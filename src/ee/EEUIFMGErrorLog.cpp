// EEUIFMGErrorLog: a list of texts on the main form.
#include "EEUIFMGErrorLog.h"

EEUIFMGErrorLog::EEUIFMGErrorLog(const GERectangle &rectangle, UIForm *form, GEFont *font,
                                 UNCHANGED std::vector<UWideString> &lines, U32 index, U32 id)
    : UILBString(id, lines, font, false, rectangle, form, index, 0)
{
    GEText *text = mText;

    text->SetFgColor(GEColor(1.0f, 1.0f, 1.0f));
    text->SetIsTransparent(true);
    mSelectedBackground->SetOpacity(0.0f);
}

S32 EEUIFMGErrorLog::MouseLButtonDown()
{
    S32 result = UILBString::MouseLButtonDown();

    if (!mScrollBarCaptured)
        ReleaseCapturedMouse();
    return result;
}
