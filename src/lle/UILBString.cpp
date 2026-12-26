#include "UILBString.h"

#include "ErrorSystem.h"
#include "UIForm.h"

S32 UILBString::DrawText()
{
    GERectangle rectangle;
    U32 i = 0;
    U32 lineHeight = mLineHeight;
    S32 result;

    DrawScrollBarText();
    mDrawCount--;
    result = keseOK;
    rectangle = mCopiedTextRectangle;
    rectangle.SetRight(rectangle.GetRight() + 1.0f);
    for (; i < mListDrawCount; i++) {
        float top = i * lineHeight + mCopiedTextRectangle.GetTop();
        rectangle.SetTop(top);
        rectangle.SetBottom(top + lineHeight);
        mCopiedText->SetLocation(rectangle.GetTopLeft());
        mCopiedText->SetText(mCopiedLines[i]);
        result = mForm->DrawClippedText(rectangle, mCopiedText, this);
    }
    return result;
}

S32 UILBString::UpdateTranslatedKey(const char *character, short)
{
    UWideString lower(character);
    UWideString upper(character);
    UWideString line;
    S32 result = 3;
    S32 start = mSelectedIndex + 1;
    U32 i;

    if (start >= (S32)GetNumLines())
        start = 0;
    lower.ToLower();
    upper.ToUpper();
    for (i = start; i < GetNumLines(); i++) {
        line = mLines[i];
        if (line.GetLength() > 0 && (line[0] == lower[0] || line[0] == upper[0]))
            break;
        if (start > 0 && i == GetNumLines() - 1) {
            start = 0;
            i = -1;
        }
    }
    if (i < GetNumLines()) {
        if (mScrollBar != 0)
            mScrollBar->SetCurrentRangeValue(i);
        ChangeSelectionIndex(i, true, true);
        SetDirty(true);
        result = keseOK;
    }
    return result;
}
