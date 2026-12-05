#pragma once
#include "../IRomBrowserController.h"

/// @brief View model for the rom browser app bar
class RomBrowserAppBarViewModel
{
public:
    explicit RomBrowserAppBarViewModel(IRomBrowserController* romBrowserController)
        : _romBrowserController(romBrowserController) { }

    void NavigateUp()
    {
        _romBrowserController->BackOrClearSearch();
    }

    void ShowSearch()
    {
        _romBrowserController->ShowSearch();
    }

    /// @brief The search the browser is filtered with, "" for none.
    const char* GetSearchQuery() const
    {
        return _romBrowserController->GetSearchQuery();
    }

    void ShowMenu()
    {
        _romBrowserController->ShowMenu();
    }

    void ShowDisplaySettings()
    {
        _romBrowserController->ShowDisplaySettings();
    }

    constexpr RomBrowserLayout GetRomBrowserLayout() const
    {
        return _romBrowserController->GetRomBrowserDisplaySettings().layout;
    }

private:
    IRomBrowserController* _romBrowserController;
};
