#include "common.h"
#include "gui/IVramManager.h"
#include "gui/VramContext.h"
#include "core/mini-printf.h"
#include "ScoreColor.h"
#include "BannerView.h"

// Between the end of the publisher's name and the opening parenthesis.
#define SCORE_GAP   4

void BannerView::CreateScoreLabel(const nft2_header_t* font)
{
    // "(100)" is the longest
    _scoreLabel = Label2DView::CreateShared(32, 16, 8, font);
    AddChildTail(_scoreLabel.GetPointer());
}

void BannerView::SetScore(int score)
{
    if (!_scoreLabel || score == _score)
        return;
    _score = score;
    if (score < 0)
    {
        _scoreLabel->SetText("");
        return;
    }
    char text[8];
    mini_snprintf(text, sizeof(text), "(%d)", score);
    _scoreLabel->SetText(text);
}

void BannerView::PlaceScore(Label2DView* const lines[3], const Rgb<8, 8, 8>& background)
{
    if (!_scoreLabel)
        return;
    int last = -1;
    for (int i = 0; i < 3; i++)
    {
        if (lines[i]->GetStringWidth() > 0)
            last = i;
    }
    // every other line gets its full width back, as the last line can change with the game
    for (int i = 0; i < 3; i++)
    {
        if (i != last)
            lines[i]->SetVisibleWidth(lines[i]->GetFullWidth());
    }
    _hasTrailingPosition = false;
    if (last < 0)
    {
        // off screen until a line has text: the label can't hide itself
        _scoreLabel->SetPosition(0, 200);
        return;
    }
    Label2DView* line = lines[last];
    // A name too long for its line scrolls. The first line keeps the ellipsis it
    // was given (a file name shown as the title).
    if (last > 0)
        line->SetEllipsisStyle(LabelView::EllipsisStyle::Marquee);
    const auto bounds = line->GetBounds();
    int fullWidth = line->GetFullWidth();
    int textWidth = line->GetStringWidth();
    // "(92)", and the markers after it, stay put at the end of the line, and a
    // name too long to fit beside them scrolls in the room left of them.
    int scoreWidth = _score < 0 ? 0
        : _scoreLabel->GetStringWidth() > 0 ? (int)_scoreLabel->GetStringWidth() : 24;
    int tail = (_score < 0 ? 0 : SCORE_GAP + scoreWidth) + _trailingWidth;
    int x;
    if (textWidth + tail <= fullWidth)
    {
        line->SetVisibleWidth(fullWidth);
        x = bounds.GetX() + textWidth + (_score < 0 ? 0 : SCORE_GAP);
    }
    else
    {
        line->SetVisibleWidth(std::max(fullWidth - tail, 16));
        x = bounds.GetX() + fullWidth - tail + (_score < 0 ? 0 : SCORE_GAP);
    }
    _trailingPosition = Point(x + scoreWidth, bounds.GetY());
    _hasTrailingPosition = true;
    if (_score < 0)
    {
        _scoreLabel->SetPosition(0, 200);
        return;
    }
    _scoreLabel->SetPosition(x, bounds.GetY());
    _scoreLabel->SetBackgroundColor(background);
    _scoreLabel->SetForegroundColor(ScoreColor(_score));
}

void BannerView::InitVram(const VramContext& vramContext)
{
    const auto objVramManager = vramContext.GetObjVramManager();
    if (objVramManager)
    {
        _iconVramOffset = objVramManager->Alloc(FILE_ICON_VRAM_SIZE);
        _iconVram = objVramManager->GetVramAddress(_iconVramOffset);
    }

    ViewContainer::InitVram(vramContext);
}

void BannerView::SetFileNameAsync(TaskQueueBase* taskQueue, const TCHAR* fileName, bool useAsTitle)
{
    if (useAsTitle)
    {
        _lines = 1;
        SetFirstLineAsync(taskQueue, fileName, true);
        SetSecondLineAsync(taskQueue, u"", 0);
        SetThirdLineAsync(taskQueue, u"", 0);
    }
}

void BannerView::SetGameTitleAsync(TaskQueueBase* taskQueue, const char16_t* gameTitle)
{
    const char16_t* p = gameTitle;
    int i = 0;
    while (true)
    {
        u16 c = *p++;
        if (c == 0 || c == '\n')
        {
            if (i == 0)
            {
                _lines = 1;
                SetFirstLineAsync(taskQueue, gameTitle, p - gameTitle, false);
            }
            else if (i == 1)
            {
                _lines = 2;
                SetSecondLineAsync(taskQueue, gameTitle, p - gameTitle);
            }
            else if (i == 2)
            {
                _lines = 3;
                SetThirdLineAsync(taskQueue, gameTitle, p - gameTitle);
            }
            gameTitle = p;
            i++;
            if (c == 0 || i == 3)
                break;
        }
    }
    if (i <= 1)
        SetSecondLineAsync(taskQueue, u"", 0);
    if (i <= 2)
        SetThirdLineAsync(taskQueue, u"", 0);
}