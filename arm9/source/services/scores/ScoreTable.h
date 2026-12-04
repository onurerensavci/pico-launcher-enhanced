#pragma once
#include <memory>

/// @brief Review scores (for example Metacritic's) and publishers for the games
///        on the card, read once at boot from /_pico/scores.txt.
///
///        Each line is `<score><TAB><file name>[<TAB><publisher>]`, the score 0
///        to 100, or `-` (or nothing) for a game that only has a publisher;
///        lines starting with # are comments. Games are matched by file name,
///        like gamedata.json and for the same reason (see
///        IGameDataService::GetEntry): the browser sorts a raw directory listing
///        that has no game codes, and reading every rom header just to sort would
///        make big folders slow.
///
///        Only a hash of each name is kept, so the table stays a few KB however
///        long the names are; a hash collision can at worst show a wrong score.
///
///        The publishers are numbered by how many games they have, most first, so
///        the publisher list can show them in that order and the browser's filter
///        can compare numbers instead of names.
class ScoreTable
{
public:
    static constexpr int NoScore = -1;
    static constexpr int NoPublisher = -1;
    static constexpr u32 MaxPublishers = 250;
    static constexpr u32 MaxPublisherNameLength = 31;

    void Load();

    /// @brief Returns the score of the given file, or NoScore.
    int Find(const TCHAR* fileName) const;

    /// @brief Returns the publisher number of the given file, or NoPublisher.
    int FindPublisher(const TCHAR* fileName) const;

    bool IsEmpty() const { return _count == 0; }

    u32 GetPublisherCount() const { return _publisherCount; }
    const char* GetPublisherName(u32 publisher) const { return _publishers[publisher].name; }
    /// @brief How many games of the file have this publisher.
    u32 GetPublisherGameCount(u32 publisher) const { return _publishers[publisher].gameCount; }
    /// @brief How many games of the file have a publisher at all.
    u32 GetGamesWithPublisherCount() const { return _gamesWithPublisherCount; }

private:
    struct Entry
    {
        u32 hash;
        s16 score;
        s16 publisher;
    };

    struct Publisher
    {
        char name[MaxPublisherNameLength + 1];
        u16 gameCount;
    };

    std::unique_ptr<Entry[]> _entries;
    u32 _count = 0;
    std::unique_ptr<Publisher[]> _publishers;
    u32 _publisherCount = 0;
    u32 _gamesWithPublisherCount = 0;

    const Entry* FindEntry(const TCHAR* fileName) const;
    static u32 HashName(const char* name, u32 length);
};

extern ScoreTable gScoreTable;
