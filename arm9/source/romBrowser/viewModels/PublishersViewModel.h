#pragma once
#include "services/scores/ScoreTable.h"
#include "../IRomBrowserController.h"

/// @brief View model for the publisher list the menu opens. Row 0 is "All
///        publishers", row N is publisher N - 1 of gScoreTable, which numbers
///        them most games first. Picking a row sets the browser's publisher filter.
class PublishersViewModel
{
public:
    explicit PublishersViewModel(IRomBrowserController* romBrowserController)
        : _romBrowserController(romBrowserController) { }

    u32 GetItemCount() const
    {
        u32 publisherCount = gScoreTable.GetPublisherCount();
        return publisherCount == 0 ? 0 : publisherCount + 1;
    }

    const char* GetItemName(u32 index) const
    {
        return index == 0 ? "All publishers" : gScoreTable.GetPublisherName(index - 1);
    }

    u32 GetItemGameCount(u32 index) const
    {
        return index == 0 ? gScoreTable.GetGamesWithPublisherCount()
            : gScoreTable.GetPublisherGameCount(index - 1);
    }

    /// @brief The row of the filter that is on now, so the list opens there.
    int GetActiveItem() const
    {
        int publisher = _romBrowserController->GetPublisherFilter();
        return publisher < 0 || publisher >= (int)gScoreTable.GetPublisherCount() ? 0 : publisher + 1;
    }

    void ActivateItem(int index)
    {
        int publisher = index - 1;
        if (publisher == _romBrowserController->GetPublisherFilter())
            _romBrowserController->HidePublishers();
        else
            _romBrowserController->SetPublisherFilter(publisher);
    }

    void Close() { _romBrowserController->HidePublishers(); }

private:
    IRomBrowserController* _romBrowserController;
};
