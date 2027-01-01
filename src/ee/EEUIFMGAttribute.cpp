// the original calls lle's copy of the constructor here
#define GE2DPOINT_COPY_IMPORTED
#include "EEUIFMGAttribute.h"

#include "../lle/UIForm.h"
#include "EmpireEarth.h"

EEUIFMGAttribute::EEUIFMGAttribute(GEFont *font, UIForm *form, const GERectangle &rectangle, U32 index, U32 id,
    const GEColor &color, bool isEditor, U32 borderThickness)
    : EEUIBUpgrade(id, rectangle.GetTopLeft(), rectangle.GetWidth(), rectangle.GetHeight(), form, index, isEditor,
        borderThickness)
{
    mHasCount = false;
    mCountText = new GEText(font);
    mCountText->SetIsTransparent(true);
    mCountText->SetFgColor(color);
    mCountText->SetLocation(GetRectangle().GetLeft() + GetBorderThickness() * 2.0f, GetRectangle().GetTop() + GetBorderThickness() * 2.0f);
}

EEUIFMGAttribute::~EEUIFMGAttribute()
{
    delete mCountText;
}

S32 EEUIFMGAttribute::CopyData()
{
    S32 result = EEUIBUpgrade::CopyData();
    if (mCount > 0) {
        char digits[32];
        _itoa(mCount, digits, 10);
        mCountText->SetText(UWideString(digits));
        mHasCount = true;
    } else {
        mHasCount = false;
    }
    return result;
}

S32 EEUIFMGAttribute::DrawText()
{
    float bottom = mCountText->GetLocation().GetY();
    float right = mCountText->GetLocation().GetX();
    bottom = GetHeight() + bottom;
    right = GetWidth() + right;
    GE2DPoint location;
    location = mCountText->GetLocation();
    GERectangle rectangle(location, GE2DPoint(right, bottom));
    S32 result = EEUIBUpgrade::DrawText();
    if (mHasCount)
        result = mForm->DrawClippedText(rectangle, mCountText, this);
    return result;
}

GERectangle EEUIFMGAttribute::FUN_00651218() const
{
    GERectangle rectangle;
    if (!DAT_0091986c)
        rectangle = mRectangle;
    else
        rectangle = GERectangle(GE2DPoint(mRectangle.GetLeft(), mRectangle.GetTop()), 17.0f, mRectangle.GetHeight());
    return rectangle;
}

#ifdef PORT
void EEUIFMGAttribute::StretchPictures(float, float)
{
    mCountText->SetLocation(GetRectangle().GetLeft() + GetBorderThickness() * 2.0f,
                            GetRectangle().GetTop() + GetBorderThickness() * 2.0f);
}
#endif
