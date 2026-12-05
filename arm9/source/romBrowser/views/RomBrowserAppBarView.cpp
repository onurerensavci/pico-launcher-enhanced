#include "common.h"
#include "../viewModels/RomBrowserAppBarViewModel.h"
#include "gui/GraphicsContext.h"
#include "gui/VramContext.h"
#include "backIcon.h"
#include "settingsIcon.h"
#include "moreIcon.h"
#include "searchIcon.h"
#include "hGridIcon.h"
#include "vGridIcon.h"
#include "bannerListIcon.h"
#include "coverflowIcon.h"
#include "listIcon.h"
#include "batteryDot.h"
#include "sharedMemory.h"
#include "gui/OamBuilder.h"
#include "gui/palette/GradientPalette.h"
#include "gui/IVramManager.h"
#include "../DisplayMode/RomBrowserDisplayMode.h"
#include "../Theme/IRomBrowserViewFactory.h"
#include "themes/material/MaterialColorScheme.h"
#include "themes/IFontRepository.h"
#include "services/options/LiveOptions.h"
#include "core/mini-printf.h"
#include "sharedMemory.h"
#include "../SearchMatch.h"
#include "RomBrowserAppBarView.h"

RomBrowserAppBarView::RomBrowserAppBarView(
    RomBrowserAppBarViewModel* viewModel, const RomBrowserDisplayMode& displayMode,
    const IRomBrowserViewFactory* romBrowserViewFactory)
    : _viewModel(viewModel)
{
    _appBarView = displayMode.CreateAppBarView(romBrowserViewFactory, 2, 2);
    _materialColorScheme = romBrowserViewFactory->GetMaterialColorScheme();
    AddChildTail(_appBarView.GetPointer());

    // The clock: white on a custom theme's dark band, the surface's own text
    // colour on Material.
    _clockLabel = Label2DView::CreateShared(32, 16, 8,
        romBrowserViewFactory->GetFontRepository()->GetFont(FontType::Medium10));
    const auto scheme = romBrowserViewFactory->GetMaterialColorScheme();
    if (romBrowserViewFactory->HasAppBarScrim())
    {
        _clockLabel->SetBackgroundColor(Rgb<8, 8, 8>(40, 40, 40));
        _clockLabel->SetForegroundColor(Rgb<8, 8, 8>(255, 255, 255));
    }
    else
    {
        _clockLabel->SetBackgroundColor(scheme->GetColor(md::sys::color::inverseOnSurface));
        _clockLabel->SetForegroundColor(scheme->onSurfaceVariant);
    }
    AddChildTail(_clockLabel.GetPointer());

    _searchLabel = Label2DView::CreateShared(96, 16, SearchMatch::kMaxQueryLength + 2,
        romBrowserViewFactory->GetFontRepository()->GetFont(FontType::Medium10));
    _searchLabel->SetEllipsisStyle(LabelView::EllipsisStyle::Ellipsis);
    if (romBrowserViewFactory->HasAppBarScrim())
        _searchLabel->SetBackgroundColor(Rgb<8, 8, 8>(40, 40, 40));
    else
        _searchLabel->SetBackgroundColor(scheme->GetColor(md::sys::color::inverseOnSurface));
    _searchLabel->SetForegroundColor(scheme->primary);
    const char* query = _viewModel->GetSearchQuery();
    if (query[0] != 0 && _appBarView->GetOrientation() == AppBarView::Orientation::Horizontal)
    {
        char text[SearchMatch::kMaxQueryLength + 3];
        mini_snprintf(text, sizeof(text), "\"%s\"", query);
        _searchLabel->SetText(text);
        AddChildTail(_searchLabel.GetPointer());
    }
    if (query[0] != 0)
        _appBarView->SetButtonIconColorOverride(APP_BAR_BUTTON_SEARCH, scheme->primary);

    _appBarView->SetButtonAction(APP_BAR_BUTTON_BACK, [] (IconButtonView* sender, void* arg)
    {
        ((RomBrowserAppBarViewModel*)arg)->NavigateUp();
    }, _viewModel);
    _appBarView->SetButtonAction(APP_BAR_BUTTON_SEARCH, [] (IconButtonView* sender, void* arg)
    {
        ((RomBrowserAppBarViewModel*)arg)->ShowSearch();
    }, _viewModel);
    _appBarView->SetButtonAction(APP_BAR_BUTTON_MENU, [] (IconButtonView* sender, void* arg)
    {
        ((RomBrowserAppBarViewModel*)arg)->ShowMenu();
    }, _viewModel);
    _appBarView->SetButtonAction(APP_BAR_BUTTON_DISPLAY_SETTINGS, [] (IconButtonView* sender, void* arg)
    {
        ((RomBrowserAppBarViewModel*)arg)->ShowDisplaySettings();
    }, _viewModel);
}

void RomBrowserAppBarView::InitVram(const VramContext& vramContext)
{
    ViewContainer::InitVram(vramContext);

    const auto objVramManager = vramContext.GetObjVramManager();
    if (objVramManager)
    {
        u32 backIconVramOffset = objVramManager->Alloc(backIconTilesLen);
        dma_ntrCopy32(3, backIconTiles, objVramManager->GetVramAddress(backIconVramOffset), backIconTilesLen);
        _appBarView->SetButtonIcon(APP_BAR_BUTTON_BACK, backIconVramOffset);

        u32 settingsIconVramOffset = objVramManager->Alloc(settingsIconTilesLen);
        dma_ntrCopy32(3, settingsIconTiles, objVramManager->GetVramAddress(settingsIconVramOffset), settingsIconTilesLen);
        _appBarView->SetButtonIcon(APP_BAR_BUTTON_DISPLAY_SETTINGS, settingsIconVramOffset);

        _batteryDotVramOffset = objVramManager->Alloc(batteryDotTilesLen);
        dma_ntrCopy32(3, batteryDotTiles, objVramManager->GetVramAddress(_batteryDotVramOffset), batteryDotTilesLen);
        _hasBatteryDot = true;

        u32 searchIconVramOffset = objVramManager->Alloc(searchIconTilesLen);
        dma_ntrCopy32(3, searchIconTiles, objVramManager->GetVramAddress(searchIconVramOffset), searchIconTilesLen);
        _appBarView->SetButtonIcon(APP_BAR_BUTTON_SEARCH, searchIconVramOffset);

        u32 moreIconVramOffset = objVramManager->Alloc(moreIconTilesLen);
        dma_ntrCopy32(3, moreIconTiles, objVramManager->GetVramAddress(moreIconVramOffset), moreIconTilesLen);
        _appBarView->SetButtonIcon(APP_BAR_BUTTON_MENU, moreIconVramOffset);

        // u32 settingsIconVramOffset = objVramManager->Alloc(settingsIconTilesLen);
        // dma_ntrCopy32(3, settingsIconTiles, objVramManager->GetVramAddress(settingsIconVramOffset), settingsIconTilesLen);
        // _appBarView->SetButtonIcon(APP_BAR_BUTTON_SETTINGS, settingsIconVramOffset);

        // u32 recentIconVramOffset = objVramManager->Alloc(recentIconTilesLen);
        // dma_ntrCopy32(3, recentIconTiles, objVramManager->GetVramAddress(recentIconVramOffset), recentIconTilesLen);
        // _appBarView->SetButtonIcon(APP_BAR_BUTTON_RECENT, recentIconVramOffset);

        // u32 displaySettingsIconVramOffset;
        // switch (_viewModel->GetRomBrowserLayout())
        // {
        //     case RomBrowserLayout::HorizontalIconGrid:
        //     default:
        //     {
        //         displaySettingsIconVramOffset = objVramManager->Alloc(hGridIconTilesLen);
        //         dma_ntrCopy32(3, hGridIconTiles, objVramManager->GetVramAddress(displaySettingsIconVramOffset), hGridIconTilesLen);
        //         break;
        //     }
        //     case RomBrowserLayout::VerticalIconGrid:
        //     {
        //         displaySettingsIconVramOffset = objVramManager->Alloc(vGridIconTilesLen);
        //         dma_ntrCopy32(3, vGridIconTiles, objVramManager->GetVramAddress(displaySettingsIconVramOffset), vGridIconTilesLen);
        //         break;
        //     }
        //     case RomBrowserLayout::BannerList:
        //     {
        //         displaySettingsIconVramOffset = objVramManager->Alloc(bannerListIconTilesLen);
        //         dma_ntrCopy32(3, bannerListIconTiles, objVramManager->GetVramAddress(displaySettingsIconVramOffset), bannerListIconTilesLen);
        //         break;
        //     }
        //     case RomBrowserLayout::FileList:
        //     {
        //         displaySettingsIconVramOffset = objVramManager->Alloc(listIconTilesLen);
        //         dma_ntrCopy32(3, listIconTiles, objVramManager->GetVramAddress(displaySettingsIconVramOffset), listIconTilesLen);
        //         break;
        //     }
        //     case RomBrowserLayout::CoverFlow:
        //     {
        //         displaySettingsIconVramOffset = objVramManager->Alloc(coverflowIconTilesLen);
        //         dma_ntrCopy32(3, coverflowIconTiles, objVramManager->GetVramAddress(displaySettingsIconVramOffset), coverflowIconTilesLen);
        //         break;
        //     }
        // }
        // _appBarView->SetButtonIcon(APP_BAR_BUTTON_DISPLAY_SETTINGS, displaySettingsIconVramOffset);
    }
}

static u32 fromBcd(u32 value)
{
    return (value >> 4) * 10 + (value & 0xF);
}

// The clock sits before the battery light: left of it in a bar along the top,
// above it in a bar down the side. The ARM7 keeps the time in shared memory.
void RomBrowserAppBarView::Update()
{
    auto menu = _appBarView->GetButtonBounds(APP_BAR_BUTTON_MENU);
    if (_appBarView->GetOrientation() == AppBarView::Orientation::Horizontal)
    {
        _clockLabel->SetHorizontalAlignment(Alignment::End);
        _clockLabel->SetPosition(menu.GetX() - 18 - 6 - 32, menu.GetY() + 9);
    }
    else
    {
        _clockLabel->SetHorizontalAlignment(Alignment::Center);
        _clockLabel->SetPosition(menu.GetX(), menu.GetY() - 18 - 4 - 12);
    }

    auto search = _appBarView->GetButtonBounds(APP_BAR_BUTTON_SEARCH);
    _searchLabel->SetPosition(search.GetX() + search.GetWidth() + 2, search.GetY() + 9);

    u32 mode = gLiveOptions.clock;
    if (mode != _clockMode || ++_clockFrames >= 60)
    {
        _clockFrames = 0;
        _clockMode = mode;
        char text[8] = "";
        u32 stamp = 0xFFFF;
        if (mode != 0)
        {
            u32 clock = SHARED_CLOCK;
            u32 hour = fromBcd(SHARED_CLOCK_HOUR(clock));
            u32 minute = fromBcd(SHARED_CLOCK_MINUTE(clock));
            if ((clock & SHARED_CLOCK_VALID) && hour < 24 && minute < 60)
            {
                stamp = hour * 60 + minute;
                if (mode == 2)
                    hour = hour % 12 == 0 ? 12 : hour % 12;
                mini_snprintf(text, sizeof(text), mode == 2 ? "%d:%02d" : "%02d:%02d", hour, minute);
            }
        }
        if (stamp != _clockStamp || text[0] == 0)
        {
            _clockStamp = stamp;
            _clockLabel->SetText(text);
        }
    }
    ViewContainer::Update();
}

// The battery light: a dot next to the menu button, green, yellow or red. A DS
// or DS Lite only tells whether the battery is low, and a DS Lite whether a
// charger is in, so there green is fine, yellow is charging and red is low;
// a DSi gives a level, and the three colours split it (see BatteryState).
void RomBrowserAppBarView::Draw(GraphicsContext& graphicsContext)
{
    ViewContainer::Draw(graphicsContext);
    u16 state = SHARED_BATTERY;
    if (!_hasBatteryDot || state == BATTERY_STATE_UNKNOWN || state > BATTERY_STATE_LOW)
        return;
    const Rgb<8, 8, 8> color = state == BATTERY_STATE_GOOD ? Rgb<8, 8, 8>(102, 204, 51)
        : state == BATTERY_STATE_MEDIUM ? Rgb<8, 8, 8>(255, 204, 51)
        : Rgb<8, 8, 8>(240, 60, 60);
    const Rgb<8, 8, 8> edge(color.r * 2 / 5, color.g * 2 / 5, color.b * 2 / 5);

    // The sprite is 16x16 with a 14 px dot at x/y 1..14. Beside the menu button
    // in a bar along the top, above it in a bar down the side, with the same 6 px
    // gap the buttons' 26 px circles (at 3..28 of their 32 px slots) leave between
    // each other, and centred on the circle the other way.
    auto menu = _appBarView->GetButtonBounds(APP_BAR_BUTTON_MENU);
    int x, y;
    if (_appBarView->GetOrientation() == AppBarView::Orientation::Horizontal)
    {
        x = menu.GetX() - 18;
        y = menu.GetY() + 8;
    }
    else
    {
        x = menu.GetX() + 8;
        y = menu.GetY() - 18;
    }
    if (!graphicsContext.IsVisible(Rectangle(x, y, 16, 16)))
        return;
    u32 paletteRow = graphicsContext.GetPaletteManager().AllocRow(GradientPalette(edge, color), y, y + 16);
    auto oams = graphicsContext.GetOamManager().AllocOams(1);
    OamBuilder::OamWithSize<16, 16>(x, y, _batteryDotVramOffset >> 7)
        .WithPalette16(paletteRow)
        .WithPriority(graphicsContext.GetPriority())
        .Build(oams[0]);
}

SharedPtr<View> RomBrowserAppBarView::MoveFocus(const SharedPtr<View>& currentFocus, FocusMoveDirection direction, View* source)
{
    if (!currentFocus)
    {
        return nullptr;
    }
    if (source == _appBarView.GetPointer())
    {
        return View::MoveFocus(currentFocus, direction, source);
    }
    else if (source == GetParent())
    {
        return _appBarView->MoveFocus(currentFocus, direction, this);
    }
    return nullptr;
}
