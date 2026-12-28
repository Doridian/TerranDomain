#include "GEFontBitmap.h"

#include "ErrorSystem.h"
#include "GEBitmap.h"
#include "GEDeviceContext.h"
#include "GEFont.h"
#include "GEPixelFormat.h"
#include "GERasterizer.h"
#include "GESurface.h"
#include "GEText.h"
#include "GETexture.h"
#include "GETextureManager.h"
#include "GEWindow.h"

#include <windows.h>
#include <mbstring.h>
#include <string.h>

#undef THIS_FILE
#define THIS_FILE ES_SOURCE("Graphics Engine\\GEFontBitmap.cpp")

GEFontBitmap::GEFontBitmap(GERasterizer *rasterizer, GEFont *font, U32 screen)
{
    UWideString character;
    GERectangle place;
    GETextureCoordinate unused;
    GEText text(font);
    GE2DPoint location;
    HDC context = GEDeviceContext::GetDeviceContext(rasterizer->GetWindow(screen)->GetOSRepresentation());
    HFONT osFont = font->GetOSFont();
    GEScreen *renderScreen = rasterizer->GetScreen(screen);
    GETexture *texture = 0;
    U32 height = 0;
    U32 source;
    U32 destination;
    HGDIOBJ oldFont;
    TEXTMETRIC metrics;
    float textHeight;

    rasterizer->GetBlending(source, destination, screen);
    rasterizer->SetBlending(4, 5, screen);
    mBitmap = new GEBitmap;
    text.SetFgColor(GEColor(1.0f, 1.0f, 1.0f));
    text.SetIsTransparent(true);
    oldFont = SelectObject(context, osFont);
    GetCurrentObject(context, OBJ_FONT);
    GetTextMetrics(context, &metrics);
    mFirstCharacter = metrics.tmFirstChar;
    mCharacters.resize(metrics.tmLastChar - metrics.tmFirstChar + 1);
    for (U32 i = metrics.tmFirstChar; i < metrics.tmLastChar; i++) {
        U32 index = i - mFirstCharacter;

        sprintf(character, "%c", i);
        text.SetText(character);
        textHeight = text.GetTextExtent().GetHeight();
        if (textHeight > height)
            height = (U32)textHeight;
        if (text.GetTextExtent().GetWidth() + location.GetX() >= 256.0f) {
            location.SetY(location.GetY() + height);
            height = 0;
            location.SetX(0.0f);
        }
        if (texture == 0 || location.GetY() + textHeight >= 256.0f) {
            if (texture != 0) {
                texture->GetSurface()->TextUnlock();
                CreateSurfaceAlpha(texture->GetSurface());
            }
            texture = CreateNewFontTexture(renderScreen);
            location.Clear();
        }
        mCharacters[index].mRectangle.SetLeft(location.GetX());
        mCharacters[index].mRectangle.SetTop(location.GetY());
        mCharacters[index].mRectangle.SetRight(text.GetTextExtent().GetWidth() + location.GetX());
        mCharacters[index].mRectangle.SetBottom(text.GetTextExtent().GetHeight() + location.GetY());
        text.SetLocation(location);
        rasterizer->Draw(&text, texture->GetSurface());
        mCharacters[index].mTexture = texture;
        mCharacters[index].mTexture->Reference();
        mBitmap->SetTexture(texture, screen);
        GE2DPoint topLeft(mCharacters[index].mRectangle.GetTopLeft());
        place.SetTopLeft(topLeft);
        place.SetRight(mCharacters[index].mRectangle.GetRight() - 1.0f);
        place.SetBottom(mCharacters[index].mRectangle.GetBottom() - 1.0f);
        mBitmap->ComputeStretchedCoordsAndScale(place, place, mCharacters[index].mRectangle, screen);
        mBitmap->GetTextureCoordinatesPerVertex(mCharacters[index].mTopLeftCorner, unused, unused,
                                                mCharacters[index].mBottomRightCorner);
        mCharacters[index].mXScale = mBitmap->GetXScale();
        mCharacters[index].mYScale = mBitmap->GetYScale();
        location.SetX(mCharacters[index].mRectangle.GetWidth() + location.GetX());
    }
    font->SetFontBitmap(this);
    texture->GetSurface()->TextUnlock();
    CreateSurfaceAlpha(texture->GetSurface());
    SelectObject(context, oldFont);
    rasterizer->SetBlending(source, destination, screen);
    GEDeviceContext::ReleaseDeviceContext(rasterizer->GetWindow(screen)->GetOSRepresentation(), context);
}

GEFontBitmap::~GEFontBitmap()
{
    mBitmap->Dereference();
}

GETexture *GEFontBitmap::CreateNewFontTexture(GEScreen *screen)
{
    GESurfaceDescription description;
    GESurface *surface;
    GETexture *theTexture;
    S32 theResult;

    description.mType = kSurfaceTexture;
    description.mPixelFormat = kPixelFormatA4R4G4B4;
    description.mPixelDepth = 16;
    description.mVolatility = 1;
    description.mWidth = 256;
    description.mHeight = 256;
    description.mBackBufferCount = 0;
    description.mMipLevelCount = 0;
    description.mIs3DRenderable = false;
    description.mIsTransparencyEnabled = false;
    theResult = screen->CreateSurface(description, &surface);
    ES_VERIFY_AT(THIS_FILE, 0xdf, theResult == keseOK);
    surface->Clear(GEColor(0.0f, 0.0f, 0.0f), 1.0f);
    theTexture = screen->GetTextureManager()->MakeTexture(surface);
    ES_VERIFY_AT(THIS_FILE, 0xe6, theTexture != NULL);
    theTexture->SetStageMinFilterMode(0, -1);
    theTexture->SetStageMagFilterMode(0, -1);
    theTexture->SetStageMipFilterMode(0, -1);
    theTexture->SetStageTextureAddressingMode(0, -1);
    theTexture->SetStageAlphaMode(kStageTexture, -1);
    theTexture->SetStageColorMode(kStageModulate, -1);
    return theTexture;
}

S32 GEFontBitmap::CreateSurfaceAlpha(GESurface *surface)
{
    U32 skipped;
    U16 *pixel;

    surface->Lock();
    skipped = (surface->GetBytesPerRow() - surface->GetWidth() * 2) / 2;
    pixel = (U16 *)surface->GetMemoryAddress();
    for (U32 y = 0; y < surface->GetHeight(); y++) {
        for (U32 x = 0; x < surface->GetWidth(); x++) {
            if (GEUnpackGreen(kPixelFormatA4R4G4B4, *pixel) == 0)
                *pixel = (U16)GEPackColor(kPixelFormatA4R4G4B4, 0, 0, 0, 0);
            else
                *pixel = (U16)GEPackColor(kPixelFormatA4R4G4B4, 255, 255, 255,
                                          GEUnpackGreen(kPixelFormatA4R4G4B4, *pixel));
            pixel++;
        }
        pixel += skipped;
    }
    surface->Unlock();
    return keseOK;
}

S32 GEFontBitmap::Draw(GEText *text, GERasterizer *rasterizer, U32 screen)
{
    S32 result = keseOK;
    GE2DPoint location;
    location = text->GetLocation();
    const unsigned char *at = (const unsigned char *)(const char *)text->GetText();

    mBitmap->SetColor(text->GetFgColor());
    while (_mbscmp(at, (const unsigned char *)"") != 0) {
        char character[5];
        S32 index;

        strcpy(character, "");
        _mbsnbcat((unsigned char *)character, at, 1);
        index = (char)*at - mFirstCharacter;
        mBitmap->SetTexture(mCharacters[index].mTexture, screen);
        mBitmap->SetTextureCoordinates(mCharacters[index].mTopLeftCorner,
                                       GETextureCoordinate(mCharacters[index].mBottomRightCorner.GetU(),
                                                           mCharacters[index].mTopLeftCorner.GetV()),
                                       GETextureCoordinate(mCharacters[index].mTopLeftCorner.GetU(),
                                                           mCharacters[index].mBottomRightCorner.GetV()),
                                       mCharacters[index].mBottomRightCorner);
        mBitmap->SetXYScale(mCharacters[index].mXScale, mCharacters[index].mYScale);
        mBitmap->SetLocation(location);
        result = rasterizer->Draw(mBitmap, screen);
        location.SetXY(mCharacters[index].mRectangle.GetWidth() + location.GetX(), location.GetY());
        at = _mbsinc(at);
    }
    return result;
}

S32 GEFontBitmap::Draw(GEText *text, const GERectangle &clip, GERasterizer *rasterizer, U32 screen)
{
    GERectangle part;
    GE2DPoint location;
    location = text->GetLocation();
    GERectangle place(text->GetLocation());
    const unsigned char *at = (const unsigned char *)(const char *)text->GetText();
    S32 result = keseOK;

    mBitmap->SetColor(text->GetFgColor());
    while (_mbscmp(at, (const unsigned char *)"") != 0) {
        char character[5];
        S32 index;

        strcpy(character, "");
        _mbsnbcat((unsigned char *)character, at, 1);
        index = (char)*at - mFirstCharacter;
        mBitmap->SetTexture(mCharacters[index].mTexture, screen);
        place.SetTopLeft(location);
        float top = place.GetTop();
        place.SetRight(mCharacters[index].mRectangle.GetWidth() - 1.0f + location.GetX());
        place.SetBottom(mCharacters[index].mRectangle.GetHeight() - 1.0f + top);
        if (clip.Contains(place)) {
            mBitmap->SetTextureCoordinates(mCharacters[index].mTopLeftCorner,
                                           GETextureCoordinate(mCharacters[index].mBottomRightCorner.GetU(),
                                                               mCharacters[index].mTopLeftCorner.GetV()),
                                           GETextureCoordinate(mCharacters[index].mTopLeftCorner.GetU(),
                                                               mCharacters[index].mBottomRightCorner.GetV()),
                                           mCharacters[index].mBottomRightCorner);
            mBitmap->SetXYScale(mCharacters[index].mXScale, mCharacters[index].mYScale);
        } else if (place.Intersects(clip)) {
            part = mCharacters[index].mRectangle;
            if (clip.GetTop() > place.GetTop()) {
                part.SetTop(clip.GetTop() - place.GetTop() + part.GetTop());
                place.SetTop(clip.GetTop());
            }
            if (clip.GetLeft() > place.GetLeft()) {
                part.SetLeft(clip.GetLeft() - place.GetLeft() + part.GetLeft());
                place.SetLeft(clip.GetLeft());
            }
            if (clip.GetRight() < place.GetRight()) {
                part.SetRight(part.GetRight() - (place.GetRight() - clip.GetRight()));
                place.SetRight(clip.GetRight());
            }
            if (clip.GetBottom() < place.GetBottom()) {
                part.SetBottom(part.GetBottom() - (place.GetBottom() - clip.GetBottom()));
                place.SetBottom(clip.GetBottom());
            }
            mBitmap->ComputeStretchedCoordsAndScale(place, place, part, screen);
        } else {
            // left of or below the part, which place no longer matters for: it's set again
            place.SetLeft(place.GetRight() + 1.0f);
            at = _mbsinc(at);
            continue;
        }
        mBitmap->SetLocation(GE2DPoint(place.GetLeft(), place.GetTop()));
        result = rasterizer->Draw(mBitmap, screen);
        location.SetX(mCharacters[index].mRectangle.GetWidth() + location.GetX());
        at = _mbsinc(at);
    }
    return result;
}
