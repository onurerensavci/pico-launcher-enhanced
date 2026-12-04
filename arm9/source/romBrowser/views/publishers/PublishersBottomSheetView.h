#pragma once
#include "core/SharedPtr.h"
#include "romBrowser/views/BottomSheetView.h"
#include "gui/views/Label2DView.h"
#include "gui/views/RecyclerView.h"
#include "romBrowser/viewModels/PublishersViewModel.h"
#include "PublishersAdapter.h"

class MaterialColorScheme;
class IFontRepository;
class IVramManager;

/// @brief Bottom sheet listing the publishers of the games on the card, most
///        games first, under "All publishers". Picking one filters the browser to
///        its games; the sheet opens on the one it is filtered to now.
class PublishersBottomSheetView : public BottomSheetView
{
    SHARED_ONLY(PublishersBottomSheetView)

public:
    void InitVram(const VramContext& vramContext) override;
    void Update() override;
    void Draw(GraphicsContext& graphicsContext) override;
    bool HandleInput(const InputProvider& inputProvider, FocusManager& focusManager) override;

    void Focus(FocusManager& focusManager) override;

protected:
    void Close() override;

private:
    SharedPtr<PublishersViewModel> _viewModel;
    SharedPtr<Label2DView> _titleLabel;
    SharedPtr<Label2DView> _emptyLabel;
    SharedPtr<RecyclerView> _recycler;
    SharedPtr<PublishersAdapter> _adapter;
    const MaterialColorScheme* _materialColorScheme;
    const IFontRepository* _fontRepository;
    IVramManager* _objVramManager = nullptr;
    FocusManager* _focusManager;
    PublisherListItemView::VramOffsets _vramOffsets;

    PublishersBottomSheetView(SharedPtr<PublishersViewModel> viewModel,
        const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository,
        FocusManager* focusManager);

    u32 LoadSprite(IVramManager& vramManager, const unsigned int* tiles, u32 tilesLength) const;
};
