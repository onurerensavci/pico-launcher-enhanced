#pragma once
#include "gui/views/ViewContainer.h"
#include "AppBarView.h"
#include "gui/views/Label2DView.h"
#include "../viewModels/RomBrowserAppBarViewModel.h"

class RomBrowserDisplayMode;
struct MaterialColorScheme;
class IRomBrowserViewFactory;

class RomBrowserAppBarView : public ViewContainer
{
    SHARED_ONLY(RomBrowserAppBarView)

public:
    void InitVram(const VramContext& vramContext) override;
    void Update() override;
    void Draw(GraphicsContext& graphicsContext) override;

    Rectangle GetBounds() const override
    {
        return Rectangle(0, 0, 256, 192);
    }

    SharedPtr<View> MoveFocus(const SharedPtr<View>& currentFocus, FocusMoveDirection direction, View* source) override;

    void Focus(FocusManager& focusManager)
    {
        _appBarView->Focus(focusManager, 0);
    }

private:
    enum AppBarButton
    {
        APP_BAR_BUTTON_BACK = 0,
        // next to back, at the start of the bar: it filters the folder, and the
        // search it holds is written after it
        APP_BAR_BUTTON_SEARCH,

        // Recents, the favorites and completed filters, delete and the panels
        // that sat behind long presses are all written out in the menu this
        // button opens: six buttons down to three, one more than upstream.
        APP_BAR_BUTTON_MENU,
        APP_BAR_BUTTON_DISPLAY_SETTINGS,
        // APP_BAR_BUTTON_SETTINGS
    };

    RomBrowserAppBarViewModel* _viewModel;
    SharedPtr<AppBarView> _appBarView;
    u32 _batteryDotVramOffset = 0;
    bool _hasBatteryDot = false;
    SharedPtr<Label2DView> _clockLabel;
    /// @brief The search the browser is filtered with, after the search button in a bar
    ///        along the top; a bar down the side has no room, and only tints the button.
    SharedPtr<Label2DView> _searchLabel;
    const MaterialColorScheme* _materialColorScheme;
    u32 _clockFrames = 0;
    u32 _clockMode = 0xFF;
    u32 _clockStamp = 0xFFFE;

    RomBrowserAppBarView(
        RomBrowserAppBarViewModel* viewModel, const RomBrowserDisplayMode& displayMode,
        const IRomBrowserViewFactory* romBrowserViewFactory);
};
