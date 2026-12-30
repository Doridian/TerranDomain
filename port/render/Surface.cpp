#include "Surface.h"

#include "Device.h"

#include "../../src/lle/GERasterizer.h"
#include "../../src/lle/GETexture.h"

#include "../../src/lle/ErrorSystem.h"
#include "../../src/lle/GEPixelFormat.h"

#include "../platform/Gdi.h"

RenderSurface::RenderSurface(const GESurfaceDescription &description, GEScreen *screen)
{
    mDescription = description;
    mScreen = screen;
    mTextDC = NULL;
    mChanges = 0;
    mIsDrawn = false;
    mIsWritten = false;
    mBytesPerPixel = description.mPixelDepth / 8;
    mBytesPerRow = (description.mWidth * mBytesPerPixel + 3) & ~3u;
    // the screen and what's drawn on belong to what draws; a depth is nobody's to read
    if (description.mType != kSurfaceDepth)
        mPixels.resize((size_t)mBytesPerRow * description.mHeight);
}

RenderSurface::~RenderSurface()
{
    TextUnlock();
    if (gRenderDevice != NULL)
        gRenderDevice->Forget(this);
    for (U32 i = 0; i < mAttachedSurfaces.size(); i++)
        mAttachedSurfaces[i]->Dereference();
}

void RenderSurface::Fetch()
{
    if (!mIsDrawn || gRenderDevice == NULL)
        return;
    gRenderDevice->Enter();
    gRenderDevice->Read(this);
    gRenderDevice->Leave();
    mIsDrawn = false;
}

void RenderSurface::Store(const unsigned char *pixels)
{
    for (U32 y = 0; y < mDescription.mHeight; y++) {
        for (U32 x = 0; x < mDescription.mWidth; x++, pixels += 4)
            SetPixel(x, y, GEPackColor(mDescription.mPixelFormat, pixels[0], pixels[1], pixels[2], 255));
    }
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
    Fetch();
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
    return GEPackColor(to, GEUnpackRed(from, pixel), GEUnpackGreen(from, pixel), GEUnpackBlue(from, pixel),
                       RenderSurface::HasAlpha(from) ? GEUnpackAlpha(from, pixel) : 255);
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
    if ((mIsDrawn || target->mIsDrawn) && this != target && !HasAlpha(target->GetPixelFormat())
        && (!isTransparent || mDescription.mIsTransparencyEnabled) && gRenderDevice != NULL) {
        // it stays where it's drawn; half a pixel before, as Direct3D's pixels are at whole numbers
        static const U32 kOrder[6] = { 0, 1, 2, 2, 1, 3 };
        RenderVertex vertices[6];
        for (U32 i = 0; i < 6; i++) {
            float x = kOrder[i] & 1 ? 1.0f : 0.0f;
            float y = kOrder[i] & 2 ? 1.0f : 0.0f;
            RenderVertex vertex = { toLeft + x * toWidth - 0.5f, toTop + y * toHeight - 0.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0xffffffff,
                                    (left + x * width) / GetWidth(), (top + y * height) / GetHeight() };
            vertices[i] = vertex;
        }
        bool isEnabled = mDescription.mIsTransparencyEnabled;
        gRenderDevice->Enter();
        mDescription.mIsTransparencyEnabled = isTransparent;
        target->DrawFlat(vertices, 6, this, true);
        mDescription.mIsTransparencyEnabled = isEnabled;
        gRenderDevice->Leave();
        return keseOK;
    }
    Fetch();
    target->Fetch();
    U32 key, mask;
    GetKey(mDescription.mPixelFormat, key, mask);
    for (S32 y = 0; y < toHeight; y++) {
        S32 fromY = top + (S32)((long long)y * height / toHeight);
        if (toTop + y < 0 || toTop + y >= (S32)target->GetHeight() || fromY < 0 || fromY >= (S32)GetHeight())
            continue;
        for (S32 x = 0; x < toWidth; x++) {
            S32 fromX = left + (S32)((long long)x * width / toWidth);
            if (toLeft + x < 0 || toLeft + x >= (S32)target->GetWidth() || fromX < 0 || fromX >= (S32)GetWidth())
                continue;
            U32 pixel = GetPixel(fromX, fromY);
            if (!isTransparent || (pixel & mask) != key)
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
    Fetch();
    target->Fetch();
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

// This one is shown, and the next one drawn on.
S32 RenderSurface::Flip(bool)
{
    if (mAttachedSurfaces.empty())
        return kErrorNotSupported;
    RenderSurface *next = (RenderSurface *)mAttachedSurfaces[0];
    if (gRenderDevice != NULL)
        gRenderDevice->Exchange(this, next);
    mPixels.swap(next->mPixels);
    std::swap(mIsDrawn, next->mIsDrawn);
    std::swap(mChanges, next->mChanges);
    return keseOK;
}

void RenderSurface::DrawFlat(const RenderVertex *vertices, U32 count, RenderSurface *texture, bool isCopy)
{
    RenderState state = {};
    for (U32 i = 0; i < 4; i++)
        state.mWorld.mElements[i * 5] = state.mView.mElements[i * 5] = state.mProjection.mElements[i * 5] = 1.0f;
    state.mProjection.mElements[0] = 2.0f / GetWidth();
    state.mProjection.mElements[5] = -2.0f / GetHeight();
    state.mProjection.mElements[12] = -1.0f;
    state.mProjection.mElements[13] = 1.0f;
    state.mTarget = this;
    state.mViewport[2] = GetWidth();
    state.mViewport[3] = GetHeight();
    state.mDepths[1] = 1.0f;
    state.mBlendingSource = isCopy ? kBlendOne : kBlendSourceAlpha;
    state.mBlendingDestination = isCopy ? kBlendZero : kBlendInverseSourceAlpha;
    state.mCulling = kCullNone;
    state.mTexture = texture;
    state.mColorMode = isCopy ? kStageTexture : kStageModulate;
    state.mAlphaMode = kStageTexture;
    state.mAddressing = kAddressingClamp;
    state.mMinFilter = state.mMagFilter = state.mMipFilter = kFilterPoint;
    state.mIsKeyed = isCopy;
    gRenderDevice->Draw(state, kRenderTriangles, vertices, count, NULL, 0);
}

void RenderSurface::WriteCoverage(U32 left, U32 top, U32 width, U32 height, const unsigned char *coverage)
{
    for (U32 y = 0; y < height; y++) {
        for (U32 x = 0; x < width; x++)
            SetPixel(left + x, top + y, 0xffffff | (U32)*coverage++ << 24);
    }
    mChanges++;
}

U32 RenderSurface::GetAllocatedSize()
{
    U32 size = mBytesPerPixel * mDescription.mWidth * mDescription.mHeight;
    for (U32 i = 0; i < mAttachedSurfaces.size(); i++)
        size += mAttachedSurfaces[i]->GetAllocatedSize();
    return size;
}

S32 RenderSurface::Lock()
{
    if (mPixels.empty())
        return kErrorNotSupported;
    Fetch();
    return keseOK;
}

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
    if (mIsWritten)
        mChanges++;
    mIsWritten = false;
    return keseOK;
}
