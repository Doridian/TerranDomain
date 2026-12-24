#include "GEText.h"

#include "../common/Platform.h"
#include "GEDeviceContext.h"

// GDI measures no more than 8192 characters at once
void GEText::ComputeTextExtent()
{
    HFONT font = mFont->GetOSFont();
    HDC context = GEDeviceContext::GetDeviceContext(0);
    if (context != 0) {
        HGDIOBJ previous = SelectObject(context, font);
        if (previous != 0) {
            U32 pieces = mText.GetLength() / 256;
            const char *text = mText;
            SIZE size;
            mTextExtent.SetRight(0.0f);
            for (U32 i = 0; i < pieces; i++) {
                if (!GetTextExtentPoint32(context, mText, mText.GetLength(), &size)) {
                    GetLastError();
                    break;
                }
                mTextExtent.SetLeft(0.0f);
                mTextExtent.SetRight(mTextExtent.GetRight() + size.cx);
                mTextExtent.SetTop(0.0f);
                mTextExtent.SetBottom((float)size.cy);
                text = _tcsninc(text, 256);
            }
            if (GetTextExtentPoint32(context, text, strlen(text), &size)) {
                mTextExtent.SetLeft(0.0f);
                mTextExtent.SetRight(mTextExtent.GetRight() + size.cx);
                mTextExtent.SetTop(0.0f);
                mTextExtent.SetBottom((float)size.cy);
            } else
                GetLastError();
            SelectObject(context, previous);
        }
    }
    GEDeviceContext::ReleaseDeviceContext(0, context);
}
