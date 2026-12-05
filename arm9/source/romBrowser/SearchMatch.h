#pragma once
#include <string.h>
#include <ctype.h>

/// @brief Matching for the search sheet. A name and a query are both reduced to their
///        letters and digits, lower case, with the accented Latin letters of UTF-8 names
///        turned into their plain ones, so "heartgold" finds "Pokemon - HeartGold Version"
///        and "pokemon" finds "Pokémon". A file's extension is left out.
namespace SearchMatch
{
    /// @brief The longest query the sheet takes.
    static constexpr unsigned kMaxQueryLength = 24;

    /// @brief The plain letter of the two-byte UTF-8 character 0xC3 nn, or 0 for none.
    inline char FoldLatin1(unsigned char second)
    {
        // U+00C0 to U+00FF: second byte 0x80 to 0xBF, the lower case half from 0xA0
        static const char kFold[64 + 1] =
            "aaaaaaaceeeeiiii" // C0-CF
            "dnooooo\0ouuuuyts" // D0-DF (D7 is the multiplication sign)
            "aaaaaaaceeeeiiii" // E0-EF
            "dnooooo\0ouuuuyty"; // F0-FF (F7 is the division sign)
        if (second < 0x80 || second > 0xBF)
            return 0;
        return kFold[second - 0x80];
    }

    /// @brief Writes the letters and digits of text up to end, lower case, to buffer.
    inline void Normalize(const char* text, const char* end, char* buffer, unsigned bufferLength)
    {
        unsigned length = 0;
        const unsigned char* p = (const unsigned char*)text;
        while ((const char*)p < end && *p != 0 && length + 1 < bufferLength)
        {
            unsigned char c = *p++;
            char plain = 0;
            if (c < 0x80)
            {
                if (isalnum(c))
                    plain = (char)tolower(c);
            }
            else if (c == 0xC3 && (const char*)p < end && *p != 0)
            {
                plain = FoldLatin1(*p++);
            }
            if (plain)
                buffer[length++] = plain;
        }
        buffer[length] = 0;
    }

    /// @brief Whether the name holds the query, which is in letters and digits already,
    ///        either case. An empty query matches everything.
    inline bool Matches(const char* fileName, bool isFolder, const char* query)
    {
        if (!query || query[0] == 0)
            return true;
        char normalizedQuery[kMaxQueryLength + 1];
        Normalize(query, query + strlen(query), normalizedQuery, sizeof(normalizedQuery));
        if (normalizedQuery[0] == 0)
            return true;

        const char* end = isFolder ? nullptr : strrchr(fileName, '.');
        if (!end || end == fileName)
            end = fileName + strlen(fileName);
        char name[256];
        Normalize(fileName, end, name, sizeof(name));
        return strstr(name, normalizedQuery) != nullptr;
    }
}
