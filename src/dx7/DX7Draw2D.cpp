// DX7Rasterizer's 2D drawing: pictures, lines, points and text. A point is a
// pixel of the view.
#include "DX7Rasterizer.h"

#include "DX7Inlining.h"
#include "DX7Rounding.h"
#include "DX7StdColorVertexArray.h"
#include "Direct3D7.h"

#include "../lle/ErrorSystem.h"
#include "../lle/GEBitmap.h"
#include "../lle/GEFont.h"
#include "../lle/GEFontBitmap.h"
#include "../lle/GELine.h"
#include "../lle/GEPoint.h"
#include "../lle/GERhombus.h"
#include "../lle/GEText.h"
#include "../lle/GETexture.h"

#include <string.h>

// so that Direct3D's rounding gives the pixel that's meant
static const float LINE_OFFSET = 0.001f;

// Our name
#define COLORREF_OF(color) RGB((color).GetRed() * 255.0f, (color).GetGreen() * 255.0f, (color).GetBlue() * 255.0f)

S32 DX7Rasterizer::Draw(GEBitmap *bitmap, U32 screen)
{
    S32 result;
    HRESULT error;
    D3DVERTEX_STD_COLOR *vertices;
    U16 indices[6] = {0, 1, 2, 2, 1, 3};
    GETextureCoordinate coordinate0;
    GETextureCoordinate coordinate1;
    GETextureCoordinate coordinate2;
    GETextureCoordinate coordinate3;
    mDrawingAccess->Enter();
    Set2DMode(screen);
    GETexture *texture = bitmap->GetTexture(screen);
    if (texture != NULL) {
        float size = texture->GetFrameUVSize();
        DX7StdColorVertexArray *array = (DX7StdColorVertexArray *)bitmap->GetVertexArray();
        if (size != 1.0f) {
            // changes the bitmap's own, each time it's drawn (docs/BUGS.md)
            GETextureCoordinate corner(texture->GetFrameTopLeftCorner());
            array->GetTextureCoordinate(coordinate0, 0);
            array->GetTextureCoordinate(coordinate1, 1);
            array->GetTextureCoordinate(coordinate2, 2);
            array->GetTextureCoordinate(coordinate3, 3);
            coordinate0.SetU(coordinate0.GetU() * size + corner.GetU());
            coordinate0.SetV(coordinate0.GetV() * size + corner.GetV());
            coordinate1.SetU(coordinate1.GetU() * size + corner.GetU());
            coordinate1.SetV(coordinate1.GetV() * size + corner.GetV());
            coordinate2.SetU(coordinate2.GetU() * size + corner.GetU());
            coordinate2.SetV(coordinate2.GetV() * size + corner.GetV());
            coordinate3.SetU(coordinate3.GetU() * size + corner.GetU());
            coordinate3.SetV(coordinate3.GetV() * size + corner.GetV());
            array->SetTextureCoordinate(coordinate0, 0);
            array->SetTextureCoordinate(coordinate1, 1);
            array->SetTextureCoordinate(coordinate2, 2);
            array->SetTextureCoordinate(coordinate3, 3);
        }
        SetTexture(texture, screen);
        LockVB(4, screen, vertices);
        memcpy(vertices + mDevices[screen]->mVertexCount, array->mVertices, 4 * sizeof(*vertices));
        result = UnlockVB(screen);
        while (true) {
            error = mDevices[screen]->mDevice->DrawIndexedPrimitiveVB(D3DPT_TRIANGLELIST, mDevices[screen]->mVertexBuffer,
                                                                     mDevices[screen]->mVertexCount, 4, indices, 6, 0);
            if (error != DDERR_WASSTILLDRAWING)
                break;
            Sleep(0);
        }
        mDevices[screen]->mVertexCount += 4;
    } else
        result = kErrorFailed;
    mDrawingAccess->Leave();
    return result;
}

S32 DX7Rasterizer::Draw(GELine *lines, U32 count, U32 screen)
{
    HRESULT error;
    D3DVERTEX_STD_COLOR *vertices;
    GETextureCoordinate coordinate;
    const U32 &vertexCount = count * 2;
    mDrawingAccess->Enter();
    Set2DMode(screen);
    GETexture *texture = lines->GetTexture(screen);
    bool isTextured = texture != NULL;
    SetTexture(texture, screen);
    LockVB(vertexCount, screen, vertices);
    vertices += mDevices[screen]->mVertexCount;
    GELine *line = lines;
    for (U32 i = 0; i < count; i++) {
        DX7StdColorVertexArray *array = (DX7StdColorVertexArray *)line->GetVertexArray();
        if (isTextured) {
            float size = texture->GetFrameUVSize();
            if (size != 1.0f) {
                GETextureCoordinate corner(texture->GetFrameTopLeftCorner());
                array->GetTextureCoordinate(coordinate, 0);
                coordinate.SetU(coordinate.GetU() * size + corner.GetU());
                coordinate.SetV(coordinate.GetV() * size + corner.GetV());
                array->SetTextureCoordinate(coordinate, 0);
            }
        }
        memcpy(vertices, array->mVertices, 2 * sizeof(*vertices));
        vertices[0].x += LINE_OFFSET;
        vertices[0].y += LINE_OFFSET;
        vertices[1].x += LINE_OFFSET;
        vertices[1].y += LINE_OFFSET;
        vertices += 2;
        line++;
    }
    S32 result = UnlockVB(screen);
    while (true) {
        error = mDevices[screen]->mDevice->DrawPrimitiveVB(D3DPT_LINELIST, mDevices[screen]->mVertexBuffer,
                                                          mDevices[screen]->mVertexCount, vertexCount, 0);
        if (error != DDERR_WASSTILLDRAWING)
            break;
        Sleep(0);
    }
    mDevices[screen]->mVertexCount += vertexCount;
    mDrawingAccess->Leave();
    return result;
}

S32 DX7Rasterizer::Draw(GEPoint *points, U32 count, U32 screen)
{
    HRESULT error;
    D3DVERTEX_STD_COLOR *vertices;
    GETextureCoordinate coordinate;
    mDrawingAccess->Enter();
    Set2DMode(screen);
    GETexture *texture = points->GetTexture(screen);
    bool isTextured = texture != NULL;
    SetTexture(texture, screen);
    LockVB(count, screen, vertices);
    vertices += mDevices[screen]->mVertexCount;
    GEPoint *point = points;
    for (U32 i = 0; i < count; i++) {
        DX7StdColorVertexArray *array = (DX7StdColorVertexArray *)point->GetVertexArray();
        if (isTextured) {
            float size = texture->GetFrameUVSize();
            if (size != 1.0f) {
                GETextureCoordinate corner(texture->GetFrameTopLeftCorner());
                array->GetTextureCoordinate(coordinate, 0);
                coordinate.SetU(coordinate.GetU() * size + corner.GetU());
                coordinate.SetV(coordinate.GetV() * size + corner.GetV());
                array->SetTextureCoordinate(coordinate, 0);
            }
        }
        memcpy(vertices, array->mVertices, 1 * sizeof(*vertices));
        vertices += 1;
        point++;
    }
    S32 result = UnlockVB(screen);
    while (true) {
        error = mDevices[screen]->mDevice->DrawPrimitiveVB(D3DPT_POINTLIST, mDevices[screen]->mVertexBuffer,
                                                          mDevices[screen]->mVertexCount, count, 0);
        if (error != DDERR_WASSTILLDRAWING)
            break;
        Sleep(0);
    }
    mDevices[screen]->mVertexCount += count;
    mDrawingAccess->Leave();
    return result;
}

S32 DX7Rasterizer::Draw(GERhombus *rhombus, U32 screen)
{
    HRESULT error;
    D3DVERTEX_STD_COLOR *vertices;
    U16 indices[6] = {0, 1, 2, 2, 1, 3};
    mDrawingAccess->Enter();
    Set2DMode(screen);
    SetTexture(NULL, screen);
    DX7StdColorVertexArray *array = (DX7StdColorVertexArray *)rhombus->GetVertexArray();
    LockVB(4, screen, vertices);
    memcpy(vertices + mDevices[screen]->mVertexCount, array->mVertices, 4 * sizeof(*vertices));
    S32 result = UnlockVB(screen);
    while (true) {
        error = mDevices[screen]->mDevice->DrawIndexedPrimitiveVB(D3DPT_TRIANGLELIST, mDevices[screen]->mVertexBuffer,
                                                                 mDevices[screen]->mVertexCount, 4, indices, 6, 0);
        if (error != DDERR_WASSTILLDRAWING)
            break;
        Sleep(0);
    }
    mDevices[screen]->mVertexCount += 4;
    mDrawingAccess->Leave();
    return result;
}

S32 DX7Rasterizer::Draw(GEText *text, GESurface *surface)
{
    S32 result = keseOK;
    if (surface->GetIsTextLocked() || surface->TextLock() == keseOK) {
        SIZE extent;
        HDC dc = surface->GetTextDC();
        int oldMode = SetBkMode(dc, text->GetIsTransparent() ? TRANSPARENT : OPAQUE);
        COLORREF oldColor = SetTextColor(dc, COLORREF_OF(text->GetFgColor()));
        COLORREF oldBackground = SetBkColor(dc, COLORREF_OF(text->GetBgColor()));
        GEFont *font = text->GetFont();
        font->Reference();
        HGDIOBJ oldFont = SelectObject(dc, font->GetOSFont());
        GE2DPoint location(text->GetLocation());
        if (GetTextExtentPoint32A(dc, text->GetText(), text->GetText().GetLength(), &extent)) {
            if (text->GetAlignment() == kTextCentered)
                location.SetX(location.GetX() - extent.cx / 2);
            else if (text->GetAlignment() == kTextRight)
                location.SetX(location.GetX() - extent.cx);
        }
        if (font->GetFontStyle() & kFontOutlined) {
            unsigned char grey;
            const GEColor &color = text->GetFgColor();
            if (color.GetRed() + (color.GetGreen() + color.GetBlue()) > 0.1f)
                grey = 0;
            else
                grey = 0xff;
            COLORREF textColor = SetTextColor(dc, RGB(grey, grey, grey));
            if (!ExtTextOutA(dc, (int)location.GetX() + 1, (int)location.GetY() + 1, 0, NULL, text->GetText(),
                             text->GetText().GetTCHARLength(), NULL)) {
                ESRecordNativeError(GetLastError());
                ESGetNativeError();
                result = kErrorNative;
            }
            SetTextColor(dc, textColor);
        }
        if (!ExtTextOutA(dc, (int)location.GetX(), (int)location.GetY(), 0, NULL, text->GetText(),
                         text->GetText().GetTCHARLength(), NULL)) {
            ESRecordNativeError(GetLastError());
            ESGetNativeError();
            result = kErrorNative;
        }
        SelectObject(dc, oldFont);
        SetTextColor(dc, oldColor);
        SetBkColor(dc, oldBackground);
        SetBkMode(dc, oldMode);
        font->Dereference();
    }
    return result;
}

S32 DX7Rasterizer::Draw(GEText *text, const GERectangle &clip, GESurface *surface)
{
    S32 result = keseOK;
    if (text->GetFont()->GetHasFontBitmap())
        result = text->GetFont()->GetFontBitmap()->Draw(text, clip, this, 0);
    else {
        RECT where;
        where.top = RoundDown(clip.GetTop());
        where.left = RoundDown(clip.GetLeft());
        where.right = RoundDown(clip.GetRight());
        where.bottom = RoundDown(clip.GetBottom());
        if (surface->GetIsTextLocked() || surface->TextLock() == keseOK) {
            SIZE extent;
            HDC dc = surface->GetTextDC();
            int oldMode = SetBkMode(dc, text->GetIsTransparent() ? TRANSPARENT : OPAQUE);
            COLORREF oldColor = SetTextColor(dc, COLORREF_OF(text->GetFgColor()));
            COLORREF oldBackground = SetBkColor(dc, COLORREF_OF(text->GetBgColor()));
            GEFont *font = text->GetFont();
            font->Reference();
            HGDIOBJ oldFont = SelectObject(dc, font->GetOSFont());
            GE2DPoint location(text->GetLocation());
            if (GetTextExtentPoint32A(dc, text->GetText(), text->GetText().GetLength(), &extent)) {
                if (text->GetAlignment() == kTextCentered)
                    location.SetX(location.GetX() - extent.cx / 2);
                else if (text->GetAlignment() == kTextRight)
                    location.SetX(location.GetX() - extent.cx);
            }
            if (font->GetFontStyle() & kFontOutlined) {
                unsigned char grey;
                if (text->GetFgColor().GetRed() + text->GetFgColor().GetGreen() + text->GetFgColor().GetBlue() > 0.1f)
                    grey = 0;
                else
                    grey = 0xff;
                COLORREF textColor = SetTextColor(dc, RGB(grey, grey, grey));
                if (!ExtTextOutA(dc, (int)location.GetX() + 1, (int)location.GetY() + 1, ETO_CLIPPED, &where, text->GetText(),
                                 text->GetText().GetTCHARLength(), NULL)) {
                    ESRecordNativeError(GetLastError());
                    ESGetNativeError();
                    result = kErrorNative;
                }
                SetTextColor(dc, textColor);
            }
            if (!ExtTextOutA(dc, (int)location.GetX(), (int)location.GetY(), ETO_CLIPPED, &where, text->GetText(),
                             text->GetText().GetTCHARLength(), NULL)) {
                ESRecordNativeError(GetLastError());
                ESGetNativeError();
                result = kErrorNative;
            }
            SelectObject(dc, oldFont);
            SetTextColor(dc, oldColor);
            SetBkColor(dc, oldBackground);
            SetBkMode(dc, oldMode);
            font->Dereference();
        }
    }
    return result;
}
