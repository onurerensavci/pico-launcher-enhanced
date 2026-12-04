#include "common.h"
#include <algorithm>
#include <string.h>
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

        if (end > pos && data[pos] != '#')
        {
            u32 i = pos;
            u32 score = 0;
            u32 digits = 0;
            while (i < end && data[i] >= '0' && data[i] <= '9' && digits < 3)
            {
                score = score * 10 + (data[i] - '0');
                i++;
                digits++;
            }
            if (digits > 0 && i < end && data[i] == '\t' && score <= 100 && i + 1 < end)
            {
                entries[count].hash = HashName(&data[i + 1], end - (i + 1));
                entries[count].score = score;
                count++;
            }
        }
        pos = lineEnd + 1;
    }

    std::sort(entries.get(), entries.get() + count,
        [] (const Entry& a, const Entry& b) { return a.hash < b.hash; });
    _entries = std::move(entries);
    _count = count;
    LOG_DEBUG("Loaded %d scores\n", count);
}

int ScoreTable::Find(const TCHAR* fileName) const
{
    if (_count == 0 || !fileName)
        return NoScore;
    u32 hash = HashName(fileName, strlen(fileName));
    const Entry* begin = _entries.get();
    const Entry* end = begin + _count;
    const Entry* it = std::lower_bound(begin, end, hash,
        [] (const Entry& entry, u32 value) { return entry.hash < value; });
    if (it == end || it->hash != hash)
        return NoScore;
    return it->score;
}
