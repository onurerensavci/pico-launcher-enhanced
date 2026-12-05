#include "common.h"
#include <algorithm>
#include <stdlib.h>
#include "core/mini-printf.h"
#include "core/math/RgbMixer.h"
#include "gui/GraphicsContext.h"
#include "gui/VramContext.h"
#include "gui/IVramManager.h"
#include "gui/OamManager.h"
#include "gui/OamBuilder.h"
#include "gui/palette/GradientPalette.h"
#include "gui/input/InputProvider.h"
#include "gui/FocusManager.h"
#include "themes/material/MaterialColorScheme.h"
#include "themes/IFontRepository.h"
#include "keyCapEdge.h"
#include "keyCapFill.h"
#include "SearchBottomSheetView.h"

// Placed from the sheet's top edge, which rests at y 32 once the sheet is open: the
// title row of the other sheets, then five rows of keys down to y 178.
#define TITLE_X             20
#define TITLE_Y             16
#define QUERY_X             66
#define QUERY_Y             16
#define QUERY_WIDTH         112
#define COUNT_X             176
#define COUNT_Y             19
#define COUNT_WIDTH         60

// Ten keys of 22 px fill a row from x 18 to 238; the third and fourth rows are moved
// half a key in, as on a typewriter. A cap is the key less 2 px, so keys stand apart.
#define KEYS_X              18
#define KEYS_Y              38
#define KEY_PITCH           22
#define CAP_GAP             2
#define CAP_HEIGHT          20
#define LABEL_DY            3

// The cap's ends are the 16 px edge sprite, the right one mirrored; a cap wider than
// two of them is filled between with 32 px pieces under the ends, which keeps the
// rounded corners clear. That needs the fill to stay 4 px off each end: caps of 44 px
// and more.
#define EDGE_WIDTH          16
#define FILL_WIDTH          32
#define CORNER              4

enum
{
    KEY_DELETE = 36,
    KEY_CLEAR = 37,
    KEY_SEARCH = 38
};

static const char kRow0[] = "1234567890";
static const char kRow1[] = "QWERTYUIOP";
static const char kRow2[] = "ASDFGHJKL";
static const char kRow3[] = "ZXCVBNM";

/// @brief The character a letter or digit key types.
static char GetKeyChar(int index)
{
    if (index < 10)
        return kRow0[index];
    if (index < 20)
        return kRow1[index - 10];
    if (index < 29)
        return kRow2[index - 20];
    if (index < 36)
        return kRow3[index - 29];
    return 0;
}

SearchKeyView::SearchKeyView(SearchBottomSheetView* sheet, int index, int row, int width, bool isAction,
    const char* text, const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository)
    : _sheet(sheet), _index(index), _row(row), _width(width), _isAction(isAction)
    , _materialColorScheme(materialColorScheme)
{
    _label = Label2DView::CreateShared(width - CAP_GAP, 16, 16, fontRepository->GetFont(FontType::Medium10));
    _label->SetHorizontalAlignment(Alignment::Center);
    _label->SetText(text);
    AddChildTail(_label.GetPointer());
}

void SearchKeyView::Update()
{
    _label->SetPosition(_position.x, _position.y + LABEL_DY);
    ViewContainer::Update();
}

void SearchKeyView::DrawCap(GraphicsContext& graphicsContext,
    const Rgb<8, 8, 8>& back, const Rgb<8, 8, 8>& cap) const
{
    int capWidth = _width - CAP_GAP;
    u32 row = graphicsContext.GetPaletteManager().AllocRow(
        GradientPalette(back, cap), _position.y, _position.y + CAP_HEIGHT);
    auto& oamManager = graphicsContext.GetOamManager();
    // the ends first, so they lie over the fill
    auto oams = oamManager.AllocOams(2);
    OamBuilder::OamWithSize<EDGE_WIDTH, 32>(_position.x, _position.y, _edgeVramOffset >> 7)
        .WithPalette16(row)
        .WithPriority(graphicsContext.GetPriority())
        .Build(oams[0]);
    OamBuilder::OamWithSize<EDGE_WIDTH, 32>(_position.x + capWidth - EDGE_WIDTH, _position.y, _edgeVramOffset >> 7)
        .WithPalette16(row)
        .WithHFlip()
        .WithPriority(graphicsContext.GetPriority())
        .Build(oams[1]);
    if (capWidth <= 2 * EDGE_WIDTH)
        return;
    int lastX = capWidth - CORNER - FILL_WIDTH;
    for (int dx = 2 * CORNER; ; dx += FILL_WIDTH)
    {
        auto fill = oamManager.AllocOams(1);
        OamBuilder::OamWithSize<FILL_WIDTH, 32>(_position.x + std::min(dx, lastX), _position.y, _fillVramOffset >> 7)
            .WithPalette16(row)
            .WithPriority(graphicsContext.GetPriority())
            .Build(fill[0]);
        if (dx >= lastX)
            break;
    }
}

void SearchKeyView::Draw(GraphicsContext& graphicsContext)
{
    // The sheet slides in from the bottom, and an oam y past the screen wraps.
    if (!graphicsContext.IsVisible(GetBounds()))
        return;

    auto back = _materialColorScheme->GetColor(md::sys::color::surfaceContainerLow);
    auto textBack = back;
    Rgb<8, 8, 8> textColor = _materialColorScheme->onSurface;
    if (_isAction)
    {
        Rgb<8, 8, 8> cap = _materialColorScheme->secondaryContainer;
        textColor = _materialColorScheme->onSecondaryContainer;
        if (!_enabled)
        {
            cap = RgbMixer::Lerp(back, _materialColorScheme->onSurface, 8, 100);
            textColor = _materialColorScheme->outline;
        }
        else if (IsFocused())
        {
            cap = _materialColorScheme->primary;
            textColor = _materialColorScheme->onPrimary;
        }
        DrawCap(graphicsContext, back, cap);
        textBack = cap;
    }
    else if (IsFocused())
    {
        Rgb<8, 8, 8> cap = _materialColorScheme->primary;
        DrawCap(graphicsContext, back, cap);
        textBack = cap;
        textColor = _materialColorScheme->onPrimary;
    }
    _label->SetBackgroundColor(textBack);
    _label->SetForegroundColor(textColor);
    ViewContainer::Draw(graphicsContext);
}

bool SearchKeyView::HandleInput(const InputProvider& inputProvider, FocusManager& focusManager)
{
    if (inputProvider.Triggered(InputKey::A))
    {
        _sheet->Activate(_index);
        return true;
    }
    // B, X and Start go up to the sheet
    return View::HandleInput(inputProvider, focusManager);
}

void SearchKeyView::HandlePenDown(const Point& touchPoint, FocusManager& focusManager)
{
    _penDown = GetBounds().Contains(touchPoint);
    if (_penDown)
        focusManager.Focus(SharedFromThis());
}

void SearchKeyView::HandlePenMove(const Point& touchPoint, FocusManager& focusManager)
{
    if (!GetBounds().Contains(touchPoint))
        _penDown = false;
}

void SearchKeyView::HandlePenUp(const Point& lastTouchPoint, FocusManager& focusManager)
{
    // a keyboard types on the first tap
    if (_penDown && GetBounds().Contains(lastTouchPoint))
        _sheet->Activate(_index);
    _penDown = false;
}

SearchBottomSheetView::SearchBottomSheetView(SharedPtr<SearchViewModel> viewModel,
    const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository)
    : _viewModel(std::move(viewModel))
    , _materialColorScheme(materialColorScheme)
{
    _titleLabel = Label2DView::CreateShared(48, 16, 8, fontRepository->GetFont(FontType::Medium11));
    _titleLabel->SetText("Search");
    AddChildTail(_titleLabel.GetPointer());

    _queryLabel = Label2DView::CreateShared(QUERY_WIDTH, 16, SearchMatch::kMaxQueryLength + 2,
        fontRepository->GetFont(FontType::Medium11));
    _queryLabel->SetEllipsisStyle(LabelView::EllipsisStyle::Ellipsis);
    AddChildTail(_queryLabel.GetPointer());

    _countLabel = Label2DView::CreateShared(COUNT_WIDTH, 16, 12, fontRepository->GetFont(FontType::Medium7_5));
    _countLabel->SetHorizontalAlignment(Alignment::End);
    AddChildTail(_countLabel.GetPointer());

    for (int i = 0; i < kKeyCount; i++)
    {
        int row, x, width = KEY_PITCH;
        const char* text;
        char letter[2] = { GetKeyChar(i), 0 };
        text = letter;
        if (i < 10)
        {
            row = 0;
            x = KEYS_X + i * KEY_PITCH;
        }
        else if (i < 20)
        {
            row = 1;
            x = KEYS_X + (i - 10) * KEY_PITCH;
        }
        else if (i < 29)
        {
            row = 2;
            x = KEYS_X + KEY_PITCH / 2 + (i - 20) * KEY_PITCH;
        }
        else if (i < 36)
        {
            row = 3;
            x = KEYS_X + KEY_PITCH / 2 + (i - 29) * KEY_PITCH;
        }
        else if (i == KEY_DELETE)
        {
            // the rest of the fourth row
            row = 3;
            x = KEYS_X + KEY_PITCH / 2 + 7 * KEY_PITCH;
            width = KEYS_X + 10 * KEY_PITCH - x;
            text = "Delete";
        }
        else if (i == KEY_CLEAR)
        {
            row = 4;
            x = KEYS_X;
            width = 3 * KEY_PITCH;
            text = "Clear";
        }
        else
        {
            row = 4;
            x = KEYS_X + 3 * KEY_PITCH;
            width = 7 * KEY_PITCH;
            text = "Search";
        }
        _keyX[i] = x;
        _keyY[i] = KEYS_Y + row * KEY_PITCH;
        _keys[i] = SearchKeyView::CreateShared(this, i, row, width, i >= KEY_DELETE, text,
            materialColorScheme, fontRepository);
        AddChildTail(_keys[i].GetPointer());
    }
    QueryChanged();
}

void SearchBottomSheetView::InitVram(const VramContext& vramContext)
{
    BottomSheetView::InitVram(vramContext);

    const auto objVramManager = vramContext.GetObjVramManager();
    if (!objVramManager)
        return;
    u32 edgeVramOffset = objVramManager->Alloc(keyCapEdgeTilesLen);
    dma_ntrCopy32(3, keyCapEdgeTiles, objVramManager->GetVramAddress(edgeVramOffset), keyCapEdgeTilesLen);
    u32 fillVramOffset = objVramManager->Alloc(keyCapFillTilesLen);
    dma_ntrCopy32(3, keyCapFillTiles, objVramManager->GetVramAddress(fillVramOffset), keyCapFillTilesLen);
    for (int i = 0; i < kKeyCount; i++)
        _keys[i]->SetVramOffsets(edgeVramOffset, fillVramOffset);
}

void SearchBottomSheetView::QueryChanged()
{
    u32 length = _viewModel->GetLength();
    if (length == 0)
    {
        _queryLabel->SetText("Type a name");
    }
    else
    {
        char text[SearchMatch::kMaxQueryLength + 2];
        mini_snprintf(text, sizeof(text), "%s_", _viewModel->GetQuery());
        _queryLabel->SetText(text);
    }

    u32 count = _viewModel->GetMatchCount();
    char countText[16];
    if (count == 0)
        mini_snprintf(countText, sizeof(countText), "No games");
    else
        mini_snprintf(countText, sizeof(countText), count == 1 ? "%u game" : "%u games", count);
    _countLabel->SetText(countText);

    _keys[KEY_SEARCH]->SetText(length == 0 ? "Show all" : "Search");
    _keys[KEY_SEARCH]->SetEnabled(_viewModel->CanApply());
    _keys[KEY_DELETE]->SetEnabled(length > 0);
    _keys[KEY_CLEAR]->SetEnabled(length > 0);
}

void SearchBottomSheetView::Update()
{
    int y = _position.y;
    _titleLabel->SetPosition(TITLE_X, y + TITLE_Y);
    _queryLabel->SetPosition(QUERY_X, y + QUERY_Y);
    _countLabel->SetPosition(COUNT_X, y + COUNT_Y);
    for (int i = 0; i < kKeyCount; i++)
        _keys[i]->SetPosition(_keyX[i], y + _keyY[i]);
    BottomSheetView::Update();
}

void SearchBottomSheetView::Draw(GraphicsContext& graphicsContext)
{
    graphicsContext.SetClipArea(GetBounds());
    u32 oldPrio = graphicsContext.SetPriority(1);
    {
        auto backColor = _materialColorScheme->GetColor(md::sys::color::surfaceContainerLow);
        _titleLabel->SetBackgroundColor(backColor);
        _titleLabel->SetForegroundColor(_materialColorScheme->onSurface);
        _queryLabel->SetBackgroundColor(backColor);
        _queryLabel->SetForegroundColor(_viewModel->GetLength() == 0
            ? _materialColorScheme->outline : _materialColorScheme->primary);
        _countLabel->SetBackgroundColor(backColor);
        _countLabel->SetForegroundColor(_viewModel->CanApply()
            ? _materialColorScheme->onSurfaceVariant : _materialColorScheme->outline);
        BottomSheetView::Draw(graphicsContext);
    }
    graphicsContext.SetPriority(oldPrio);
    graphicsContext.ResetClipArea();
}

bool SearchBottomSheetView::HandleInput(const InputProvider& inputProvider, FocusManager& focusManager)
{
    if (inputProvider.Triggered(InputKey::B))
    {
        if (_viewModel->Backspace())
            QueryChanged();
        else
            _viewModel->Close();
        return true;
    }
    if (inputProvider.Triggered(InputKey::Start))
    {
        _viewModel->Apply();
        return true;
    }
    if (inputProvider.Triggered(InputKey::X))
    {
        _viewModel->Clear();
        QueryChanged();
        return true;
    }
    return false;
}

SharedPtr<View> SearchBottomSheetView::MoveFocus(const SharedPtr<View>& currentFocus,
    FocusMoveDirection direction, View* source)
{
    int current = -1;
    for (int i = 0; i < kKeyCount; i++)
    {
        if (currentFocus.GetPointer() == _keys[i].GetPointer())
            current = i;
    }
    if (current < 0)
        return nullptr;

    int row = _keys[current]->GetRow();
    if (direction == FocusMoveDirection::Left || direction == FocusMoveDirection::Right)
    {
        // along the row, round from one end to the other
        int first = -1, last = -1;
        for (int i = 0; i < kKeyCount; i++)
        {
            if (_keys[i]->GetRow() != row)
                continue;
            if (first < 0)
                first = i;
            last = i;
        }
        int next = direction == FocusMoveDirection::Left ? current - 1 : current + 1;
        if (next < first)
            next = last;
        else if (next > last)
            next = first;
        return _keys[next];
    }

    // to the key of the next row nearest above or below
    int targetRow = direction == FocusMoveDirection::Up ? row - 1 : row + 1;
    if (targetRow < 0)
        targetRow = 4;
    else if (targetRow > 4)
        targetRow = 0;
    int centerX = _keys[current]->GetCenterX();
    int best = -1;
    int bestDistance = 0;
    for (int i = 0; i < kKeyCount; i++)
    {
        if (_keys[i]->GetRow() != targetRow)
            continue;
        int distance = abs(_keys[i]->GetCenterX() - centerX);
        if (best < 0 || distance < bestDistance)
        {
            best = i;
            bestDistance = distance;
        }
    }
    return best >= 0 ? _keys[best] : nullptr;
}

void SearchBottomSheetView::Focus(FocusManager& focusManager)
{
    // on the first letter of the top letter row, or on Search to apply a query kept from
    // last time again
    focusManager.Focus(_keys[_viewModel->GetLength() > 0 ? KEY_SEARCH : 10]);
}

void SearchBottomSheetView::Activate(int index)
{
    if (index == KEY_SEARCH)
    {
        _viewModel->Apply();
        return;
    }
    bool changed;
    if (index == KEY_DELETE)
        changed = _viewModel->Backspace();
    else if (index == KEY_CLEAR)
    {
        changed = _viewModel->GetLength() > 0;
        _viewModel->Clear();
    }
    else
        changed = _viewModel->Type(GetKeyChar(index));
    if (changed)
        QueryChanged();
}

void SearchBottomSheetView::Close()
{
    _viewModel->Close();
}
