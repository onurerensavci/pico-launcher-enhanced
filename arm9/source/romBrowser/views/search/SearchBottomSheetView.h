#pragma once
#include "core/SharedPtr.h"
#include "core/math/Rgb.h"
#include "romBrowser/views/BottomSheetView.h"
#include "gui/views/Label2DView.h"
#include "romBrowser/viewModels/SearchViewModel.h"

class MaterialColorScheme;
class IFontRepository;
class SearchBottomSheetView;

/// @brief One key of the search keyboard. A letter or digit is bare until it has the
///        focus, which puts a rounded cap under it; Delete, Clear and Search always have
///        their cap, in the secondary container colour.
class SearchKeyView : public ViewContainer
{
    SHARED_ONLY(SearchKeyView)

public:
    static constexpr int HEIGHT = 22;

    void Update() override;
    void Draw(GraphicsContext& graphicsContext) override;
    bool HandleInput(const InputProvider& inputProvider, FocusManager& focusManager) override;
    void HandlePenDown(const Point& touchPoint, FocusManager& focusManager) override;
    void HandlePenMove(const Point& touchPoint, FocusManager& focusManager) override;
    void HandlePenUp(const Point& lastTouchPoint, FocusManager& focusManager) override;

    Rectangle GetBounds() const override
    {
        return Rectangle(_position.x, _position.y, _width, HEIGHT);
    }

    void SetText(const char* text) { _label->SetText(text); }
    void SetEnabled(bool enabled) { _enabled = enabled; }
    void SetVramOffsets(u32 edgeVramOffset, u32 fillVramOffset)
    {
        _edgeVramOffset = edgeVramOffset;
        _fillVramOffset = fillVramOffset;
    }

    int GetIndex() const { return _index; }
    int GetRow() const { return _row; }
    int GetCenterX() const { return _position.x + _width / 2; }

private:
    SearchBottomSheetView* _sheet;
    int _index;
    int _row;
    int _width;
    bool _isAction;
    bool _enabled = true;
    bool _penDown = false;
    u32 _edgeVramOffset = 0;
    u32 _fillVramOffset = 0;
    const MaterialColorScheme* _materialColorScheme;
    SharedPtr<Label2DView> _label;

    SearchKeyView(SearchBottomSheetView* sheet, int index, int row, int width, bool isAction,
        const char* text, const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository);

    void DrawCap(GraphicsContext& graphicsContext, const Rgb<8, 8, 8>& back, const Rgb<8, 8, 8>& cap) const;
};

/// @brief The sheet behind the app bar's search button: the query, how many games of
///        the folder hold it, and a keyboard of digits and letters under them. Names are
///        matched on their letters and digits only (see SearchMatch), so there is no space
///        or punctuation to type. Search filters the browser to the games found; B takes
///        the last character off and, with nothing typed, closes the sheet; Start searches
///        and X clears.
class SearchBottomSheetView : public BottomSheetView
{
    SHARED_ONLY(SearchBottomSheetView)

public:
    void InitVram(const VramContext& vramContext) override;
    void Update() override;
    void Draw(GraphicsContext& graphicsContext) override;
    bool HandleInput(const InputProvider& inputProvider, FocusManager& focusManager) override;
    SharedPtr<View> MoveFocus(const SharedPtr<View>& currentFocus,
        FocusMoveDirection direction, View* source) override;
    void Focus(FocusManager& focusManager) override;

    /// @brief Runs the key at index; the keys call this on A or a tap.
    void Activate(int index);

protected:
    void Close() override;

private:
    static constexpr int kKeyCount = 39;

    SharedPtr<SearchViewModel> _viewModel;
    const MaterialColorScheme* _materialColorScheme;
    SharedPtr<Label2DView> _titleLabel;
    SharedPtr<Label2DView> _queryLabel;
    SharedPtr<Label2DView> _countLabel;
    SharedPtr<SearchKeyView> _keys[kKeyCount];
    int _keyX[kKeyCount];
    int _keyY[kKeyCount];

    SearchBottomSheetView(SharedPtr<SearchViewModel> viewModel,
        const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository);

    void QueryChanged();
};
