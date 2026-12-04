#pragma once
#include "core/SharedPtr.h"
#include "gui/views/ViewContainer.h"
#include "gui/views/Label2DView.h"
#include "romBrowser/viewModels/PublishersViewModel.h"

class MaterialColorScheme;
class IFontRepository;

/// @brief A row of the publisher list: the publisher's name and how many games
///        it has, with a check in front of the one the browser is filtered to.
class PublisherListItemView : public ViewContainer
{
    SHARED_ONLY(PublisherListItemView)

public:
    static constexpr int WIDTH = 224;
    static constexpr int HEIGHT = 24;

    struct VramOffsets
    {
        u32 selectorVramOffset = 0;
        u32 checkIconVramOffset = 0;
    };

    void Update() override;
    void Draw(GraphicsContext& graphicsContext) override;
    bool HandleInput(const InputProvider& inputProvider, FocusManager& focusManager) override;
    void HandlePenDown(const Point& touchPoint, FocusManager& focusManager) override;
    void HandlePenMove(const Point& touchPoint, FocusManager& focusManager) override;
    void HandlePenUp(const Point& lastTouchPoint, FocusManager& focusManager) override;

    Rectangle GetBounds() const override
    {
        return Rectangle(_position.x, _position.y, WIDTH, HEIGHT);
    }

    void SetItem(int index);

private:
    SharedPtr<PublishersViewModel> _viewModel;
    SharedPtr<Label2DView> _nameLabel;
    SharedPtr<Label2DView> _countLabel;
    VramOffsets _vramOffsets;
    const MaterialColorScheme* _materialColorScheme;
    int _index = -1;
    bool _active = false;
    bool _penDown = false;
    int _stateWidth = 44;

    void Pick();

    PublisherListItemView(SharedPtr<PublishersViewModel> viewModel, const VramOffsets& vramOffsets,
        const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository);
};
