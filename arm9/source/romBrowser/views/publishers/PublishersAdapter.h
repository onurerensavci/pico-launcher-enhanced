#pragma once
#include "gui/views/RecyclerAdapter.h"
#include "romBrowser/viewModels/PublishersViewModel.h"
#include "PublisherListItemView.h"

/// @brief Recycler adapter for the publisher list.
class PublishersAdapter : public RecyclerAdapter
{
public:
    PublishersAdapter(SharedPtr<PublishersViewModel> viewModel,
        const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository,
        const PublisherListItemView::VramOffsets& vramOffsets)
        : _viewModel(std::move(viewModel)), _materialColorScheme(materialColorScheme)
        , _fontRepository(fontRepository), _vramOffsets(vramOffsets) { }

    u32 GetItemCount() const override
    {
        return _viewModel->GetItemCount();
    }

    void GetViewSize(int& width, int& height) const override
    {
        width = PublisherListItemView::WIDTH;
        height = PublisherListItemView::HEIGHT;
    }

    SharedPtr<View> CreateView() const override
    {
        return PublisherListItemView::CreateShared(_viewModel, _vramOffsets, _materialColorScheme, _fontRepository);
    }

    void BindView(SharedPtr<View> view, int index) const override
    {
        static_cast<PublisherListItemView*>(view.GetPointer())->SetItem(index);
    }

    void ReleaseView(SharedPtr<View> view, int index) const override { }

private:
    SharedPtr<PublishersViewModel> _viewModel;
    const MaterialColorScheme* _materialColorScheme;
    const IFontRepository* _fontRepository;
    PublisherListItemView::VramOffsets _vramOffsets;
};
