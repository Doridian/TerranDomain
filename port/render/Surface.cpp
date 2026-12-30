#include "Surface.h"

#include "../../src/lle/ErrorSystem.h"
#include "../../src/lle/GEPixelFormat.h"

#include "../platform/Gdi.h"

RenderSurface::RenderSurface(const GESurfaceDescription &description, GEScreen *screen)
{
    mDescription = description;
    mScreen = screen;
    mTextDC = NULL;
    mChanges = 0;
    mBytesPerPixel = description.mPixelDepth / 8;
    mBytesPerRow = (description.mWidth * mBytesPerPixel + 3) & ~3u;
    // the screen and what's drawn on belong to what draws; a depth is nobody's to read
    if (description.mType != kSurfaceDepth)
        mPixels.resize((size_t)mBytesPerRow * description.mHeight);
}

RenderSurface::~RenderSurface()
{
    TextUnlock();
    for (U32 i = 0; i < mAttachedSurfaces.size(); i++)
        mAttachedSurfaces[i]->Dereference();
}

S32 RenderSurface::AttachSurface(GESurface *surface)
{
    surface->Reference();
    mAttachedSurfaces.push_back(surface);
    return keseOK;
}

S32 RenderSurface::DetachSurface(U32 index)
{
    GESurface *surface = mAttachedSurfaces[index];
    mAttachedSurfaces.erase(mAttachedSurfaces.begin() + index);
    surface->Dereference();
    return keseOK;
}

U32 RenderSurface::GetPixel(U32 x, U32 y) const
{
    const unsigned char *at = &mPixels[(size_t)y * mBytesPerRow + x * mBytesPerPixel];
    U32 pixel = 0;
    for (U32 i = 0; i < mBytesPerPixel; i++)
        pixel |= (U32)at[i] << 8 * i;
    return pixel;
}

void RenderSurface::SetPixel(U32 x, U32 y, U32 pixel)
{
    unsigned char *at = &mPixels[(size_t)y * mBytesPerRow + x * mBytesPerPixel];
    for (U32 i = 0; i < mBytesPerPixel; i++)
        at[i] = (unsigned char)(pixel >> 8 * i);
}

void RenderSurface::Fill(S32 left, S32 top, S32 right, S32 bottom, U32 pixel)
{
    if (mPixels.empty())
        return;
    right = min(right, (S32)mDescription.mWidth);
    bottom = min(bottom, (S32)mDescription.mHeight);
    for (S32 y = max(top, 0); y < bottom; y++) {
        for (S32 x = max(left, 0); x < right; x++)
            SetPixel(x, y, pixel);
    }
    mChanges++;
}

S32 RenderSurface::Clear(UNCHANGED GEColor &color, float opacity)
{
    Fill(0, 0, mDescription.mWidth, mDescription.mHeight, GEPackColor(mDescription.mPixelFormat, color, opacity));
    return keseOK;
}

S32 RenderSurface::Clear(UNCHANGED GERectangle &rectangle, UNCHANGED GEColor &color, float opacity)
{
    Fill((S32)rectangle.GetLeft(), (S32)rectangle.GetTop(), (S32)rectangle.GetRight(), (S32)rectangle.GetBottom(),
         GEPackColor(mDescription.mPixelFormat, color, opacity));
    return keseOK;
}

// A pixel of one format in another.
static U32 Convert(U32 pixel, U32 from, U32 to)
{
    if (from == to)
        return pixel;
    bool hasAlpha = from == kPixelFormatA8R8G8B8 || (from >= kPixelFormatA4R4G4B4 && from <= kPixelFormatR5G5B5A1);
    return GEPackColor(to, GEUnpackRed(from, pixel), GEUnpackGreen(from, pixel), GEUnpackBlue(from, pixel),
                       hasAlpha ? GEUnpackAlpha(from, pixel) : 255);
}

// the nearest pixel, where the sizes differ
S32 RenderSurface::CopyTo(GESurface *to, UNCHANGED GERectangle &from, UNCHANGED GERectangle &where, bool isTransparent)
{
    RenderSurface *target = (RenderSurface *)to;
    S32 left = (S32)from.GetLeft();
    S32 top = (S32)from.GetTop();
    S32 width = (S32)from.GetRight() - left;
    S32 height = (S32)from.GetBottom() - top;
    S32 toLeft = (S32)where.GetLeft();
    S32 toTop = (S32)where.GetTop();
    S32 toWidth = (S32)where.GetRight() - toLeft;
    S32 toHeight = (S32)where.GetBottom() - toTop;
    if (mPixels.empty() || target->mPixels.empty() || width <= 0 || height <= 0)
        return kErrorFailed;
    U32 key = GEPackColor(mDescription.mPixelFormat, mTransparencyColor, 1.0f);
    for (S32 y = 0; y < toHeight; y++) {
        S32 fromY = top + (S32)((long long)y * height / toHeight);
        if (toTop + y < 0 || toTop + y >= (S32)target->GetHeight() || fromY < 0 || fromY >= (S32)GetHeight())
            continue;
        for (S32 x = 0; x < toWidth; x++) {
            S32 fromX = left + (S32)((long long)x * width / toWidth);
            if (toLeft + x < 0 || toLeft + x >= (S32)target->GetWidth() || fromX < 0 || fromX >= (S32)GetWidth())
                continue;
            U32 pixel = GetPixel(fromX, fromY);
            if (!isTransparent || pixel != key)
                target->SetPixel(toLeft + x, toTop + y, Convert(pixel, GetPixelFormat(), target->GetPixelFormat()));
        }
    }
    target->mChanges++;
    return keseOK;
}

// The four nearest pixels, each by how near it is; at the edge, the edge's again. (The original reads behind it.)
S32 RenderSurface::CopyWithFilter(GESurface *to, GERectangle &from, GERectangle &where)
{
    RenderSurface *target = (RenderSurface *)to;
    S32 left = (S32)where.GetLeft();
    S32 top = (S32)where.GetTop();
    S32 right = min((S32)where.GetRight(), (S32)target->GetWidth());
    S32 bottom = min((S32)where.GetBottom(), (S32)target->GetHeight());
    U32 format = GetPixelFormat();
    if (mPixels.empty() || target->mPixels.empty())
        return kErrorFailed;
    for (S32 y = top; y < bottom; y++) {
        double row = from.GetTop() + from.GetHeight() * (y - top + 0.5) / where.GetHeight() - 0.5;
        S32 firstRow = (S32)floor(row);
        for (S32 x = left; x < right; x++) {
            double column = from.GetLeft() + from.GetWidth() * (x - left + 0.5) / where.GetWidth() - 0.5;
            S32 firstColumn = (S32)floor(column);
            double sums[4] = { 0.0, 0.0, 0.0, 0.0 };
            for (S32 i = 0; i < 4; i++) {
                S32 atX = min(max(firstColumn + (i & 1), 0), (S32)GetWidth() - 1);
                S32 atY = min(max(firstRow + (i >> 1), 0), (S32)GetHeight() - 1);
                double part = (i & 1 ? column - firstColumn : 1.0 - (column - firstColumn))
                    * (i >> 1 ? row - firstRow : 1.0 - (row - firstRow));
                U32 pixel = GetPixel(atX, atY);
                sums[0] += part * GEUnpackRed(format, pixel);
                sums[1] += part * GEUnpackGreen(format, pixel);
                sums[2] += part * GEUnpackBlue(format, pixel);
                sums[3] += part * GEUnpackAlpha(format, pixel);
            }
            target->SetPixel(x, y, GEPackColor(target->GetPixelFormat(), (U32)lrint(sums[0]), (U32)lrint(sums[1]),
                                               (U32)lrint(sums[2]), (U32)lrint(sums[3])));
        }
    }
    target->mChanges++;
    return keseOK;
}

S32 RenderSurface::Flip(bool) { return keseOK; }

U32 RenderSurface::GetAllocatedSize()
{
    U32 size = mBytesPerPixel * mDescription.mWidth * mDescription.mHeight;
    for (U32 i = 0; i < mAttachedSurfaces.size(); i++)
        size += mAttachedSurfaces[i]->GetAllocatedSize();
    return size;
}

S32 RenderSurface::Lock() { return mPixels.empty() ? kErrorNotSupported : keseOK; }

S32 RenderSurface::Unlock()
{
    mChanges++;
    return keseOK;
}

S32 RenderSurface::RestoreSurface() { return keseOK; }

S32 RenderSurface::TextLock()
{
    if (mTextDC != NULL)
        return kErrorAlreadyDone;
    if (mPixels.empty())
        return kErrorNotSupported;
    mTextDC = PlatformCreateDC(&mPixels[0], mDescription.mWidth, mDescription.mHeight, mBytesPerRow, mDescription.mPixelFormat);
    return keseOK;
}

S32 RenderSurface::TextUnlock()
{
    if (mTextDC == NULL)
        return kErrorNotRunning;
    PlatformDeleteDC(mTextDC);
    mTextDC = NULL;
    mChanges++;
    return keseOK;
}
