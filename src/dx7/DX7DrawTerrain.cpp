// DX7Rasterizer's drawing of the ground and the water. TransformToCamera and
// Light prepare the points that the camera sees, in the mesh's own arrays, and
// the others draw them as they are: in the camera's space.
#include "DX7Rasterizer.h"

#include "DX7Inlining.h"
#include "Direct3D7.h"

#include "../lle/ErrorSystem.h"
#include "../lle/GE3DPoint.h"
#include "../lle/GEVector.h"
#include "../lle/GE3DPlane.h"
#include "../lle/UMath.h"
#include "../lle/U2DRectangle.h"
#include "../lle/UFloat.h"

#include <math.h>

#define LINE_COLOR 0xffff0000               // red
#define HIGHLIGHT_TILES (VERTEX_BUFFER_SIZE / 6)    // that fit the vertex buffer
// the black ground that is drawn when the camera sees nothing of the map
static const float EMPTY_HALF_WIDTH = 1000.0f;
static const float EMPTY_NEAR = 7.071067f;
// ground deeper than this moves with the water above it
static const float RIPPLING_DEPTH = -0.5f;

// GETMRenderVertex::mClipFlags: our names
enum {
    kClippedNear = 1,
    kClippedFar = 2,
    kClippedLeft = 4,
    kClippedRight = 8,
    kClippedTop = 0x10,
    kClippedBottom = 0x20,
    kClippedAlways = 0x3f                   // those of the ground beyond the map's edges
};

static float sWaterPhase;                   // our name

inline S32 Absolute(S32 value)
{
    if (value < 0)
        value = -value;
    return value;
}

S32 DX7Rasterizer::Draw(GETerrainMesh &mesh, U32 screen, bool orthographic)
{
    HRESULT error;
    D3DVERTEX_STD_COLOR *vertices;
    D3DMATRIX matrix;
    GETransformation transform;
    std::map<GETexture *, U32>::iterator material;
    S32 result;
    S32 alpha = URound(255.0f);
    S32 red = URound(0.0f);
    S32 green = URound(0.0f);
    S32 blue = URound(0.0f);
    D3DCOLOR black = RGBA_MAKE(red, green, blue, alpha);
    GEViewport *viewport = AT(mScreens, screen);
    ConvertToD3DMatrix(transform, matrix);
    AT(mDevices, screen)->mDevice->SetTransform(D3DTRANSFORMSTATE_WORLD, &matrix);
    transform.SetElement(1, 1, 0.0f);
    transform.SetElement(1, 2, 1.0f);
    transform.SetElement(2, 1, 1.0f);
    transform.SetElement(2, 2, 0.0f);
    ConvertToD3DMatrix(transform, matrix);
    result = AT(mDevices, screen)->mDevice->SetTransform(D3DTRANSFORMSTATE_VIEW, &matrix);
    if (!orthographic)
        ConvertToD3DMatrix(viewport->GetPerspectiveProjection(), matrix);
    else
        ConvertToD3DMatrix(viewport->GetOrthographicProjection(), matrix);
    AT(mDevices, screen)->mDevice->SetTransform(D3DTRANSFORMSTATE_PROJECTION, &matrix);
    if (mesh.GetNumVisibleTileRows() != 0) {
        for (material = mesh.GetTerrainMaterialMap().begin(); material != mesh.GetTerrainMaterialMap().end(); ++material) {
            U32 index = (*material).second;
            AT(mScreens, screen)->mScenePolyCount += (U32)LAST(AT(mesh.GetTerrainMaterialList(), index).mInsidePolygons);
            AT(mScreens, screen)->mScenePolyCount += (U32)LAST(AT(mesh.GetTerrainMaterialList(), index).mClippedPolygons);
            SetTexture((*material).first, screen);
            AT(mDevices, screen)->mDevice->SetRenderState(D3DRENDERSTATE_CLIPPING, FALSE);
            DrawTerrainMaterial(viewport, AT(mesh.GetTerrainMaterialList(), index).mInsidePolygons, screen);
            mDevices[screen]->mDevice->SetRenderState(D3DRENDERSTATE_CLIPPING, TRUE);
            result = DrawTerrainMaterial(viewport, mesh.GetTerrainMaterialList()[index].mClippedPolygons, screen);
        }
        mDevices[screen]->mHasViewportChanged = true;
    } else {
        GE3DPoint points[6];
        GE3DPoint seen[6];
        GE3DPoint middle;
        GEVector offset;
        GEVector forward;
        GEVector right;
        offset.SetX(0.0f);
        offset.SetY(1.0f);
        offset.SetZ(0.0f);
        viewport->GetCamera().Apply(offset, forward);
        forward.SetZ(0.0f);
        forward.Normalize();
        offset.SetX(1.0f);
        offset.SetY(0.0f);
        offset.SetZ(0.0f);
        viewport->GetCamera().Apply(offset, right);
        right.SetZ(0.0f);
        right.Normalize();
        GE3DPoint eye(viewport->GetCamera().GetX(), viewport->GetCamera().GetY(), 0.0f);
        right.Scale(-EMPTY_HALF_WIDTH, offset);
        eye.Add(offset, points[0]);
        right.Scale(EMPTY_HALF_WIDTH, offset);
        eye.Add(offset, points[1]);
        forward.Scale(EMPTY_NEAR, offset);
        eye.Add(offset, middle);
        right.Scale(-EMPTY_HALF_WIDTH, offset);
        middle.Add(offset, points[2]);
        right.Scale(EMPTY_HALF_WIDTH, offset);
        middle.Add(offset, points[3]);
        float distance = viewport->GetRearClippingDistance();
        forward.Scale((float)sqrt(distance * distance + distance * distance), offset);
        eye.Add(offset, middle);
        right.Scale(-EMPTY_HALF_WIDTH, offset);
        middle.Add(offset, points[4]);
        right.Scale(EMPTY_HALF_WIDTH, offset);
        middle.Add(offset, points[5]);
        const GETransformation &inverse = viewport->GetCameraInverse();
        inverse.Apply(points[0], seen[0]);
        inverse.Apply(points[1], seen[1]);
        inverse.Apply(points[2], seen[2]);
        inverse.Apply(points[3], seen[3]);
        inverse.Apply(points[4], seen[4]);
        inverse.Apply(points[5], seen[5]);
        mScreens[screen]->mScenePolyCount += 4;
        SetTexture(NULL, screen);
        mDevices[screen]->mDevice->SetRenderState(D3DRENDERSTATE_CLIPPING, TRUE);
        LockVB(12, screen, vertices);
        vertices += mDevices[screen]->mVertexCount;
        vertices->x = seen[2].GetX();
        vertices->y = seen[2].GetY();
        vertices->z = seen[2].GetZ();
        vertices->nx = 0.0f;
        vertices->ny = 0.0f;
        vertices->nz = 0.0f;
        vertices->color = black;
        vertices->tu = 0.0f;
        vertices->tv = 0.0f;
        vertices++;
        vertices->x = seen[3].GetX();
        vertices->y = seen[3].GetY();
        vertices->z = seen[3].GetZ();
        vertices->nx = 0.0f;
        vertices->ny = 0.0f;
        vertices->nz = 0.0f;
        vertices->color = black;
        vertices->tu = 0.0f;
        vertices->tv = 0.0f;
        vertices++;
        vertices->x = seen[0].GetX();
        vertices->y = seen[0].GetY();
        vertices->z = seen[0].GetZ();
        vertices->nx = 0.0f;
        vertices->ny = 0.0f;
        vertices->nz = 0.0f;
        vertices->color = black;
        vertices->tu = 0.0f;
        vertices->tv = 0.0f;
        vertices++;
        vertices->x = seen[3].GetX();
        vertices->y = seen[3].GetY();
        vertices->z = seen[3].GetZ();
        vertices->nx = 0.0f;
        vertices->ny = 0.0f;
        vertices->nz = 0.0f;
        vertices->color = black;
        vertices->tu = 0.0f;
        vertices->tv = 0.0f;
        vertices++;
        vertices->x = seen[1].GetX();
        vertices->y = seen[1].GetY();
        vertices->z = seen[1].GetZ();
        vertices->nx = 0.0f;
        vertices->ny = 0.0f;
        vertices->nz = 0.0f;
        vertices->color = black;
        vertices->tu = 0.0f;
        vertices->tv = 0.0f;
        vertices++;
        vertices->x = seen[0].GetX();
        vertices->y = seen[0].GetY();
        vertices->z = seen[0].GetZ();
        vertices->nx = 0.0f;
        vertices->ny = 0.0f;
        vertices->nz = 0.0f;
        vertices->color = black;
        vertices->tu = 0.0f;
        vertices->tv = 0.0f;
        vertices++;
        vertices->x = seen[4].GetX();
        vertices->y = seen[4].GetY();
        vertices->z = seen[4].GetZ();
        vertices->nx = 0.0f;
        vertices->ny = 0.0f;
        vertices->nz = 0.0f;
        vertices->color = black;
        vertices->tu = 0.0f;
        vertices->tv = 0.0f;
        vertices++;
        vertices->x = seen[5].GetX();
        vertices->y = seen[5].GetY();
        vertices->z = seen[5].GetZ();
        vertices->nx = 0.0f;
        vertices->ny = 0.0f;
        vertices->nz = 0.0f;
        vertices->color = black;
        vertices->tu = 0.0f;
        vertices->tv = 0.0f;
        vertices++;
        vertices->x = seen[2].GetX();
        vertices->y = seen[2].GetY();
        vertices->z = seen[2].GetZ();
        vertices->nx = 0.0f;
        vertices->ny = 0.0f;
        vertices->nz = 0.0f;
        vertices->color = black;
        vertices->tu = 0.0f;
        vertices->tv = 0.0f;
        vertices++;
        vertices->x = seen[5].GetX();
        vertices->y = seen[5].GetY();
        vertices->z = seen[5].GetZ();
        vertices->nx = 0.0f;
        vertices->ny = 0.0f;
        vertices->nz = 0.0f;
        vertices->color = black;
        vertices->tu = 0.0f;
        vertices->tv = 0.0f;
        vertices++;
        vertices->x = seen[3].GetX();
        vertices->y = seen[3].GetY();
        vertices->z = seen[3].GetZ();
        vertices->nx = 0.0f;
        vertices->ny = 0.0f;
        vertices->nz = 0.0f;
        vertices->color = black;
        vertices->tu = 0.0f;
        vertices->tv = 0.0f;
        vertices++;
        vertices->x = seen[2].GetX();
        vertices->y = seen[2].GetY();
        vertices->z = seen[2].GetZ();
        vertices->nx = 0.0f;
        vertices->ny = 0.0f;
        vertices->nz = 0.0f;
        vertices->color = black;
        vertices->tu = 0.0f;
        vertices->tv = 0.0f;
        vertices++;
        UnlockVB(screen);
        while (true) {
            error = mDevices[screen]->mDevice->DrawPrimitiveVB(D3DPT_TRIANGLELIST, mDevices[screen]->mVertexBuffer, mDevices[screen]->mVertexCount, 12, 0);
            if (error != DDERR_WASSTILLDRAWING)
                break;
            Sleep(0);
        }
        mDevices[screen]->mVertexCount += 12;
        result = keseOK;
    }
    return result;
}

// Lines from point to point, over the water where there is some
S32 DX7Rasterizer::DrawGridLines(GETerrainMesh &mesh, std::vector<GEGridLine<S32> > &lines,
                                 GETexture *texture, float position, U32 screen, bool orthographic)
{
    HRESULT error;
    D3DVERTEX_STD_COLOR *vertices;
    GE3DPoint point;
    GE3DPoint seen;
    D3DMATRIX matrix;
    GETransformation transform;
    D3DMATERIAL7 material;
    S32 result = keseOK;
    U32 lineCount = lines.size();
    U32 vertexCount = lines.size() * 2;
    float end = position + 1.0f;
    U32 drawnCount = 0;
    if (mesh.GetNumVisibleTileRows() != 0) {
        GEViewport *viewport = mScreens[screen];
        ConvertToD3DMatrix(transform, matrix);
        mDevices[screen]->mDevice->SetTransform(D3DTRANSFORMSTATE_WORLD, &matrix);
        transform.SetElement(1, 1, 0.0f);
        transform.SetElement(1, 2, 1.0f);
        transform.SetElement(2, 1, 1.0f);
        transform.SetElement(2, 2, 0.0f);
        ConvertToD3DMatrix(transform, matrix);
        mDevices[screen]->mDevice->SetTransform(D3DTRANSFORMSTATE_VIEW, &matrix);
        if (!orthographic)
            ConvertToD3DMatrix(viewport->GetPerspectiveProjection(), matrix);
        else
            ConvertToD3DMatrix(viewport->GetOrthographicProjection(), matrix);
        mDevices[screen]->mDevice->SetTransform(D3DTRANSFORMSTATE_PROJECTION, &matrix);
        SetTexture(texture, screen);
        material.dcvAmbient.r = 1.0f;
        material.dcvAmbient.g = 1.0f;
        material.dcvAmbient.b = 1.0f;
        material.dcvAmbient.a = 1.0f;
        material.dcvDiffuse.r = 1.0f;
        material.dcvDiffuse.g = 1.0f;
        material.dcvDiffuse.b = 1.0f;
        material.dcvDiffuse.a = 1.0f;
        material.dcvEmissive.r = 0.0f;
        material.dcvEmissive.g = 0.0f;
        material.dcvEmissive.b = 0.0f;
        material.dcvEmissive.a = 0.0f;
        material.dcvSpecular.r = 0.0f;
        material.dcvSpecular.g = 0.0f;
        material.dcvSpecular.b = 0.0f;
        material.dcvSpecular.a = 0.0f;
        material.dvPower = 0.0f;
        mDevices[screen]->mDevice->SetMaterial(&material);
        SetShadingColorSource(kShadingColorMaterial, screen);
        U32 width;
        U32 height;
        U32 left;
        U32 bottom;
        mesh.GetTerrainVisibleBottomLeftIndices(left, bottom);
        mesh.GetTerrainVisibleTileDimensions(width, height);
        U32 right = left + width + 1;
        U32 top = bottom + height + 1;
        if (vertexCount > VERTEX_BUFFER_SIZE) {
            vertexCount = VERTEX_BUFFER_SIZE;
            lineCount = VERTEX_BUFFER_SIZE / 2;
        }
        LockVB(vertexCount, screen, vertices);
        vertices += mDevices[screen]->mVertexCount;
        for (U32 i = 0; i < lineCount; i++) {
            U32 fromX = lines[i].mStart.GetX();
            U32 fromY = lines[i].mStart.GetY();
            U32 toX = lines[i].mEnd.GetX();
            U32 toY = lines[i].mEnd.GetY();
            if (fromX >= left && fromX < right && toX >= left && toX < right && fromY >= bottom && fromY < top
                && toY >= bottom && toY < top && mesh.GetTerrainPointVisibilityArray()[fromX - left][fromY - bottom]
                && mesh.GetTerrainPointVisibilityArray()[toX - left][toY - bottom]) {
                point.SetX((float)fromX);
                point.SetY((float)fromY);
                point.SetZ(mesh.GetZ(fromX, fromY) >= 0.0f ? mesh.GetZ(fromX, fromY) : 0.0f);
                viewport->GetCameraInverse().Apply(point, seen);
                vertices->x = seen.GetX();
                vertices->y = seen.GetY();
                vertices->z = seen.GetZ();
                vertices->nx = 0.0f;
                vertices->ny = 0.0f;
                vertices->nz = 0.0f;
                vertices->color = LINE_COLOR;
                vertices->tu = 0.0f;
                vertices->tv = position;
                vertices++;
                point.SetX((float)toX);
                point.SetY((float)toY);
                point.SetZ(mesh.GetZ(toX, toY) >= 0.0f ? mesh.GetZ(toX, toY) : 0.0f);
                viewport->GetCameraInverse().Apply(point, seen);
                vertices->x = seen.GetX();
                vertices->y = seen.GetY();
                vertices->z = seen.GetZ();
                vertices->nx = 0.0f;
                vertices->ny = 0.0f;
                vertices->nz = 0.0f;
                vertices->color = LINE_COLOR;
                vertices->tu = 0.0f;
                vertices->tv = end;
                vertices++;
                drawnCount++;
            }
        }
        result = UnlockVB(screen);
        if (drawnCount > 0) {
            while (true) {
                error = mDevices[screen]->mDevice->DrawPrimitiveVB(D3DPT_LINELIST, mDevices[screen]->mVertexBuffer, mDevices[screen]->mVertexCount, drawnCount * 2, 0);
                if (error != DDERR_WASSTILLDRAWING)
                    break;
                Sleep(0);
            }
        }
        mDevices[screen]->mVertexCount += vertexCount;
    }
    return result;
}

S32 DX7Rasterizer::DrawTerrainGrid(GETerrainMesh &mesh, U32 screen, bool orthographic)
{
    HRESULT error;
    D3DVERTEX_STD_COLOR *vertices;
    D3DMATRIX matrix;
    GETransformation transform;
    S32 result = keseOK;
    if (mesh.GetNumVisibleTileRows() != 0) {
        GEViewport *viewport = mScreens[screen];
        ConvertToD3DMatrix(transform, matrix);
        mDevices[screen]->mDevice->SetTransform(D3DTRANSFORMSTATE_WORLD, &matrix);
        transform.SetElement(1, 1, 0.0f);
        transform.SetElement(1, 2, 1.0f);
        transform.SetElement(2, 1, 1.0f);
        transform.SetElement(2, 2, 0.0f);
        ConvertToD3DMatrix(transform, matrix);
        result = mDevices[screen]->mDevice->SetTransform(D3DTRANSFORMSTATE_VIEW, &matrix);
        if (!orthographic)
            ConvertToD3DMatrix(viewport->GetPerspectiveProjection(), matrix);
        else
            ConvertToD3DMatrix(viewport->GetOrthographicProjection(), matrix);
        mDevices[screen]->mDevice->SetTransform(D3DTRANSFORMSTATE_PROJECTION, &matrix);
        U32 width;
        U32 height;
        U32 left;
        U32 bottom;
        mesh.GetTerrainVisibleBottomLeftIndices(left, bottom);
        mesh.GetTerrainVisibleTileDimensions(width, height);
        U32 right = left + width + 1;
        U32 top = bottom + height + 1;
        for (U32 y = bottom; y < top; y++) {
            for (U32 x = left; x < right; x++) {
                if (mesh.GetTerrainPointVisibilityArray()[x - left][y - bottom] && mesh.GetTerrainPointVisibilityArray()[x - left + 1][y - bottom]
                    && mesh.GetTerrainPointVisibilityArray()[x - left][y - bottom + 1]) {
                    LockVB(4, screen, vertices);
                    vertices += mDevices[screen]->mVertexCount;
                    vertices->x = mesh.GetTerrainRenderVertexArray()[x - left][y - bottom].mPoint.GetX();
                    vertices->y = mesh.GetTerrainRenderVertexArray()[x - left][y - bottom].mPoint.GetY();
                    vertices->z = mesh.GetTerrainRenderVertexArray()[x - left][y - bottom].mPoint.GetZ();
                    vertices->nx = 0.0f;
                    vertices->ny = 0.0f;
                    vertices->nz = 0.0f;
                    vertices->color = LINE_COLOR;
                    vertices->tu = 0.0f;
                    vertices->tv = 0.0f;
                    vertices++;
                    vertices->x = mesh.GetTerrainRenderVertexArray()[x - left][y - bottom + 1].mPoint.GetX();
                    vertices->y = mesh.GetTerrainRenderVertexArray()[x - left][y - bottom + 1].mPoint.GetY();
                    vertices->z = mesh.GetTerrainRenderVertexArray()[x - left][y - bottom + 1].mPoint.GetZ();
                    vertices->nx = 0.0f;
                    vertices->ny = 0.0f;
                    vertices->nz = 0.0f;
                    vertices->color = LINE_COLOR;
                    vertices->tu = 0.0f;
                    vertices->tv = 0.0f;
                    vertices++;
                    vertices->x = mesh.GetTerrainRenderVertexArray()[x - left][y - bottom].mPoint.GetX();
                    vertices->y = mesh.GetTerrainRenderVertexArray()[x - left][y - bottom].mPoint.GetY();
                    vertices->z = mesh.GetTerrainRenderVertexArray()[x - left][y - bottom].mPoint.GetZ();
                    vertices->nx = 0.0f;
                    vertices->ny = 0.0f;
                    vertices->nz = 0.0f;
                    vertices->color = LINE_COLOR;
                    vertices->tu = 0.0f;
                    vertices->tv = 0.0f;
                    vertices++;
                    vertices->x = mesh.GetTerrainRenderVertexArray()[x - left + 1][y - bottom].mPoint.GetX();
                    vertices->y = mesh.GetTerrainRenderVertexArray()[x - left + 1][y - bottom].mPoint.GetY();
                    vertices->z = mesh.GetTerrainRenderVertexArray()[x - left + 1][y - bottom].mPoint.GetZ();
                    vertices->nx = 0.0f;
                    vertices->ny = 0.0f;
                    vertices->nz = 0.0f;
                    vertices->color = LINE_COLOR;
                    vertices->tu = 0.0f;
                    vertices->tv = 0.0f;
                    result = UnlockVB(screen);
                    while (true) {
                        error = mDevices[screen]->mDevice->DrawPrimitiveVB(D3DPT_LINELIST, mDevices[screen]->mVertexBuffer, mDevices[screen]->mVertexCount, 4, 0);
                        if (error != DDERR_WASSTILLDRAWING)
                            break;
                        Sleep(0);
                    }
                    mDevices[screen]->mVertexCount += 4;
                }
            }
        }
    }
    return result;
}

// The whole tiles of the area that the camera sees
S32 DX7Rasterizer::DrawTerrainHighlight(GETerrainMesh &mesh, const U2DRectangle<S32> &area, U32 screen,
                                        bool orthographic, const GEColor &color, float opacity)
{
    HRESULT error;
    D3DVERTEX_STD_COLOR *vertices;
    D3DMATRIX matrix;
    GETransformation transform;
    S32 result = keseOK;
    S32 count = 0;
    U32 lastX = area.GetRight();
    U32 firstX = area.GetLeft();
    U32 lastY = area.GetBottom();
    U32 firstY = area.GetTop();
    S32 tilesLeft = (Absolute(lastX - firstX) + 1) * (Absolute(lastY - firstY) + 1);
    if (mesh.GetNumVisibleTileRows() != 0) {
        S32 alpha = URound(opacity * 255.0f);
        S32 red = URound(color.GetRed() * 255.0f);
        S32 green = URound(color.GetGreen() * 255.0f);
        S32 blue = URound(color.GetBlue() * 255.0f);
        D3DCOLOR highlight = RGBA_MAKE(red, green, blue, alpha);
        GEViewport *viewport = mScreens[screen];
        SetTexture(NULL, screen);
        ConvertToD3DMatrix(transform, matrix);
        mDevices[screen]->mDevice->SetTransform(D3DTRANSFORMSTATE_WORLD, &matrix);
        transform.SetElement(1, 1, 0.0f);
        transform.SetElement(1, 2, 1.0f);
        transform.SetElement(2, 1, 1.0f);
        transform.SetElement(2, 2, 0.0f);
        ConvertToD3DMatrix(transform, matrix);
        mDevices[screen]->mDevice->SetTransform(D3DTRANSFORMSTATE_VIEW, &matrix);
        if (!orthographic)
            ConvertToD3DMatrix(viewport->GetPerspectiveProjection(), matrix);
        else
            ConvertToD3DMatrix(viewport->GetOrthographicProjection(), matrix);
        mDevices[screen]->mDevice->SetTransform(D3DTRANSFORMSTATE_PROJECTION, &matrix);
        U32 width;
        U32 height;
        U32 left;
        U32 bottom;
        mesh.GetTerrainVisibleBottomLeftIndices(left, bottom);
        mesh.GetTerrainVisibleTileDimensions(width, height);
        U32 right = left + width + 1;
        U32 top = bottom + height + 1;
        LockVB(tilesLeft <= HIGHLIGHT_TILES ? tilesLeft * 6 : VERTEX_BUFFER_SIZE, screen, vertices);
        vertices += mDevices[screen]->mVertexCount;
        for (U32 y = firstY; y <= lastY; y++) {
            for (U32 x = firstX; x <= lastX; x++) {
                U32 column = x - left;
                U32 row = y - bottom;
                tilesLeft--;
                if (mesh.GetIsValidTile(x, y) && x >= left && x <= right && y >= bottom && y <= top
                    && mesh.GetTerrainPointVisibilityArray()[column][row]
                    && mesh.GetTerrainPointVisibilityArray()[column + 1][row]
                    && mesh.GetTerrainPointVisibilityArray()[column][row + 1]
                    && mesh.GetTerrainPointVisibilityArray()[column + 1][row + 1]) {
                    vertices->x = mesh.GetTerrainRenderVertexArray()[column][row].mPoint.GetX();
                    vertices->y = mesh.GetTerrainRenderVertexArray()[column][row].mPoint.GetY();
                    vertices->z = mesh.GetTerrainRenderVertexArray()[column][row].mPoint.GetZ();
                    vertices->nx = 0.0f;
                    vertices->ny = 0.0f;
                    vertices->nz = 0.0f;
                    vertices->color = highlight;
                    vertices->tu = 0.0f;
                    vertices->tv = 0.0f;
                    vertices++;
                    vertices->x = mesh.GetTerrainRenderVertexArray()[column][row + 1].mPoint.GetX();
                    vertices->y = mesh.GetTerrainRenderVertexArray()[column][row + 1].mPoint.GetY();
                    vertices->z = mesh.GetTerrainRenderVertexArray()[column][row + 1].mPoint.GetZ();
                    vertices->nx = 0.0f;
                    vertices->ny = 0.0f;
                    vertices->nz = 0.0f;
                    vertices->color = highlight;
                    vertices->tu = 0.0f;
                    vertices->tv = 0.0f;
                    vertices++;
                    vertices->x = mesh.GetTerrainRenderVertexArray()[column + 1][row].mPoint.GetX();
                    vertices->y = mesh.GetTerrainRenderVertexArray()[column + 1][row].mPoint.GetY();
                    vertices->z = mesh.GetTerrainRenderVertexArray()[column + 1][row].mPoint.GetZ();
                    vertices->nx = 0.0f;
                    vertices->ny = 0.0f;
                    vertices->nz = 0.0f;
                    vertices->color = highlight;
                    vertices->tu = 0.0f;
                    vertices->tv = 0.0f;
                    vertices++;
                    vertices->x = mesh.GetTerrainRenderVertexArray()[column][row + 1].mPoint.GetX();
                    vertices->y = mesh.GetTerrainRenderVertexArray()[column][row + 1].mPoint.GetY();
                    vertices->z = mesh.GetTerrainRenderVertexArray()[column][row + 1].mPoint.GetZ();
                    vertices->nx = 0.0f;
                    vertices->ny = 0.0f;
                    vertices->nz = 0.0f;
                    vertices->color = highlight;
                    vertices->tu = 0.0f;
                    vertices->tv = 0.0f;
                    vertices++;
                    vertices->x = mesh.GetTerrainRenderVertexArray()[column + 1][row + 1].mPoint.GetX();
                    vertices->y = mesh.GetTerrainRenderVertexArray()[column + 1][row + 1].mPoint.GetY();
                    vertices->z = mesh.GetTerrainRenderVertexArray()[column + 1][row + 1].mPoint.GetZ();
                    vertices->nx = 0.0f;
                    vertices->ny = 0.0f;
                    vertices->nz = 0.0f;
                    vertices->color = highlight;
                    vertices->tu = 0.0f;
                    vertices->tv = 0.0f;
                    vertices++;
                    vertices->x = mesh.GetTerrainRenderVertexArray()[column + 1][row].mPoint.GetX();
                    vertices->y = mesh.GetTerrainRenderVertexArray()[column + 1][row].mPoint.GetY();
                    vertices->z = mesh.GetTerrainRenderVertexArray()[column + 1][row].mPoint.GetZ();
                    vertices->nx = 0.0f;
                    vertices->ny = 0.0f;
                    vertices->nz = 0.0f;
                    vertices->color = highlight;
                    vertices->tu = 0.0f;
                    vertices->tv = 0.0f;
                    vertices++;
                    count++;
                    if (count == HIGHLIGHT_TILES && tilesLeft > 0) {
                        UnlockVB(screen);
                        while (true) {
                            error = mDevices[screen]->mDevice->DrawPrimitiveVB(D3DPT_TRIANGLELIST, mDevices[screen]->mVertexBuffer, mDevices[screen]->mVertexCount, VERTEX_BUFFER_SIZE, 0);
                            if (error != DDERR_WASSTILLDRAWING)
                                break;
                            Sleep(0);
                        }
                        count = 0;
                        mDevices[screen]->mVertexCount += VERTEX_BUFFER_SIZE;
                        LockVB(tilesLeft <= HIGHLIGHT_TILES ? tilesLeft * 6 : VERTEX_BUFFER_SIZE, screen, vertices);
                        vertices += mDevices[screen]->mVertexCount;
                    }
                }
            }
        }
        result = UnlockVB(screen);
        if (count > 0) {
            while (true) {
                error = mDevices[screen]->mDevice->DrawPrimitiveVB(D3DPT_TRIANGLELIST, mDevices[screen]->mVertexBuffer, mDevices[screen]->mVertexCount, count * 6, 0);
                if (error != DDERR_WASSTILLDRAWING)
                    break;
                Sleep(0);
            }
            mDevices[screen]->mVertexCount += count * 6;
        }
    }
    return result;
}

S32 DX7Rasterizer::DrawTerrainMaterial(GEViewport *, std::vector<GETerrainMesh::GETMPolygon *> &polygons, U32 screen)
{
    HRESULT error;
    D3DVERTEX_STD_COLOR *vertices;
    S32 result = keseOK;
    U32 vertexCount = (U32)polygons.back() * 3;
    if (vertexCount > 0) {
        LockVB(vertexCount, screen, vertices);
        vertices += mDevices[screen]->mVertexCount;
        for (std::vector<GETerrainMesh::GETMPolygon *>::iterator at = polygons.begin(); *at != NULL; ++at) {
            GETerrainMesh::GETMPolygon *polygon = *at;
            GETerrainMesh::GETMRenderVertex *vertex;
            vertex = polygon->mVertices[0];
            vertices->x = vertex->mPoint.GetX();
            vertices->y = vertex->mPoint.GetY();
            vertices->z = vertex->mPoint.GetZ();
            vertices->nx = 0.0f;
            vertices->ny = 0.0f;
            vertices->nz = 0.0f;
            S32 alpha0 = URound(polygon->mOpacity[0] * 255.0f);
            S32 red0 = URound(vertex->mColor.GetRed() * vertex->mVisibility * 255.0f);
            S32 green0 = URound(vertex->mColor.GetGreen() * vertex->mVisibility * 255.0f);
            S32 blue0 = URound(vertex->mColor.GetBlue() * vertex->mVisibility * 255.0f);
            vertices->color = RGBA_MAKE(red0, green0, blue0, alpha0);
            vertices->tu = polygon->mCoordinates[0].GetU();
            vertices->tv = polygon->mCoordinates[0].GetV();
            vertices++;
            vertex = polygon->mVertices[1];
            vertices->x = vertex->mPoint.GetX();
            vertices->y = vertex->mPoint.GetY();
            vertices->z = vertex->mPoint.GetZ();
            vertices->nx = 0.0f;
            vertices->ny = 0.0f;
            vertices->nz = 0.0f;
            S32 alpha1 = URound(polygon->mOpacity[1] * 255.0f);
            S32 red1 = URound(vertex->mColor.GetRed() * vertex->mVisibility * 255.0f);
            S32 green1 = URound(vertex->mColor.GetGreen() * vertex->mVisibility * 255.0f);
            S32 blue1 = URound(vertex->mColor.GetBlue() * vertex->mVisibility * 255.0f);
            vertices->color = RGBA_MAKE(red1, green1, blue1, alpha1);
            vertices->tu = polygon->mCoordinates[1].GetU();
            vertices->tv = polygon->mCoordinates[1].GetV();
            vertices++;
            vertex = polygon->mVertices[2];
            vertices->x = vertex->mPoint.GetX();
            vertices->y = vertex->mPoint.GetY();
            vertices->z = vertex->mPoint.GetZ();
            vertices->nx = 0.0f;
            vertices->ny = 0.0f;
            vertices->nz = 0.0f;
            S32 alpha2 = URound(polygon->mOpacity[2] * 255.0f);
            S32 red2 = URound(vertex->mColor.GetRed() * vertex->mVisibility * 255.0f);
            S32 green2 = URound(vertex->mColor.GetGreen() * vertex->mVisibility * 255.0f);
            S32 blue2 = URound(vertex->mColor.GetBlue() * vertex->mVisibility * 255.0f);
            vertices->color = RGBA_MAKE(red2, green2, blue2, alpha2);
            vertices->tu = polygon->mCoordinates[2].GetU();
            vertices->tv = polygon->mCoordinates[2].GetV();
            vertices++;
        }
        result = UnlockVB(screen);
        while (true) {
            error = mDevices[screen]->mDevice->DrawPrimitiveVB(D3DPT_TRIANGLELIST, mDevices[screen]->mVertexBuffer, mDevices[screen]->mVertexCount, vertexCount, 0);
            if (error != DDERR_WASSTILLDRAWING)
                break;
            Sleep(0);
        }
        mDevices[screen]->mVertexCount += vertexCount;
    }
    return result;
}

S32 DX7Rasterizer::DrawWater(GETerrainMesh &mesh, U32 screen, bool orthographic)
{
    // for what the original has inline after it (docs/DECOMPILING.md)
    mDevices.size(), mDevices.size(), mDevices.size(), mDevices.size(), mDevices.size(), mDevices.size(),
        mDevices.size(), mDevices.size(), mDevices.size(), mDevices.size(), mDevices.size(), mDevices.size(),
        mDevices.size(), mDevices.size();
    D3DMATRIX matrix;
    GETransformation transform;
    S32 result = keseOK;
    if (mesh.GetNumVisibleTileRows() != 0) {
        GEViewport *viewport = AT(mScreens, screen);
        ConvertToD3DMatrix(transform, matrix);
        AT(mDevices, screen)->mDevice->SetTransform(D3DTRANSFORMSTATE_WORLD, &matrix);
        transform.SetElement(1, 1, 0.0f);
        transform.SetElement(1, 2, 1.0f);
        transform.SetElement(2, 1, 1.0f);
        transform.SetElement(2, 2, 0.0f);
        ConvertToD3DMatrix(transform, matrix);
        result = AT(mDevices, screen)->mDevice->SetTransform(D3DTRANSFORMSTATE_VIEW, &matrix);
        if (!orthographic)
            ConvertToD3DMatrix(viewport->GetPerspectiveProjection(), matrix);
        else
            ConvertToD3DMatrix(viewport->GetOrthographicProjection(), matrix);
        AT(mDevices, screen)->mDevice->SetTransform(D3DTRANSFORMSTATE_PROJECTION, &matrix);
        U32 count = mesh.GetWaterMaterialList().size();
        for (U32 i = 0; i < count; i++) {
            AT(mScreens, screen)->mScenePolyCount += (U32)AT(mesh.GetWaterMaterialList(), i).mInsidePolygons.back();
            mScreens[screen]->mScenePolyCount += (U32)mesh.GetWaterMaterialList()[i].mClippedPolygons.back();
            SetTexture(mesh.GetWaterMaterialList()[i].mTexture, screen);
            mDevices[screen]->mDevice->SetRenderState(D3DRENDERSTATE_CLIPPING, FALSE);
            DrawTerrainMaterial(viewport, mesh.GetWaterMaterialList()[i].mInsidePolygons, screen);
            mDevices[screen]->mDevice->SetRenderState(D3DRENDERSTATE_CLIPPING, TRUE);
            result = DrawTerrainMaterial(viewport, mesh.GetWaterMaterialList()[i].mClippedPolygons, screen);
        }
        AT(mDevices, screen)->mHasViewportChanged = true;
    }
    return result;
}

// Only directional lights light the ground, and the water as if it were flat
void DX7Rasterizer::Light(GETerrainMesh &mesh, U32 screen)
{
    std::vector<std::pair<GEColor, GEVector> > lights;
    std::pair<GEColor, GEVector> light;
    D3DLIGHT7 description;
    GEColor sum;
    GEColor waterSum;
    U32 i;
    if (mesh.GetNumVisibleTileRows() != 0) {
        for (i = 0; i < MAX_LIGHTS; i++) {
            if (sLights[i] != 0) {
                mDevices[screen]->mDevice->GetLight(i, &description);
                if (description.dltType == D3DLIGHT_DIRECTIONAL
                    && (description.dcvDiffuse.r != 0.0f || description.dcvDiffuse.g != 0.0f
                        || description.dcvDiffuse.b != 0.0f)) {
                    light.first.SetRed(description.dcvDiffuse.r);
                    light.first.SetGreen(description.dcvDiffuse.g);
                    light.first.SetBlue(description.dcvDiffuse.b);
                    light.second.SetX(-description.dvDirection.x);
                    light.second.SetY(-description.dvDirection.y);
                    light.second.SetZ(-description.dvDirection.z);
                    lights.push_back(light);
                }
            }
        }
        waterSum = mComputedAmbientColor;
        for (i = 0; i < lights.size(); i++) {
            float amount = lights[i].second.GetZ();
            if (amount > 0.0f) {
                waterSum.SetRed(waterSum.GetRed() + lights[i].first.GetRed() * amount);
                waterSum.SetGreen(waterSum.GetGreen() + lights[i].first.GetGreen() * amount);
                waterSum.SetBlue(waterSum.GetBlue() + lights[i].first.GetBlue() * amount);
            }
        }
        waterSum.Normalize();
        U32 width;
        U32 height;
        U32 left;
        U32 bottom;
        mesh.GetTerrainVisibleBottomLeftIndices(left, bottom);
        mesh.GetTerrainVisibleTileDimensions(width, height);
        U32 right = left + width + 2;
        U32 top = bottom + height + 2;
        for (U32 y = bottom; y < top; y++) {
            for (U32 x = left; x < right; x++) {
                if (mesh.GetTerrainPointVisibilityArray()[x - left][y - bottom]) {
                    const GEVector *normal = mesh.GetVertexNormal(x, y);
                    sum = mComputedAmbientColor;
                    for (i = 0; i < lights.size(); i++) {
                        float amount = normal->GetX() * lights[i].second.GetX()
                            + normal->GetY() * lights[i].second.GetY() + normal->GetZ() * lights[i].second.GetZ();
                        if (amount > 0.0f) {
                            sum.SetRed(sum.GetRed() + lights[i].first.GetRed() * amount);
                            sum.SetGreen(sum.GetGreen() + lights[i].first.GetGreen() * amount);
                            sum.SetBlue(sum.GetBlue() + lights[i].first.GetBlue() * amount);
                        }
                    }
                    sum.Normalize();
                    GEColor color = mesh.GetVertexColor(x, y);
                    color.SetRed(color.GetRed() * sum.GetRed());
                    color.SetGreen(color.GetGreen() * sum.GetGreen());
                    color.SetBlue(color.GetBlue() * sum.GetBlue());
                    mesh.GetTerrainRenderVertexArray()[x - left][y - bottom].mColor = color;
                    if (mesh.GetWaterPointVisibilityArray()[x - left][y - bottom]) {
                        color = mesh.GetWaterColor(x, y);
                        color.SetRed(color.GetRed() * waterSum.GetRed());
                        color.SetGreen(color.GetGreen() * waterSum.GetGreen());
                        color.SetBlue(color.GetBlue() * waterSum.GetBlue());
                        mesh.GetWaterRenderVertexArray()[x - left][y - bottom].mColor = color;
                    }
                }
            }
        }
    }
}

// The points that the camera sees, into its space, with the planes that they
// are outside of, and the triangles, into those that need clipping and those
// that don't. With isUnchanged, the camera and the ground are as in the last
// call, and only the water moves, and the ground under it, which seems to.
void DX7Rasterizer::TransformToCamera(GETerrainMesh &mesh, GEViewport &viewport, float time, bool isUnchanged,
                                      bool orthographic)
{
    GE3DPoint point;
    GE3DPoint waterPoint;
    GEVector normal;
    GE3DPlane leftPlane = viewport.GetLeftPlane();
    GE3DPlane rightPlane = viewport.GetRightPlane();
    GE3DPlane topPlane = viewport.GetTopPlane();
    GE3DPlane bottomPlane = viewport.GetBottomPlane();
    float nearest = viewport.GetFrontClippingDistance();
    float farthest = viewport.GetRearClippingDistance();
    if (mesh.GetNumVisibleTileRows() == 0)
        return;
    // a pixel inside the edges of the picture
    float halfHeight = viewport.GetHalfHeight();
    float halfWidth = viewport.GetHalfWidth();
    float angle = UMArcTan(UMTan(viewport.GetFieldOfView() * 0.5f) * halfHeight / (halfWidth - 1.0f));
    normal.SetX(0.0f);
    normal.SetY(UMSin(angle));
    normal.SetZ(UMCos(angle));
    normal.Normalize();
    bottomPlane.Define(point, normal);
    normal.SetZ(-normal.GetZ());
    topPlane.Define(point, normal);
    if ((mWaterRipple1 == 0.0f || mesh.GetVisibileWaterTilePercentage() == 0.0f) && isUnchanged)
        return;
    sWaterPhase += time * mWaterRipple1;
    U32 width;
    U32 height;
    U32 left;
    U32 bottom;
    U32 x;
    U32 y;
    U32 i;
    U32 count;
    U32 clipFlags;
    float z;
    float wave;
    mesh.GetTerrainVisibleBottomLeftIndices(left, bottom);
    mesh.GetTerrainVisibleTileDimensions(width, height);
    U32 right = left + width + 2;
    U32 top = bottom + height + 2;
    if (!orthographic) {
        if (isUnchanged) {
            for (y = bottom; y < top; y++) {
                for (x = left; x < right; x++) {
                    if (mesh.GetTerrainPointVisibilityArray()[x - left][y - bottom]) {
                        z = mesh.GetZ(x, y);
                        bool isWater = mesh.GetWaterPointVisibilityArray()[x - left][y - bottom];
                        if (z < 0.0f || isWater) {
                            point.SetX((float)x);
                            point.SetY((float)y);
                            wave = (float)sin(point.GetY() * point.GetX() + sWaterPhase);
                            if (z < RIPPLING_DEPTH) {
                                point.SetZ(z - wave * mWaterRipple3);
                                viewport.GetCameraInverse().Apply(point, mesh.GetTerrainRenderVertexArray()[x - left][y - bottom].mPoint);
                                clipFlags = 0;
                                if (mesh.GetTerrainRenderVertexArray()[x - left][y - bottom].mPoint.GetY() <= nearest)
                                    clipFlags |= kClippedNear;
                                if (mesh.GetTerrainRenderVertexArray()[x - left][y - bottom].mPoint.GetY() >= farthest)
                                    clipFlags |= kClippedFar;
                                if (leftPlane.IsPointOnOrBelowPlane(mesh.GetTerrainRenderVertexArray()[x - left][y - bottom].mPoint))
                                    clipFlags |= kClippedLeft;
                                if (rightPlane.IsPointOnOrBelowPlane(mesh.GetTerrainRenderVertexArray()[x - left][y - bottom].mPoint))
                                    clipFlags |= kClippedRight;
                                if (topPlane.IsPointOnOrBelowPlane(mesh.GetTerrainRenderVertexArray()[x - left][y - bottom].mPoint))
                                    clipFlags |= kClippedTop;
                                if (bottomPlane.IsPointOnOrBelowPlane(mesh.GetTerrainRenderVertexArray()[x - left][y - bottom].mPoint))
                                    clipFlags |= kClippedBottom;
                                mesh.GetTerrainRenderVertexArray()[x - left][y - bottom].mClipFlags = clipFlags;
                            }
                            if (isWater) {
                                waterPoint.SetX(point.GetX());
                                waterPoint.SetY(point.GetY());
                                if (z < 0.0f)
                                    waterPoint.SetZ(wave * mWaterRipple2);
                                else
                                    waterPoint.SetZ((wave - 1.0f) * mWaterRipple2 * 0.5f);
                                viewport.GetCameraInverse().Apply(waterPoint, mesh.GetWaterRenderVertexArray()[x - left][y - bottom].mPoint);
                                clipFlags = 0;
                                if (mesh.GetWaterRenderVertexArray()[x - left][y - bottom].mPoint.GetY() <= nearest)
                                    clipFlags |= kClippedNear;
                                if (mesh.GetWaterRenderVertexArray()[x - left][y - bottom].mPoint.GetY() >= farthest)
                                    clipFlags |= kClippedFar;
                                if (leftPlane.IsPointOnOrBelowPlane(mesh.GetWaterRenderVertexArray()[x - left][y - bottom].mPoint))
                                    clipFlags |= kClippedLeft;
                                if (rightPlane.IsPointOnOrBelowPlane(mesh.GetWaterRenderVertexArray()[x - left][y - bottom].mPoint))
                                    clipFlags |= kClippedRight;
                                if (topPlane.IsPointOnOrBelowPlane(mesh.GetWaterRenderVertexArray()[x - left][y - bottom].mPoint))
                                    clipFlags |= kClippedTop;
                                if (bottomPlane.IsPointOnOrBelowPlane(mesh.GetWaterRenderVertexArray()[x - left][y - bottom].mPoint))
                                    clipFlags |= kClippedBottom;
                                mesh.GetWaterRenderVertexArray()[x - left][y - bottom].mClipFlags = clipFlags;
                            }
                        }
                    }
                }
            }
        } else {
            for (y = bottom; y < top; y++) {
                for (x = left; x < right; x++) {
                    if (mesh.GetTerrainPointVisibilityArray()[x - left][y - bottom]) {
                        point.SetX((float)x);
                        point.SetY((float)y);
                        z = mesh.GetZ(x, y);
                        wave = (float)sin(point.GetY() * point.GetX() + sWaterPhase);
                        if (z >= RIPPLING_DEPTH)
                            point.SetZ(z);
                        else
                            point.SetZ(z - wave * mWaterRipple3);
                        viewport.GetCameraInverse().Apply(point, mesh.GetTerrainRenderVertexArray()[x - left][y - bottom].mPoint);
                        clipFlags = 0;
                        if (mesh.GetTerrainRenderVertexArray()[x - left][y - bottom].mPoint.GetY() <= nearest)
                            clipFlags |= kClippedNear;
                        if (mesh.GetTerrainRenderVertexArray()[x - left][y - bottom].mPoint.GetY() >= farthest)
                            clipFlags |= kClippedFar;
                        if (leftPlane.IsPointOnOrBelowPlane(mesh.GetTerrainRenderVertexArray()[x - left][y - bottom].mPoint))
                            clipFlags |= kClippedLeft;
                        if (rightPlane.IsPointOnOrBelowPlane(mesh.GetTerrainRenderVertexArray()[x - left][y - bottom].mPoint))
                            clipFlags |= kClippedRight;
                        if (topPlane.IsPointOnOrBelowPlane(mesh.GetTerrainRenderVertexArray()[x - left][y - bottom].mPoint))
                            clipFlags |= kClippedTop;
                        if (bottomPlane.IsPointOnOrBelowPlane(mesh.GetTerrainRenderVertexArray()[x - left][y - bottom].mPoint))
                            clipFlags |= kClippedBottom;
                        mesh.GetTerrainRenderVertexArray()[x - left][y - bottom].mClipFlags = clipFlags;
                        if (mesh.GetWaterPointVisibilityArray()[x - left][y - bottom]) {
                            waterPoint.SetX(point.GetX());
                            waterPoint.SetY(point.GetY());
                            if (z < 0.0f)
                                waterPoint.SetZ(wave * mWaterRipple2);
                            else
                                waterPoint.SetZ((wave - 1.0f) * mWaterRipple2 * 0.5f);
                            viewport.GetCameraInverse().Apply(waterPoint, mesh.GetWaterRenderVertexArray()[x - left][y - bottom].mPoint);
                            clipFlags = 0;
                            if (mesh.GetWaterRenderVertexArray()[x - left][y - bottom].mPoint.GetY() <= nearest)
                                clipFlags |= kClippedNear;
                            if (mesh.GetWaterRenderVertexArray()[x - left][y - bottom].mPoint.GetY() >= farthest)
                                clipFlags |= kClippedFar;
                            if (leftPlane.IsPointOnOrBelowPlane(mesh.GetWaterRenderVertexArray()[x - left][y - bottom].mPoint))
                                clipFlags |= kClippedLeft;
                            if (rightPlane.IsPointOnOrBelowPlane(mesh.GetWaterRenderVertexArray()[x - left][y - bottom].mPoint))
                                clipFlags |= kClippedRight;
                            if (topPlane.IsPointOnOrBelowPlane(mesh.GetWaterRenderVertexArray()[x - left][y - bottom].mPoint))
                                clipFlags |= kClippedTop;
                            if (bottomPlane.IsPointOnOrBelowPlane(mesh.GetWaterRenderVertexArray()[x - left][y - bottom].mPoint))
                                clipFlags |= kClippedBottom;
                            mesh.GetWaterRenderVertexArray()[x - left][y - bottom].mClipFlags = clipFlags;
                        }
                    }
                }
            }
            for (i = 0; i < mesh.GetEdgeWorldPoints().size(); i++)
                viewport.GetCameraInverse().Apply(mesh.GetEdgeWorldPoints()[i], mesh.GetEdgeRenderVertices()[i]->mPoint);
        }
    } else {
        if (isUnchanged) {
            for (y = bottom; y < top; y++) {
                for (x = left; x < right; x++) {
                    if (mesh.GetTerrainPointVisibilityArray()[x - left][y - bottom]) {
                        z = mesh.GetZ(x, y);
                        bool isWater = mesh.GetWaterPointVisibilityArray()[x - left][y - bottom];
                        if (z < 0.0f || isWater) {
                            point.SetX((float)x);
                            point.SetY((float)y);
                            wave = (float)sin(point.GetY() * point.GetX() + sWaterPhase);
                            if (z < RIPPLING_DEPTH) {
                                point.SetZ(z - wave * mWaterRipple3);
                                viewport.GetCameraInverse().Apply(point, mesh.GetTerrainRenderVertexArray()[x - left][y - bottom].mPoint);
                                clipFlags = 0;
                                if (mesh.GetTerrainRenderVertexArray()[x - left][y - bottom].mPoint.GetY() <= nearest)
                                    clipFlags |= kClippedNear;
                                if (mesh.GetTerrainRenderVertexArray()[x - left][y - bottom].mPoint.GetY() >= farthest)
                                    clipFlags |= kClippedFar;
                                if (viewport.GetOrthographicRectangle().GetLeft() >= mesh.GetTerrainRenderVertexArray()[x - left][y - bottom].mPoint.GetX())
                                    clipFlags |= kClippedLeft;
                                if (viewport.GetOrthographicRectangle().GetRight() <= mesh.GetTerrainRenderVertexArray()[x - left][y - bottom].mPoint.GetX())
                                    clipFlags |= kClippedRight;
                                if (-(viewport.GetOrthographicRectangle().GetTop() * viewport.GetYClippingPlane()) <= mesh.GetTerrainRenderVertexArray()[x - left][y - bottom].mPoint.GetZ())
                                    clipFlags |= kClippedTop;
                                if (-(viewport.GetOrthographicRectangle().GetBottom() * viewport.GetYClippingPlane()) >= mesh.GetTerrainRenderVertexArray()[x - left][y - bottom].mPoint.GetZ())
                                    clipFlags |= kClippedBottom;
                                mesh.GetTerrainRenderVertexArray()[x - left][y - bottom].mClipFlags = clipFlags;
                            }
                            if (isWater) {
                                waterPoint.SetX(point.GetX());
                                waterPoint.SetY(point.GetY());
                                if (z < 0.0f)
                                    waterPoint.SetZ(wave * mWaterRipple2);
                                else
                                    waterPoint.SetZ((wave - 1.0f) * mWaterRipple2 * 0.5f);
                                viewport.GetCameraInverse().Apply(waterPoint, mesh.GetWaterRenderVertexArray()[x - left][y - bottom].mPoint);
                                clipFlags = 0;
                                if (mesh.GetWaterRenderVertexArray()[x - left][y - bottom].mPoint.GetY() <= nearest)
                                    clipFlags |= kClippedNear;
                                if (mesh.GetWaterRenderVertexArray()[x - left][y - bottom].mPoint.GetY() >= farthest)
                                    clipFlags |= kClippedFar;
                                if (viewport.GetOrthographicRectangle().GetLeft() >= mesh.GetWaterRenderVertexArray()[x - left][y - bottom].mPoint.GetX())
                                    clipFlags |= kClippedLeft;
                                if (viewport.GetOrthographicRectangle().GetRight() <= mesh.GetWaterRenderVertexArray()[x - left][y - bottom].mPoint.GetX())
                                    clipFlags |= kClippedRight;
                                if (-(viewport.GetOrthographicRectangle().GetTop() * viewport.GetYClippingPlane()) <= mesh.GetWaterRenderVertexArray()[x - left][y - bottom].mPoint.GetZ())
                                    clipFlags |= kClippedTop;
                                if (-(viewport.GetOrthographicRectangle().GetBottom() * viewport.GetYClippingPlane()) >= mesh.GetWaterRenderVertexArray()[x - left][y - bottom].mPoint.GetZ())
                                    clipFlags |= kClippedBottom;
                                mesh.GetWaterRenderVertexArray()[x - left][y - bottom].mClipFlags = clipFlags;
                            }
                        }
                    }
                }
            }
        } else {
            for (y = bottom; y < top; y++) {
                for (x = left; x < right; x++) {
                    if (mesh.GetTerrainPointVisibilityArray()[x - left][y - bottom]) {
                        point.SetX((float)x);
                        point.SetY((float)y);
                        z = mesh.GetZ(x, y);
                        wave = (float)sin(point.GetY() * point.GetX() + sWaterPhase);
                        if (z >= RIPPLING_DEPTH)
                            point.SetZ(z);
                        else
                            point.SetZ(z - wave * mWaterRipple3);
                        viewport.GetCameraInverse().Apply(point, mesh.GetTerrainRenderVertexArray()[x - left][y - bottom].mPoint);
                        clipFlags = 0;
                        if (mesh.GetTerrainRenderVertexArray()[x - left][y - bottom].mPoint.GetY() <= nearest)
                            clipFlags |= kClippedNear;
                        if (mesh.GetTerrainRenderVertexArray()[x - left][y - bottom].mPoint.GetY() >= farthest)
                            clipFlags |= kClippedFar;
                        if (viewport.GetOrthographicRectangle().GetLeft() >= mesh.GetTerrainRenderVertexArray()[x - left][y - bottom].mPoint.GetX())
                            clipFlags |= kClippedLeft;
                        if (viewport.GetOrthographicRectangle().GetRight() <= mesh.GetTerrainRenderVertexArray()[x - left][y - bottom].mPoint.GetX())
                            clipFlags |= kClippedRight;
                        if (-(viewport.GetOrthographicRectangle().GetTop() * viewport.GetYClippingPlane()) <= mesh.GetTerrainRenderVertexArray()[x - left][y - bottom].mPoint.GetZ())
                            clipFlags |= kClippedTop;
                        if (-(viewport.GetOrthographicRectangle().GetBottom() * viewport.GetYClippingPlane()) >= mesh.GetTerrainRenderVertexArray()[x - left][y - bottom].mPoint.GetZ())
                            clipFlags |= kClippedBottom;
                        mesh.GetTerrainRenderVertexArray()[x - left][y - bottom].mClipFlags = clipFlags;
                        if (mesh.GetWaterPointVisibilityArray()[x - left][y - bottom]) {
                            waterPoint.SetX(point.GetX());
                            waterPoint.SetY(point.GetY());
                            if (z < 0.0f)
                                waterPoint.SetZ(wave * mWaterRipple2);
                            else
                                waterPoint.SetZ((wave - 1.0f) * mWaterRipple2 * 0.5f);
                            viewport.GetCameraInverse().Apply(waterPoint, mesh.GetWaterRenderVertexArray()[x - left][y - bottom].mPoint);
                            clipFlags = 0;
                            if (mesh.GetWaterRenderVertexArray()[x - left][y - bottom].mPoint.GetY() <= nearest)
                                clipFlags |= kClippedNear;
                            if (mesh.GetWaterRenderVertexArray()[x - left][y - bottom].mPoint.GetY() >= farthest)
                                clipFlags |= kClippedFar;
                            if (viewport.GetOrthographicRectangle().GetLeft() >= mesh.GetWaterRenderVertexArray()[x - left][y - bottom].mPoint.GetX())
                                clipFlags |= kClippedLeft;
                            if (viewport.GetOrthographicRectangle().GetRight() <= mesh.GetWaterRenderVertexArray()[x - left][y - bottom].mPoint.GetX())
                                clipFlags |= kClippedRight;
                            if (-(viewport.GetOrthographicRectangle().GetTop() * viewport.GetYClippingPlane()) <= mesh.GetWaterRenderVertexArray()[x - left][y - bottom].mPoint.GetZ())
                                clipFlags |= kClippedTop;
                            if (-(viewport.GetOrthographicRectangle().GetBottom() * viewport.GetYClippingPlane()) >= mesh.GetWaterRenderVertexArray()[x - left][y - bottom].mPoint.GetZ())
                                clipFlags |= kClippedBottom;
                            mesh.GetWaterRenderVertexArray()[x - left][y - bottom].mClipFlags = clipFlags;
                        }
                    }
                }
            }
            for (i = 0; i < mesh.GetEdgeWorldPoints().size(); i++)
                viewport.GetCameraInverse().Apply(mesh.GetEdgeWorldPoints()[i], mesh.GetEdgeRenderVertices()[i]->mPoint);
        }
    }
    count = mesh.GetTerrainMaterialList().size();
    for (i = 0; i < count; i++) {
        U32 clippedCount = 0;
        U32 insideCount = 0;
        U32 polygonCount = mesh.GetTerrainMaterialList()[i].mPolygons.size();
        for (U32 j = 0; j < polygonCount; j++) {
            GETerrainMesh::GETMPolygon *polygon = mesh.GetTerrainMaterialList()[i].mPolygons[j];
            U32 first = polygon->mVertices[0]->mClipFlags;
            U32 second = polygon->mVertices[1]->mClipFlags;
            U32 third = polygon->mVertices[2]->mClipFlags;
            U32 outside = (first != 0) + (second != 0) + (third != 0);
            if (outside == 0) {
                mesh.GetTerrainMaterialList()[i].mInsidePolygons[insideCount] = polygon;
                insideCount++;
            } else if (outside != 3 || (first & second & third) == 0 || (first & second & third) == kClippedAlways) {
                mesh.GetTerrainMaterialList()[i].mClippedPolygons[clippedCount] = polygon;
                clippedCount++;
            }
        }
        mesh.GetTerrainMaterialList()[i].mClippedPolygons[clippedCount] = NULL;
        mesh.GetTerrainMaterialList()[i].mInsidePolygons[insideCount] = NULL;
        LAST(mesh.GetTerrainMaterialList()[i].mClippedPolygons) = (GETerrainMesh::GETMPolygon *)clippedCount;
        LAST(mesh.GetTerrainMaterialList()[i].mInsidePolygons) = (GETerrainMesh::GETMPolygon *)insideCount;
    }
    count = mesh.GetWaterMaterialList().size();
    for (i = 0; i < count; i++) {
        U32 clippedCount = 0;
        U32 insideCount = 0;
        U32 polygonCount = mesh.GetWaterMaterialList()[i].mPolygons.size();
        for (U32 j = 0; j < polygonCount; j++) {
            GETerrainMesh::GETMPolygon *polygon = mesh.GetWaterMaterialList()[i].mPolygons[j];
            U32 first = polygon->mVertices[0]->mClipFlags;
            U32 second = polygon->mVertices[1]->mClipFlags;
            U32 third = polygon->mVertices[2]->mClipFlags;
            U32 outside = (first != 0) + (second != 0) + (third != 0);
            if (outside == 0) {
                mesh.GetWaterMaterialList()[i].mInsidePolygons[insideCount] = polygon;
                insideCount++;
            } else if (outside != 3 || (first & second & third) == 0 || (first & second & third) == kClippedAlways) {
                mesh.GetWaterMaterialList()[i].mClippedPolygons[clippedCount] = polygon;
                clippedCount++;
            }
        }
        mesh.GetWaterMaterialList()[i].mClippedPolygons[clippedCount] = NULL;
        mesh.GetWaterMaterialList()[i].mInsidePolygons[insideCount] = NULL;
        LAST(mesh.GetWaterMaterialList()[i].mClippedPolygons) = (GETerrainMesh::GETMPolygon *)clippedCount;
        LAST(mesh.GetWaterMaterialList()[i].mInsidePolygons) = (GETerrainMesh::GETMPolygon *)insideCount;
    }
}
