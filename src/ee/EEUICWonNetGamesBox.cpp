// EEUICWonNetGamesBox: the list of the games of the lobby.
#include "EEUICWonNetGamesBox.h"

#include "../lle/GEFont.h"
#include "../lle/GEText.h"
#include "../lle/UIForm.h"
#include "../lle/UIFontTable.h"
#include "../lle/UMath.h"
#include "../lle/UIListBox.inl"
#include "../lle/UResourceFile.h"
#include "EmpireEarth.h"

const S32 kStringMark1c = 0x8020;               // (our names)
const S32 kStringMark1d = 0x8021;
const S32 kStringMark1e = 0x8022;
#define kMarkMargin 8.0f
#define kMarksLeft 415.0f

EEUICWonNetGamesBox::EEUICWonNetGamesBox(U32 id, GEFont *font, const GE2DPoint &location, U32 width, U32 height,
                                         UIForm *form, U32 index, U32 borderThickness)
    : UIListBox<EEUICWNGBLine>(id, std::vector<EEUICWNGBLine>(), font->GetHeight(), false,
                               GERectangle(location, (float)width, (float)height), form, index, borderThickness)
{
    UWideString string;

    mCopiedText = new GEText(font);
    mText = new GEText(font);
    mText->SetFgColor(GEColor(1.0f, 1.0f, 1.0f));
    mText->SetIsTransparent(true);
    mSelectedBackground->SetColor(GEColor(0.0f, 0.0f, 0.0f));
    mFocusedRectColor = GEColor(0.0f, 0.0f, 0.0f);

    gResource->GetString(kStringMark1c, string);
    mMark1c = UWideString("[") + string + UWideString("]");
    mCopiedText->SetText(mMark1c);
    mMark1cWidth = mCopiedText->GetTextExtent().GetWidth() + kMarkMargin;
    gResource->GetString(kStringMark1d, string);
    mMark1d = UWideString("[") + string + UWideString("]");
    mCopiedText->SetText(mMark1d);
    mMark1dWidth = mCopiedText->GetTextExtent().GetWidth() + kMarkMargin;
    gResource->GetString(kStringMark1e, string);
    mMark1e = UWideString("[") + string + UWideString("]");
    mCopiedText->SetText(mMark1e);
    mMark1eWidth = mCopiedText->GetTextExtent().GetWidth() + kMarkMargin;
}

EEUICWonNetGamesBox::~EEUICWonNetGamesBox()
{
    delete mCopiedText;
    delete mText;
}

S32 EEUICWonNetGamesBox::CopyData()
{
    S32 result = UIListBox<EEUICWNGBLine>::CopyData();

    *mCopiedText = *mText;
    return result;
}

S32 EEUICWonNetGamesBox::DrawPolygons()
{
    return UIListBox<EEUICWNGBLine>::DrawPolygons();
}

S32 EEUICWonNetGamesBox::DrawText()
{
    GERectangle place;
    UWideString string;
    S32 result;
    U32 i;
    U32 column;

    DrawScrollBarText();
    mDrawCount--;
    result = keseOK;
    for (i = 0; i < mListDrawCount; i++) {
        place.SetTop(mCopiedTextRectangle.GetTop() + mLineHeight * i);
        place.SetBottom(place.GetTop() + mLineHeight);
        if (!mCopiedLines[i].mUnknown1e && mCopiedLines[i].mUnknown14 != mCopiedLines[i].mUnknown18) {
            mCopiedText->SetFgColor(GEColor(1.0f, 1.0f, 1.0f));
            mCopiedText->SetFont(UIFontTable::FindOrCreateFont(
                mCopiedText->GetFont()->GetFontName(), mCopiedText->GetFont()->GetFontStyle() | kFontBold,
                mCopiedText->GetFont()->GetFontQuality(), mCopiedText->GetFont()->GetFontSize()));
        } else {
            mCopiedText->SetFgColor(GEColor(0.8f, 0.8f, 0.8f));
            mCopiedText->SetFont(UIFontTable::FindOrCreateFont(
                mCopiedText->GetFont()->GetFontName(), mCopiedText->GetFont()->GetFontStyle() & ~kFontBold,
                mCopiedText->GetFont()->GetFontQuality(), mCopiedText->GetFont()->GetFontSize()));
        }
        for (column = 0; column < 6; column++) {
            switch (column) {
            case 0:
                place.SetLeft(mCopiedTextRectangle.GetLeft() + 57.0f);
                place.SetRight(place.GetLeft() + 350.0f);
                mCopiedText->SetText(mCopiedLines[i].mName);
                break;
            case 1:
                place.SetLeft(mCopiedTextRectangle.GetLeft() + 2.0f);
                place.SetRight(place.GetLeft() + 55.0f);
                sprintf(string, "[%02d/%02d]", mCopiedLines[i].mUnknown14, mCopiedLines[i].mUnknown18);
                mCopiedText->SetText(string);
                break;
            case 5:
                place.SetLeft(mCopiedTextRectangle.GetLeft() + kMarksLeft);
                place.SetRight(place.GetLeft() + mMark1eWidth);
                if (mCopiedLines[i].mUnknown1e)
                    mCopiedText->SetText(mMark1e);
                else
                    mCopiedText->SetText(UWideString(""));
                break;
            case 3:
                place.SetLeft(mCopiedTextRectangle.GetLeft() + mMark1eWidth + kMarksLeft);
                place.SetRight(place.GetLeft() + mMark1cWidth);
                if (mCopiedLines[i].mUnknown1c)
                    mCopiedText->SetText(mMark1c);
                else
                    mCopiedText->SetText(UWideString(""));
                break;
            case 4:
                place.SetLeft(mCopiedTextRectangle.GetLeft() + mMark1eWidth + mMark1cWidth + kMarksLeft);
                place.SetRight(place.GetLeft() + mMark1dWidth);
                if (mCopiedLines[i].mUnknown1d)
                    mCopiedText->SetText(mMark1d);
                else
                    mCopiedText->SetText(UWideString(""));
                break;
            }
            mCopiedText->SetLocation(place.GetTopLeft());
            result = mForm->DrawClippedText(place, mCopiedText, this);
        }
    }
    return result;
}
