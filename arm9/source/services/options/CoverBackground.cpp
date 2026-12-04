#include "common.h"
#include <string.h>
#include <new>
#include <nds/arm9/background.h>
#include "gui/color/TopScreenColorFix.h"
#include "LiveOptions.h"
#include "CoverBackground.h"

LiveOptions gLiveOptions;
CoverBackground gCoverBackground;

#define SCREEN_WIDTH    256
#define SCREEN_HEIGHT   192
#define COVER_STRIDE    128
#define COVER_WIDTH     106
#define COVER_HEIGHT    96
#define ROWS_PER_FRAME  8
#define SETTLE_FRAMES   14

static u16* picture() { return (u16*)((u8*)BG_GFX_SUB + 0x8000); }

void CoverBackground::OnThemePictureLoaded()
{
    _supported = true;
    _showsCover = false;
    _themePicture.reset();
    _state = _hasCover ? State::Waiting : State::Idle;
    _wait = SETTLE_FRAMES;
}

bool CoverBackground::Prepare()
{
    if (!_themePicture)
    {
        _themePicture.reset(new(std::nothrow) u16[SCREEN_WIDTH * SCREEN_HEIGHT]);
        if (!_themePicture)
            return false;
        memcpy(_themePicture.get(), picture(), SCREEN_WIDTH * SCREEN_HEIGHT * 2);
        // a theme drawn dark keeps the cover dark, a light one washes it out
        u32 sum = 0;
        for (u32 i = 0; i < SCREEN_WIDTH * SCREEN_HEIGHT; i += 37)
        {
            u32 c = _themePicture[i];
            sum += (c & 31) + ((c >> 5) & 31) * 2 + ((c >> 10) & 31);
        }
        _darkTheme = sum / (SCREEN_WIDTH * SCREEN_HEIGHT / 37) < 62;
    }
    return true;
}

void CoverBackground::SetCover(const u8* bitmap, const u16* palette)
{
    if (!bitmap || !palette)
    {
        _hasCover = false;
    }
    else
    {
        if (!_cover)
            _cover.reset(new(std::nothrow) u8[COVER_STRIDE * COVER_HEIGHT]);
        if (!_colors)
            _colors.reset(new(std::nothrow) u8[256 * 3]);
        if (!_cover || !_colors)
            return;
        memcpy(_cover.get(), bitmap, COVER_STRIDE * COVER_HEIGHT);
        for (u32 i = 0; i < 256; i++)
        {
            u32 c = gTopScreenColorFix.Apply(palette[i]);
            _colors[i * 3] = c & 31;
            _colors[i * 3 + 1] = (c >> 5) & 31;
            _colors[i * 3 + 2] = (c >> 10) & 31;
        }
        _hasCover = true;
    }
    _state = State::Waiting;
    _wait = SETTLE_FRAMES;
}

void CoverBackground::Step()
{
    if (!_supported || _state == State::Idle)
        return;
    bool wantCover = _hasCover && gLiveOptions.coverBackground;
    if (_state == State::Waiting)
    {
        if (_wait != 0)
        {
            _wait--;
            return;
        }
        if (!wantCover)
        {
            if (_showsCover && _themePicture)
                memcpy(picture(), _themePicture.get(), SCREEN_WIDTH * SCREEN_HEIGHT * 2);
            _showsCover = false;
            _state = State::Idle;
            return;
        }
        if (!Prepare())
        {
            _state = State::Idle;
            return;
        }
        _row = 0;
        _state = State::Painting;
    }

    // The cover fills the width and is cut evenly above and below: 256 px from
    // its 106, which makes 232 of its 96 rows, of which the middle 192 show.
    // 8.8 fixed point steps through the source, with the two nearest pixels of
    // the two nearest rows mixed.
    constexpr u32 step = (COVER_WIDTH - 1) * 256 / (SCREEN_WIDTH - 1);
    constexpr u32 yStart = (COVER_HEIGHT * 256 - SCREEN_HEIGHT * step) / 2;
    const u8* cover = _cover.get();
    const u8* colors = _colors.get();
    u16* dst = picture() + _row * SCREEN_WIDTH;
    // 13/32 of the cover over black, or 14/32 of it over white
    const u32 scale = _darkTheme ? 13 : 14;
    const u32 base = _darkTheme ? 0 : 31 * 18 * 256;
    for (u32 n = 0; n < ROWS_PER_FRAME && _row < SCREEN_HEIGHT; n++, _row++)
    {
        u32 sy = yStart + _row * step;
        u32 fy = sy & 255;
        u32 y0 = sy >> 8;
        u32 y1 = y0 + 1 < COVER_HEIGHT ? y0 + 1 : y0;
        // rows are stored bottom up
        const u8* row0 = cover + (COVER_HEIGHT - 1 - y0) * COVER_STRIDE;
        const u8* row1 = cover + (COVER_HEIGHT - 1 - y1) * COVER_STRIDE;
        u32 sx = 0;
        for (u32 x = 0; x < SCREEN_WIDTH; x++, sx += step)
        {
            u32 fx = sx & 255;
            u32 x0 = sx >> 8;
            u32 x1 = x0 + 1 < COVER_WIDTH ? x0 + 1 : x0;
            const u8* c00 = colors + row0[x0] * 3;
            const u8* c01 = colors + row0[x1] * 3;
            const u8* c10 = colors + row1[x0] * 3;
            const u8* c11 = colors + row1[x1] * 3;
            u32 out = 0x8000;
            for (u32 ch = 0; ch < 3; ch++)
            {
                u32 top = c00[ch] * (256 - fx) + c01[ch] * fx;
                u32 bottom = c10[ch] * (256 - fx) + c11[ch] * fx;
                u32 v = (top * (256 - fy) + bottom * fy) >> 8; // 5.8
                v = (v * scale + base) >> 13;
                out |= (v > 31 ? 31 : v) << (ch * 5);
            }
            *dst++ = out;
        }
    }
    _showsCover = true;
    if (_row >= SCREEN_HEIGHT)
        _state = State::Idle;
}
