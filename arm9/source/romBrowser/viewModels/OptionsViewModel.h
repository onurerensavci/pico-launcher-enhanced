#pragma once
#include "PublishersViewModel.h"
#include "services/options/LiveOptions.h"
#include "services/options/CoverBackground.h"
#include "gui/color/TopScreenColorFix.h"

/// @brief The options list behind the display settings' sliders button, shown
///        by the publisher list's sheet: the screen (brightness, auto-dim, the
///        top screen's colour fix), the clock, the cover background and the
///        language the highlighted game starts in. A or a tap moves a row to its
///        next value, which applies at once and is saved when the sheet closes.
class OptionsViewModel : public PublishersViewModel
{
public:
    explicit OptionsViewModel(IRomBrowserController* romBrowserController)
        : PublishersViewModel(romBrowserController)
        , _bootColorFix(gTopScreenColorFix.GetLevel())
    {
        if (romBrowserController->HasBacklightLevels())
        {
            _items[_itemCount++] = Item::Brightness;
            _items[_itemCount++] = Item::AutoDim;
        }
        _items[_itemCount++] = Item::TopColor;
        _items[_itemCount++] = Item::Clock;
        _items[_itemCount++] = Item::CoverBackground;
        if (romBrowserController->SelectedHasSaveSlots())
        {
            _gameLanguageMask = romBrowserController->GetGameLanguageMaskOfSelected();
            _gameLanguage = romBrowserController->GetGameLanguageOfSelected();
            if (_gameLanguageMask != 0)
                _items[_itemCount++] = Item::GameLanguage;
        }
    }

    const char* GetTitle() const override { return "Screen & options"; }
    const char* GetEmptyText() const override { return ""; }
    int GetStateWidth() const override { return 88; }
    bool ClosesOnPick() const override { return false; }
    u32 GetItemCount() const override { return _itemCount; }
    int GetActiveItem() const override { return -1; }

    const char* GetItemName(u32 index) const override
    {
        switch (_items[index])
        {
            case Item::Brightness: return "Brightness";
            case Item::AutoDim: return "Dim when idle";
            case Item::TopColor: return "Top screen colour";
            case Item::Clock: return "Clock";
            case Item::CoverBackground: return "Cover as background";
            default: return "Game language";
        }
    }

    void GetItemState(u32 index, char* text, u32 length) const override
    {
        static constexpr const char* kLevels[] = { "Off", "Cooler 1", "Cooler 2", "Cooler 3" };
        static constexpr const char* kClock[] = { "Off", "24 hour", "12 hour" };
        static constexpr const char* kLanguages[] =
            { "Japanese", "English", "French", "German", "Italian", "Spanish", "Chinese", "Korean" };
        const auto& settings = _romBrowserController->GetAppSettings();
        switch (_items[index])
        {
            case Item::Brightness:
                if (settings.backlightLevel < 0)
                    mini_snprintf(text, length, "Console's");
                else
                    mini_snprintf(text, length, "%d of 4", settings.backlightLevel + 1);
                break;
            case Item::AutoDim:
            {
                u32 seconds = LiveOptions::kAutoDimSeconds[settings.autoDim];
                if (seconds == 0)
                    mini_snprintf(text, length, "Off");
                else if (seconds < 60)
                    mini_snprintf(text, length, "%u seconds", seconds);
                else
                    mini_snprintf(text, length, seconds == 60 ? "%u minute" : "%u minutes", seconds / 60);
                break;
            }
            case Item::TopColor:
                // the theme's picture is only run through the fix when it loads
                mini_snprintf(text, length, settings.topScreenColorFix == _bootColorFix ? "%s" : "%s, on restart",
                    kLevels[settings.topScreenColorFix]);
                break;
            case Item::Clock:
                mini_snprintf(text, length, "%s", kClock[settings.clock]);
                break;
            case Item::CoverBackground:
                mini_snprintf(text, length, "%s", !gCoverBackground.IsSupported() ? "Not in this theme"
                    : settings.coverBackground ? "On" : "Off");
                break;
            default:
                mini_snprintf(text, length, "%s", _gameLanguage == PLOAD_GAME_LANGUAGE_AUTO
                    ? "Console's" : kLanguages[_gameLanguage]);
                break;
        }
    }

    void ActivateItem(int index) override
    {
        auto& settings = _romBrowserController->GetAppSettings();
        switch (_items[index])
        {
            case Item::Brightness:
                _romBrowserController->SetBacklightLevel(settings.backlightLevel < 0 ? 3 : (settings.backlightLevel + 1) & 3);
                return;
            case Item::AutoDim:
                settings.autoDim = settings.autoDim >= 4 ? 0 : settings.autoDim + 1;
                gLiveOptions.autoDim = settings.autoDim;
                // dimming goes back to the level set here, so there has to be one
                if (settings.autoDim != 0 && settings.backlightLevel < 0)
                    _romBrowserController->SetBacklightLevel(3);
                break;
            case Item::TopColor:
                settings.topScreenColorFix = (settings.topScreenColorFix + 1) & 3;
                break;
            case Item::Clock:
                settings.clock = settings.clock >= 2 ? 0 : settings.clock + 1;
                gLiveOptions.clock = settings.clock;
                break;
            case Item::CoverBackground:
                if (!gCoverBackground.IsSupported())
                    return;
                settings.coverBackground = !settings.coverBackground;
                gLiveOptions.coverBackground = settings.coverBackground;
                gCoverBackground.Refresh();
                break;
            default:
            {
                // the console's language comes before Japanese, which is bit 0
                u32 first = _gameLanguage == PLOAD_GAME_LANGUAGE_AUTO ? 0 : _gameLanguage + 1;
                u32 next = _gameLanguageMask & (0xFFu << first);
                _gameLanguage = next != 0 ? (PicoLoaderGameLanguage)__builtin_ctz(next) : PLOAD_GAME_LANGUAGE_AUTO;
                _romBrowserController->SetGameLanguageOfSelected(_gameLanguage);
                return;
            }
        }
        _romBrowserController->SettingsChanged();
    }

private:
    enum class Item : u8 { Brightness, AutoDim, TopColor, Clock, CoverBackground, GameLanguage };

    Item _items[6];
    u32 _itemCount = 0;
    u32 _bootColorFix;
    u32 _gameLanguageMask = 0;
    PicoLoaderGameLanguage _gameLanguage = PLOAD_GAME_LANGUAGE_AUTO;
};
