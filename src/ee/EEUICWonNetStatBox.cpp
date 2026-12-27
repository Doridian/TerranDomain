// EEUICWonNetStatBox: the table of the players' scores in the lobby.
#include "EEUICWonNetStatBox.h"

#include "../lle/GEFont.h"
#include "../lle/GEText.h"
#include "../lle/UIForm.h"
#include "../lle/UMath.h"
#include "../lle/UIListBox.inl"

#define CLAMP(value, low, high) ((value) < (low) ? (low) : (value) > (high) ? (high) : (value))

EEUICWonNetStatBox::EEUICWonNetStatBox(U32 id, GEFont *font, const GE2DPoint &location, U32 width, U32 height,
                                       UIForm *form, U32 index, U32 borderThickness)
    : UIListBox<EEUICWNSBStat>(id, mUnknown138, font->GetHeight(), false,
                               GERectangle(location, (float)width, (float)height), form, index, borderThickness)
{
    mTextHeight = font->GetHeight();
    mText = new GEText(font);
}

EEUICWonNetStatBox::~EEUICWonNetStatBox()
{
    delete mText;
}

S32 EEUICWonNetStatBox::CopyData()
{
    S32 result = UIListBox<EEUICWNSBStat>::CopyData();

    if (mNumberLinesDisplayed < 2)
        mCopiedHasSelection = false;
    return result;
}

S32 EEUICWonNetStatBox::DrawText()
{
    GERectangle place;
    UWideString string;
    S32 result;
    U32 i;
    U32 column;

    DrawScrollBarText();
    mDrawCount--;
    result = keseOK;
    for (i = 0; i < mCopiedLines.size(); i++) {
        place.SetTop(mCopiedTextRectangle.GetTop() + mTextHeight * i);
        place.SetBottom(place.GetTop() + mTextHeight - 1.0f);
        for (column = 0; column < 12; column++) {
            float part;
            float whole;
            U32 seconds;

            switch (column) {
            case 0:
                place.SetLeft(mCopiedTextRectangle.GetLeft());
                place.SetRight(place.GetLeft() + 150.0f);
                mText->SetText(mCopiedLines[i].mName);
                break;
            case 1:
                place.SetLeft((float)(S32)(mCopiedTextRectangle.GetLeft() + 151.0f));
                place.SetRight((float)(S32)(place.GetLeft() + 69.0f));
                sprintf(string, "%ld", mCopiedLines[i].mUnknown14);
                mText->SetText(string);
                break;
            case 2:
                place.SetLeft((float)(S32)(mCopiedTextRectangle.GetLeft() + 221.0f));
                place.SetRight((float)(S32)(place.GetLeft() + 69.0f));
                sprintf(string, "%ld", mCopiedLines[i].mUnknown18);
                mText->SetText(string);
                break;
            case 3:
                place.SetLeft((float)(S32)(mCopiedTextRectangle.GetLeft() + 291.0f));
                place.SetRight((float)(S32)(place.GetLeft() + 69.0f));
                sprintf(string, "%ld", mCopiedLines[i].mUnknown1c);
                mText->SetText(string);
                break;
            case 4:
                place.SetLeft((float)(S32)(mCopiedTextRectangle.GetLeft() + 361.0f));
                place.SetRight((float)(S32)(place.GetLeft() + 69.0f));
                sprintf(string, "%ld", mCopiedLines[i].mUnknown20);
                mText->SetText(string);
                break;
            case 5:
                place.SetLeft((float)(S32)(mCopiedTextRectangle.GetLeft() + 431.0f));
                place.SetRight((float)(S32)(place.GetLeft() + 69.0f));
                sprintf(string, "%ld", mCopiedLines[i].mUnknown24);
                mText->SetText(string);
                break;
            case 6:
                place.SetLeft((float)(S32)(mCopiedTextRectangle.GetLeft() + 501.0f));
                place.SetRight((float)(S32)(place.GetLeft() + 69.0f));
                sprintf(string, "%ld", mCopiedLines[i].mUnknown28);
                mText->SetText(string);
                break;
            case 7:
                place.SetLeft((float)(S32)(mCopiedTextRectangle.GetLeft() + 571.0f));
                place.SetRight((float)(S32)(place.GetLeft() + 69.0f));
                whole = (float)mCopiedLines[i].mUnknown1c;
                part = mCopiedLines[i].mUnknown20 / whole * 100.0f;
                sprintf(string, "%ld", (U32)CLAMP(part, 0.0f, 100.0f));
                mText->SetText(string);
                break;
            case 8:
                place.SetLeft((float)(S32)(mCopiedTextRectangle.GetLeft() + 641.0f));
                place.SetRight((float)(S32)(place.GetLeft() + 69.0f));
                part = (float)mCopiedLines[i].mUnknown24;
                part = part / mCopiedLines[i].mUnknown1c * 100.0f;
                sprintf(string, "%ld", (U32)CLAMP(part, 0.0f, 100.0f));
                mText->SetText(string);
                break;
            case 9:
                place.SetLeft((float)(S32)(mCopiedTextRectangle.GetLeft() + 711.0f));
                place.SetRight((float)(S32)(place.GetLeft() + 69.0f));
                part = (float)mCopiedLines[i].mUnknown28;
                part = part / mCopiedLines[i].mUnknown1c * 100.0f;
                sprintf(string, "%ld", (U32)CLAMP(part, 0.0f, 100.0f));
                mText->SetText(string);
                break;
            case 10:
                place.SetLeft((float)(S32)(mCopiedTextRectangle.GetLeft() + 781.0f));
                place.SetRight((float)(S32)(place.GetLeft() + 69.0f));
                sprintf(string, "%ld", mCopiedLines[i].mUnknown2c);
                mText->SetText(string);
                break;
            case 11:
                place.SetLeft((float)(S32)(mCopiedTextRectangle.GetLeft() + 851.0f));
                place.SetRight((float)(S32)(place.GetLeft() + 69.0f));
                seconds = mCopiedLines[i].mUnknown30 / mCopiedLines[i].mUnknown1c;
                if (seconds >= 3600)
                    sprintf(string, "%02ldh:%02ldm", seconds / 3600, (seconds - seconds / 3600 * 3600) / 60);
                else
                    sprintf(string, "00h:%02ldm", seconds / 60);
                mText->SetText(string);
                break;
            }
            mText->SetBgColor(GEColor(0.0f, 0.0f, 0.0f));
            mText->SetFgColor(GEColor(0.0f, 0.0f, 1.0f));
            mText->SetLocation(place.GetTopLeft());
            mText->SetIsTransparent(true);
            mText->SetAlignment(kTextLeft);
            result = mForm->DrawClippedText(place, mText, this);
        }
    }
    return result;
}

void EEUICWonNetStatBox::FUN_006485c0()
{
    EEUICWNSBStat stat;
    U32 i;

    DeleteAllEntries();
    stat.mUnknown30 = 2720000;
    stat.mUnknown20 = 324;
    stat.mUnknown24 = 128;
    stat.mUnknown28 = 12;
    stat.mUnknown1c = 464;
    stat.mUnknown14 = 8888888;
    stat.mUnknown18 = 492;
    stat.mUnknown2c = (U32)-6;
    stat.mName = UWideString("Joe Mamma II");
    for (i = 0; i < mNumberLinesDisplayed; i++)
        AppendLine(stat);
}
