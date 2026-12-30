// The renderer's text. src/dx7 has Windows write into the surface's memory. That is done here for a surface that is
// there; one that the device draws on stays where it is, and gets a picture for each letter.
#include "Rasterizer.h"

#include "Surface.h"

#include "../platform/Fonts.h"
#include "../../src/lle/GEFont.h"
#include "../../src/lle/GEFontBitmap.h"

#include <math.h>

static const U32 kAtlasSize = 512;
static const size_t kMostPages = 16;

// The letters that were drawn so far, white, on a few textures.
class Atlas {
public:
    struct Place {
        U32 mPage;                          // or kNone
        U32 mLeft, mTop;
    };
    enum { kNone = 0xffffffff };

    const Place &Find(Font &font, U32 character, const Letter &letter);
    RenderSurface *GetPage(U32 index) { return mPages[index]; }

private:
    std::map<std::pair<U32, U32>, Place> mPlaces;               // by the font's number and the character
    std::vector<RenderSurface *> mPages;
    U32 mLeft, mTop, mRowHeight;            // where there's room on the last page
};

const Atlas::Place &Atlas::Find(Font &font, U32 character, const Letter &letter)
{
    U32 width = letter.mWidth + 1;
    U32 height = letter.mHeight + 1;
    std::pair<U32, U32> key(font.mNumber, character);
    std::map<std::pair<U32, U32>, Place>::iterator found = mPlaces.find(key);
    if (found != mPlaces.end())
        return found->second;
    Place place = { kNone, 0, 0 };
    if (letter.mWidth > 0 && letter.mHeight > 0 && width <= kAtlasSize && height <= kAtlasSize) {
        if (!mPages.empty() && mLeft + width > kAtlasSize) {
            mLeft = 0;
            mTop += mRowHeight;
            mRowHeight = 0;
        }
        if (mPages.empty() || mTop + height > kAtlasSize) {
            if (mPages.size() == kMostPages) {      // all over again: the fonts of other sizes may never come back
                for (size_t i = 0; i < mPages.size(); i++)
                    mPages[i]->Dereference();
                mPages.clear();
                mPlaces.clear();
            }
            GESurfaceDescription description;
            description.mType = kSurfaceTexture;
            description.mPixelFormat = kPixelFormatA8R8G8B8;
            description.mPixelDepth = 32;
            description.mWidth = description.mHeight = kAtlasSize;
            description.mBackBufferCount = description.mMipLevelCount = 0;
            description.mIs3DRenderable = description.mIsTransparencyEnabled = false;
            mPages.push_back(new RenderSurface(description, NULL));
            mLeft = mTop = mRowHeight = 0;
        }
        place.mPage = (U32)mPages.size() - 1;
        place.mLeft = mLeft;
        place.mTop = mTop;
        mPages.back()->WriteCoverage(mLeft, mTop, letter.mWidth, letter.mHeight, letter.mCoverage.data());
        mLeft += width;
        mRowHeight = max(mRowHeight, height);
    }
    return mPlaces[key] = place;
}

static U32 ColorOf(COLORREF color)
{
    return 0xff000000 | (color & 0xff) << 16 | (color & 0xff00) | (color >> 16 & 0xff);
}

// Two triangles for a part of the target, cut off at the limits
static void AddQuad(std::vector<RenderVertex> &vertices, float left, float top, float width, float height, const RECT &limit,
                    float atlasLeft, float atlasTop, U32 color)
{
    float right = min(left + width, (float)limit.right);
    float bottom = min(top + height, (float)limit.bottom);
    float cutLeft = max(left, (float)limit.left);
    float cutTop = max(top, (float)limit.top);
    if (cutLeft >= right || cutTop >= bottom)
        return;
    RenderVertex corners[4];
    for (U32 i = 0; i < 4; i++) {
        float x = i & 1 ? right : cutLeft;
        float y = i & 2 ? bottom : cutTop;
        // half a pixel before it: Direct3D's pixels are at whole numbers
        RenderVertex corner = { x - 0.5f, y - 0.5f, 0.0f, 0.0f, 0.0f, 0.0f, color, (atlasLeft + x - left) / kAtlasSize,
                                (atlasTop + y - top) / kAtlasSize };
        corners[i] = corner;
    }
    static const U32 kOrder[6] = { 0, 1, 2, 2, 1, 3 };
    for (U32 i = 0; i < 6; i++)
        vertices.push_back(corners[kOrder[i]]);
}

// As ExtTextOutA in port/platform/Gdi.cpp does in memory
static void DrawLetters(RenderSurface *target, Font &font, int x, int y, const RECT *clip, const char *text, U32 length,
                        COLORREF color, const COLORREF *background)
{
    static Atlas sAtlas;                                        // with the device entered
    std::map<U32, std::vector<RenderVertex> > pages;
    RECT limit = { 0, 0, (LONG)target->GetWidth(), (LONG)target->GetHeight() };
    if (clip != NULL) {
        limit.left = max(limit.left, clip->left);
        limit.top = max(limit.top, clip->top);
        limit.right = min(limit.right, clip->right);
        limit.bottom = min(limit.bottom, clip->bottom);
    }
    int line = y + font.mAscent;
    int left = x;
    std::vector<RenderVertex> plain;
    gRenderDevice->Enter();
    for (const char *at = text, *end = text + length; at < end;) {
        U32 character = FontNextCharacter(at, end);
        const Letter &letter = font.Get(character);
        Atlas::Place place = sAtlas.Find(font, character, letter);
        if (place.mPage != Atlas::kNone)
            AddQuad(pages[place.mPage], (float)(x + letter.mLeft), (float)(line - letter.mTop), (float)letter.mWidth,
                    (float)letter.mHeight, limit, (float)place.mLeft, (float)place.mTop, ColorOf(color));
        x += letter.mAdvance;
    }
    if (background != NULL)
        AddQuad(plain, (float)left, (float)y, (float)(x - left), (float)(font.mAscent + font.mDescent), limit, 0.0f, 0.0f,
                ColorOf(*background));
    if (!plain.empty())
        target->DrawFlat(plain.data(), (U32)plain.size(), NULL, false);
    for (std::map<U32, std::vector<RenderVertex> >::iterator page = pages.begin(); page != pages.end(); ++page)
        target->DrawFlat(page->second.data(), (U32)page->second.size(), sAtlas.GetPage(page->first), false);
    plain.clear();
    if (font.mIsUnderlined)
        AddQuad(plain, (float)left, (float)(line + 1), (float)(x - left), 1.0f, limit, 0.0f, 0.0f, ColorOf(color));
    if (!plain.empty())
        target->DrawFlat(plain.data(), (U32)plain.size(), NULL, false);
    gRenderDevice->Leave();
}

static COLORREF ColorOf(const GEColor &color)
{
    return RGB(color.GetRed() * 255.0f, color.GetGreen() * 255.0f, color.GetBlue() * 255.0f);
}

static S32 WriteText(GEText *text, const RECT *clip, RenderSurface *surface)
{
    if (!surface->GetIsTextLocked() && surface->TextLock() != keseOK)
        return keseOK;
    HDC dc = surface->GetTextDC();
    GEFont *font = text->GetFont();
    const UWideString &line = text->GetText();
    U32 length = line.GetTCHARLength();
    const GEColor &color = text->GetFgColor();
    GE2DPoint location(text->GetLocation());
    COLORREF background = ColorOf(text->GetBgColor());
    COLORREF behind = 0;                    // an outlined text has one a pixel further, below it
    bool isOutlined = (font->GetFontStyle() & kFontOutlined) != 0;
    SIZE extent;
    font->Reference();
    HGDIOBJ oldFont = SelectObject(dc, font->GetOSFont());
    if (GetTextExtentPoint32A(dc, line, length, &extent)) {
        if (text->GetAlignment() == kTextCentered)
            location.SetX(location.GetX() - extent.cx / 2);
        else if (text->GetAlignment() == kTextRight)
            location.SetX(location.GetX() - extent.cx);
    }
    int x = (int)location.GetX();
    int y = (int)location.GetY();
    if (isOutlined && color.GetRed() + color.GetGreen() + color.GetBlue() <= 0.1f)
        behind = 0xffffff;
    if (surface->IsDrawn()) {
        Font &letters = *(Font *)font->GetOSFont();
        const COLORREF *filled = text->GetIsTransparent() ? NULL : &background;
        if (isOutlined)
            DrawLetters(surface, letters, x + 1, y + 1, clip, line, length, behind, filled);
        DrawLetters(surface, letters, x, y, clip, line, length, ColorOf(color), filled);
    } else {
        int options = clip != NULL ? ETO_CLIPPED : 0;
        SetBkMode(dc, text->GetIsTransparent() ? TRANSPARENT : OPAQUE);
        SetBkColor(dc, background);
        if (isOutlined) {
            SetTextColor(dc, behind);
            ExtTextOutA(dc, x + 1, y + 1, options, clip, line, length, NULL);
        }
        SetTextColor(dc, ColorOf(color));
        ExtTextOutA(dc, x, y, options, clip, line, length, NULL);
        surface->SetWritten();
    }
    SelectObject(dc, oldFont);
    font->Dereference();
    return keseOK;
}

S32 RenderRasterizer::Draw(GEText *text, GESurface *surface)
{
    return gRenderDevice != NULL ? WriteText(text, NULL, (RenderSurface *)surface) : keseOK;
}

S32 RenderRasterizer::Draw(GEText *text, const GERectangle &clip, GESurface *surface)
{
    if (gRenderDevice == NULL)
        return keseOK;
    if (text->GetFont()->GetHasFontBitmap())
        return text->GetFont()->GetFontBitmap()->Draw(text, clip, this, 0);
    RECT where = { (S32)floor(clip.GetLeft()), (S32)floor(clip.GetTop()), (S32)floor(clip.GetRight()),
                   (S32)floor(clip.GetBottom()) };
    return WriteText(text, &where, (RenderSurface *)surface);
}
