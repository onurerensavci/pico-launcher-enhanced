#pragma once
#include <memory>

/// @brief Review scores (for example Metacritic's) for the games on the card,
///        read once at boot from /_pico/scores.txt.
///
///        Each line is `<score><TAB><file name>`, the score 0 to 100; lines
///        starting with # are comments. Games are matched by file name, like
///        gamedata.json and for the same reason (see IGameDataService::GetEntry):
///        the browser sorts a raw directory listing that has no game codes, and
///        reading every rom header just to sort would make big folders slow.
///
///        Only a hash of each name is kept, so the table stays a few KB however
///        long the names are; a hash collision can at worst show a wrong score.
class ScoreTable
{
public:
    static constexpr int NoScore = -1;

    void Load();

    /// @brief Returns the score of the given file, or NoScore.
    int Find(const TCHAR* fileName) const;

    bool IsEmpty() const { return _count == 0; }

private:
    struct Entry
    {
        u32 hash;
        u32 score;
    };

    std::unique_ptr<Entry[]> _entries;
    u32 _count = 0;

    static u32 HashName(const char* name, u32 length);
};

extern ScoreTable gScoreTable;
