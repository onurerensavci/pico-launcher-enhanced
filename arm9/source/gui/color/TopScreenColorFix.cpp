#include "common.h"
#include "TopScreenColorFix.h"

TopScreenColorFix gTopScreenColorFix;

// Per level, in 1/256: how much red and green stay, and how much blue grows.
// A yellowed panel is short on blue; taking a little red and green as well
// keeps whites white instead of turning them blue.
static const u16 kRed[4] = { 256, 243, 230, 216 };
static const u16 kGreen[4] = { 256, 249, 242, 234 };
static const u16 kBlue[4] = { 256, 276, 296, 316 };

void TopScreenColorFix::SetLevel(u32 level)
{
    _level = level > 3 ? 3 : level;
    _generation++;
    for (u32 i = 0; i < 32; i++)
    {
        u32 r = (i * kRed[_level] + 128) >> 8;
        u32 g = (i * kGreen[_level] + 128) >> 8;
        u32 b = (i * kBlue[_level] + 128) >> 8;
        _r[i] = r > 31 ? 31 : r;
        _g[i] = g > 31 ? 31 : g;
        _b[i] = b > 31 ? 31 : b;
    }
}

void TopScreenColorFix::ApplyTo(u16* colors, u32 count) const
{
    if (_level == 0)
        return;
    for (u32 i = 0; i < count; i++)
        colors[i] = Apply(colors[i]);
}

void TopScreenColorFix::ApplyTo(vu16* colors, u32 count) const
{
    if (_level == 0)
        return;
    for (u32 i = 0; i < count; i++)
        colors[i] = Apply(colors[i]);
}
