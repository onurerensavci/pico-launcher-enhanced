#pragma once
#include "services/scores/ScoreTable.h"
#include "../IRomBrowserController.h"
#include "core/mini-printf.h"

/// @brief View model for the publisher list the menu opens. Row 0 is "All
///        publishers", row N is publisher N - 1 of gScoreTable, which numbers
///        them most games first. Picking a row sets the browser's publisher filter.
///
///        The options list behind the display settings is shown by the same
///        sheet, so what a list says is virtual: OptionsViewModel overrides it.
class PublishersViewModel
{
public:
    explicit PublishersViewModel(IRomBrowserController* romBrowserController)
        : _romBrowserController(romBrowserController) { }
    virtual ~PublishersViewModel() = default;

    virtual const char* GetTitle() const { return "Publishers"; }
    virtual const char* GetEmptyText() const { return "No publishers in /_pico/scores.txt."; }
    /// @brief The width of the small text at the end of a row.
    virtual int GetStateWidth() const { return 44; }
    /// @brief The small text at the end of a row.
    virtual void GetItemState(u32 index, char* text, u32 length) const
    {
        u32 gameCount = GetItemGameCount(index);
        mini_snprintf(text, length, gameCount == 1 ? "%u game" : "%u games", gameCount);
    }
    /// @brief Whether a row stays as it is once picked; otherwise it is read again.
    virtual bool ClosesOnPick() const { return true; }

    virtual u32 GetItemCount() const
    {
        u32 publisherCount = gScoreTable.GetPublisherCount();
        return publisherCount == 0 ? 0 : publisherCount + 1;
    }

    virtual const char* GetItemName(u32 index) const
    {
        return index == 0 ? "All publishers" : gScoreTable.GetPublisherName(index - 1);
    }

    u32 GetItemGameCount(u32 index) const
    {
        return index == 0 ? gScoreTable.GetGamesWithPublisherCount()
            : gScoreTable.GetPublisherGameCount(index - 1);
    }

    /// @brief The row of the filter that is on now, so the list opens there.
    virtual int GetActiveItem() const
    {
        int publisher = _romBrowserController->GetPublisherFilter();
        return publisher < 0 || publisher >= (int)gScoreTable.GetPublisherCount() ? 0 : publisher + 1;
    }

    virtual void ActivateItem(int index)
    {
        int publisher = index - 1;
        if (publisher == _romBrowserController->GetPublisherFilter())
            _romBrowserController->HidePublishers();
        else
            _romBrowserController->SetPublisherFilter(publisher);
    }

    void Close() { _romBrowserController->HidePublishers(); }

protected:
    IRomBrowserController* _romBrowserController;
};
