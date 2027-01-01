// The renderer's drawing: what src/dx7's DX7Draw2D, DX7DrawModel and DX7DrawTerrain do, for a device of the port's.
// What was there for the cards of 2001 is left out (docs/ENGINE.md, "Drawing the same picture"): the graphics card clips.
#include "Rasterizer.h"

#include "Surface.h"

#include "../../src/common/Look.h"
#include "../../src/lle/ErrorSystem.h"
#include "../../src/lle/TMTimer.h"
#include "../../src/lle/GEBitmap.h"
#include "../../src/lle/GELine.h"
#include "../../src/lle/GEMaterial.h"
#include "../../src/lle/GEModel.h"
#include "../../src/lle/GEPoint.h"
#include "../../src/lle/GERhombus.h"
#include "../../src/lle/U2DRectangle.h"
#include "../../src/lle/UFloat.h"

#include <math.h>

static const U32 kRed = 0xffff0000, kBlack = 0xff000000;
static const U16 kRectangle[6] = { 0, 1, 2, 2, 1, 3 };
static const float kLineOffset = 0.001f;            // so that a line ends up in the pixel that's meant
static const float kLODScreenWidth = 800.0f;        // that lodScale is meant for
// the black ground that is drawn when the camera sees nothing of the map
static const float kEmptyHalfWidth = 1000.0f, kEmptyNear = 7.071067f;
// ground deeper than this moves with the water above it
static const float kRipplingDepth = -0.5f;

static RenderMatrix MatrixOf(const GETransformation &from)
{
    RenderMatrix to;
    for (U32 row = 0; row < 4; row++) {
        for (U32 column = 0; column < 4; column++)
            to.mElements[column * 4 + row] = from.GetElement(row, column);
    }
    return to;
}

// y and z exchanged: the game's z is up, the device's is the depth
static GETransformation Exchange()
{
    GETransformation swap;
    swap.SetElement(1, 1, 0.0f);
    swap.SetElement(1, 2, 1.0f);
    swap.SetElement(2, 1, 1.0f);
    swap.SetElement(2, 2, 0.0f);
    return swap;
}

static RenderVertex VertexAt(const GE3DPoint &point, U32 color, float u = 0.0f, float v = 0.0f)
{
    return { point.GetX(), point.GetY(), point.GetZ(), 0.0f, 0.0f, 0.0f, color, u, v };
}

static U32 Pack(float red, float green, float blue, float opacity)
{
    return (U32)URound(opacity * 255.0f) << 24 | (U32)URound(red * 255.0f) << 16 | (U32)URound(green * 255.0f) << 8
        | (U32)URound(blue * 255.0f);
}

static const RenderVertex *VerticesOf(const GEVertexArray *array) { return ((const RenderVertices *)array)->GetVertices(); }

// --- the device's state

void RenderRasterizer::Set2DMode()
{
    if (!mIsIn3DMode && !mHasViewportChanged)
        return;
    GETransformation transform;
    mState.mWorld = mState.mView = MatrixOf(transform);
    transform.SetElement(0, 0, 2.0f / mState.mViewport[2]);
    transform.SetElement(0, 3, -1.0f);
    transform.SetElement(1, 1, -2.0f / mState.mViewport[3]);
    transform.SetElement(1, 3, 1.0f);
    mState.mProjection = MatrixOf(transform);
    mIsIn3DMode = false;
    mHasViewportChanged = false;
}

void RenderRasterizer::Set3DMode(U32 screen)
{
    if (mIsIn3DMode && !mHasViewportChanged)
        return;
    GETransformation view(false);
    Screen *state = mScreens[screen];
    Exchange().Apply(state->GetCameraInverse(), view);
    mState.mView = MatrixOf(view);
    mState.mProjection = MatrixOf(state->mProjectionMode == kProjectionPerspective ? state->GetPerspectiveProjection()
                                                                                    : state->GetOrthographicProjection());
    mIsIn3DMode = true;
    mHasViewportChanged = false;
}

// for points that are in the camera's space already
void RenderRasterizer::SetCameraSpace(U32 screen, bool orthographic)
{
    GEViewport *viewport = mScreens[screen];
    mState.mWorld = MatrixOf(GETransformation());
    mState.mView = MatrixOf(Exchange());
    mState.mProjection = MatrixOf(orthographic ? viewport->GetOrthographicProjection() : viewport->GetPerspectiveProjection());
}

void RenderRasterizer::SetMaterial(const GEColor &color, float opacity)
{
    mState.mMaterial[0] = color.GetRed();
    mState.mMaterial[1] = color.GetGreen();
    mState.mMaterial[2] = color.GetBlue();
    mState.mMaterial[3] = opacity;
}

void RenderRasterizer::SetViewport(const GEViewport &viewport, U32 screen)
{
    GERasterizer::SetViewport(viewport, screen);
    GERectangle rectangle = viewport.GetViewRectangle();
    rectangle.RoundToNearest();
    mState.mViewport[0] = (U32)rectangle.GetLeft();
    mState.mViewport[1] = (U32)rectangle.GetTop();
    mState.mViewport[2] = (U32)rectangle.GetWidth();
    mState.mViewport[3] = (U32)rectangle.GetHeight();
    viewport.GetDepthRange(mState.mDepths[0], mState.mDepths[1]);
    mHasViewportChanged = true;
}

// Compares with the wrong state, as the original does (docs/BUGS.md).
void RenderRasterizer::SetAlphaTestingCompareState(U32 state, U32 screen)
{
    if (state != mScreens[screen]->mAlphaTesting)
        GERasterizer::SetAlphaTestingCompareState(state, screen);
}

void RenderRasterizer::SetShadingColorSource(U32 source, U32 screen)
{
    if (source != mScreens[screen]->mShadingColorSource && source != kShadingColorMaterial)
        SetMaterial(GEColor(1.0f, 1.0f, 1.0f), 1.0f);
    GERasterizer::SetShadingColorSource(source, screen);
}

void RenderRasterizer::Submit(U32 screen, U32 kind, const RenderVertex *vertices, U32 vertexCount, const U16 *indices,
                              U32 indexCount)
{
    const Screen *state = mScreens[screen];
    const GERFogAttributes &fog = state->mFogAttributes;
    if (vertexCount == 0)
        return;
    mState.mBlendingSource = state->mBlendingSource;
    mState.mBlendingDestination = state->mBlendingDestination;
    mState.mZBuffer = state->mZBuffer;
    mState.mZCompare = state->mZCompare;
    mState.mCulling = mCulling;
    mState.mIsAlphaTested = state->mAlphaTesting != 0;
    mState.mAlphaCompare = state->mAlphaTestingCompareState;
    mState.mAlphaReference = state->mAlphaTestingRefValue;
    mState.mHasFog = state->mFog == 1;
    mState.mFogColor[0] = fog.mColor.GetRed();
    mState.mFogColor[1] = fog.mColor.GetGreen();
    mState.mFogColor[2] = fog.mColor.GetBlue();
    mState.mFogStart = fog.mStart;
    mState.mFogEnd = fog.mEnd;
    mState.mIsLit = state->mLighting == 1;
    mState.mIsLitFinely = mState.mIsLit && gLook.mHasFineLight;
    mState.mAmbient[0] = mComputedAmbientColor.GetRed();
    mState.mAmbient[1] = mComputedAmbientColor.GetGreen();
    mState.mAmbient[2] = mComputedAmbientColor.GetBlue();
    mState.mIsMaterialUsed = state->mShadingColorSource == kShadingColorMaterial;
    mState.mIsKeyed = state->mColorKeying == 1;
    gRenderDevice->Enter();
    if (mState.mShadow == kShadowCast) {
        RenderState state = mState;
        state.mView = MatrixOf(GETransformation());
        state.mProjection = mShadowLight;
        state.mZBuffer = kZBufferWrite | kZBufferTest;
        state.mZCompare = kCompareLessEqual;
        state.mCulling = kCullNone;
        state.mDepths[0] = 0.0f;
        state.mDepths[1] = 1.0f;
        gRenderDevice->Draw(state, kind, vertices, vertexCount, indices, indexCount);
    } else
        gRenderDevice->Draw(mState, kind, vertices, vertexCount, indices, indexCount);
    gRenderDevice->Leave();
}

S32 RenderRasterizer::Clear(const GEColor &color, const GERectangle &rectangle, U32)
{
    if (gRenderDevice == NULL)
        return keseOK;
    GERectangle rounded = rectangle;
    float values[3] = { color.GetRed(), color.GetGreen(), color.GetBlue() };
    rounded.RoundToNearest();
    gRenderDevice->Enter();
    gRenderDevice->Clear(mState.mTarget, (S32)rounded.GetLeft(), (S32)rounded.GetTop(), (S32)rounded.GetRight(),
                         (S32)rounded.GetBottom(), values);
    gRenderDevice->Leave();
    return keseOK;
}

S32 RenderRasterizer::ClearZBuffer(float depth, const GERectangle &rectangle, U32)
{
    if (gRenderDevice == NULL)
        return keseOK;
    GERectangle rounded = rectangle;
    rounded.RoundToNearest();
    gRenderDevice->Enter();
    gRenderDevice->ClearDepth(mState.mTarget, (S32)rounded.GetLeft(), (S32)rounded.GetTop(), (S32)rounded.GetRight(),
                              (S32)rounded.GetBottom(), depth);
    gRenderDevice->Leave();
    return keseOK;
}

// --- pictures, lines and points: a point is a pixel

// To the image that is shown now, for a texture with several. Changes the array itself, each time it's drawn
// (docs/BUGS.md).
static void MoveToFrame(GEVertexArray *array, GETexture *texture, U32 count)
{
    float size = texture->GetFrameUVSize();
    if (size == 1.0f)
        return;
    GETextureCoordinate corner(texture->GetFrameTopLeftCorner());
    for (U32 i = 0; i < count; i++) {
        GETextureCoordinate coordinate;
        array->GetTextureCoordinate(coordinate, i);
        coordinate.SetU(coordinate.GetU() * size + corner.GetU());
        coordinate.SetV(coordinate.GetV() * size + corner.GetV());
        array->SetTextureCoordinate(coordinate, i);
    }
}

S32 RenderRasterizer::Draw(GEBitmap *bitmap, U32 screen)
{
    if (gRenderDevice == NULL)
        return keseOK;
    TSCriticalSection &access = *mDrawingAccess;
    S32 result = kErrorFailed;
    access.Enter();
    Set2DMode();
    GETexture *texture = bitmap->GetTexture(screen);
    if (texture != NULL) {
        MoveToFrame(bitmap->GetVertexArray(), texture, 4);
        SetTexture(texture, screen);
        Submit(screen, kRenderTriangles, VerticesOf(bitmap->GetVertexArray()), 4, kRectangle, 6);
        result = keseOK;
    }
    access.Leave();
    return result;
}

S32 RenderRasterizer::Draw(GERhombus *rhombus, U32 screen)
{
    if (gRenderDevice == NULL)
        return keseOK;
    mDrawingAccess->Enter();
    Set2DMode();
    SetTexture(NULL, screen);
    Submit(screen, kRenderTriangles, VerticesOf(rhombus->GetVertexArray()), 4, kRectangle, 6);
    mDrawingAccess->Leave();
    return keseOK;
}

S32 RenderRasterizer::Draw(GELine *lines, U32 count, U32 screen)
{
    if (gRenderDevice == NULL)
        return keseOK;
    mDrawingAccess->Enter();
    Set2DMode();
    GETexture *texture = lines->GetTexture(screen);
    SetTexture(texture, screen);
    mVertices.clear();
    for (U32 i = 0; i < count; i++) {
        if (texture != NULL)
            MoveToFrame(lines[i].GetVertexArray(), texture, 1);
        for (U32 j = 0; j < 2; j++) {
            RenderVertex vertex = VerticesOf(lines[i].GetVertexArray())[j];
            vertex.mX += kLineOffset;
            vertex.mY += kLineOffset;
            mVertices.push_back(vertex);
        }
    }
    Submit(screen, kRenderLines, mVertices.data(), (U32)mVertices.size());
    mDrawingAccess->Leave();
    return keseOK;
}

S32 RenderRasterizer::Draw(GEPoint *points, U32 count, U32 screen)
{
    if (gRenderDevice == NULL)
        return keseOK;
    mDrawingAccess->Enter();
    Set2DMode();
    GETexture *texture = points->GetTexture(screen);
    SetTexture(texture, screen);
    mVertices.clear();
    for (U32 i = 0; i < count; i++) {
        if (texture != NULL)
            MoveToFrame(points[i].GetVertexArray(), texture, 1);
        mVertices.push_back(VerticesOf(points[i].GetVertexArray())[0]);
    }
    Submit(screen, kRenderPoints, mVertices.data(), (U32)mVertices.size());
    mDrawingAccess->Leave();
    return keseOK;
}

// --- models

S32 RenderRasterizer::Draw(GEModel *model, U32 screen, float lodScale, bool orthographic)
{
    if (gRenderDevice == NULL)
        return keseOK;
    mDrawingAccess->Enter();
    Set3DMode(screen);
    S32 result = DrawModelHierarchy(model, screen, lodScale, orthographic);
    mDrawingAccess->Leave();
    return result;
}

S32 RenderRasterizer::DrawSky(GEModel *sky, U32 screen, float lodScale, bool orthographic)
{
    Draw(sky, screen, lodScale, orthographic);
    return keseOK;
}

S32 RenderRasterizer::DrawModelHierarchy(GEModel *model, U32 screen, float lodScale, bool orthographic)
{
    GEViewport *viewport = mScreens[screen];
    GETransformation transform(false);
    bool isSubModel = !sTransformStack.empty();
    float scale = model->GetGraphicsScale();
    bool isVisible;
    bool isClipped;
    if (isSubModel) {
        sTransformStack.back().mTransform->Apply(model->GetGraphicsTransform(), transform);
        scale *= sTransformStack.back().mScale;
    } else
        transform = model->GetGraphicsTransform();
    TransformStack stacked = { &transform, scale };
    sTransformStack.push_back(stacked);
    if (orthographic)
        IsOrthographicModelVisible(model, viewport, transform, isVisible, isClipped);
    else
        IsPerspectiveModelVisible(model, scale, viewport, transform, isVisible, isClipped);
    if (isVisible) {
        // a model below another is always drawn in its finest level
        U32 lod = 0;
        if (!isSubModel) {
            double detail = GetPixelSize(model, viewport, transform, scale, orthographic) / lodScale;
            if (!gLook.mIsSharp || viewport->GetViewRectangle().GetWidth() < kLODScreenWidth)
                detail *= kLODScreenWidth / viewport->GetViewRectangle().GetWidth();    // else by the real pixels
            lod = min((U32)URound((1.0f - min(detail, 1.0)) * model->GetLODCount()), model->GetLODCount() - 1);
        }
        mState.mWorld = MatrixOf(transform);
        const RenderPolygons *polygons = (const RenderPolygons *)model->GetPolygonArray(lod);
        float toNext = model->GetFractionalFramePosition();
        float toCurrent = 1.0f - toNext;
        const RenderVertex *current = VerticesOf(model->GetVertexArray(model->GetGraphicsCurrentFrame()));
        for (U32 i = 0; i < model->GetMaterialCount(); i++) {
            GEMaterial *part = model->GetMaterial(i);
            U32 count = part->GetPolygonRangeLength(lod);
            if (count == 0)
                continue;
            mScreens[screen]->mScenePolyCount += count;
            SetTexture(part->GetTexture(screen), screen);
            SetMaterial(part->GetColor(), part->GetOpacity() * model->GetModelOpacity());
            U32 length = part->GetVertexRangeLength();
            const RenderVertex *from = current + part->GetVertexStartingIndex();
            if (toNext != 0.0f) {
                const RenderVertex *next = VerticesOf(model->GetVertexArray(model->GetGraphicsNextFrame()))
                    + part->GetVertexStartingIndex();
                mVertices.assign(from, from + length);
                for (U32 j = 0; j < length; j++) {
                    RenderVertex &vertex = mVertices[j];
                    vertex.mX = toCurrent * from[j].mX + toNext * next[j].mX;
                    vertex.mY = toCurrent * from[j].mY + toNext * next[j].mY;
                    vertex.mZ = toCurrent * from[j].mZ + toNext * next[j].mZ;
                    vertex.mNormalX = toCurrent * from[j].mNormalX + toNext * next[j].mNormalX;
                    vertex.mNormalY = toCurrent * from[j].mNormalY + toNext * next[j].mNormalY;
                    vertex.mNormalZ = toCurrent * from[j].mNormalZ + toNext * next[j].mNormalZ;
                }
                from = mVertices.data();
            }
            Submit(screen, kRenderTriangles, from, length, polygons->GetIndices() + part->GetPolygonStartingIndex(lod) * 3,
                   count * 3);
        }
    }
    S32 result = keseOK;
    for (U32 i = 0; i < model->GetSubModelCount() && result == keseOK; i++)
        result = DrawModelHierarchy(model->GetSubModel(i), screen, lodScale, orthographic);
    sTransformStack.pop_back();
    return result;
}

S32 RenderRasterizer::Draw(GEPolygonArray &polygons, U32 polygonCount, GEVertexArray &vertices, U32 vertexCount,
                           GETexture *texture, U32 screen, bool)
{
    if (gRenderDevice == NULL)
        return keseOK;
    mDrawingAccess->Enter();
    Set3DMode(screen);
    mState.mWorld = MatrixOf(GETransformation());
    SetTexture(texture, screen);
    Submit(screen, kRenderTriangles, VerticesOf(&vertices), vertexCount, ((RenderPolygons &)polygons).GetIndices(),
           polygonCount * 3);
    mScreens[screen]->mScenePolyCount += polygonCount;
    mDrawingAccess->Leave();
    return keseOK;
}

// Each point has the length, in textures, of the line from it to the next one; position is where in the texture the
// first one is.
S32 RenderRasterizer::Draw3DLine(std::vector<std::pair<GE3DPoint, float> > &points, GETexture *texture, float position,
                                 U32 screen, bool orthographic)
{
    if (gRenderDevice == NULL)
        return keseOK;
    GEViewport *viewport = mScreens[screen];
    GE3DPoint seen;
    SetCameraSpace(screen, orthographic);
    SetTexture(texture, screen);
    SetMaterial(GEColor(1.0f, 1.0f, 1.0f), 1.0f);
    SetShadingColorSource(kShadingColorMaterial, screen);
    mVertices.clear();
    for (U32 i = 1; i < points.size(); i++) {
        viewport->GetCameraInverse().Apply(points[i - 1].first, seen);
        mVertices.push_back(VertexAt(seen, kRed, 0.0f, position));
        position += points[i - 1].second;
        viewport->GetCameraInverse().Apply(points[i].first, seen);
        mVertices.push_back(VertexAt(seen, kRed, 0.0f, position));
        if (position <= -1.0f)
            position = ceilf(position) - position;
        else if (position > 1.0f)
            position -= floorf(position);
    }
    Submit(screen, kRenderLines, mVertices.data(), (U32)mVertices.size());
    return keseOK;
}

// --- the ground and the water

// The points that the camera sees, into its space. With isUnchanged, the camera and the ground are as in the last
// call, and only the water moves, and the ground under it, which seems to.
void RenderRasterizer::TransformToCamera(GETerrainMesh &mesh, GEViewport &viewport, float time, bool isUnchanged, bool)
{
    U32 width, height, left, bottom;
    if (gRenderDevice == NULL || mesh.GetNumVisibleTileRows() == 0)
        return;
    if (isUnchanged && (mWaterRipple1 == 0.0f || mesh.GetVisibileWaterTilePercentage() == 0.0f))
        return;
    mWaterPhase += time * mWaterRipple1;
    mesh.GetTerrainVisibleBottomLeftIndices(left, bottom);
    mesh.GetTerrainVisibleTileDimensions(width, height);
    const GETransformation &inverse = viewport.GetCameraInverse();
    for (U32 row = 0; row < height + 2; row++) {
        for (U32 column = 0; column < width + 2; column++) {
            if (!mesh.GetTerrainPointVisibilityArray()[column][row])
                continue;
            float x = (float)(left + column);
            float y = (float)(bottom + row);
            float z = mesh.GetZ(left + column, bottom + row);
            float wave = (float)sin(y * x + mWaterPhase);
            if (!isUnchanged || z < kRipplingDepth)
                inverse.Apply(GE3DPoint(x, y, z < kRipplingDepth ? z - wave * mWaterRipple3 : z),
                              mesh.GetTerrainRenderVertexArray()[column][row].mPoint);
            if (mesh.GetWaterPointVisibilityArray()[column][row])
                inverse.Apply(GE3DPoint(x, y, z < 0.0f ? wave * mWaterRipple2 : (wave - 1.0f) * mWaterRipple2 * 0.5f),
                              mesh.GetWaterRenderVertexArray()[column][row].mPoint);
        }
    }
    if (!isUnchanged) {
        for (U32 i = 0; i < mesh.GetEdgeWorldPoints().size(); i++)
            inverse.Apply(mesh.GetEdgeWorldPoints()[i], mesh.GetEdgeRenderVertices()[i]->mPoint);
    }
}

// The ambient light and that of the directional ones, limited to white.
static GEColor LightOn(const GEVector &normal, const GEColor &ambient, const RenderLight *lights)
{
    GEColor sum = ambient;
    for (U32 i = 0; i < kRenderLights; i++) {
        const RenderLight &light = lights[i];
        if (!light.mIsOn || !light.mIsDirectional)
            continue;
        float amount = normal.GetX() * light.mToLight[0] + normal.GetY() * light.mToLight[1] + normal.GetZ() * light.mToLight[2];
        if (amount > 0.0f) {
            sum.SetRed(sum.GetRed() + light.mColor[0] * amount);
            sum.SetGreen(sum.GetGreen() + light.mColor[1] * amount);
            sum.SetBlue(sum.GetBlue() + light.mColor[2] * amount);
        }
    }
    sum.Normalize();
    return sum;
}

static GEColor Times(const GEColor &first, const GEColor &second)
{
    return GEColor(first.GetRed() * second.GetRed(), first.GetGreen() * second.GetGreen(), first.GetBlue() * second.GetBlue());
}

// Point lights don't light the ground, and the water is lit as if it were flat.
void RenderRasterizer::Light(GETerrainMesh &mesh, U32)
{
    U32 width, height, left, bottom;
    if (gRenderDevice == NULL || mesh.GetNumVisibleTileRows() == 0)
        return;
    GEColor onWater = LightOn(GEVector(0.0f, 0.0f, 1.0f), mComputedAmbientColor, mState.mLights);
    mesh.GetTerrainVisibleBottomLeftIndices(left, bottom);
    mesh.GetTerrainVisibleTileDimensions(width, height);
    for (U32 row = 0; row < height + 2; row++) {
        for (U32 column = 0; column < width + 2; column++) {
            U32 x = left + column;
            U32 y = bottom + row;
            if (!mesh.GetTerrainPointVisibilityArray()[column][row])
                continue;
            mesh.GetTerrainRenderVertexArray()[column][row].mColor =
                Times(mesh.GetVertexColor(x, y), LightOn(*mesh.GetVertexNormal(x, y), mComputedAmbientColor, mState.mLights));
            if (mesh.GetWaterPointVisibilityArray()[column][row])
                mesh.GetWaterRenderVertexArray()[column][row].mColor = Times(mesh.GetWaterColor(x, y), onWater);
        }
    }
}

void RenderRasterizer::DrawMaterial(std::vector<GETerrainMesh::GETMPolygon *> &polygons, U32 screen)
{
    mVertices.clear();
    for (U32 i = 0; i < polygons.size(); i++) {
        const GETerrainMesh::GETMPolygon &polygon = *polygons[i];
        for (U32 j = 0; j < 3; j++) {
            const GETerrainMesh::GETMRenderVertex &vertex = *polygon.mVertices[j];
            float seen = vertex.mSeenAs != NULL ? vertex.mSeenAs->mVisibility : vertex.mVisibility;
            if (polygon.mOpacity[j] == kHidesUnseen) {
                mVertices.push_back(VertexAt(vertex.mPoint, Pack(0.0f, 0.0f, 0.0f, 1.0f - seen)));
                continue;
            }
            mVertices.push_back(VertexAt(vertex.mPoint, Pack(vertex.mColor.GetRed() * seen, vertex.mColor.GetGreen() * seen,
                                                            vertex.mColor.GetBlue() * seen, polygon.mOpacity[j]),
                                         polygon.mCoordinates[j].GetU(), polygon.mCoordinates[j].GetV()));
        }
    }
    mScreens[screen]->mScenePolyCount += (U32)polygons.size();
    Submit(screen, kRenderTriangles, mVertices.data(), (U32)mVertices.size());
}

S32 RenderRasterizer::Draw(GETerrainMesh &mesh, U32 screen, bool orthographic)
{
    if (gRenderDevice == NULL)
        return keseOK;
    SetCameraSpace(screen, orthographic);
    if (mesh.GetNumVisibleTileRows() != 0) {
        // each texture over the ones before it, as the mesh's tiles are made for
        std::map<GETexture *, U32 BY_TEXTURE> &map = mesh.GetTerrainMaterialMap();
        for (std::map<GETexture *, U32 BY_TEXTURE>::iterator each = map.begin(); each != map.end(); ++each) {
            SetTexture(each->first, screen);
            // what isn't seen of space is dark, and behind everything: the cliffs go down into it
            U32 zBuffer = GetZBuffer(screen);
            bool isSpace = each->first == NULL && mesh.GetIsSpaceMap();
            if (isSpace)
                SetZBuffer(kZBufferTest, screen);
            DrawMaterial(mesh.GetTerrainMaterialList()[each->second].mPolygons, screen);
            if (isSpace)
                SetZBuffer(zBuffer, screen);
        }
        mHasViewportChanged = true;
        return keseOK;
    }
    const GEViewport *viewport = mScreens[screen];
    const GETransformation &camera = viewport->GetCamera();
    GEVector forward, right;
    camera.Apply(GEVector(0.0f, 1.0f, 0.0f), forward);
    forward.SetZ(0.0f);
    forward.Normalize();
    camera.Apply(GEVector(1.0f, 0.0f, 0.0f), right);
    right.SetZ(0.0f);
    right.Normalize();
    float distances[3] = { 0.0f, kEmptyNear, (float)(viewport->GetRearClippingDistance() * sqrt(2.0)) };
    GE3DPoint corners[6];
    for (U32 i = 0; i < 6; i++) {
        float aside = i & 1 ? kEmptyHalfWidth : -kEmptyHalfWidth;
        viewport->GetCameraInverse().Apply(GE3DPoint(camera.GetX() + forward.GetX() * distances[i / 2] + right.GetX() * aside,
                                                     camera.GetY() + forward.GetY() * distances[i / 2] + right.GetY() * aside,
                                                     0.0f), corners[i]);
    }
    static const U32 kCorners[12] = { 2, 3, 0, 3, 1, 0, 4, 5, 2, 5, 3, 2 };
    SetTexture(NULL, screen);
    mVertices.clear();
    for (U32 i = 0; i < 12; i++)
        mVertices.push_back(VertexAt(corners[kCorners[i]], kBlack));
    mScreens[screen]->mScenePolyCount += 4;
    Submit(screen, kRenderTriangles, mVertices.data(), 12);
    return keseOK;
}

S32 RenderRasterizer::DrawWater(GETerrainMesh &mesh, U32 screen, bool orthographic)
{
    if (gRenderDevice == NULL || mesh.GetNumVisibleTileRows() == 0)
        return keseOK;
    SetCameraSpace(screen, orthographic);
    GETransformation fromView(false);
    mScreens[screen]->GetCamera().Apply(Exchange(), fromView);
    mState.mFromView = MatrixOf(fromView);
    mState.mSeconds = (float)(TMGetTime() % 1000000) * 0.001f;
    mState.mIsWater = gLook.mHasWaves && !orthographic;
    for (U32 i = 0; i < mesh.GetWaterMaterialList().size(); i++) {
        SetTexture(mesh.GetWaterMaterialList()[i].mTexture, screen);
        DrawMaterial(mesh.GetWaterMaterialList()[i].mPolygons, screen);
    }
    mState.mIsWater = false;
    mHasViewportChanged = true;
    return keseOK;
}

// Lines from point to point, over the water where there is some.
S32 RenderRasterizer::DrawGridLines(GETerrainMesh &mesh, std::vector<GEGridLine<S32> > &lines, GETexture *texture,
                                    float position, U32 screen, bool orthographic)
{
    U32 width, height, left, bottom;
    if (gRenderDevice == NULL || mesh.GetNumVisibleTileRows() == 0)
        return keseOK;
    SetCameraSpace(screen, orthographic);
    SetTexture(texture, screen);
    SetMaterial(GEColor(1.0f, 1.0f, 1.0f), 1.0f);
    SetShadingColorSource(kShadingColorMaterial, screen);
    mesh.GetTerrainVisibleBottomLeftIndices(left, bottom);
    mesh.GetTerrainVisibleTileDimensions(width, height);
    mVertices.clear();
    for (U32 i = 0; i < lines.size(); i++) {
        U32 x[2] = { (U32)lines[i].mStart.GetX(), (U32)lines[i].mEnd.GetX() };
        U32 y[2] = { (U32)lines[i].mStart.GetY(), (U32)lines[i].mEnd.GetY() };
        bool isSeen = true;
        for (U32 j = 0; j < 2; j++)
            isSeen = isSeen && x[j] - left <= width && y[j] - bottom <= height
                && mesh.GetTerrainPointVisibilityArray()[x[j] - left][y[j] - bottom];
        for (U32 j = 0; j < 2 && isSeen; j++) {
            GE3DPoint seen;
            float z = mesh.GetZ(x[j], y[j]);
            mScreens[screen]->GetCameraInverse().Apply(GE3DPoint((float)x[j], (float)y[j], z >= 0.0f ? z : 0.0f), seen);
            mVertices.push_back(VertexAt(seen, kRed, 0.0f, position + j));
        }
    }
    Submit(screen, kRenderLines, mVertices.data(), (U32)mVertices.size());
    return keseOK;
}

S32 RenderRasterizer::DrawTerrainGrid(GETerrainMesh &mesh, U32 screen, bool orthographic)
{
    U32 width, height;
    if (gRenderDevice == NULL || mesh.GetNumVisibleTileRows() == 0)
        return keseOK;
    SetCameraSpace(screen, orthographic);
    mesh.GetTerrainVisibleTileDimensions(width, height);
    const auto &isSeen = mesh.GetTerrainPointVisibilityArray();
    const auto &points = mesh.GetTerrainRenderVertexArray();
    mVertices.clear();
    for (U32 y = 0; y <= height; y++) {
        for (U32 x = 0; x <= width; x++) {
            if (!isSeen[x][y] || !isSeen[x + 1][y] || !isSeen[x][y + 1])
                continue;
            mVertices.push_back(VertexAt(points[x][y].mPoint, kRed));
            mVertices.push_back(VertexAt(points[x][y + 1].mPoint, kRed));
            mVertices.push_back(VertexAt(points[x][y].mPoint, kRed));
            mVertices.push_back(VertexAt(points[x + 1][y].mPoint, kRed));
        }
    }
    Submit(screen, kRenderLines, mVertices.data(), (U32)mVertices.size());
    return keseOK;
}

// The whole tiles of the area that the camera sees.
S32 RenderRasterizer::DrawTerrainHighlight(GETerrainMesh &mesh, const U2DRectangle<S32> &area, U32 screen,
                                           bool orthographic, const GEColor &color, float opacity)
{
    U32 width, height, left, bottom;
    if (gRenderDevice == NULL || mesh.GetNumVisibleTileRows() == 0)
        return keseOK;
    U32 highlight = Pack(color.GetRed(), color.GetGreen(), color.GetBlue(), opacity);
    SetTexture(NULL, screen);
    SetCameraSpace(screen, orthographic);
    mesh.GetTerrainVisibleBottomLeftIndices(left, bottom);
    mesh.GetTerrainVisibleTileDimensions(width, height);
    const auto &isSeen = mesh.GetTerrainPointVisibilityArray();
    const auto &points = mesh.GetTerrainRenderVertexArray();
    mVertices.clear();
    for (S32 y = area.GetTop(); y <= area.GetBottom(); y++) {
        for (S32 x = area.GetLeft(); x <= area.GetRight(); x++) {
            U32 column = (U32)x - left;
            U32 row = (U32)y - bottom;
            if (!mesh.GetIsValidTile(x, y) || column > width || row > height || !isSeen[column][row]
                || !isSeen[column + 1][row] || !isSeen[column][row + 1] || !isSeen[column + 1][row + 1])
                continue;
            static const U32 kCorners[6][2] = { { 0, 0 }, { 0, 1 }, { 1, 0 }, { 0, 1 }, { 1, 1 }, { 1, 0 } };
            for (U32 i = 0; i < 6; i++)
                mVertices.push_back(VertexAt(points[column + kCorners[i][0]][row + kCorners[i][1]].mPoint, highlight));
        }
    }
    Submit(screen, kRenderTriangles, mVertices.data(), (U32)mVertices.size());
    return keseOK;
}
