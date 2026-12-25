// DX7Surface: a DirectDraw surface.
#include "DX7Surface.h"

#include "../lle/ErrorSystem.h"
#include "../lle/GEPixelFormat.h"
#include "../lle/UFloat.h"

#include <string.h>

DX7Surface::DX7Surface(IDirectDrawSurface7 *surface, const GESurfaceDescription &description, GEScreen *screen)
{
    mSurface = surface;
    mDescription = description;
    mIsLocked = false;
    mIsTextLocked = false;
    mScreen = screen;
}

DX7Surface::~DX7Surface()
{
    TextUnlock();
    for (U32 i = 0; i < mAttachedSurfaces.size(); i++)
        mAttachedSurfaces[i]->Dereference();
    // the back buffers go with the front one
    if (mDescription.mType != kSurfaceBackBuffer)
        mSurface->Release();
}

S32 DX7Surface::AttachSurface(GESurface *surface)
{
    S32 result = keseOK;
    DX7Surface *other = (DX7Surface *)surface;
    HRESULT error = mSurface->AddAttachedSurface(other->mSurface);
    if (error == DD_OK) {
        other->Reference();
        mAttachedSurfaces.push_back(other);
    } else {
        result = kErrorNative;
        ESRecordNativeError(error);
    }
    return result;
}

S32 DX7Surface::Clear(GEColor &color, float opacity)
{
    S32 result = keseOK;
    HRESULT error;
    DDBLTFX effects;
    memset(&effects, 0, sizeof(effects));
    effects.dwSize = sizeof(effects);
    effects.dwFillColor = GEPackColor(mDescription.mPixelFormat, color, opacity);
    while (true) {
        error = mSurface->Blt(NULL, NULL, NULL, DDBLT_COLORFILL, &effects);
        if (error != DDERR_WASSTILLDRAWING)
            break;
        Sleep(0);
    }
    if (error != DD_OK) {
        if (error == DDERR_SURFACELOST)
            result = kErrorNotSupported;
        else {
            result = kErrorNative;
            ESRecordNativeError(error);
        }
    }
    return result;
}

S32 DX7Surface::Clear(GERectangle &rectangle, GEColor &color, float opacity)
{
    S32 result = keseOK;
    HRESULT error;
    DDBLTFX effects;
    RECT where;
    where.left = (LONG)rectangle.GetLeft();
    where.right = (LONG)rectangle.GetRight();
    where.top = (LONG)rectangle.GetTop();
    where.bottom = (LONG)rectangle.GetBottom();
    memset(&effects, 0, sizeof(effects));
    effects.dwSize = sizeof(effects);
    effects.dwFillColor = GEPackColor(mDescription.mPixelFormat, color, opacity);
    while (true) {
        error = mSurface->Blt(&where, NULL, NULL, DDBLT_COLORFILL, &effects);
        if (error != DDERR_WASSTILLDRAWING)
            break;
        Sleep(0);
    }
    if (error != DD_OK) {
        if (error == DDERR_SURFACELOST)
            result = kErrorNotSupported;
        else {
            result = kErrorNative;
            ESRecordNativeError(error);
        }
    }
    return result;
}

S32 DX7Surface::CopyTo(GESurface *to, GERectangle &from, GERectangle &where, bool isTransparent)
{
    S32 result = keseOK;
    HRESULT error;
    RECT source;
    RECT target;
    source.left = (LONG)from.GetLeft();
    source.right = (LONG)from.GetRight();
    source.top = (LONG)from.GetTop();
    source.bottom = (LONG)from.GetBottom();
    target.left = (LONG)where.GetLeft();
    target.right = (LONG)where.GetRight();
    target.top = (LONG)where.GetTop();
    target.bottom = (LONG)where.GetBottom();
    U32 flags = isTransparent ? DDBLT_DONOTWAIT | DDBLT_KEYSRC : DDBLT_DONOTWAIT;
    while (true) {
        error = ((DX7Surface *)to)->mSurface->Blt(&target, mSurface, &source, flags, NULL);
        if (error != DDERR_WASSTILLDRAWING)
            break;
        Sleep(0);
    }
    if (error != DD_OK) {
        if (error == DDERR_SURFACELOST || error == DDERR_SURFACEBUSY)
            result = kErrorNotSupported;
        else {
            result = kErrorNative;
            ESRecordNativeError(error);
        }
    }
    return result;
}

S32 DX7Surface::CopyWithFilter(GESurface *to, GERectangle &from, GERectangle &where)
{
    if (mDescription.mPixelDepth == 32)
        return Copy32BitWithFilter((DX7Surface *)to, from, where);
    return Copy16BitWithFilter((DX7Surface *)to, from, where);
}

S32 DX7Surface::Copy16BitWithFilter(DX7Surface *to, GERectangle &from, GERectangle &where)
{
    U32 top = (U32)where.GetTop();
    U32 bottom = (U32)where.GetBottom();
    U32 left = (U32)where.GetLeft();
    U32 right = (U32)where.GetRight();
    float width = where.GetWidth();
    float stepU = 1.0f / width;
    float height = where.GetHeight();
    float stepV = 1.0f / height;
    float halfU = 1.0f / (width * 2.0f);
    float halfV = 1.0f / (height * 2.0f);
    S32 result = Lock();
    if (result == keseOK) {
        U16 *source = (U16 *)mMemory;
        U32 format = mDescription.mPixelFormat;
        U32 sourceStride = mBytesPerRow / sizeof(U16);
        result = to->Lock();
        if (result == keseOK) {
            U16 *target = (U16 *)to->mMemory;
            U32 stride = to->mBytesPerRow / sizeof(U16);
            for (U32 y = top; y < bottom; y++) {
                for (U32 x = left; x < right; x++) {
                    float u = (x - left + 1) * stepU - halfU;
                    float v = (y - top + 1) * stepV - halfV;
                    float column = from.GetWidth() * u + from.GetLeft() - 0.5f;
                    float row = from.GetHeight() * v + from.GetTop() - 0.5f;
                    S32 firstColumn = URound(column);
                    S32 firstRow = URound(row);
                    float right = column - firstColumn;
                    float low = row - firstRow;
                    if (right < 0.0f)
                        right += 1.0f;
                    if (low < 0.0f)
                        low += 1.0f;
                    float leftPart = 1.0f - right;
                    float highPart = 1.0f - low;
                    U32 at = firstRow * sourceStride + firstColumn;
                    U32 pixel1 = source[at];
                    U32 pixel2 = source[at + 1];
                    U32 pixel3 = source[at + sourceStride];
                    U32 pixel4 = source[at + sourceStride + 1];
                    unsigned char red1 = GEUnpackRed(format, pixel1);
                    unsigned char green1 = GEUnpackGreen(format, pixel1);
                    unsigned char blue1 = GEUnpackBlue(format, pixel1);
                    unsigned char alpha1 = GEUnpackAlpha(format, pixel1);
                    unsigned char red2 = GEUnpackRed(format, pixel2);
                    unsigned char green2 = GEUnpackGreen(format, pixel2);
                    unsigned char blue2 = GEUnpackBlue(format, pixel2);
                    unsigned char alpha2 = GEUnpackAlpha(format, pixel2);
                    unsigned char red3 = GEUnpackRed(format, pixel3);
                    unsigned char green3 = GEUnpackGreen(format, pixel3);
                    unsigned char blue3 = GEUnpackBlue(format, pixel3);
                    unsigned char alpha3 = GEUnpackAlpha(format, pixel3);
                    unsigned char red4 = GEUnpackRed(format, pixel4);
                    unsigned char green4 = GEUnpackGreen(format, pixel4);
                    unsigned char blue4 = GEUnpackBlue(format, pixel4);
                    unsigned char alpha4 = GEUnpackAlpha(format, pixel4);
                    float redHigh = red1 * leftPart + red2 * right;
                    float redLow = red3 * leftPart + red4 * right;
                    float greenHigh = green1 * leftPart + green2 * right;
                    float greenLow = green3 * leftPart + green4 * right;
                    float blueHigh = blue1 * leftPart + blue2 * right;
                    float blueLow = blue3 * leftPart + blue4 * right;
                    float alphaHigh = alpha1 * leftPart + alpha2 * right;
                    float alphaLow = alpha3 * leftPart + alpha4 * right;
                    float red = redHigh * highPart + redLow * low;
                    float green = greenHigh * highPart + greenLow * low;
                    float blue = blueHigh * highPart + blueLow * low;
                    float alpha = alphaHigh * highPart + alphaLow * low;
                    target[y * stride + x] = (U16)GEPackColor(format, URound(red), URound(green), URound(blue), URound(alpha));
                }
            }
            to->Unlock();
        }
        result = Unlock();
    }
    return result;
}

S32 DX7Surface::Copy32BitWithFilter(DX7Surface *to, GERectangle &from, GERectangle &where)
{
    U32 top = (U32)where.GetTop();
    U32 bottom = (U32)where.GetBottom();
    U32 left = (U32)where.GetLeft();
    U32 right = (U32)where.GetRight();
    float width = where.GetWidth();
    float stepU = 1.0f / width;
    float height = where.GetHeight();
    float stepV = 1.0f / height;
    float halfU = 1.0f / (width * 2.0f);
    float halfV = 1.0f / (height * 2.0f);
    S32 result = Lock();
    if (result == keseOK) {
        U32 *source = (U32 *)mMemory;
        U32 format = mDescription.mPixelFormat;
        U32 sourceStride = mBytesPerRow / sizeof(U32);
        result = to->Lock();
        if (result == keseOK) {
            U32 *target = (U32 *)to->mMemory;
            U32 stride = to->mBytesPerRow / sizeof(U32);
            for (U32 y = top; y < bottom; y++) {
                for (U32 x = left; x < right; x++) {
                    float u = (x - left + 1) * stepU - halfU;
                    float v = (y - top + 1) * stepV - halfV;
                    float column = from.GetWidth() * u + from.GetLeft() - 0.5f;
                    float row = from.GetHeight() * v + from.GetTop() - 0.5f;
                    S32 firstColumn = URound(column);
                    S32 firstRow = URound(row);
                    float right = column - firstColumn;
                    float low = row - firstRow;
                    if (right < 0.0f)
                        right += 1.0f;
                    if (low < 0.0f)
                        low += 1.0f;
                    float leftPart = 1.0f - right;
                    float highPart = 1.0f - low;
                    U32 at = firstRow * sourceStride + firstColumn;
                    U32 pixel1 = source[at];
                    U32 pixel2 = source[at + 1];
                    U32 pixel3 = source[at + sourceStride];
                    U32 pixel4 = source[at + sourceStride + 1];
                    unsigned char red1 = GEUnpackRed(format, pixel1);
                    unsigned char green1 = GEUnpackGreen(format, pixel1);
                    unsigned char blue1 = GEUnpackBlue(format, pixel1);
                    unsigned char alpha1 = GEUnpackAlpha(format, pixel1);
                    unsigned char red2 = GEUnpackRed(format, pixel2);
                    unsigned char green2 = GEUnpackGreen(format, pixel2);
                    unsigned char blue2 = GEUnpackBlue(format, pixel2);
                    unsigned char alpha2 = GEUnpackAlpha(format, pixel2);
                    unsigned char red3 = GEUnpackRed(format, pixel3);
                    unsigned char green3 = GEUnpackGreen(format, pixel3);
                    unsigned char blue3 = GEUnpackBlue(format, pixel3);
                    unsigned char alpha3 = GEUnpackAlpha(format, pixel3);
                    unsigned char red4 = GEUnpackRed(format, pixel4);
                    unsigned char green4 = GEUnpackGreen(format, pixel4);
                    unsigned char blue4 = GEUnpackBlue(format, pixel4);
                    unsigned char alpha4 = GEUnpackAlpha(format, pixel4);
                    float redHigh = red1 * leftPart + red2 * right;
                    float redLow = red3 * leftPart + red4 * right;
                    float greenHigh = green1 * leftPart + green2 * right;
                    float greenLow = green3 * leftPart + green4 * right;
                    float blueHigh = blue1 * leftPart + blue2 * right;
                    float blueLow = blue3 * leftPart + blue4 * right;
                    float alphaHigh = alpha1 * leftPart + alpha2 * right;
                    float alphaLow = alpha3 * leftPart + alpha4 * right;
                    float red = redHigh * highPart + redLow * low;
                    float green = greenHigh * highPart + greenLow * low;
                    float blue = blueHigh * highPart + blueLow * low;
                    float alpha = alphaHigh * highPart + alphaLow * low;
                    target[y * stride + x] = (U32)GEPackColor(format, URound(red), URound(green), URound(blue), URound(alpha));
                }
            }
            to->Unlock();
        }
        result = Unlock();
    }
    return result;
}

S32 DX7Surface::DetachSurface(U32 index)
{
    S32 result = keseOK;
    GESurface *surface = mAttachedSurfaces[index];
    HRESULT error = mSurface->DeleteAttachedSurface(0, ((DX7Surface *)surface)->mSurface);
    if (error == DD_OK) {
        mAttachedSurfaces.erase(mAttachedSurfaces.begin() + index);
        surface->Dereference();
    } else {
        result = kErrorNative;
        ESRecordNativeError(error);
    }
    return result;
}

S32 DX7Surface::Flip(bool waitForVSync)
{
    S32 result = keseOK;
    HRESULT error;
    U32 flags = waitForVSync ? DDFLIP_DONOTWAIT : DDFLIP_DONOTWAIT | DDFLIP_NOVSYNC;
    while (true) {
        error = mSurface->Flip(NULL, flags);
        if (error != DDERR_WASSTILLDRAWING)
            break;
        Sleep(0);
    }
    if (error != DD_OK) {
        if (error == DDERR_SURFACELOST)
            result = kErrorNotSupported;
        else {
            result = kErrorNative;
            ESRecordNativeError(error);
        }
    }
    return result;
}

U32 DX7Surface::GetAllocatedSize()
{
    U32 size = (mDescription.mPixelDepth >> 3) * mDescription.mHeight * mDescription.mWidth;
    for (U32 i = 0; i < mAttachedSurfaces.size(); i++)
        size += mAttachedSurfaces[i]->GetAllocatedSize();
    return size;
}

S32 DX7Surface::Lock()
{
    S32 result = keseOK;
    HRESULT error;
    DDSURFACEDESC2 description;
    memset(&description, 0, sizeof(description));
    description.dwSize = sizeof(description);
    while (true) {
        error = mSurface->Lock(NULL, &description, 0, NULL);
        if (error != DDERR_WASSTILLDRAWING)
            break;
        Sleep(0);
    }
    if (error == DD_OK) {
        mMemory = (unsigned char *)description.lpSurface;
        mIsLocked = true;
        mBytesPerRow = description.lPitch;
    } else if (error == DDERR_SURFACELOST)
        result = kErrorNotSupported;
    else {
        result = kErrorNative;
        ESRecordNativeError(error);
    }
    return result;
}

S32 DX7Surface::RestoreSurface()
{
    S32 result = keseOK;
    HRESULT error = mSurface->Restore();
    if (error != DD_OK) {
        ESRecordNativeError(error);
        result = kErrorNative;
    }
    return result;
}

void DX7Surface::SetTransparencyColor(GEColor &color)
{
    DDCOLORKEY key;
    mTransparencyColor = color;
    key.dwColorSpaceLowValue = GEPackColor(mDescription.mPixelFormat, color, 1.0f);
    key.dwColorSpaceHighValue = key.dwColorSpaceLowValue;
    mSurface->SetColorKey(DDCKEY_SRCBLT, &key);
}

S32 DX7Surface::TextLock()
{
    S32 result;
    if (mIsTextLocked == true)
        result = kErrorAlreadyDone;
    else {
        HRESULT error;
        while (true) {
            error = mSurface->GetDC(&mTextDC);
            if (error != DDERR_WASSTILLDRAWING)
                break;
            Sleep(0);
        }
        if (error == DD_OK) {
            mIsTextLocked = true;
            result = keseOK;
        } else if (error == DDERR_SURFACELOST)
            result = kErrorNotSupported;
        else {
            result = kErrorNative;
            ESRecordNativeError(error);
        }
    }
    return result;
}

S32 DX7Surface::TextUnlock()
{
    S32 result;
    if (mIsTextLocked) {
        HRESULT error = mSurface->ReleaseDC(mTextDC);
        if (error == DD_OK) {
            mIsTextLocked = false;
            result = keseOK;
        } else {
            ESRecordNativeError(error);
            result = kErrorNative;
        }
    } else
        result = kErrorNotRunning;
    return result;
}

S32 DX7Surface::Unlock()
{
    S32 result = keseOK;
    HRESULT error = mSurface->Unlock(NULL);
    if (error == DD_OK || error == DDERR_NOTLOCKED)
        mIsLocked = false;
    else {
        result = kErrorNative;
        ESRecordNativeError(error);
    }
    return result;
}
