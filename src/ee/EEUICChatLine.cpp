#define GE2DPOINT_COPY_IMPORTED     // the DLL's copy constructor of GE2DPoint
// EEUICChatLine: a line of the chat in a game. It goes after a time.
#include "EEUICChatLine.h"

#include "../lle/GEFont.h"
#include "../lle/GEText.h"
#include "../lle/TMTimer.h"
#include "../lle/UIControlsTable.h"
#include "../lle/UIFontTable.h"
#include "../lle/UIForm.h"
#include "../lle/UserInterface.h"
#include "../lle/UWideString.h"

EEUICChatLine::EEUICChatLine(const GERectangle &rectangle, const UIControlsTable &data, UIForm *form)
    : UIControl(0, data.GetID(), rectangle, form, data.GetFormIndex(), data.GetBorderThickness())
{
    mBackgroundOpacity = data.GetBackgroundOpacity();
    SetAlwaysDirty(data.GetAlwaysDirty());
    UIControl::SetBgColor(data.GetBackground());
    UIControl::SetBgOpacity(mBackgroundOpacity);
    mName = new GEText(UIFontTable::FindOrCreateFont(data.GetFont()->GetFontName(), data.GetFont()->GetFontStyle() | kFontBold,
                                                     data.GetFont()->GetFontQuality(), data.GetFont()->GetFontSize()));
    data.SetupGEText(mName);
    mName->SetLocation(mRectangle.GetTopLeft());
    mCopiedName = new GEText(UIFontTable::FindOrCreateFont(data.GetFont()->GetFontName(),
                                                           data.GetFont()->GetFontStyle() | kFontBold,
                                                           data.GetFont()->GetFontQuality(), data.GetFont()->GetFontSize()));
    data.SetupGEText(mCopiedName);
    mCopiedName->SetLocation(GE2DPoint(mRectangle.GetLeft(), mRectangle.GetTop()));
    mText = new GEText(data.GetFont());
    data.SetupGEText(mText);
    mCopiedText = new GEText(data.GetFont());
    data.SetupGEText(mCopiedText);
    mPoll = new TMPoll(1, kTimeMilliseconds, false);
    mPoll->Stop();
    mUnknownc8 = 0;
    mIsShown = true;
}

EEUICChatLine::~EEUICChatLine()
{
    delete mName;
    delete mCopiedName;
    delete mText;
    delete mCopiedText;
    delete mPoll;
}

void EEUICChatLine::FUN_00640eb8(EEUICChatLine *other)
{
    U32 time = other->mPoll->GetTimeLeft();

    FUN_006410d8(other->mName->GetFgColor(), other->mName->GetText(), other->mText->GetText(), time);
}

S32 EEUICChatLine::CopyData()
{
    GERectangle rectangle;

    if (mPoll->Poll() == 0) {
        *mCopiedName = *mName;
        *mCopiedText = *mText;
        mCopiedName->SetLocation(mRectangle.GetLeft(), mRectangle.GetTop() + mUnknownc8);
        if (mCopiedName->GetText().GetLength() > 0)
            mCopiedText->SetLocation(mCopiedName->GetTextExtent().GetRight() + 5.0f, mRectangle.GetTop() + mUnknownc8);
        else
            mCopiedText->SetLocation(mRectangle.GetLeft(), mRectangle.GetTop() + mUnknownc8);
        rectangle = mRectangle;
        rectangle.SetRight(mCopiedText->GetLocation().GetX() + mCopiedText->GetTextExtent().GetRight());
        rectangle.SetTop(rectangle.GetTop() + mUnknownc8);
        rectangle.SetBottom(rectangle.GetBottom() + mUnknownc8);
        SetBgRectangle(rectangle);
        if (mPoll->GetTimeLeft() <= 1)
            SetBgOpacity(mPoll->GetTimeLeft() * mBackgroundOpacity);
        else
            SetBgOpacity(mBackgroundOpacity);
        mIsShown = true;
    } else {
        mIsShown = false;
        SetDisplayMode(kDisplayHidden);
        mPoll->Stop();
    }

    S32 result = UIControl::CopyData();

    mTextRectangle = mCopiedDrawRectangle;
    mTextRectangle.SetTop(mTextRectangle.GetTop() + mUnknownc8);
    mTextRectangle.SetBottom(mTextRectangle.GetBottom() + mUnknownc8);
    return result;
}

U32 EEUICChatLine::FUN_006410d8(const GEColor &color, const UWideString &name, const UWideString &text, U32 time)
{
    UWideString part;

    if (time <= 0)
        time = 1;
    mName->SetText(name);
    mName->SetFgColor(color);

    U32 width = (U32)(mRectangle.GetWidth() - mName->GetTextExtent().GetWidth());
    U32 length = UIGetStringCutOffIndex(text, mText->GetFont(), width, true, true);

    if (length < text.GetLength()) {
        part.CopyString((const char *)text, length);
        mText->SetText(part);
    } else
        mText->SetText(text);
    mPoll->Stop();
    mPoll->SetTimeDelay(time);
    mPoll->Start();
    SetDisplayMode(kDisplayShown);
    SetDirty(true);
    return length;
}

S32 EEUICChatLine::DrawPolygons()
{
    S32 result = 0;

    if (mIsShown)
        result = UIControl::DrawPolygons();
    return result;
}

S32 EEUICChatLine::DrawText()
{
    mDrawCount--;

    S32 result = 0;

    if (mIsShown == true && mPoll->GetTimeLeft() > 1) {
        mForm->DrawClippedText(mTextRectangle, mCopiedName, this);
        result = mForm->DrawClippedText(mTextRectangle, mCopiedText, this);
    }
    return result;
}
