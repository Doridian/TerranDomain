#include "GEFont.h"

#include "../common/Platform.h"
#include "GEDeviceContext.h"
#include "GEFontBitmap.h"

GEFont::GEFont(const UString &name, U32 size, U32 style, U32 quality) : mFontName(name)
{
    U32 theQuality = 0;
    S32 height = 0;

    mFontSize = size;
    mFontStyle = style;
    mFontQuality = quality;
    switch (quality) {
    case kFontQualityDefault:
        theQuality = DEFAULT_QUALITY;
        break;
    case kFontQualityDraft:
        theQuality = DRAFT_QUALITY;
        break;
    case kFontQualityAntiAliased:
        theQuality = ANTIALIASED_QUALITY;
        break;
    }
    mOSFont = CreateFont(-(int)size, 0, 0, 0, style & kFontBold ? FW_BOLD : FW_NORMAL, (style & kFontItalic) != 0,
                         (style & kFontUnderlined) != 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                         theQuality, DEFAULT_PITCH, mFontName);
    if (mOSFont != 0) {
        HDC context = GEDeviceContext::GetDeviceContext(0);
        if (context != 0) {
            HGDIOBJ previous = SelectObject(context, mOSFont);
            if (previous != 0) {
                TEXTMETRIC metrics;
                if (GetTextMetrics(context, &metrics)) {
                    height = metrics.tmHeight;
                    SelectObject(context, previous);
                } else
                    GetLastError();
            }
        }
        GEDeviceContext::ReleaseDeviceContext(0, context);
    }
    mFontBitmap = 0;
    mHeight = height;
}

GEFont::~GEFont()
{
    DeleteObject(mOSFont);
    if (mFontBitmap != 0)
        mFontBitmap->Dereference();
}
