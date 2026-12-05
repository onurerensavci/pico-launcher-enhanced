#pragma once
#include "SdFolderSortType.h"
#include "SdFolderSortDirection.h"
#include "CompletedFilter.h"

class IGameDataService;

class SdFolderFilterSortParams
{
public:
    SdFolderSortType sortType = SdFolderSortType::Name;
    SdFolderSortDirection sortDirection = SdFolderSortDirection::Ascending;
    bool includeHiddenFiles = false;
    /// @brief When true only folders and favorite games are kept.
    ///        Requires gameDataService.
    bool favoritesOnly = false;
    /// @brief Hidden drops completed games, Only keeps folders and completed games.
    ///        Requires gameDataService.
    CompletedFilter completedFilter = CompletedFilter::All;
    /// @brief A publisher number of gScoreTable to keep only folders and that
    ///        publisher's games, or -1 for all games.
    int publisher = -1;
    /// @brief When true, folders with no visible content are dropped. Relies
    ///        on FileInfo::IsEmptyFolder() already being populated (see
    ///        SdFolderFactory::HasVisibleContent) - this flag itself does no SD
    ///        access. That answer ignores favoritesOnly/completedFilter on
    ///        purpose, so it stays valid when a filter is toggled without
    ///        reloading the folder.
    bool hideEmptyFolders = false;
    /// @brief When true, folders named "saves" are dropped: with the saves folder setting
    ///        on they hold save files the browser has nothing to show for.
    bool hideSavesFolders = false;
    /// @brief Letters and digits a name has to hold (see SearchMatch), or nullptr or
    ///        empty for every name. Folders are kept only when their name matches too.
    const char* searchQuery = nullptr;
    const IGameDataService* gameDataService = nullptr;

    SdFolderFilterSortParams() { }

    SdFolderFilterSortParams(SdFolderSortType sortType, SdFolderSortDirection sortDirection, bool includeHiddenFiles)
        : sortType(sortType), sortDirection(sortDirection), includeHiddenFiles(includeHiddenFiles) { }
};
