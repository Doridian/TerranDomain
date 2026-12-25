// DX7Rasterizer's drawing of models, single triangles and lines in the world.
#include "DX7Rasterizer.h"

#include "DX7Inlining.h"
#include "DX7PolygonArray.h"
#include "DX7Rounding.h"
#include "DX7StandardVertexArray.h"
#include "DX7StdColorVertexArray.h"
#include "Direct3D7.h"

#include "../lle/ErrorSystem.h"
#include "../lle/GEMaterial.h"
#include "../lle/GEModel.h"
#include "../lle/GETexture.h"
#include "../lle/UFloat.h"

#include <string.h>

// the screen's width that lodScale is meant for
#define LOD_SCREEN_WIDTH 800.0f
// Draw3DLine's: red
#define LINE_COLOR 0xffff0000

void DX7Rasterizer::CopyStdColorVertices(GEModel *model, GEMaterial *material, D3DVERTEX_STD_COLOR *vertices)
{
    DX7StdColorVertexArray *array = (DX7StdColorVertexArray *)model->GetVertexArray(model->GetGraphicsCurrentFrame());
    memcpy(vertices, array->mVertices + material->GetVertexStartingIndex(),
           material->GetVertexRangeLength() * sizeof(*vertices));
}

void DX7Rasterizer::CopyStdVertices(GEModel *model, GEMaterial *material, D3DVERTEX_STD_COLOR *vertices)
{
    DX7StandardVertexArray *array = (DX7StandardVertexArray *)model->GetVertexArray(model->GetGraphicsCurrentFrame());
    D3DVERTEX *from = array->mVertices + material->GetVertexStartingIndex();
    D3DVERTEX *end = from + material->GetVertexRangeLength();
    while (from < end) {
        vertices->x = from->x;
        vertices->y = from->y;
        vertices->z = from->z;
        vertices->nx = from->nx;
        vertices->ny = from->ny;
        vertices->nz = from->nz;
        vertices->color = 0xffffffff;
        vertices->tu = from->tu;
        vertices->tv = from->tv;
        from++;
        vertices++;
    }
}

void DX7Rasterizer::CopyAndSmoothStdColorVertices(GEModel *model, GEMaterial *material, D3DVERTEX_STD_COLOR *vertices)
{
    float toNext = model->GetFractionalFramePosition();
    float toCurrent = 1.0f - toNext;
    DX7StdColorVertexArray *array = (DX7StdColorVertexArray *)model->GetVertexArray(model->GetGraphicsCurrentFrame());
    DX7StdColorVertexArray *nextArray = (DX7StdColorVertexArray *)model->GetVertexArray(model->GetGraphicsNextFrame());
    D3DVERTEX_STD_COLOR *from = array->mVertices + material->GetVertexStartingIndex();
    D3DVERTEX_STD_COLOR *end = from + material->GetVertexRangeLength();
    D3DVERTEX_STD_COLOR *next = nextArray->mVertices + material->GetVertexStartingIndex();
    while (from < end) {
        vertices->x = toCurrent * from->x + toNext * next->x;
        vertices->y = toCurrent * from->y + toNext * next->y;
        vertices->z = toCurrent * from->z + toNext * next->z;
        vertices->nx = toCurrent * from->nx + toNext * next->nx;
        vertices->ny = toCurrent * from->ny + toNext * next->ny;
        vertices->nz = toCurrent * from->nz + toNext * next->nz;
        vertices->color = from->color;
        vertices->tu = from->tu;
        vertices->tv = from->tv;
        from++;
        next++;
        vertices++;
    }
}

void DX7Rasterizer::CopyAndSmoothStdVertices(GEModel *model, GEMaterial *material, D3DVERTEX_STD_COLOR *vertices)
{
    float toNext = model->GetFractionalFramePosition();
    float toCurrent = 1.0f - toNext;
    DX7StandardVertexArray *array = (DX7StandardVertexArray *)model->GetVertexArray(model->GetGraphicsCurrentFrame());
    DX7StandardVertexArray *nextArray = (DX7StandardVertexArray *)model->GetVertexArray(model->GetGraphicsNextFrame());
    D3DVERTEX *from = array->mVertices + material->GetVertexStartingIndex();
    D3DVERTEX *end = from + material->GetVertexRangeLength();
    D3DVERTEX *next = nextArray->mVertices + material->GetVertexStartingIndex();
    while (from < end) {
        vertices->x = toCurrent * from->x + toNext * next->x;
        vertices->y = toCurrent * from->y + toNext * next->y;
        vertices->z = toCurrent * from->z + toNext * next->z;
        vertices->nx = toCurrent * from->nx + toNext * next->nx;
        vertices->ny = toCurrent * from->ny + toNext * next->ny;
        vertices->nz = toCurrent * from->nz + toNext * next->nz;
        vertices->color = 0xffffffff;
        vertices->tu = from->tu;
        vertices->tv = from->tv;
        from++;
        next++;
        vertices++;
    }
}

S32 DX7Rasterizer::Draw(GEPolygonArray &polygons, U32 polygonCount, GEVertexArray &vertexArray, U32 vertexCount,
                        GETexture *texture, U32 screen, bool)
{
    HRESULT error;
    D3DVERTEX_STD_COLOR *vertices;
    GETransformation transform;
    D3DMATRIX matrix;
    mDrawingAccess->Enter();
    Set3DMode(screen);
    ConvertToD3DMatrix(transform, matrix);
    mDevices[screen]->mDevice->SetTransform(D3DTRANSFORMSTATE_WORLD, &matrix);
    mDevices[screen]->mDevice->SetRenderState(D3DRENDERSTATE_CLIPPING, TRUE);
    SetTexture(texture, screen);
    LockVB(vertexCount, screen, vertices);
    vertices += mDevices[screen]->mVertexCount;
    if (vertexArray.GetType() == kVertexArrayColored)
        memcpy(vertices, ((DX7StdColorVertexArray &)vertexArray).mVertices, vertexCount * sizeof(*vertices));
    else {
        D3DVERTEX *from = ((DX7StandardVertexArray &)vertexArray).mVertices;
        D3DVERTEX *end = from + vertexCount;
        while (from < end) {
            vertices->x = from->x;
            vertices->y = from->y;
            vertices->z = from->z;
            vertices->nx = from->nx;
            vertices->ny = from->ny;
            vertices->nz = from->nz;
            vertices->color = 0xffffffff;
            vertices->tu = from->tu;
            vertices->tv = from->tv;
            from++;
            vertices++;
        }
    }
    S32 result = UnlockVB(screen);
    U32 indexCount = polygonCount * 3;
    while (true) {
        error = mDevices[screen]->mDevice->DrawIndexedPrimitiveVB(
            D3DPT_TRIANGLELIST, mDevices[screen]->mVertexBuffer, mDevices[screen]->mVertexCount, vertexCount,
            ((DX7PolygonArray &)polygons).mIndices, indexCount, 0);
        if (error != DDERR_WASSTILLDRAWING)
            break;
        Sleep(0);
    }
    mDevices[screen]->mVertexCount += vertexCount;
    mScreens[screen]->mScenePolyCount += polygonCount;
    mDrawingAccess->Leave();
    return result;
}

S32 DX7Rasterizer::Draw(GEModel *model, U32 screen, float lodScale, bool orthographic)
{
    mDrawingAccess->Enter();
    Set3DMode(screen);
    S32 result = DrawModelHierarchy(model, screen, lodScale, orthographic);
    mDrawingAccess->Leave();
    return result;
}

// Each point has the length, in textures, of the line from it to the next one.
// position is where in the texture the first one is. It leaves its own view
// transformation behind (docs/BUGS.md)
S32 DX7Rasterizer::Draw3DLine(std::vector<std::pair<GE3DPoint, float> > &points, GETexture *texture, float position,
                              U32 screen, bool orthographic)
{
    HRESULT error;
    D3DVERTEX_STD_COLOR *vertices;
    GE3DPoint point;
    D3DMATERIAL7 material;
    D3DMATRIX matrix;
    GETransformation transform;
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
    U32 pointCount = points.size();
    U32 vertexCount = pointCount * 2 - 2;
    if (vertexCount > VERTEX_BUFFER_SIZE) {
        vertexCount = VERTEX_BUFFER_SIZE;
        pointCount = VERTEX_BUFFER_SIZE / 2 + 1;
    }
    LockVB(vertexCount, screen, vertices);
    vertices += mDevices[screen]->mVertexCount;
    for (U32 i = 1; i < pointCount; i++) {
        viewport->GetCameraInverse().Apply(points[i - 1].first, point);
        vertices->x = point.GetX();
        vertices->y = point.GetY();
        vertices->z = point.GetZ();
        vertices->nx = 0.0f;
        vertices->ny = 0.0f;
        vertices->nz = 0.0f;
        vertices->color = LINE_COLOR;
        vertices->tu = 0.0f;
        vertices->tv = position;
        position += points[i - 1].second;
        vertices++;
        viewport->GetCameraInverse().Apply(points[i].first, point);
        vertices->x = point.GetX();
        vertices->y = point.GetY();
        vertices->z = point.GetZ();
        vertices->nx = 0.0f;
        vertices->ny = 0.0f;
        vertices->nz = 0.0f;
        vertices->color = LINE_COLOR;
        vertices->tu = 0.0f;
        vertices->tv = position;
        vertices++;
        // to between 0 and 1
        if (position <= -1.0f)
            position = RoundUp(position) - position;
        else if (position > 1.0f)
            position -= RoundDown(position);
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
    return result;
}

S32 DX7Rasterizer::DrawModelHierarchy(GEModel *model, U32 screen, float lodScale, bool orthographic)
{
    HRESULT error;
    bool isVisible;
    bool isClipped;
    bool isSubModel;
    float scale;
    U32 lod;
    U32 i;
    D3DVERTEX_STD_COLOR *vertices;
    D3DMATERIAL7 material;
    GETransformation transform(false);
    D3DMATRIX matrix;
    S32 result = keseOK;
    GEViewport *viewport = AT(mScreens, screen);
    U32 materialCount = model->GetMaterialCount();
    if (sTransformStack.size() == 0) {
        transform = model->GetGraphicsTransform();
        scale = model->GetGraphicsScale();
        isSubModel = false;
    } else {
        LAST(sTransformStack).mTransform->Apply(model->GetGraphicsTransform(), transform);
        scale = model->GetGraphicsScale() * LAST(sTransformStack).mScale;
        isSubModel = true;
    }
    {
        TransformStack stacked;
        stacked.mScale = scale;
        stacked.mTransform = &transform;
        sTransformStack.push_back(stacked);
    }
    if (!orthographic)
        IsPerspectiveModelVisible(model, scale, viewport, transform, isVisible, isClipped);
    else
        IsOrthographicModelVisible(model, viewport, transform, isVisible, isClipped);
    if (isVisible) {
        // a model below another is always drawn in its finest level
        if (!isSubModel) {
            float width = viewport->GetViewRectangle().GetWidth();
            float detail = GetPixelSize(model, viewport, transform, scale, orthographic) * (LOD_SCREEN_WIDTH / width) /
                lodScale;
            if (1.0f < detail)
                detail = 1.0f;
            lod = URound((1.0f - detail) * model->GetLODCount());
            if (lod >= model->GetLODCount() - 1)
                lod = model->GetLODCount() - 1;
        } else
            lod = 0;
        ConvertToD3DMatrix(transform, matrix);
        mDevices[screen]->mDevice->SetTransform(D3DTRANSFORMSTATE_WORLD, &matrix);
        if (!isClipped)
            error = mDevices[screen]->mDevice->SetRenderState(D3DRENDERSTATE_CLIPPING, FALSE);
        else
            error = mDevices[screen]->mDevice->SetRenderState(D3DRENDERSTATE_CLIPPING, TRUE);
        result = error;
        DX7PolygonArray *polygons = (DX7PolygonArray *)model->GetPolygonArray(lod);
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
        for (i = 0; i < materialCount; i++) {
            GEMaterial *part = model->GetMaterial(i);
            if (part->GetPolygonRangeLength(lod) > 0) {
                mScreens[screen]->mScenePolyCount += part->GetPolygonRangeLength(lod);
                SetTexture(part->GetTexture(screen), screen);
                material.dcvAmbient.r = part->GetColor().GetRed();
                material.dcvAmbient.g = part->GetColor().GetGreen();
                material.dcvAmbient.b = part->GetColor().GetBlue();
                material.dcvDiffuse.r = part->GetColor().GetRed();
                material.dcvDiffuse.g = part->GetColor().GetGreen();
                material.dcvDiffuse.b = part->GetColor().GetBlue();
                material.dcvDiffuse.a = part->GetOpacity() * model->GetModelOpacity();
                mDevices[screen]->mDevice->SetMaterial(&material);
                LockVB(part->GetVertexRangeLength(), screen, vertices);
                vertices += mDevices[screen]->mVertexCount;
                if (model->GetVertexArray(0)->GetType() == kVertexArrayStandard) {
                    if (model->GetFractionalFramePosition() != 0.0f)
                        CopyAndSmoothStdVertices(model, part, vertices);
                    else
                        CopyStdVertices(model, part, vertices);
                } else {
                    if (model->GetFractionalFramePosition() != 0.0f)
                        CopyAndSmoothStdColorVertices(model, part, vertices);
                    else
                        CopyStdColorVertices(model, part, vertices);
                }
                result = UnlockVB(screen);
                while (true) {
                    error = mDevices[screen]->mDevice->DrawIndexedPrimitiveVB(
                        D3DPT_TRIANGLELIST, mDevices[screen]->mVertexBuffer, mDevices[screen]->mVertexCount,
                        part->GetVertexRangeLength(),
                        polygons->mIndices + part->GetPolygonStartingIndex(lod) * 3,
                        part->GetPolygonRangeLength(lod) * 3, 0);
                    if (error != DDERR_WASSTILLDRAWING)
                        break;
                    Sleep(0);
                }
                mDevices[screen]->mVertexCount += part->GetVertexRangeLength();
            }
        }
    }
    for (i = 0; i < model->GetSubModelCount() && result == keseOK; i++)
        result = DrawModelHierarchy(model->GetSubModel(i), screen, lodScale, orthographic);
    sTransformStack.pop_back();
    return result;
}

S32 DX7Rasterizer::DrawSky(GEModel *sky, U32 screen, float lodScale, bool orthographic)
{
    Draw(sky, screen, lodScale, orthographic);
    return keseOK;
}
