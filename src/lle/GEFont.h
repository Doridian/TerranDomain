// GEFont: a font of the system's, and a bitmap of its characters for the
// renderer (lle's exports).
#ifndef LLE_GEFONT_H
#define LLE_GEFONT_H

#include "GEFontBitmap.h"
#include "UReferenceCounter.h"
#include "UString.h"

struct HFONT__;

// styles, added up, and qualities; the names are ours
enum {
    kFontBold = 1,
    kFontItalic = 2,
    kFontUnderlined = 4,
    kFontOutlined = 0x10            // dx7 draws it twice, one pixel apart
};
enum {
    kFontQualityDefault = 0,
    kFontQualityDraft = 1,
    kFontQualityAntiAliased = 2
};

class LLE_API GEFont : public UReferenceCounter {
public:
    GEFont(const UString &name, U32 size, U32 style, U32 quality);
    virtual ~GEFont();

    bool CompareFont(const UString &name, U32 style, U32 quality, U32 size)
    {
        return mFontQuality == quality && mFontStyle == style && mFontSize == size && mFontName == name;
    }
    GEFontBitmap *GetFontBitmap() const { return mFontBitmap; }
    const UString &GetFontName() const { return mFontName; }
    U32 GetFontQuality() const { return mFontQuality; }
    U32 GetFontSize() const { return mFontSize; }
    U32 GetFontStyle() const { return mFontStyle; }
    bool GetHasFontBitmap() const { return mFontBitmap != 0; }
    S32 GetHeight() const { return mHeight; }
    HFONT__ *GetOSFont() const { return mOSFont; }
    void SetFontBitmap(GEFontBitmap *bitmap)        // takes a reference of its own
    {
        mFontBitmap = bitmap;
        mFontBitmap->Reference();
    }

private:
    UString mFontName;
    HFONT__ *mOSFont;
    U32 mFontQuality;
    U32 mFontStyle;
    GEFontBitmap *mFontBitmap;      // or 0
    U32 mFontSize;
    S32 mHeight;                    // of a line, in pixels
};

ASSERT_SIZE(GEFont, 0x30);

#endif
