#pragma once
#include "common.h"
#include <memory>

/// @brief Paints the selected game's cover over a custom theme's top screen
///        picture: enlarged to fill the screen, smoothed and toned towards the
///        theme's own brightness so its text stays readable. Painted a few rows
///        a frame once the selection has settled, so scrolling stays smooth; the
///        theme's picture comes back for a game without a cover.
class CoverBackground
{
public:
    /// @brief The theme has just put its picture in the top screen's bitmap.
    void OnThemePictureLoaded();
    /// @brief The theme has no bitmap to paint over.
    void OnNoThemePicture() { _supported = false; }
    bool IsSupported() const { return _supported; }

    /// @brief The cover to show: a 128x96 bitmap of palette indices, rows bottom
    ///        up, of which the first 106 columns are the cover, or nullptr for none.
    void SetCover(const u8* bitmap, const u16* palette);
    /// @brief The setting changed: paint the cover or bring the theme's picture back.
    void Refresh()
    {
        _state = State::Waiting;
        _wait = 0;
    }
    /// @brief Once a frame, outside vblank.
    void Step();

private:
    enum class State : u8 { Idle, Waiting, Painting };

    bool _supported = false;
    bool _showsCover = false;
    bool _hasCover = false;
    bool _darkTheme = true;
    State _state = State::Idle;
    u8 _wait = 0;
    u16 _row = 0;
    std::unique_ptr<u16[]> _themePicture;
    std::unique_ptr<u8[]> _cover;
    /// The cover's palette, toned, as 5-bit r, g, b.
    std::unique_ptr<u8[]> _colors;

    bool Prepare();
};

extern CoverBackground gCoverBackground;
