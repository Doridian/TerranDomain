// EEUICWonNetRoomsBox: the list of the rooms of the lobby.
#include "EEUICWonNetRoomsBox.h"

#include "../lle/GEFont.h"
#include "../lle/GEText.h"
#include "../lle/UIForm.h"
#include "../lle/UMath.h"
#include "../lle/UIListBox.inl"

EEUICWonNetRoomsBox::EEUICWonNetRoomsBox(U32 id, GEFont *font, const GE2DPoint &location, U32 width, U32 height,
                                         UIForm *form, U32 index, U32 borderThickness)
    : UIListBox<EEUICWNRBLine>(id, std::vector<EEUICWNRBLine>(), font->GetHeight(), false,
                               GERectangle(location, (float)width, (float)height), form, index, borderThickness)
{
    mCopiedText = new GEText(font);
    mText = new GEText(font);
    mText->SetFgColor(GEColor(1.0f, 1.0f, 1.0f));
    mText->SetIsTransparent(true);
    mSelectedBackground->SetColor(GEColor(0.0f, 0.0f, 0.0f));
    mFocusedRectColor = GEColor(0.0f, 0.0f, 0.0f);
}

EEUICWonNetRoomsBox::~EEUICWonNetRoomsBox()
{
    delete mCopiedText;
    delete mText;
}

S32 EEUICWonNetRoomsBox::CopyData()
{
    S32 result = UIListBox<EEUICWNRBLine>::CopyData();

    *mCopiedText = *mText;
    return result;
}

S32 EEUICWonNetRoomsBox::DrawText()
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
        for (column = 0; column < 4; column++) {
            switch (column) {
            case 0:
                place.SetLeft(mCopiedTextRectangle.GetLeft() + 2.0f);
                place.SetRight(place.GetLeft() + 198.0f);
                mCopiedText->SetText(mCopiedLines[i].mUnknown0);
                break;
            case 1:
                place.SetLeft((float)(S32)(mCopiedTextRectangle.GetLeft() + 200.0f));
                place.SetRight((float)(S32)(place.GetLeft() + 445.0f));
                mCopiedText->SetText(mCopiedLines[i].mUnknown14);
                break;
            case 2:
                place.SetLeft((float)(S32)(mCopiedTextRectangle.GetLeft() + 645.0f));
                place.SetRight((float)(S32)(place.GetLeft() + 185.0f));
                sprintf(string, "%ld", mCopiedLines[i].mUnknown2c);
                mCopiedText->SetText(string);
                break;
            case 3:
                place.SetLeft((float)(S32)(mCopiedTextRectangle.GetLeft() + 830.0f));
                place.SetRight((float)(S32)(place.GetLeft() + 100.0f));
                sprintf(string, "%ld", mCopiedLines[i].mUnknown28);
                mCopiedText->SetText(string);
                break;
            }
            mCopiedText->SetLocation(place.GetTopLeft());
            result = mForm->DrawClippedText(place, mCopiedText, this);
        }
    }
    return result;
}

#ifdef PORT
// EEUIEWonNetEvents.cpp calls it; the original's linker took another list's
template S32 UIListBox<EEUICWNRBLine>::GetCurrentSelection(U32 &index) const;
#endif
