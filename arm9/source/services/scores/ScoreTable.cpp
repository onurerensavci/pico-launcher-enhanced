#include "common.h"
#include <algorithm>
#include <string.h>
#include <strings.h>
#include "fat/File.h"
#include "ScoreTable.h"

#define SCORES_FILE_PATH    "/_pico/scores.txt"
// Far more than a card holds; it keeps a damaged file from eating the heap.
#define SCORES_MAX_FILE_SIZE    (256 * 1024)
#define SCORES_MAX_ENTRIES      4096

ScoreTable gScoreTable;

// FNV-1a over the name with ASCII folded to lower case, so the file matches
// whatever case the card's directory entry ends up with.
u32 ScoreTable::HashName(const char* name, u32 length)
{
    u32 hash = 2166136261u;
    for (u32 i = 0; i < length; i++)
    {
        u8 c = name[i];
        if (c >= 'A' && c <= 'Z')
            c += 'a' - 'A';
        hash ^= c;
        hash *= 16777619u;
    }
    return hash;
}

void ScoreTable::Load()
{
    _entries.reset();
    _count = 0;
    _publishers.reset();
    _publisherCount = 0;
    _gamesWithPublisherCount = 0;

    const auto file = std::make_unique<File>();
    if (file->Open(SCORES_FILE_PATH, FA_READ | FA_OPEN_EXISTING) != FR_OK)
        return; // no file is the normal case: scores are optional

    u32 fileSize = file->GetSize();
    if (fileSize == 0 || fileSize > SCORES_MAX_FILE_SIZE)
    {
        LOG_ERROR("Ignoring scores file of %d bytes\n", fileSize);
        return;
    }

    std::unique_ptr<char[]> data(new(cache_align) char[fileSize]);
    u32 bytesRead = 0;
    if (file->Read(data.get(), fileSize, bytesRead) != FR_OK || bytesRead != fileSize)
    {
        LOG_ERROR("Couldn't read scores file\n");
        return;
    }

    // Count the lines first so the table is one allocation of the right size.
    u32 lineCount = 1;
    for (u32 i = 0; i < fileSize; i++)
        lineCount += data[i] == '\n';
    lineCount = std::min<u32>(lineCount, SCORES_MAX_ENTRIES);
    auto entries = std::make_unique<Entry[]>(lineCount);

    auto publishers = std::make_unique<Publisher[]>(MaxPublishers);
    u32 publisherCount = 0;

    u32 count = 0;
    u32 pos = 0;
    // A UTF-8 byte order mark is what Windows editors put in front.
    if (fileSize >= 3 && (u8)data[0] == 0xEF && (u8)data[1] == 0xBB && (u8)data[2] == 0xBF)
        pos = 3;
    while (pos < fileSize && count < lineCount)
    {
        u32 lineEnd = pos;
        while (lineEnd < fileSize && data[lineEnd] != '\n')
            lineEnd++;
        u32 end = lineEnd;
        if (end > pos && data[end - 1] == '\r')
            end--;
        u32 nextLine = lineEnd + 1;

        if (end <= pos || data[pos] == '#')
        {
            pos = nextLine;
            continue;
        }

        // score: up to three digits, or "-" or nothing for none
        u32 i = pos;
        int score = NoScore;
        if (i < end && data[i] == '-')
        {
            i++;
        }
        else if (i < end && data[i] >= '0' && data[i] <= '9')
        {
            u32 value = 0;
            u32 digits = 0;
            while (i < end && data[i] >= '0' && data[i] <= '9' && digits < 3)
            {
                value = value * 10 + (data[i] - '0');
                i++;
                digits++;
            }
            if (value <= 100)
                score = value;
        }
        if (i >= end || data[i] != '\t')
        {
            pos = nextLine;
            continue;
        }
        u32 nameStart = i + 1;
        u32 nameEnd = nameStart;
        while (nameEnd < end && data[nameEnd] != '\t')
            nameEnd++;
        if (nameEnd == nameStart)
        {
            pos = nextLine;
            continue;
        }

        int publisher = NoPublisher;
        if (nameEnd < end)
        {
            u32 publisherStart = nameEnd + 1;
            u32 publisherEnd = end;
            // trailing spaces or tabs would make two names of one publisher
            while (publisherEnd > publisherStart &&
                (data[publisherEnd - 1] == ' ' || data[publisherEnd - 1] == '\t'))
                publisherEnd--;
            u32 length = std::min<u32>(publisherEnd - publisherStart, MaxPublisherNameLength);
            if (length > 0)
            {
                for (u32 p = 0; p < publisherCount; p++)
                {
                    if (strlen(publishers[p].name) == length &&
                        !strncasecmp(publishers[p].name, &data[publisherStart], length))
                    {
                        publisher = p;
                        break;
                    }
                }
                if (publisher == NoPublisher && publisherCount < MaxPublishers)
                {
                    memcpy(publishers[publisherCount].name, &data[publisherStart], length);
                    publishers[publisherCount].name[length] = 0;
                    publishers[publisherCount].gameCount = 0;
                    publisher = publisherCount++;
                }
            }
        }

        if (score != NoScore || publisher != NoPublisher)
        {
            entries[count].hash = HashName(&data[nameStart], nameEnd - nameStart);
            entries[count].score = score;
            entries[count].publisher = publisher;
            if (publisher != NoPublisher)
                publishers[publisher].gameCount++;
            count++;
        }
        pos = nextLine;
    }

    // Number the publishers by game count, most first, then by name: the list
    // shows them in this order.
    u8 order[MaxPublishers];
    for (u32 p = 0; p < publisherCount; p++)
        order[p] = p;
    std::sort(order, order + publisherCount, [&publishers] (u8 a, u8 b)
    {
        if (publishers[a].gameCount != publishers[b].gameCount)
            return publishers[a].gameCount > publishers[b].gameCount;
        return strcasecmp(publishers[a].name, publishers[b].name) < 0;
    });
    s16 newNumber[MaxPublishers];
    auto sortedPublishers = std::make_unique<Publisher[]>(std::max<u32>(publisherCount, 1));
    u32 gamesWithPublisher = 0;
    for (u32 p = 0; p < publisherCount; p++)
    {
        newNumber[order[p]] = p;
        sortedPublishers[p] = publishers[order[p]];
        gamesWithPublisher += publishers[order[p]].gameCount;
    }
    for (u32 e = 0; e < count; e++)
    {
        if (entries[e].publisher != NoPublisher)
            entries[e].publisher = newNumber[entries[e].publisher];
    }

    std::sort(entries.get(), entries.get() + count,
        [] (const Entry& a, const Entry& b) { return a.hash < b.hash; });
    _entries = std::move(entries);
    _count = count;
    _publishers = std::move(sortedPublishers);
    _publisherCount = publisherCount;
    _gamesWithPublisherCount = gamesWithPublisher;
    LOG_DEBUG("Loaded %d scores, %d publishers\n", count, publisherCount);
}

const ScoreTable::Entry* ScoreTable::FindEntry(const TCHAR* fileName) const
{
    if (_count == 0 || !fileName)
        return nullptr;
    u32 hash = HashName(fileName, strlen(fileName));
    const Entry* begin = _entries.get();
    const Entry* end = begin + _count;
    const Entry* it = std::lower_bound(begin, end, hash,
        [] (const Entry& entry, u32 value) { return entry.hash < value; });
    if (it == end || it->hash != hash)
        return nullptr;
    return it;
}

int ScoreTable::Find(const TCHAR* fileName) const
{
    const Entry* entry = FindEntry(fileName);
    return entry ? entry->score : NoScore;
}

int ScoreTable::FindPublisher(const TCHAR* fileName) const
{
    const Entry* entry = FindEntry(fileName);
    return entry ? entry->publisher : NoPublisher;
}
