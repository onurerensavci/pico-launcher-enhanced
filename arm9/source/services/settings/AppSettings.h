#pragma once
#include <memory>
#include "core/String.h"
#include "RomBrowserDisplaySettings.h"
#include "SaveLocation.h"
#include "FileAssociation.h"

class AppSettings
{
public:
    String<char, 16> language = "english";
    String<char, 64> theme = "material";
    String<char, 256> lastUsedFilePath = "";
    /// @brief DS Lite backlight level (0 = low .. 3 = max), or -1 to leave
    ///        the firmware's level untouched (the default until the user
    ///        picks one in display settings).
    s8 backlightLevel = -1;
    SaveLocation saveLocation = SaveLocation::NextToRom;
    /// @brief Whether a launch is recorded in the game data (launch count,
    ///        play time, last played). Off, nothing about launches is
    ///        written; favorites and completed marks keep working.
    bool launchTracking = true;
    /// @brief How much the top screen's colours are shifted towards blue to make up
    ///        for a yellowed panel: 0 = off .. 3 = strong.
    u8 topScreenColorFix = 0;
    /// @brief The clock in the app bar: 0 = off, 1 = 24 hour, 2 = 12 hour.
    u8 clock = 1;
    /// @brief Dims the backlight to its lowest level when nothing was pressed for a
    ///        while, on a console with levels: 0 = off, else an index into
    ///        LiveOptions::kAutoDimSeconds.
    u8 autoDim = 0;
    /// @brief A custom theme's top screen shows the selected game's cover, enlarged
    ///        and toned down, in place of its own picture.
    bool coverBackground = false;
    static constexpr u32 EXIT_COMBO_MAX_LENGTH = 64;
    /// @brief The in-game exit combo as settings.json has it, kept to write it back
    ///        unchanged when it fits, and its keys for Pico Loader Enhanced: 0 when it
    ///        is empty or names an unknown key, and the loader turns 0 into its default.
    String<char, EXIT_COMBO_MAX_LENGTH> exitCombo = "";
    u16 exitComboKeys = 0;
    RomBrowserDisplaySettings romBrowserDisplaySettings;

    std::unique_ptr<FileAssociation[]> fileAssociations;
    u32 numberOfFileAssociations = 0;
};