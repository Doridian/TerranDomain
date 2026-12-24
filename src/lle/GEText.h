// GEText: a line of text to draw (lle's exports).
#ifndef LLE_GETEXT_H
#define LLE_GETEXT_H

#include "GEColor.h"
#include "GEFont.h"
#include "GERectangle.h"
#include "UWideString.h"

// where its location is; the names are ours
enum {
    kTextLeft = 0,
    kTextCentered = 1,
    kTextRight = 2
};

class LLE_API GEText {
public:
    GEText(GEFont *font) : mTextExtent(0.0f, 0.0f, 0.0f, 0.0f), mText(256)
    {
        mFont = font;
        mFont->Reference();
        mIsTransparent = false;
        mAlignment = kTextLeft;
    }
    ~GEText() { mFont->Dereference(); }

    void operator=(const GEText &other)
    {
        mFont->Dereference();
        mFont = other.mFont;
        mFont->Reference();
        mIsTransparent = other.mIsTransparent;
        mAlignment = other.mAlignment;
        mText = other.mText;
        mTextExtent = other.mTextExtent;
        mFgColor = other.mFgColor;
        mBgColor = other.mBgColor;
        mLocation = other.mLocation;
    }

    U32 GetAlignment() const { return mAlignment; }
    const GEColor &GetBgColor() const { return mBgColor; }
    const GEColor &GetFgColor() const { return mFgColor; }
    GEFont *GetFont() const { return mFont; }
    bool GetIsTransparent() const { return mIsTransparent; }
    const GE2DPoint &GetLocation() const { return mLocation; }
    const UWideString &GetText() const { return mText; }
    const GERectangle &GetTextExtent() const { return mTextExtent; }

    void SetAlignment(U32 alignment) { mAlignment = alignment; }
    void SetBgColor(const GEColor &color) { mBgColor = color; }
    void SetFgColor(const GEColor &color) { mFgColor = color; }
    void SetFont(GEFont *font)
    {
        mFont->Dereference();
        mFont = font;
        mFont->Reference();
        ComputeTextExtent();
    }
    void SetIsTransparent(bool isTransparent) { mIsTransparent = isTransparent; }
    void SetLocation(const GE2DPoint &location) { mLocation = location; }
    void SetLocation(float x, float y) { mLocation.SetXY(x, y); }
    void SetText(const UWideString &text)
    {
        mText = text;
        ComputeTextExtent();
    }

private:
    void ComputeTextExtent();

    GE2DPoint mLocation;
    GEColor mBgColor;
    GEColor mFgColor;
    GERectangle mTextExtent;        // its size in pixels, from 0, 0
    UWideString mText;
    GEFont *mFont;
    U32 mAlignment;
    bool mIsTransparent;            // nothing behind the characters
};

ASSERT_SIZE(GEText, 0x50);

#endif
