#include "common.h"
#include "gui/GraphicsContext.h"
#include "themes/material/MaterialColorScheme.h"
#include "themes/IFontRepository.h"
#include "gui/input/InputProvider.h"
#include "gui/VramContext.h"
#include "gui/palette/GradientPalette.h"
#include "gui/OamBuilder.h"
#include "cheatSelector.h"
#include "checkIcon.h"
#include "PublishersBottomSheetView.h"

// The recents sheet's layout, so the two lists look alike.
#define TITLE_LABEL_X               20
#define TITLE_LABEL_Y               16

#define EMPTY_LABEL_X               20
#define EMPTY_LABEL_Y               36

#define LIST_X                      16
#define LIST_Y                      40
#define LIST_WIDTH                  224
#define LIST_HEIGHT                 120

PublishersBottomSheetView::PublishersBottomSheetView(SharedPtr<PublishersViewModel> viewModel,
    const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository,
    FocusManager* focusManager)
    : _viewModel(std::move(viewModel))
    , _titleLabel(Label2DView::CreateShared(128, 16, 25, fontRepository->GetFont(FontType::Medium11)))
    , _emptyLabel(Label2DView::CreateShared(208, 16, 40, fontRepository->GetFont(FontType::Regular10)))
    , _recycler(RecyclerView::CreateShared(
        LIST_X, LIST_Y, LIST_WIDTH, LIST_HEIGHT, RecyclerView::Mode::VerticalList))
    , _materialColorScheme(materialColorScheme)
    , _fontRepository(fontRepository)
    , _focusManager(focusManager)
{
    _titleLabel->SetText("Publishers");
    _emptyLabel->SetText("No publishers in /_pico/scores.txt.");
    AddChildTail(_titleLabel.GetPointer());
    if (_viewModel->GetItemCount() == 0)
        AddChildTail(_emptyLabel.GetPointer());
    else
        AddChildTail(_recycler.GetPointer());
}

void PublishersBottomSheetView::InitVram(const VramContext& vramContext)
{
    BottomSheetView::InitVram(vramContext);

    const auto objVramManager = vramContext.GetObjVramManager();
    if (objVramManager)
    {
        _vramOffsets.selectorVramOffset
            = LoadSprite(*objVramManager, cheatSelectorTiles, cheatSelectorTilesLen);
        _vramOffsets.checkIconVramOffset
            = LoadSprite(*objVramManager, checkIconTiles, checkIconTilesLen);
    }
    _objVramManager = objVramManager;
}

void PublishersBottomSheetView::Update()
{
    _titleLabel->SetPosition(TITLE_LABEL_X, _position.y + TITLE_LABEL_Y);
    _emptyLabel->SetPosition(EMPTY_LABEL_X, _position.y + EMPTY_LABEL_Y);
    _recycler->SetPosition(LIST_X, _position.y + LIST_Y);
    if (_viewModel->GetItemCount() > 0 && !_adapter && _objVramManager != nullptr)
    {
        _adapter = SharedPtr<PublishersAdapter>::MakeShared(
            _viewModel, _materialColorScheme, _fontRepository, _vramOffsets);
        _recycler->SetAdapter(_adapter, _viewModel->GetActiveItem());
        _recycler->InitVram(VramContext(nullptr, _objVramManager, nullptr, nullptr));
        _recycler->Focus(*_focusManager);
    }
    BottomSheetView::Update();
}

void PublishersBottomSheetView::Draw(GraphicsContext& graphicsContext)
{
    graphicsContext.SetClipArea(GetBounds());
    u32 oldPrio = graphicsContext.SetPriority(1);
    {
        auto backColor = _materialColorScheme->GetColor(md::sys::color::surfaceContainerLow);

        if (_adapter)
        {
            graphicsContext.SetClipArea(_recycler->GetBounds());
            _recycler->Draw(graphicsContext);
            graphicsContext.SetClipArea(GetBounds());

            // mask strip above the list so scrolled-out rows don't bleed into the title
            auto maskOam = graphicsContext.GetOamManager().AllocOams(4);
            u32 maskPaletteRow = graphicsContext.GetPaletteManager().AllocRow(
                GradientPalette(backColor, backColor),
                _position.y + LIST_Y - 24, _position.y + LIST_Y);
            for (int i = 0; i < 4; i++)
            {
                int x = LIST_X + (i < 3 ? i * 64 : 2 * 64 + 32);
                OamBuilder::OamWithSize<64, 32>(x, _position.y + LIST_Y - 24, _vramOffsets.selectorVramOffset >> 7)
                    .WithPalette16(maskPaletteRow)
                    .WithPriority(graphicsContext.GetPriority())
                    .Build(maskOam[i]);
            }
        }

        _titleLabel->SetBackgroundColor(backColor);
        _titleLabel->SetForegroundColor(_materialColorScheme->onSurface);
        _titleLabel->Draw(graphicsContext);

        if (_viewModel->GetItemCount() == 0)
        {
            _emptyLabel->SetBackgroundColor(backColor);
            _emptyLabel->SetForegroundColor(_materialColorScheme->onSurfaceVariant);
            _emptyLabel->Draw(graphicsContext);
        }
    }
    graphicsContext.SetPriority(oldPrio);
    graphicsContext.ResetClipArea();
}

void PublishersBottomSheetView::Focus(FocusManager& focusManager)
{
    if (_viewModel->GetItemCount() > 0)
    {
        _recycler->Focus(focusManager);
    }
    else
    {
        // a child, not the sheet: FocusManager::Update skips parent-less views
        // (see RecentsBottomSheetView::Focus)
        focusManager.Focus(_titleLabel->SharedFromThis());
    }
}

bool PublishersBottomSheetView::HandleInput(const InputProvider& inputProvider, FocusManager& focusManager)
{
    if (inputProvider.Triggered(InputKey::B))
    {
        _viewModel->Close();
        return true;
    }
    return false;
}

void PublishersBottomSheetView::Close()
{
    _viewModel->Close();
}

u32 PublishersBottomSheetView::LoadSprite(IVramManager& vramManager, const unsigned int* tiles, u32 tilesLength) const
{
    u32 vramOffset = vramManager.Alloc(tilesLength);
    dma_ntrCopy32(3, tiles, vramManager.GetVramAddress(vramOffset), tilesLength);
    return vramOffset;
}
