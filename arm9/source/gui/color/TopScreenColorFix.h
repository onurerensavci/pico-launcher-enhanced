#pragma once
#include "common.h"

/// @brief Evens out a top screen that has turned yellow with age: every colour
///        the top screen shows passes through here, losing a little red and
///        green and gaining a little blue. Set once at start from settings.json
///        ("topScreenColorFix": 0 = off .. 3 = strong).
class TopScreenColorFix
{
public:
    void SetLevel(u32 level);
    u32 GetLevel() const { return _level; }
    bool IsOn() const { return _level != 0; }

    /// @brief A BGR555 colour as the top screen should show it; bit 15 is kept.
    u16 Apply(u16 color) const
    {
        return (color & 0x8000) | _r[color & 31] | (_g[(color >> 5) & 31] << 5) | (_b[(color >> 10) & 31] << 10);
    }

    void ApplyTo(u16* colors, u32 count) const;
    void ApplyTo(vu16* colors, u32 count) const;

private:
    u32 _level = 0;
    u8 _r[32], _g[32], _b[32];
};

extern TopScreenColorFix gTopScreenColorFix;
