// UILBString: a list of texts (lle's exports): UIListBox with the drawing of its lines, and a key that
// goes to the next one which begins with it.
#ifndef LLE_UILBSTRING_H
#define LLE_UILBSTRING_H

#include "GEText.h"
#include "UIListBox.h"

class LLE_API UILBString : public UIListBox<UWideString> {
public:
    UILBString(U32 id, UNCHANGED std::vector<UWideString> &lines, GEFont *font, bool autoSelect, const GERectangle &rectangle,
               UIForm *form, U32 index, U32 borderThickness)
        : UIListBox<UWideString>(id, lines, font->GetHeight() + 1, autoSelect, rectangle, form, index, borderThickness)
    {
        mText = new GEText(font);
        mCopiedText = new GEText(font);
    }
    virtual ~UILBString()
    {
        delete mText;
        delete mCopiedText;
    }

#ifdef PORT
    virtual void ChangeFont(GEFont *font)
    {
        mText->SetFont(font);
        mCopiedText->SetFont(font);
        FollowSize(font->GetHeight() + 1);
    }
#endif
    virtual S32 CopyData()
    {
        *mCopiedText = *mText;
        return UIListBox<UWideString>::CopyData();
    }
    virtual S32 DrawText();
    virtual S32 UpdateTranslatedKey(const char *character, short repeatCount);

    GEText *GetGEText() const { return mText; }

protected:
    GEText *mText;
    GEText *mCopiedText;
};

ASSERT_SIZE(UILBString, 0x13c);

#endif
