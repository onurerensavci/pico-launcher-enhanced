#pragma once
#include <string.h>
#include "core/StringUtil.h"
#include "../IRomBrowserController.h"
#include "../SearchMatch.h"

/// @brief View model for the search sheet: the query typed on its keyboard and how many
///        games of the folder hold it, counted again on every key. Search applies it to the
///        browser, which closes the sheet; leaving any other way keeps the search there was.
class SearchViewModel
{
public:
    explicit SearchViewModel(IRomBrowserController* romBrowserController)
        : _romBrowserController(romBrowserController)
    {
        StringUtil::Copy(_query, romBrowserController->GetSearchQuery(), sizeof(_query));
        _length = strlen(_query);
        Recount();
    }

    const char* GetQuery() const { return _query; }
    u32 GetLength() const { return _length; }
    u32 GetMatchCount() const { return _matchCount; }

    /// @brief Adds a letter or digit; false when the query is full.
    bool Type(char c)
    {
        if (_length >= SearchMatch::kMaxQueryLength)
            return false;
        _query[_length++] = c;
        _query[_length] = 0;
        Recount();
        return true;
    }

    /// @brief Takes the last character off; false when there was none.
    bool Backspace()
    {
        if (_length == 0)
            return false;
        _query[--_length] = 0;
        Recount();
        return true;
    }

    void Clear()
    {
        _length = 0;
        _query[0] = 0;
        Recount();
    }

    /// @brief Whether Search would show anything: a query no game holds can't be applied,
    ///        an empty one drops the search.
    bool CanApply() const { return _length == 0 || _matchCount > 0; }

    void Apply()
    {
        if (!CanApply())
            return;
        if (strcmp(_query, _romBrowserController->GetSearchQuery()) == 0)
            _romBrowserController->HideSearch();
        else
            _romBrowserController->SetSearchQuery(_query);
    }

    void Close()
    {
        _romBrowserController->HideSearch();
    }

private:
    IRomBrowserController* _romBrowserController;
    char _query[SearchMatch::kMaxQueryLength + 1];
    u32 _length = 0;
    u32 _matchCount = 0;

    void Recount()
    {
        _matchCount = _romBrowserController->CountSearchMatches(_query);
    }
};
