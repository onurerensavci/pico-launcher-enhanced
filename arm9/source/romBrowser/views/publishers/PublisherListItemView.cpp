#include "common.h"
#include "core/mini-printf.h"
#include "core/math/RgbMixer.h"
#include "themes/material/MaterialColorScheme.h"
#include "themes/IFontRepository.h"
#include "gui/palette/GradientPalette.h"
#include "gui/GraphicsContext.h"
#include "gui/OamBuilder.h"
#include "gui/FocusManager.h"
#include "gui/input/InputProvider.h"
#include "PublisherListItemView.h"

#define CHECK_X             4
#define CHECK_Y             4

#define NAME_LABEL_X        24
#define NAME_LABEL_Y        5
#define NAME_LABEL_WIDTH    148

#define COUNT_LABEL_WIDTH   44
#define COUNT_LABEL_X       (PublisherListItemView::WIDTH - 4 - COUNT_LABEL_WIDTH)
#define COUNT_LABEL_Y       7

// The recents list's highlight sprite: 64 px wide, laid end to end.
#define SELECTOR_WIDTH      64

PublisherListItemView::PublisherListItemView(SharedPtr<PublishersViewModel> viewModel,
    const VramOffsets& vramOffsets, const MaterialColorScheme* materialColorScheme,
    const IFontRepository* fontRepository)
    : _viewModel(std::move(viewModel))
    , _nameLabel(Label2DView::CreateShared(NAME_LABEL_WIDTH, 16,
        ScoreTable::MaxPublisherNameLength + 1, fontRepository->GetFont(FontType::Regular10)))
    , _countLabel(Label2DView::CreateShared(COUNT_LABEL_WIDTH, 16, 12, fontRepository->GetFont(FontType::Medium7_5)))
    , _vramOffsets(vramOffsets)
    , _materialColorScheme(materialColorScheme)
{
    _nameLabel->SetEllipsisStyle(LabelView::EllipsisStyle::Ellipsis);
    _countLabel->SetHorizontalAlignment(Alignment::End);
    AddChildTail(_nameLabel.GetPointer());
    AddChildTail(_countLabel.GetPointer());
}

void PublisherListItemView::SetItem(int index)
{
    _index = index;
    _active = index == _viewModel->GetActiveItem();
    _nameLabel->SetText(_viewModel->GetItemName(index));
    u32 gameCount = _viewModel->GetItemGameCount(index);
    char countText[12];
    mini_snprintf(countText, sizeof(countText), gameCount == 1 ? "%u game" : "%u games", gameCount);
    _countLabel->SetText(countText);
}

void PublisherListItemView::Update()
{
    _nameLabel->SetPosition(_position.x + NAME_LABEL_X, _position.y + NAME_LABEL_Y);
    _countLabel->SetPosition(_position.x + COUNT_LABEL_X, _position.y + COUNT_LABEL_Y);
    ViewContainer::Update();
}

void PublisherListItemView::Draw(GraphicsContext& graphicsContext)
{
    if (!graphicsContext.IsVisible(GetBounds()))
        return;

    auto backColor = _materialColorScheme->GetColor(md::sys::color::surfaceContainerLow);
    if (IsFocused())
    {
        backColor = RgbMixer::Lerp(backColor, _materialColorScheme->onSurface, 10, 100);
        u32 selectorRow = graphicsContext.GetPaletteManager().AllocRow(
            GradientPalette(backColor, backColor), _position.y, _position.y + HEIGHT);
        for (int dx = 0; dx < WIDTH; dx += SELECTOR_WIDTH)
        {
            // the last sprite is pulled back to the edge, so the bar ends rounded
            auto oams = graphicsContext.GetOamManager().AllocOams(1);
            OamBuilder::OamWithSize<SELECTOR_WIDTH, 32>(
                    _position.x + std::min(dx, WIDTH - SELECTOR_WIDTH), _position.y,
                    _vramOffsets.selectorVramOffset >> 7)
                .WithPalette16(selectorRow)
                .WithPriority(graphicsContext.GetPriority())
                .Build(oams[0]);
        }
    }

    // the publisher the browser is filtered to reads in the accent, with a check
    auto accent = _materialColorScheme->primary;
    _nameLabel->SetBackgroundColor(backColor);
    _nameLabel->SetForegroundColor(_active ? accent : _materialColorScheme->onSurface);
    _countLabel->SetBackgroundColor(backColor);
    _countLabel->SetForegroundColor(_materialColorScheme->onSurfaceVariant);
    ViewContainer::Draw(graphicsContext);

    if (_active && graphicsContext.IsVisible(
        Rectangle(_position.x + CHECK_X, _position.y + CHECK_Y, 16, 16)))
    {
        u32 iconRow = graphicsContext.GetPaletteManager().AllocRow(
            GradientPalette(backColor, accent), _position.y + CHECK_Y, _position.y + CHECK_Y + 16);
        auto oams = graphicsContext.GetOamManager().AllocOams(1);
        OamBuilder::OamWithSize<16, 16>(_position.x + CHECK_X, _position.y + CHECK_Y,
                _vramOffsets.checkIconVramOffset >> 7)
            .WithPalette16(iconRow)
            .WithPriority(graphicsContext.GetPriority())
            .Build(oams[0]);
    }
}

bool PublisherListItemView::HandleInput(const InputProvider& inputProvider, FocusManager& focusManager)
{
    if (inputProvider.Triggered(InputKey::A))
    {
        _viewModel->ActivateItem(_index);
        return true;
    }
    return ViewContainer::HandleInput(inputProvider, focusManager);
}

void PublisherListItemView::HandlePenDown(const Point& touchPoint, FocusManager& focusManager)
{
    _penDown = GetBounds().Contains(touchPoint);
}

void PublisherListItemView::HandlePenMove(const Point& touchPoint, FocusManager& focusManager)
{
    if (!GetBounds().Contains(touchPoint))
        _penDown = false;
}

void PublisherListItemView::HandlePenUp(const Point& lastTouchPoint, FocusManager& focusManager)
{
    // like the recents list: the first tap highlights a row, a tap on the
    // highlighted row picks it, so a list being scrolled isn't picked from
    if (_penDown && GetBounds().Contains(lastTouchPoint))
    {
        if (focusManager.GetCurrentFocus().GetPointer() == this)
            _viewModel->ActivateItem(_index);
        else
            focusManager.Focus(SharedFromThis());
    }
    _penDown = false;
}
