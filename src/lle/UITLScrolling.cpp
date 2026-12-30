#include "UITLScrolling.h"

#include "ErrorSystem.h"
#include "TMTimer.h"
#include "UIForm.h"
#include "UMath.h"
#include "../common/Spend.h"

UITLScrolling::UITLScrolling(const UWideString &text, GEFont *font, U32 id, const GERectangle &rectangle,
                             UIForm *form, U32 index, U32 borderThickness)
    : UITextLabel(text, font, id, rectangle, form, kLabelMultiLine, index, borderThickness)
{
    mStepTimer = new TMPoll(1000, kTimeMilliseconds, false);
    mStartTimer = new TMPoll(1000, kTimeMilliseconds, false);
    mEndTimer = new TMPoll(1000, kTimeMilliseconds, false);
    mScrolledText = new GEText(font);
    mStartingLine = 0;
    mCopiedStartingLine = 0;
    mEndOffset = 0;
    mScrolledLineCount = 0;
    mIsScrolling = false;
    mPixelStartingOffset = UMFloor(mRectangle.GetTop() + GetBorderThickness() + 1.0f);
    mCopiedPixelStartingOffset = 0;
    SetTextRectangle(GERectangle(mRectangle.GetLeft() + GetBorderThickness() + 1.0f,
                                 mRectangle.GetTop() + GetBorderThickness() + 1.0f,
                                 mRectangle.GetRight() - GetBorderThickness() - 1.0f,
                                 mRectangle.GetBottom() - GetBorderThickness() - 1.0f));
}

UITLScrolling::~UITLScrolling()
{
    delete mStepTimer;
    delete mStartTimer;
    delete mEndTimer;
    delete mScrolledText;
}

S32 UITLScrolling::CopyData()
{
    U32 lineHeight;
    U32 count;
    S32 result;

    *mScrolledText = *GetGEText();
    lineHeight = mScrolledText->GetFont()->GetHeight();
    count = UMFloor((mRectangle.GetHeight() - GetBorderThickness() * 2) / lineHeight) + 2;
    if (mScrolledLines.size() != count)
        mScrolledLines.resize(count);
    mScrolledRectangle = GetTextRectangle();
    if (mStepTimer->GetIsRunning())
        mPixelStartingOffset -= mStepTimer->Poll();
    if (mStartTimer->GetIsRunning() && mStartTimer->Poll() > 0) {
        mStartTimer->Stop();
        mStepTimer->Start();
    }
    while (mPixelStartingOffset < mRectangle.GetTop() + GetBorderThickness() + 1.0f - lineHeight) {
        mPixelStartingOffset += lineHeight;
        mStartingLine++;
    }
    if (mStartingLine < GetLineCount()) {
        U32 i = 0;
        U32 y;
        U32 bottom;

        mCopiedPixelStartingOffset = mPixelStartingOffset;
        mCopiedStartingLine = mStartingLine;
        bottom = UMFloor(mRectangle.GetBottom() - GetBorderThickness());
        for (y = mPixelStartingOffset; y < bottom; y += lineHeight) {
            U32 line = mStartingLine + i;
            if (line >= GetLineCount())
                break;
            mScrolledLines[i] = GetText(line);
            i++;
        }
        mScrolledLineCount = i;
        if (mStepTimer->GetIsRunning() == true && mStartingLine + i >= GetLineCount()
            && mPixelStartingOffset - mRectangle.GetTop() + (GetBorderThickness() + 1.0f) + i * lineHeight
                   < mEndOffset) {
            mStepTimer->Stop();
            mEndTimer->Start();
        }
    } else if (mIsScrolling == true) {
        mStepTimer->Stop();
        mEndTimer->Start();
    }
    result = UIControl::CopyData();
    if (mEndTimer->GetIsRunning() && mEndTimer->Poll() > 0) {
        mIsScrolling = false;
        mEndTimer->Stop();
        FireTriggerEvent(kTriggerScrollingDone);
    } else if (mIsScrolling == true) {
        SetDirty(true);
    }
    return result;
}

S32 UITLScrolling::DrawText()
{
    SPEND(5, mScrolledLines.size());
    mDrawCount--;

    S32 result = keseOK;
    U32 y = mCopiedPixelStartingOffset;
    for (U32 i = 0; i < mScrolledLineCount; i++) {
        mScrolledText->SetText(mScrolledLines[i]);
        mScrolledText->SetLocation(GE2DPoint(mScrolledRectangle.GetLeft(),
                                             i * mScrolledText->GetFont()->GetHeight() + y));
        result = mForm->DrawClippedText(mScrolledRectangle, mScrolledText, this);
    }
    return result;
}

void UITLScrolling::PauseScrolling()
{
    if (mIsScrolling) {
        if (mEndTimer->GetIsRunning())
            mEndTimer->Pause();
        else if (mStartTimer->GetIsRunning())
            mStartTimer->Pause();
        else if (mStepTimer->GetIsRunning())
            mStepTimer->Pause();
    }
}

void UITLScrolling::ResumeScrolling()
{
    if (mIsScrolling) {
        if (mEndTimer->GetIsRunning())
            mEndTimer->Resume();
        else if (mStartTimer->GetIsRunning())
            mStartTimer->Resume();
        else if (mStepTimer->GetIsRunning())
            mStepTimer->Resume();
        SetDirty(true);
    }
}

void UITLScrolling::ScrollText(float linesPerSecond, S32 startDelay, S32 endDelay, S32 startOffset, S32 endOffset)
{
    float interval = 1000.0f / (GetGEText()->GetFont()->GetHeight() * linesPerSecond);

    if (interval < 1.0f)
        interval = 1.0f;
    mStepTimer->Stop();
    mStepTimer->SetTimeDelay(UMFloor(interval));
    mEndTimer->Stop();
    mEndTimer->SetTimeDelay(endDelay);
    mStartTimer->Stop();
    mStartTimer->SetTimeDelay(startDelay);
    mStartTimer->Start();
    mPixelStartingOffset = UMFloor(mRectangle.GetTop() + GetBorderThickness() + startOffset + 1.0f);
    mEndOffset = endOffset;
    mStartingLine = 0;
    mIsScrolling = true;
    SetDirty(true);
}

void UITLScrolling::ScrollText(U32 time, U32 endDelay)
{
    S32 startDelay;
    S32 delay = endDelay;

    if (GetLineCount() > GetNumberLinesDisplayed()) {
        startDelay = URound(time / GetLineCount() * (GetNumberLinesDisplayed() * 0.5f));
#ifdef PORT
        float height = GetTextRectangle().GetHeight();          // stored, as it waits for the other
        KEPT seconds = (GetLineCount() - height / (S32)GetGEText()->GetFont()->GetHeight()) * 2.0f;
#else
        float seconds = (GetLineCount() - GetTextRectangle().GetHeight() / (S32)GetGEText()->GetFont()->GetHeight())
                      * 2.0f;
#endif
        delay = time - URound(seconds * 1000.0f) - startDelay;
    } else {
        startDelay = time;
    }
    ScrollText(0.5f, startDelay, delay, 0, UMFloor(mRectangle.GetHeight()));
}

void UITLScrolling::StopScrolling()
{
    if (mIsScrolling) {
        mIsScrolling = false;
        mEndTimer->Stop();
        mStepTimer->Stop();
        mStartTimer->Stop();
        FireTriggerEvent(kTriggerScrollingDone);
    }
}
