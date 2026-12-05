#pragma once
#include "gui/views/ViewContainer.h"
#include "gui/views/Label2DView.h"
#include "../FileType/FileIcon.h"

class TaskQueueBase;

class BannerView : public ViewContainer
{
public:
    void InitVram(const VramContext& vramContext) override;

    void SetFileName(const TCHAR* fileName, bool useAsTitle)
    {
        SetFileNameAsync(nullptr, fileName, useAsTitle);
    }

    virtual void SetFileNameAsync(TaskQueueBase* taskQueue, const TCHAR* fileName, bool useAsTitle);

    void SetGameTitle(const char16_t* gameTitle)
    {
        SetGameTitleAsync(nullptr, gameTitle);
    }

    void SetGameTitleAsync(TaskQueueBase* taskQueue, const char16_t* gameTitle);

    void SetIcon(std::unique_ptr<FileIcon> icon)
    {
        _icon = std::move(icon);
        if (_icon)
        {
            _icon->SetVramAddress(_iconVram, _iconVramOffset);
        }
    }

    /// @brief Shows a review score, "(92)" in its colour, after the banner's last line,
    ///        which on a DS banner is the publisher. A negative score hides it.
    void SetScore(int score);

    /// @brief Whether this banner shows the score itself, so the top screen leaves it
    ///        out of the marker row.
    bool ShowsScore() const { return _scoreLabel.GetPointer() != nullptr; }

    /// @brief Room to keep free after the score for what the top screen puts there,
    ///        the markers; a name too long for both scrolls in the rest.
    void SetTrailingWidth(int width) { _trailingWidth = width; }

    /// @brief Where what follows the score starts: just past "(92)", or past the
    ///        last line's text for a game without a score. False when no line has text.
    bool GetTrailingPosition(Point& position) const
    {
        position = _trailingPosition;
        return _hasTrailingPosition;
    }

    void UploadIconGraphics() const
    {
        if (_icon)
        {
            _icon->UploadGraphics();
        }
    }

protected:
    std::unique_ptr<FileIcon> _icon = nullptr;
    vu16* _iconVram = nullptr;
    u32 _iconVramOffset = 0;
    u32 _lines = 3;
    SharedPtr<Label2DView> _scoreLabel;
    int _score = -1;
    int _trailingWidth = 0;
    Point _trailingPosition;
    bool _hasTrailingPosition = false;

    /// @brief Banners that show the score call this from their constructor.
    void CreateScoreLabel(const nft2_header_t* font);
    /// @brief Puts the score after the last line that has text, a few pixels past its end,
    ///        on that line's background. Call from Update, after placing the lines.
    void PlaceScore(Label2DView* const lines[3], const Rgb<8, 8, 8>& background);

    virtual void SetFirstLineAsync(TaskQueueBase* taskQueue, const char* firstLine, bool ellipsis) = 0;
    virtual void SetFirstLineAsync(TaskQueueBase* taskQueue, const char16_t* firstLine, bool ellipsis) = 0;
    virtual void SetFirstLineAsync(TaskQueueBase* taskQueue, const char16_t* firstLine, u32 length, bool ellipsis) = 0;
    virtual void SetSecondLineAsync(TaskQueueBase* taskQueue, const char16_t* secondLine) = 0;
    virtual void SetSecondLineAsync(TaskQueueBase* taskQueue, const char16_t* secondLine, u32 length) = 0;
    virtual void SetThirdLineAsync(TaskQueueBase* taskQueue, const char16_t* thirdLine) = 0;
    virtual void SetThirdLineAsync(TaskQueueBase* taskQueue, const char16_t* thirdLine, u32 length) = 0;
};
