#include "GETerrainMesh.h"

#include "FSFile.h"
#include "GETexture.h"
#include "GETextureSet.h"
#include "GETransformation.h"
#include "GEViewport.h"
#include "TMTimer.h"
#include "U2DConvexHull.h"
#include "U2DFractal.h"
#include "URandom.h"
#include "UString.h"
#include "../common/Fixes.h"

#include <float.h>
#include <limits.h>

const UString GETerrainMesh::sPlayableWidthID("GETerrainMesh-PlayableWidth");
const UString GETerrainMesh::sPlayableHeightID("GETerrainMesh-PlayableHeight");
const UString GETerrainMesh::sTextureSetID("GETerrainMesh-TextureSet");
const UString GETerrainMesh::sWaterInfoID("GETerrainMesh-WaterInfo");
const UString GETerrainMesh::sZID("GETerrainMesh-Z-ID");
const UString GETerrainMesh::sFractalSeedID("GETerrainMesh-FractalSeed");
const UString GETerrainMesh::sColorLookupID("GETerrainMesh-ColorLookup");

static const float kFractalRoughness = 10.5f;

void GETerrainMesh::GETMPointRow::DeallocateInternalData()
{
    delete[] mPoints;
    mPoints = 0;
    mStart = 0;
    mLength = 0;
}

void GETerrainMesh::GETMPointRow::Initialize(U32 first, U32 last, GEVector *normal)
{
    mStart = first;
    mLength = last - first + 1;
    mPoints = new GETMPoint[mLength];
    for (U32 i = 0; i < mLength; i++)
        mPoints[i].mNormal = normal;
}

void GETerrainMesh::GETMTileRow::DeallocateInternalData()
{
    delete[] mTiles;
    mTiles = 0;
    mStart = 0;
    mLength = 0;
}

void GETerrainMesh::GETMTileRow::Initialize(U32 first, U32 last)
{
    mStart = first;
    mLength = last - first + 1;
    mTiles = new GETMTile[mLength];
}

GETerrainMesh::GETerrainMesh()
{
    mVisibleWaterTilePercentage = 0.0f;
    mPointRows = 0;
    mTileRows = 0;
    mPointRowCount = 0;
    mTileRowCount = 0;
    mWaterFrame = 0;
    mGlobalWaterSetID = 0;
    mWaterColorSetID = 0;
    mWaterFrameTime = 80;
    mInverseWaterDepth = 1.0f / -1.4f;
    mMinimumZ = FLT_MAX;
    mMaximumZ = -FLT_MAX;
    mFractalSeed = TMGetTime();
    mFractal = new U2DFractal(64, 0.0f, 10.5f, mFractalSeed);
}

GETerrainMesh::GETMRenderVertex::GETMRenderVertex()
{
}

GETerrainMesh::~GETerrainMesh()
{
    std::map<GETexture *, U32 BY_TEXTURE>::iterator at;
    U32 i;
    for (i = 0; i < mTextureSets.size(); i++)
        delete mTextureSets[i];
    for (i = 0; i < mEdgeRenderVertices.size(); i++)
        delete mEdgeRenderVertices[i];
    delete[] mPointRows;
    delete[] mTileRows;
    delete mFractal;
    for (at = mTerrainMaterialMap.begin(); at != mTerrainMaterialMap.end(); ++at) {
        if ((*at).first != 0)
            (*at).first->Dereference();
    }
}

void GETerrainMesh::ComputeShorelines(U32 x, U32 y)
{
#ifdef PORT
    if (GetIsSpaceTile(x, y)) {
        ComputeSpaceEdges(x, y);
        return;
    }
#endif
    if (GetIsWaterTile(x, y)) {
        U32 info = kWater;
        if (GetIsValidTile(x - 1, y + 1) && !GetIsWaterTile(x - 1, y + 1))
            info |= kShoreTopLeft;
        if (GetIsValidTile(x + 1, y + 1) && !GetIsWaterTile(x + 1, y + 1))
            info |= kShoreTopRight;
        if (GetIsValidTile(x - 1, y - 1) && !GetIsWaterTile(x - 1, y - 1))
            info |= kShoreBottomLeft;
        if (GetIsValidTile(x + 1, y - 1) && !GetIsWaterTile(x + 1, y - 1))
            info |= kShoreBottomRight;
        if (GetIsValidTile(x, y + 1) && !GetIsWaterTile(x, y + 1))
            info |= kShoreTopLeft | kShoreTopRight;
        if (GetIsValidTile(x + 1, y) && !GetIsWaterTile(x + 1, y))
            info |= kShoreTopRight | kShoreBottomRight;
        if (GetIsValidTile(x, y - 1) && !GetIsWaterTile(x, y - 1))
            info |= kShoreBottomLeft | kShoreBottomRight;
        if (GetIsValidTile(x - 1, y) && !GetIsWaterTile(x - 1, y))
            info |= kShoreBottomLeft | kShoreTopLeft;
        SetWaterInfo(x, y, info);
    }
}

void GETerrainMesh::ComputeVertexNormal(U32 x, U32 y)
{
    GEVector normal;
    GETMPointRow &row = mPointRows[y];
    GETMPointRow &above = mPointRows[y + 1];
    KEPT z = row.mPoints[x - row.mStart].mZ;
    // the height on one side less the one on the other: along the two diagonals
    // and the two axes
    float falling;
    float rising;
    float vertical;
    U32 index;
    if (y + 1 < mPointRowCount) {
        index = x - above.mStart;
        falling = index - 1 < above.mLength ? above.mPoints[index - 1].mZ : z;
        vertical = index < above.mLength ? above.mPoints[index].mZ : z;
        rising = index + 1 < above.mLength ? above.mPoints[index + 1].mZ : z;
    } else {
        falling = z;
        vertical = z;
        rising = z;
    }
    if (y - 1 < mPointRowCount) {
        GETMPointRow &below = mPointRows[y - 1];
        index = x - below.mStart;
        if (index - 1 < below.mLength)
            rising = below.mPoints[index - 1].mZ - rising;
        else
            rising = z - rising;
        if (index < below.mLength)
            vertical = below.mPoints[index].mZ - vertical;
        else
            vertical = z - vertical;
        if (index + 1 < below.mLength)
            falling -= below.mPoints[index + 1].mZ;
        else
            falling -= z;
    } else {
        falling -= z;
        vertical = z - vertical;
        rising = z - rising;
    }
    index = x - row.mStart;
    float left = index - 1 < row.mLength ? row.mPoints[index - 1].mZ : z;
    KEPT horizontal;
    if (index + 1 < row.mLength)
        horizontal = left - row.mPoints[index + 1].mZ;
    else
        horizontal = left - z;
    falling *= 0.70710677f;
    rising *= 0.70710677f;
    normal.SetX(horizontal + rising + falling);
    normal.SetY(rising + vertical - falling);
    normal.SetZ(5.0f);
    row.mPoints[x - row.mStart].mNormal = normal.GetQuantizedVersion();
}

void GETerrainMesh::CreateFlatMesh(S32 width, S32 height)
{
    GEVector up(0.0f, 0.0f, 1.0f);
    GEVector *normal = up.GetQuantizedVersion();
    U32 first = height - 1;
    U32 last = height;
    bool isGrowingLeft = true;
    bool isGrowingRight = true;
    U32 firstAtEdge = 0;
    U32 lastAtEdge = 0;
    delete[] mPointRows;
    delete[] mTileRows;
    mPlayableWidth = width;
    mPlayableHeight = height;
    U32 rows = width + height;
    mTileRowCount = rows;
    mLeftEdge = height - 1;
    mTopEdge = height;
    mRightEdge = rows + width - 1;
    mBottomEdge = height;
    mTileRows = new GETMTileRow[mTileRowCount];
    U32 i;
    for (i = 0; i < mTileRowCount; i++) {
        mTileRows[i].Initialize(first, last);
        if (isGrowingLeft) {
            if (first != 0)
                first--;
            else
                isGrowingLeft = false;
        } else
            first++;
        if (isGrowingRight) {
            if (last != mTileRowCount - 1)
                last++;
            else
                isGrowingRight = false;
        } else
            last--;
    }
    first = height - 1;
    mPointRowCount = rows + 1;
    height++;
    isGrowingLeft = true;
    isGrowingRight = true;
    mPointRows = new GETMPointRow[mPointRowCount];
    for (i = 0; i < mPointRowCount; i++) {
        mPointRows[i].Initialize(first, height, normal);
        if (isGrowingLeft) {
            if (first != 0)
                first--;
            else if (++firstAtEdge == 2)
                isGrowingLeft = false;
        } else
            first++;
        if (isGrowingRight) {
            if (height != mPointRowCount - 1)
                height++;
            else if (++lastAtEdge == 2)
                isGrowingRight = false;
        } else
            height--;
    }
    InitializePlanes();
    mMinimumZ = 0.0f;
    mMaximumZ = 0.0f;
#ifdef PORT
    mSpaceTileCount = 0;
#endif
}

void GETerrainMesh::CreateNewEdgeVertex(S32 x, S32 y, float z)
{
    GE3DPoint point((KEPT)x, (KEPT)y, z);
    mEdgeWorldPoints.push_back(point);
    GETMRenderVertex *vertex = new GETMRenderVertex;
    vertex->mColor.SetRed(0.0f);
    vertex->mColor.SetGreen(0.0f);
    vertex->mColor.SetBlue(0.0f);
    vertex->mVisibility = 1.0f;
    vertex->mClipFlags = 0x3f;
    mEdgeRenderVertices.push_back(vertex);
}

void GETerrainMesh::DefineNewEdgePolygon(U32 firstVertex, U32 first, U32 second, U32 third, GETMPolygon *&polygon)
{
    polygon->mVertices[0] = mEdgeRenderVertices[firstVertex + first];
    polygon->mVertices[1] = mEdgeRenderVertices[firstVertex + second];
    polygon->mVertices[2] = mEdgeRenderVertices[firstVertex + third];
    polygon->mOpacity[0] = 1.0f;
    polygon->mOpacity[1] = 1.0f;
    polygon->mOpacity[2] = 1.0f;
    mTerrainMaterials[0].mPolygons.push_back(polygon);
    polygon++;
    mVisiblePolyCount++;
}

// Whether the camera may see a part of a line, in its own space (our name)
static bool IsLineInView(const GEViewport &viewport, const GE3DPoint &start, const GE3DPoint &end)
{
    if (viewport.GetFrontClippingDistance() > start.GetY() && viewport.GetFrontClippingDistance() > end.GetY())
        return false;
    if (viewport.GetRearClippingDistance() < start.GetY() && viewport.GetRearClippingDistance() < end.GetY())
        return false;
    if (!viewport.GetLeftPlane().IsPointOnOrAbovePlane(start) && !viewport.GetLeftPlane().IsPointOnOrAbovePlane(end))
        return false;
    if (!viewport.GetRightPlane().IsPointOnOrAbovePlane(start) && !viewport.GetRightPlane().IsPointOnOrAbovePlane(end))
        return false;
    if (!viewport.GetTopPlane().IsPointOnOrAbovePlane(start) && !viewport.GetTopPlane().IsPointOnOrAbovePlane(end))
        return false;
    if (!viewport.GetBottomPlane().IsPointOnOrAbovePlane(start) && !viewport.GetBottomPlane().IsPointOnOrAbovePlane(end))
        return false;
    return true;
}

// Whether the camera may see the ground beyond the back edge, from a point of
// it on (our name)
static bool IsBackEdgeInView(const GEViewport &viewport, const GETerrainMesh &mesh, S32 x, S32 y, S32 distance)
{
    GE3DPoint cameraStart;
    GE3DPoint cameraEnd;
    GE3DPoint start;
    GE3DPoint end;
    if (!mesh.GetIsValidPoint(x, y))
        return false;
    start.SetX((KEPT)x);
    start.SetY((KEPT)y);
    start.SetZ(0.0f);
    end.SetX((KEPT)(x + distance));
    end.SetY((KEPT)(y - distance));
    end.SetZ(0.0f);
    viewport.GetCameraInverse().Apply(start, cameraStart);
    viewport.GetCameraInverse().Apply(end, cameraEnd);
    return IsLineInView(viewport, cameraStart, cameraEnd);
}

void GETerrainMesh::GenerateBackEdgePolygons(const GEViewport &viewport, U2DPoint<S32> (&ends)[2],
                                             GETMPolygon *&polygon, U32 &firstVertex)
{
    GE3DPoint origin;
    GEVector direction;
    GE3DLine line;
    float at;
    float distance;
    viewport.GetCamera().GetPosition(origin);
    mBackPlane.GetNormal().Scale(-1.0f, direction);
    line.Define(origin, direction);
    if (line.Intersects(mBackPlane, at) && at > 0.0f)
        distance = viewport.GetRearClippingDistance() - at + 1.0f;
    else
        distance = viewport.GetRearClippingDistance();
    S32 length = UMFloor(distance);
    while (IsBackEdgeInView(viewport, *this, ends[0].GetX() - 1, ends[0].GetY() - 1, length)) {
        ends[0].SetX(ends[0].GetX() - 1);
        ends[0].SetY(ends[0].GetY() - 1);
    }
    if (GetIsValidTile(ends[0].GetX() - 1, ends[0].GetY() - 1)) {
        ends[0].SetX(ends[0].GetX() - 1);
        ends[0].SetY(ends[0].GetY() - 1);
    }
    while (IsBackEdgeInView(viewport, *this, ends[1].GetX() + 1, ends[1].GetY() + 1, length)) {
        ends[1].SetX(ends[1].GetX() + 1);
        ends[1].SetY(ends[1].GetY() + 1);
    }
    if (GetIsValidTile(ends[1].GetX() + 1, ends[1].GetY() + 1)) {
        ends[1].SetX(ends[1].GetX() + 1);
        ends[1].SetY(ends[1].GetY() + 1);
    }
    S32 x = ends[0].GetX();
    S32 y = ends[0].GetY();
    for (; x <= ends[1].GetX(); x++, y++) {
        GETMPointRow &row = mPointRows[y];
        CreateNewEdgeVertex(x, y, row.mPoints[x - row.mStart].mZ);
        CreateNewEdgeVertex(x + 5, y - 5, 0.0f);
        CreateNewEdgeVertex(x + length, y - length, 0.0f);
        if (x != ends[0].GetX()) {
            DefineNewEdgePolygon(firstVertex, 0, 4, 1, polygon);
            DefineNewEdgePolygon(firstVertex, 0, 3, 4, polygon);
            DefineNewEdgePolygon(firstVertex, 1, 5, 2, polygon);
            DefineNewEdgePolygon(firstVertex, 1, 4, 5, polygon);
            firstVertex += 3;
        }
    }
    firstVertex += 3;
}

void GETerrainMesh::GenerateCornerBackLeftPolygons(const GEViewport &viewport, U2DPoint<S32> (&backEnds)[2],
                                                       bool isBackVisible, U2DPoint<S32> (&leftEnds)[2], bool isLeftVisible,
                                                       GETMPolygon *&polygon, U32 &firstVertex)
{
    GEVector direction;
    GE3DLine line;
    GE3DPoint origin(viewport.GetCamera().GetPosition());
    float at;
    float distance;
    mBackPlane.GetNormal().Scale(-1.0f, direction);
    line.Define(origin, direction);
    if (line.Intersects(mBackPlane, at) && at > 0.0f)
        distance = viewport.GetRearClippingDistance() - at + 1.0f;
    else
        distance = viewport.GetRearClippingDistance();
    S32 backLength = UMFloor(distance);
    mLeftPlane.GetNormal().Scale(-1.0f, direction);
    line.Define(origin, direction);
    if (line.Intersects(mLeftPlane, at) && at > 0.0f)
        distance = viewport.GetRearClippingDistance() - at + 1.0f;
    else
        distance = viewport.GetRearClippingDistance();
    S32 leftLength = UMFloor(distance);
    if (isBackVisible && !isLeftVisible) {
        if (!GetIsValidTile(backEnds[0].GetX() - 1, backEnds[0].GetY() - 1)) {
            S32 x = backEnds[0].GetX();
            S32 y = backEnds[0].GetY();
            GETMPointRow &row = mPointRows[y];
            float z = row.mPoints[x - row.mStart].mZ;
            CreateNewEdgeVertex(x, y, z);
            CreateNewEdgeVertex(x + 5, y - 5, 0.0f);
            CreateNewEdgeVertex(x + backLength, y - backLength, 0.0f);
            x -= 1000;
            y -= 1000;
            CreateNewEdgeVertex(x, y, z);
            CreateNewEdgeVertex(x + 5, y - 5, 0.0f);
            CreateNewEdgeVertex(x + backLength, y - backLength, 0.0f);
            DefineNewEdgePolygon(firstVertex, 0, 4, 1, polygon);
            DefineNewEdgePolygon(firstVertex, 0, 3, 4, polygon);
            DefineNewEdgePolygon(firstVertex, 1, 4, 5, polygon);
            DefineNewEdgePolygon(firstVertex, 1, 5, 2, polygon);
            firstVertex += 6;
        }
    } else if (!isBackVisible && isLeftVisible) {
        if (!GetIsValidTile(leftEnds[1].GetX() + 1, leftEnds[1].GetY() - 1)) {
            S32 x = leftEnds[1].GetX();
            S32 y = leftEnds[1].GetY();
            GETMPointRow &row = mPointRows[y];
            float z = row.mPoints[x - row.mStart].mZ;
            CreateNewEdgeVertex(x, y, z);
            CreateNewEdgeVertex(x - 5, y - 5, 0.0f);
            CreateNewEdgeVertex(x - leftLength, y - leftLength, 0.0f);
            x += 1000;
            y -= 1000;
            CreateNewEdgeVertex(x, y, z);
            CreateNewEdgeVertex(x - 5, y - 5, 0.0f);
            CreateNewEdgeVertex(x - leftLength, y - leftLength, 0.0f);
            DefineNewEdgePolygon(firstVertex, 0, 4, 1, polygon);
            DefineNewEdgePolygon(firstVertex, 0, 3, 4, polygon);
            DefineNewEdgePolygon(firstVertex, 1, 4, 5, polygon);
            DefineNewEdgePolygon(firstVertex, 1, 5, 2, polygon);
            firstVertex += 6;
        }
    } else if (isBackVisible && isLeftVisible) {
        S32 x = backEnds[0].GetX();
        S32 y = backEnds[0].GetY();
        CreateNewEdgeVertex(x, y, GetZ(x, y));
        CreateNewEdgeVertex(x - 5, y - 5, 0.0f);
        CreateNewEdgeVertex(x, y - 7, 0.0f);
        CreateNewEdgeVertex(x + 5, y - 5, 0.0f);
        CreateNewEdgeVertex(x - leftLength, y - leftLength, 0.0f);
        x += backLength;
        y -= backLength;
        CreateNewEdgeVertex(x - leftLength, y - leftLength, 0.0f);
        CreateNewEdgeVertex(x, y, 0.0f);
        DefineNewEdgePolygon(firstVertex, 0, 2, 1, polygon);
        DefineNewEdgePolygon(firstVertex, 0, 3, 2, polygon);
        DefineNewEdgePolygon(firstVertex, 1, 2, 4, polygon);
        DefineNewEdgePolygon(firstVertex, 2, 3, 6, polygon);
        DefineNewEdgePolygon(firstVertex, 2, 6, 4, polygon);
        DefineNewEdgePolygon(firstVertex, 4, 6, 5, polygon);
        firstVertex += 7;
    }
}

void GETerrainMesh::GenerateCornerBackRightPolygons(const GEViewport &viewport, U2DPoint<S32> (&backEnds)[2],
                                                        bool isBackVisible, U2DPoint<S32> (&rightEnds)[2], bool isRightVisible,
                                                        GETMPolygon *&polygon, U32 &firstVertex)
{
    GEVector direction;
    GE3DLine line;
    GE3DPoint origin(viewport.GetCamera().GetPosition());
    float at;
    float distance;
    mBackPlane.GetNormal().Scale(-1.0f, direction);
    line.Define(origin, direction);
    if (line.Intersects(mBackPlane, at) && at > 0.0f)
        distance = viewport.GetRearClippingDistance() - at + 1.0f;
    else
        distance = viewport.GetRearClippingDistance();
    S32 backLength = UMFloor(distance);
    mRightPlane.GetNormal().Scale(-1.0f, direction);
    line.Define(origin, direction);
    if (line.Intersects(mRightPlane, at) && at > 0.0f)
        distance = viewport.GetRearClippingDistance() - at + 1.0f;
    else
        distance = viewport.GetRearClippingDistance();
    S32 rightLength = UMFloor(distance);
    float z;
    if (isBackVisible && !isRightVisible) {
        if (!GetIsValidTile(backEnds[1].GetX() + 1, backEnds[1].GetY() + 1)) {
            S32 x = backEnds[1].GetX();
            S32 y = backEnds[1].GetY();
            GETMPointRow &row = mPointRows[y];
            z = row.mPoints[x - row.mStart].mZ;
            CreateNewEdgeVertex(x, y, z);
            CreateNewEdgeVertex(x + 5, y - 5, 0.0f);
            CreateNewEdgeVertex(x + backLength, y - backLength, 0.0f);
            x += 1000;
            y += 1000;
            CreateNewEdgeVertex(x, y, z);
            CreateNewEdgeVertex(x + 5, y - 5, 0.0f);
            CreateNewEdgeVertex(x + backLength, y - backLength, 0.0f);
            DefineNewEdgePolygon(firstVertex, 0, 4, 1, polygon);
            DefineNewEdgePolygon(firstVertex, 0, 3, 4, polygon);
            DefineNewEdgePolygon(firstVertex, 1, 4, 5, polygon);
            DefineNewEdgePolygon(firstVertex, 1, 5, 2, polygon);
            firstVertex += 6;
        }
    } else if (!isBackVisible && isRightVisible) {
        if (!GetIsValidTile(rightEnds[1].GetX() + 1, rightEnds[1].GetY() - 1)) {
            S32 x = rightEnds[1].GetX();
            S32 y = rightEnds[1].GetY();
            GETMPointRow &row = mPointRows[y];
            z = row.mPoints[x - row.mStart].mZ;
            CreateNewEdgeVertex(x, y, z);
            CreateNewEdgeVertex(x + 5, y + 5, 0.0f);
            CreateNewEdgeVertex(x + rightLength, y + rightLength, 0.0f);
            x += 1000;
            y -= 1000;
            CreateNewEdgeVertex(x, y, z);
            CreateNewEdgeVertex(x + 5, y + 5, 0.0f);
            CreateNewEdgeVertex(x + rightLength, y + rightLength, 0.0f);
            DefineNewEdgePolygon(firstVertex, 0, 4, 1, polygon);
            DefineNewEdgePolygon(firstVertex, 0, 3, 4, polygon);
            DefineNewEdgePolygon(firstVertex, 1, 4, 5, polygon);
            DefineNewEdgePolygon(firstVertex, 1, 5, 2, polygon);
            firstVertex += 6;
        }
    } else if (isBackVisible && isRightVisible) {
        S32 x = backEnds[1].GetX();
        S32 y = backEnds[1].GetY();
        CreateNewEdgeVertex(x, y, GetZ(x, y));
        CreateNewEdgeVertex(x + 5, y + 5, 0.0f);
        CreateNewEdgeVertex(x + 7, y, 0.0f);
        CreateNewEdgeVertex(x + 5, y - 5, 0.0f);
        CreateNewEdgeVertex(x + rightLength, y + rightLength, 0.0f);
        x += backLength;
        y -= backLength;
        CreateNewEdgeVertex(x + rightLength, y + rightLength, 0.0f);
        CreateNewEdgeVertex(x, y, 0.0f);
        DefineNewEdgePolygon(firstVertex, 0, 2, 1, polygon);
        DefineNewEdgePolygon(firstVertex, 0, 3, 2, polygon);
        DefineNewEdgePolygon(firstVertex, 1, 2, 4, polygon);
        DefineNewEdgePolygon(firstVertex, 2, 3, 6, polygon);
        DefineNewEdgePolygon(firstVertex, 2, 6, 4, polygon);
        DefineNewEdgePolygon(firstVertex, 4, 6, 5, polygon);
        firstVertex += 7;
    }
}

void GETerrainMesh::GenerateCornerFrontLeftPolygons(const GEViewport &viewport, U2DPoint<S32> (&frontEnds)[2],
                                                        bool isFrontVisible, U2DPoint<S32> (&leftEnds)[2], bool isLeftVisible,
                                                        GETMPolygon *&polygon, U32 &firstVertex)
{
    GEVector direction;
    GE3DLine line;
    GE3DPoint origin(viewport.GetCamera().GetPosition());
    float at;
    float distance;
    mFrontPlane.GetNormal().Scale(-1.0f, direction);
    line.Define(origin, direction);
    if (line.Intersects(mFrontPlane, at) && at > 0.0f)
        distance = viewport.GetRearClippingDistance() - at + 1.0f;
    else
        distance = viewport.GetRearClippingDistance();
    S32 frontLength = UMFloor(distance);
    mLeftPlane.GetNormal().Scale(-1.0f, direction);
    line.Define(origin, direction);
    if (line.Intersects(mLeftPlane, at) && at > 0.0f)
        distance = viewport.GetRearClippingDistance() - at + 1.0f;
    else
        distance = viewport.GetRearClippingDistance();
    S32 leftLength = UMFloor(distance);
    if (isFrontVisible && !isLeftVisible) {
        if (!GetIsValidTile(frontEnds[0].GetX() - 1, frontEnds[0].GetY() - 1)) {
            S32 x = frontEnds[0].GetX();
            S32 y = frontEnds[0].GetY();
            GETMPointRow &row = mPointRows[y];
            float z = row.mPoints[x - row.mStart].mZ;
            CreateNewEdgeVertex(x, y, z);
            CreateNewEdgeVertex(x - 5, y + 5, 0.0f);
            CreateNewEdgeVertex(x - frontLength, y + frontLength, 0.0f);
            x -= 1000;
            y -= 1000;
            CreateNewEdgeVertex(x, y, z);
            CreateNewEdgeVertex(x - 5, y + 5, 0.0f);
            CreateNewEdgeVertex(x - frontLength, y + frontLength, 0.0f);
            DefineNewEdgePolygon(firstVertex, 0, 4, 1, polygon);
            DefineNewEdgePolygon(firstVertex, 0, 3, 4, polygon);
            DefineNewEdgePolygon(firstVertex, 1, 4, 5, polygon);
            DefineNewEdgePolygon(firstVertex, 1, 5, 2, polygon);
            firstVertex += 6;
        }
    } else if (!isFrontVisible && isLeftVisible) {
        if (!GetIsValidTile(leftEnds[0].GetX() - 1, leftEnds[0].GetY() + 1)) {
            S32 x = leftEnds[0].GetX();
            S32 y = leftEnds[0].GetY();
            GETMPointRow &row = mPointRows[y];
            float z = row.mPoints[x - row.mStart].mZ;
            CreateNewEdgeVertex(x, y, z);
            CreateNewEdgeVertex(x - 5, y - 5, 0.0f);
            CreateNewEdgeVertex(x - leftLength, y - leftLength, 0.0f);
            x -= 1000;
            y += 1000;
            CreateNewEdgeVertex(x, y, z);
            CreateNewEdgeVertex(x - 5, y - 5, 0.0f);
            CreateNewEdgeVertex(x - leftLength, y - leftLength, 0.0f);
            DefineNewEdgePolygon(firstVertex, 0, 4, 1, polygon);
            DefineNewEdgePolygon(firstVertex, 0, 3, 4, polygon);
            DefineNewEdgePolygon(firstVertex, 1, 4, 5, polygon);
            DefineNewEdgePolygon(firstVertex, 1, 5, 2, polygon);
            firstVertex += 6;
        }
    } else if (isFrontVisible && isLeftVisible) {
        S32 x = frontEnds[0].GetX();
        S32 y = frontEnds[0].GetY();
        CreateNewEdgeVertex(x, y, GetZ(x, y));
        CreateNewEdgeVertex(x - 5, y + 5, 0.0f);
        CreateNewEdgeVertex(x - 7, y, 0.0f);
        CreateNewEdgeVertex(x - 5, y - 5, 0.0f);
        CreateNewEdgeVertex(x - frontLength, y + frontLength, 0.0f);
        x -= leftLength;
        y -= leftLength;
        CreateNewEdgeVertex(x - frontLength, y + frontLength, 0.0f);
        CreateNewEdgeVertex(x, y, 0.0f);
        DefineNewEdgePolygon(firstVertex, 0, 2, 1, polygon);
        DefineNewEdgePolygon(firstVertex, 0, 3, 2, polygon);
        DefineNewEdgePolygon(firstVertex, 1, 2, 4, polygon);
        DefineNewEdgePolygon(firstVertex, 2, 3, 6, polygon);
        DefineNewEdgePolygon(firstVertex, 2, 6, 4, polygon);
        DefineNewEdgePolygon(firstVertex, 4, 6, 5, polygon);
        firstVertex += 7;
    }
}

void GETerrainMesh::GenerateCornerFrontRightPolygons(const GEViewport &viewport, U2DPoint<S32> (&frontEnds)[2],
                                                         bool isFrontVisible, U2DPoint<S32> (&rightEnds)[2], bool isRightVisible,
                                                         GETMPolygon *&polygon, U32 &firstVertex)
{
    GEVector direction;
    GE3DLine line;
    GE3DPoint origin(viewport.GetCamera().GetPosition());
    float at;
    float distance;
    mFrontPlane.GetNormal().Scale(-1.0f, direction);
    line.Define(origin, direction);
    if (line.Intersects(mFrontPlane, at) && at > 0.0f)
        distance = viewport.GetRearClippingDistance() - at + 1.0f;
    else
        distance = viewport.GetRearClippingDistance();
    S32 frontLength = UMFloor(distance);
    mRightPlane.GetNormal().Scale(-1.0f, direction);
    line.Define(origin, direction);
    if (line.Intersects(mRightPlane, at) && at > 0.0f)
        distance = viewport.GetRearClippingDistance() - at + 1.0f;
    else
        distance = viewport.GetRearClippingDistance();
    S32 rightLength = UMFloor(distance);
    if (isFrontVisible && !isRightVisible) {
        if (!GetIsValidTile(frontEnds[1].GetX() + 1, frontEnds[1].GetY() + 1)) {
            S32 x = frontEnds[1].GetX();
            S32 y = frontEnds[1].GetY();
            GETMPointRow &row = mPointRows[y];
            float z = row.mPoints[x - row.mStart].mZ;
            CreateNewEdgeVertex(x, y, z);
            CreateNewEdgeVertex(x - 5, y + 5, 0.0f);
            CreateNewEdgeVertex(x - frontLength, y + frontLength, 0.0f);
            x += 1000;
            y += 1000;
            CreateNewEdgeVertex(x, y, z);
            CreateNewEdgeVertex(x - 5, y + 5, 0.0f);
            CreateNewEdgeVertex(x - frontLength, y + frontLength, 0.0f);
            DefineNewEdgePolygon(firstVertex, 0, 4, 1, polygon);
            DefineNewEdgePolygon(firstVertex, 0, 3, 4, polygon);
            DefineNewEdgePolygon(firstVertex, 1, 4, 5, polygon);
            DefineNewEdgePolygon(firstVertex, 1, 5, 2, polygon);
            firstVertex += 6;
        }
    } else if (!isFrontVisible && isRightVisible) {
        if (!GetIsValidTile(rightEnds[0].GetX() - 1, rightEnds[0].GetY() + 1)) {
            S32 x = rightEnds[0].GetX();
            S32 y = rightEnds[0].GetY();
            GETMPointRow &row = mPointRows[y];
            float z = row.mPoints[x - row.mStart].mZ;
            CreateNewEdgeVertex(x, y, z);
            CreateNewEdgeVertex(x + 5, y + 5, 0.0f);
            CreateNewEdgeVertex(x + rightLength, y + rightLength, 0.0f);
            x -= 1000;
            y += 1000;
            CreateNewEdgeVertex(x, y, z);
            CreateNewEdgeVertex(x + 5, y + 5, 0.0f);
            CreateNewEdgeVertex(x + rightLength, y + rightLength, 0.0f);
            DefineNewEdgePolygon(firstVertex, 0, 4, 1, polygon);
            DefineNewEdgePolygon(firstVertex, 0, 3, 4, polygon);
            DefineNewEdgePolygon(firstVertex, 1, 4, 5, polygon);
            DefineNewEdgePolygon(firstVertex, 1, 5, 2, polygon);
            firstVertex += 6;
        }
    } else if (isFrontVisible && isRightVisible) {
        S32 x = frontEnds[1].GetX();
        S32 y = frontEnds[1].GetY();
        CreateNewEdgeVertex(x, y, GetZ(x, y));
        CreateNewEdgeVertex(x - 5, y + 5, 0.0f);
        CreateNewEdgeVertex(x, y + 7, 0.0f);
        CreateNewEdgeVertex(x + 5, y + 5, 0.0f);
        CreateNewEdgeVertex(x - frontLength, y + frontLength, 0.0f);
        x += rightLength;
        y += rightLength;
        CreateNewEdgeVertex(x - frontLength, y + frontLength, 0.0f);
        CreateNewEdgeVertex(x, y, 0.0f);
        DefineNewEdgePolygon(firstVertex, 0, 2, 1, polygon);
        DefineNewEdgePolygon(firstVertex, 0, 3, 2, polygon);
        DefineNewEdgePolygon(firstVertex, 1, 2, 4, polygon);
        DefineNewEdgePolygon(firstVertex, 2, 3, 6, polygon);
        DefineNewEdgePolygon(firstVertex, 2, 6, 4, polygon);
        DefineNewEdgePolygon(firstVertex, 4, 6, 5, polygon);
        firstVertex += 7;
    }
}

// Whether the camera may see the ground beyond the front edge, from a point of
// it on (our name)
static bool IsFrontEdgeInView(const GEViewport &viewport, const GETerrainMesh &mesh, S32 x, S32 y, S32 distance)
{
    GE3DPoint cameraStart;
    GE3DPoint cameraEnd;
    GE3DPoint start;
    GE3DPoint end;
    if (!mesh.GetIsValidPoint(x, y))
        return false;
    start.SetX((KEPT)x);
    start.SetY((KEPT)y);
    start.SetZ(0.0f);
    end.SetX((KEPT)(x - distance));
    end.SetY((KEPT)(y + distance));
    end.SetZ(0.0f);
    viewport.GetCameraInverse().Apply(start, cameraStart);
    viewport.GetCameraInverse().Apply(end, cameraEnd);
    return IsLineInView(viewport, cameraStart, cameraEnd);
}

void GETerrainMesh::GenerateFrontEdgePolygons(const GEViewport &viewport, U2DPoint<S32> (&ends)[2],
                                              GETMPolygon *&polygon, U32 &firstVertex)
{
    GE3DPoint origin;
    GEVector direction;
    GE3DLine line;
    float at;
    float distance;
    viewport.GetCamera().GetPosition(origin);
    mFrontPlane.GetNormal().Scale(-1.0f, direction);
    line.Define(origin, direction);
    if (line.Intersects(mFrontPlane, at) && at > 0.0f)
        distance = viewport.GetRearClippingDistance() - at + 1.0f;
    else
        distance = viewport.GetRearClippingDistance();
    S32 length = UMFloor(distance);
    while (IsFrontEdgeInView(viewport, *this, ends[0].GetX() - 1, ends[0].GetY() - 1, length)) {
        ends[0].SetX(ends[0].GetX() - 1);
        ends[0].SetY(ends[0].GetY() - 1);
    }
    if (GetIsValidTile(ends[0].GetX() - 1, ends[0].GetY() - 1)) {
        ends[0].SetX(ends[0].GetX() - 1);
        ends[0].SetY(ends[0].GetY() - 1);
    }
    while (IsFrontEdgeInView(viewport, *this, ends[1].GetX() + 1, ends[1].GetY() + 1, length)) {
        ends[1].SetX(ends[1].GetX() + 1);
        ends[1].SetY(ends[1].GetY() + 1);
    }
    if (GetIsValidTile(ends[1].GetX() + 1, ends[1].GetY() + 1)) {
        ends[1].SetX(ends[1].GetX() + 1);
        ends[1].SetY(ends[1].GetY() + 1);
    }
    S32 x = ends[0].GetX();
    S32 y = ends[0].GetY();
    for (; x <= ends[1].GetX(); x++, y++) {
        GETMPointRow &row = mPointRows[y];
        CreateNewEdgeVertex(x, y, row.mPoints[x - row.mStart].mZ);
        CreateNewEdgeVertex(x - 5, y + 5, 0.0f);
        CreateNewEdgeVertex(x - length, y + length, 0.0f);
        if (x != ends[0].GetX()) {
            DefineNewEdgePolygon(firstVertex, 0, 1, 4, polygon);
            DefineNewEdgePolygon(firstVertex, 0, 4, 3, polygon);
            DefineNewEdgePolygon(firstVertex, 1, 2, 5, polygon);
            DefineNewEdgePolygon(firstVertex, 1, 5, 4, polygon);
            firstVertex += 3;
        }
    }
    firstVertex += 3;
}

// Whether the camera may see the ground beyond the left edge, from a point of
// it on (our name)
static bool IsLeftEdgeInView(const GEViewport &viewport, const GETerrainMesh &mesh, S32 x, S32 y, S32 distance)
{
    GE3DPoint cameraStart;
    GE3DPoint cameraEnd;
    GE3DPoint start;
    GE3DPoint end;
    if (!mesh.GetIsValidPoint(x, y))
        return false;
    start.SetX((KEPT)x);
    start.SetY((KEPT)y);
    start.SetZ(0.0f);
    end.SetX((KEPT)(x - distance));
    end.SetY((KEPT)(y - distance));
    end.SetZ(0.0f);
    viewport.GetCameraInverse().Apply(start, cameraStart);
    viewport.GetCameraInverse().Apply(end, cameraEnd);
    return IsLineInView(viewport, cameraStart, cameraEnd);
}

void GETerrainMesh::GenerateLeftEdgePolygons(const GEViewport &viewport, U2DPoint<S32> (&ends)[2],
                                             GETMPolygon *&polygon, U32 &firstVertex)
{
    GE3DPoint origin;
    GEVector direction;
    GE3DLine line;
    float at;
    float distance;
    viewport.GetCamera().GetPosition(origin);
    mLeftPlane.GetNormal().Scale(-1.0f, direction);
    line.Define(origin, direction);
    if (line.Intersects(mLeftPlane, at) && at > 0.0f)
        distance = viewport.GetRearClippingDistance() - at + 1.0f;
    else
        distance = viewport.GetRearClippingDistance();
    S32 length = UMFloor(distance);
    while (IsLeftEdgeInView(viewport, *this, ends[0].GetX() - 1, ends[0].GetY() + 1, length)) {
        ends[0].SetX(ends[0].GetX() - 1);
        ends[0].SetY(ends[0].GetY() + 1);
    }
    if (GetIsValidTile(ends[0].GetX() - 1, ends[0].GetY() + 1)) {
        ends[0].SetX(ends[0].GetX() - 1);
        ends[0].SetY(ends[0].GetY() + 1);
    }
    while (IsLeftEdgeInView(viewport, *this, ends[1].GetX() + 1, ends[1].GetY() - 1, length)) {
        ends[1].SetX(ends[1].GetX() + 1);
        ends[1].SetY(ends[1].GetY() - 1);
    }
    if (GetIsValidTile(ends[1].GetX() + 1, ends[1].GetY() - 1)) {
        ends[1].SetX(ends[1].GetX() + 1);
        ends[1].SetY(ends[1].GetY() - 1);
    }
    S32 x = ends[0].GetX();
    S32 y = ends[0].GetY();
    for (; x <= ends[1].GetX(); x++, y--) {
        GETMPointRow &row = mPointRows[y];
        CreateNewEdgeVertex(x, y, row.mPoints[x - row.mStart].mZ);
        CreateNewEdgeVertex(x - 5, y - 5, 0.0f);
        CreateNewEdgeVertex(x - length, y - length, 0.0f);
        if (x != ends[0].GetX()) {
            DefineNewEdgePolygon(firstVertex, 0, 4, 1, polygon);
            DefineNewEdgePolygon(firstVertex, 0, 3, 4, polygon);
            DefineNewEdgePolygon(firstVertex, 1, 5, 2, polygon);
            DefineNewEdgePolygon(firstVertex, 1, 4, 5, polygon);
            firstVertex += 3;
        }
    }
    firstVertex += 3;
}

// Whether the camera may see the ground beyond the right edge, from a point of
// it on (our name)
static bool IsRightEdgeInView(const GEViewport &viewport, const GETerrainMesh &mesh, S32 x, S32 y, S32 distance)
{
    GE3DPoint cameraStart;
    GE3DPoint cameraEnd;
    GE3DPoint start;
    GE3DPoint end;
    if (!mesh.GetIsValidPoint(x, y))
        return false;
    start.SetX((KEPT)x);
    start.SetY((KEPT)y);
    start.SetZ(0.0f);
    end.SetX((KEPT)(x + distance));
    end.SetY((KEPT)(y + distance));
    end.SetZ(0.0f);
    viewport.GetCameraInverse().Apply(start, cameraStart);
    viewport.GetCameraInverse().Apply(end, cameraEnd);
    return IsLineInView(viewport, cameraStart, cameraEnd);
}

void GETerrainMesh::GenerateRightEdgePolygons(const GEViewport &viewport, U2DPoint<S32> (&ends)[2],
                                              GETMPolygon *&polygon, U32 &firstVertex)
{
    GE3DPoint origin;
    GEVector direction;
    GE3DLine line;
    float at;
    float distance;
    viewport.GetCamera().GetPosition(origin);
    mRightPlane.GetNormal().Scale(-1.0f, direction);
    line.Define(origin, direction);
    if (line.Intersects(mRightPlane, at) && at > 0.0f)
        distance = viewport.GetRearClippingDistance() - at + 1.0f;
    else
        distance = viewport.GetRearClippingDistance();
    S32 length = UMFloor(distance);
    while (IsRightEdgeInView(viewport, *this, ends[0].GetX() - 1, ends[0].GetY() + 1, length)) {
        ends[0].SetX(ends[0].GetX() - 1);
        ends[0].SetY(ends[0].GetY() + 1);
    }
    if (GetIsValidTile(ends[0].GetX() - 1, ends[0].GetY() + 1)) {
        ends[0].SetX(ends[0].GetX() - 1);
        ends[0].SetY(ends[0].GetY() + 1);
    }
    while (IsRightEdgeInView(viewport, *this, ends[1].GetX() + 1, ends[1].GetY() - 1, length)) {
        ends[1].SetX(ends[1].GetX() + 1);
        ends[1].SetY(ends[1].GetY() - 1);
    }
    if (GetIsValidTile(ends[1].GetX() + 1, ends[1].GetY() - 1)) {
        ends[1].SetX(ends[1].GetX() + 1);
        ends[1].SetY(ends[1].GetY() - 1);
    }
    S32 x = ends[0].GetX();
    S32 y = ends[0].GetY();
    for (; x <= ends[1].GetX(); x++, y--) {
        GETMPointRow &row = mPointRows[y];
        CreateNewEdgeVertex(x, y, row.mPoints[x - row.mStart].mZ);
        CreateNewEdgeVertex(x + 5, y + 5, 0.0f);
        CreateNewEdgeVertex(x + length, y + length, 0.0f);
        if (x != ends[0].GetX()) {
            DefineNewEdgePolygon(firstVertex, 0, 1, 4, polygon);
            DefineNewEdgePolygon(firstVertex, 0, 4, 3, polygon);
            DefineNewEdgePolygon(firstVertex, 1, 2, 5, polygon);
            DefineNewEdgePolygon(firstVertex, 1, 5, 4, polygon);
            firstVertex += 3;
        }
    }
    firstVertex += 3;
}

void GETerrainMesh::GetMeshNormal(float x, float y, GEVector &normal) const
{
    U32 left = UMFloorUnsigned(x);
    U32 bottom = UMFloorUnsigned(y);
    KEPT across = x - left;
    float up = y - bottom;
    const GETMPointRow *rows = &mPointRows[bottom];
    const GEVector *bottomLeft = rows[0].mPoints[left - rows[0].mStart].mNormal;
    const GEVector *bottomRight = rows[0].mPoints[left - rows[0].mStart + 1].mNormal;
    const GEVector *topLeft = rows[1].mPoints[left - rows[1].mStart].mNormal;
    const GEVector *topRight = rows[1].mPoints[left - rows[1].mStart + 1].mNormal;
    GEVector below(bottomLeft->GetX() * (1.0f - across) + bottomRight->GetX() * across,
                   bottomLeft->GetY() * (1.0f - across) + bottomRight->GetY() * across,
                   bottomLeft->GetZ() * (1.0f - across) + bottomRight->GetZ() * across);
    GEVector above(topLeft->GetX() * (1.0f - across) + topRight->GetX() * across,
                   topLeft->GetY() * (1.0f - across) + topRight->GetY() * across,
                   topLeft->GetZ() * (1.0f - across) + topRight->GetZ() * across);
    normal.SetX(below.GetX() * (1.0f - up) + above.GetX() * up);
    normal.SetY(below.GetY() * (1.0f - up) + above.GetY() * up);
#ifdef PORT
    // the last one isn't stored
    normal.SetZ(below.GetZ() * (1.0f - up) + (topLeft->GetZ() * (1.0f - across) + topRight->GetZ() * across) * up);
#else
    normal.SetZ(below.GetZ() * (1.0f - up) + above.GetZ() * up);
#endif
}

// Each tile is two triangles, divided from the bottom left to the top right.
// The simulation stands on this.
KEPT GETerrainMesh::GetMeshZ(float x, float y) const
{
    U32 left = UMFloorUnsigned(x);
    U32 bottom = UMFloorUnsigned(y);
    KEPT across = x - left;
    KEPT up = y - bottom;
    float rest = 1.0f - across;
    const GETMPointRow *rows = &mPointRows[bottom];
    float bottomLeft = rows[0].mPoints[left - rows[0].mStart].mZ;
    KEPT bottomRight = rows[0].mPoints[left - rows[0].mStart + 1].mZ;
    float topRight = rows[1].mPoints[left - rows[1].mStart + 1].mZ;
#ifdef PORT
    float diagonal = topRight * across + bottomLeft * rest;     // before the two are stored
#endif
    bottomLeft *= rest;
    topRight *= across;
#ifndef PORT
    float diagonal = bottomLeft + topRight;         // on it, above x
#endif
    if (up >= across) {
        KEPT at = (up - across) / rest;
        return (rows[1].mPoints[left - rows[1].mStart].mZ * rest + topRight) * at + (1.0f - at) * diagonal;
    }
    KEPT at = up / across;
    bottomRight = bottomRight * across + bottomLeft;
    return bottomRight * (1.0f - at) + at * diagonal;
}

// Where a line comes onto the map, or crosses the level of the water
void GETerrainMesh::GetClosestTile(const GE3DLine &line, S32 &x, S32 &y) const
{
    bool isFound = false;
    GE3DPoint point;
    float at;
    if (line.Intersects(mLeftPlane, at) && at >= 0.0f && at <= 1.0f) {
        line.GetPointAt(at, point);
        isFound = GetIsValidTile(UMFloorUnsigned(point.GetX()), UMFloorUnsigned(point.GetY()));
    } else if (line.Intersects(mRightPlane, at) && at >= 0.0f && at <= 1.0f) {
        line.GetPointAt(at, point);
        isFound = GetIsValidTile(UMFloorUnsigned(point.GetX()), UMFloorUnsigned(point.GetY()));
    }
    if (line.Intersects(mFrontPlane, at) && at >= 0.0f && at <= 1.0f && !isFound) {
        line.GetPointAt(at, point);
        isFound = GetIsValidTile(UMFloorUnsigned(point.GetX()), UMFloorUnsigned(point.GetY()));
    } else if (line.Intersects(mBackPlane, at) && at >= 0.0f && at <= 1.0f && !isFound) {
        line.GetPointAt(at, point);
        isFound = GetIsValidTile(UMFloorUnsigned(point.GetX()), UMFloorUnsigned(point.GetY()));
    }
    if (isFound) {
        x = UMFloor(point.GetX());
        y = UMFloor(point.GetY());
    } else {
        if (!line.SolveForZ(0.0f, at, point))
            point = line.GetStart();
        GetClosestTile(point, x, y);
    }
}

void GETerrainMesh::GetClosestTile(const GE3DPoint &point, S32 &x, S32 &y) const
{
    GE3DPoint closest(point);
    GE3DLine line;
    float at;
    if (mLeftPlane.IsPointOnOrBelowPlane(closest)) {
        line.Define(closest, mLeftPlane.GetNormal());
        line.Intersects(mLeftPlane, at);
        line.GetPointAt(at, closest);
        closest.SetX(closest.GetX() + 0.001f);
        closest.SetY(closest.GetY() + 0.001f);
    } else if (mRightPlane.IsPointOnOrBelowPlane(closest)) {
        line.Define(closest, mRightPlane.GetNormal());
        line.Intersects(mRightPlane, at);
        line.GetPointAt(at, closest);
        closest.SetX(closest.GetX() - 0.001f);
        closest.SetY(closest.GetY() - 0.001f);
    }
    if (mFrontPlane.IsPointOnOrBelowPlane(closest)) {
        line.Define(closest, mFrontPlane.GetNormal());
        line.Intersects(mFrontPlane, at);
        line.GetPointAt(at, closest);
        closest.SetX(closest.GetX() + 0.001f);
        closest.SetY(closest.GetY() - 0.001f);
    } else if (mBackPlane.IsPointOnOrBelowPlane(closest)) {
        line.Define(closest, mBackPlane.GetNormal());
        line.Intersects(mBackPlane, at);
        line.GetPointAt(at, closest);
        closest.SetX(closest.GetX() - 0.001f);
        closest.SetY(closest.GetY() + 0.001f);
    }
    x = UMFloor(closest.GetX());
    y = UMFloor(closest.GetY());
}

void GETerrainMesh::InitializePlanes()
{
    GE3DPoint point;
    GEVector normal;
    point.SetX(mTileRows[mTileRowCount - 1].mStart + 1.0f);
    point.SetY((KEPT)mTileRowCount);
    normal.SetX(1.0f);
    normal.SetY(-1.0f);
    normal.Normalize();
    mFrontPlane.Define(point, normal);
    point.SetX(mTileRows[0].mStart + 1.0f);
    point.SetY(0.0f);
    normal.SetX(-1.0f);
    normal.SetY(1.0f);
    normal.Normalize();
    mBackPlane.Define(point, normal);
    point.SetX(mTileRows[0].mStart + 1.0f);
    point.SetY(0.0f);
    normal.SetX(1.0f);
    normal.SetY(1.0f);
    normal.Normalize();
    mLeftPlane.Define(point, normal);
    point.SetX(mTileRows[mTileRowCount - 1].mStart + 1.0f);
    point.SetY((KEPT)mTileRowCount);
    normal.SetX(-1.0f);
    normal.SetY(-1.0f);
    normal.Normalize();
    mRightPlane.Define(point, normal);
}

// From tile to tile under the line, to its end at most
bool GETerrainMesh::Intersects(const GE3DLine &line, float &at) const
{
    GE3DLine edge(GE3DPoint(0.0f, 0.0f, 0.0f), GEVector(0.0f, 1.0f, 0.0f));     // the one it leaves a tile by
    GE3DPoint end;
    bool isFound = false;
    GE3DPoint start;
    start = line.GetStart();
    S32 startX = UMFloor(start.GetX());
    S32 startY = UMFloor(start.GetY());
    line.GetPointAt(1.0f, end);
    S32 endX = UMFloor(end.GetX());
    S32 endY = UMFloor(end.GetY());
    S32 width = UMAbs(endX - startX);
    S32 height = UMAbs(endY - startY);
    S32 stepX;
    S32 stepY;
    float edgeOffset;
    if (line.GetDirection().GetX() >= 0.0f) {
        stepX = 1;
        edgeOffset = 1.0f;
    } else {
        stepX = -1;
        edgeOffset = 0.0f;
    }
    if (line.GetDirection().GetY() >= 0.0f)
        stepY = 1;
    else
        stepY = -1;
    S32 x = startX;
    S32 y = startY;
    float lineAt;
    float edgeAt;
    while (true) {
        if (DoesLineIntersectTile(line, x, y, at)) {
            if (at <= 1.0f)
                isFound = true;
            break;
        }
        S32 doneX = UMAbs(x - startX);
        S32 doneY = UMAbs(y - startY);
        if (doneX > width || doneY > height)
            break;
        edge.SetStart(GE3DPoint(x + edgeOffset, (KEPT)y, 0.0f));
        if (line.IntersectsIn2D(edge, lineAt, edgeAt) && edgeAt >= -1e-5f && edgeAt <= 1.0001f)
            x += stepX;
        else
            y += stepY;
    }
    return isFound;
}

void GETerrainMesh::AddDenormalizedPointToList(const GEViewport &viewport, GE3DPoint &point,
                                               std::vector<U2DPoint<float> > &points, bool orthographic)
{
    GE3DPoint nearest;
    GE3DPoint farthest;
    U2DPoint<float> flat;
    point.SetZ(0.0f);
    if (!orthographic) {
        viewport.DenormalizePerspectivePoint(point, viewport.GetFrontClippingDistance(), nearest);
        point.SetZ(1.0f);
        viewport.DenormalizePerspectivePoint(point, viewport.GetRearClippingDistance(), farthest);
    } else {
        viewport.DenormalizeOrthographicPoint(point, nearest);
        point.SetZ(1.0f);
        viewport.DenormalizeOrthographicPoint(point, farthest);
    }
    flat.SetXY(nearest.GetX(), nearest.GetY());
    points.push_back(flat);
    flat.SetXY(farthest.GetX(), farthest.GetY());
    points.push_back(flat);
}

S32 GETerrainMesh::RegisterColorSet(std::vector<U32> &colors, U32 &id)
{
    id = mColorSets.size();
    mColorSets.push_back(colors);
    return 0;
}

S32 GETerrainMesh::RegisterTextureSet(GETextureSet *textures, U32 &id)
{
    id = mTextureSets.size();
    mTextureSets.push_back(textures);
    return 0;
}

void GETerrainMesh::SetColorFromColorTableIndex(U32 x, U32 y, unsigned char index)
{
    mPointRows[y].mPoints[x - mPointRows[y].mStart].mColorIndex = index;
}

void GETerrainMesh::SetColorSet(U32 x, U32 y, U32 colorSet)
{
    GETMPointRow &row = mPointRows[y];
    U32 count = mColorSets[colorSet].size();
    float value = mFractal->GetValue(x & 63, y & 63) * ((KEPT)count - 1.0f);
    S32 index = URound(value);
    row.mPoints[x - row.mStart].mColorIndex = (unsigned char)mColorSets[colorSet][index];
}

void GETerrainMesh::SetWaterColorSet(U32 x, U32 y)
{
    GETMPointRow &row = mPointRows[y];
    U32 index = (U32)(S32)((mColorSets[mWaterColorSetID].size() - 1)
                      * (mInverseWaterDepth * row.mPoints[x - row.mStart].mZ));
    if (index >= mColorSets[mWaterColorSetID].size())
        index = mColorSets[mWaterColorSetID].size() - 1;
    row.mPoints[x - row.mStart].mColorIndex = (unsigned char)mColorSets[mWaterColorSetID][index];
}

void GETerrainMesh::SetColorTable(std::vector<GEColor> &colors)
{
    U32 count = colors.size() > kTerrainColors ? kTerrainColors : colors.size();
    U32 i;
    for (i = 0; i < count; i++)
        mColorTable[i] = colors[i];
    for (; i < kTerrainColors; i++)
        mColorTable[i] = GEColor(1.0f, 1.0f, 1.0f);
}

void GETerrainMesh::SetGlobalWaterState(U32 textureSet, U32 colorSet, U32 frameTime, float depth)
{
    URandomIntegers random;
    GETMMaterial material;
    mGlobalWaterSetID = textureSet;
    mWaterColorSetID = colorSet;
    mInverseWaterDepth = 1.0f / depth;
    mWaterFrameTime = frameTime;
    GETextureSet *textures = mTextureSets.begin()[textureSet];
    U32 width = textures->GetNumTexturesInWidth();
    U32 height = textures->GetNumTexturesInHeight();
    mWaterMaterials.clear();
    for (U32 row = 0; row < width; row++) {
        for (U32 column = 0; column < height; column++) {
            material.mTexture = textures->GetTexture(row, column);
            mWaterMaterials.push_back(material);
        }
    }
    U32 i;
    U32 j;
    for (i = 0; i < kWaterPatternSize; i++) {
        for (j = 0; j < kWaterPatternSize; j++)
            mWaterPattern[i][j] = random.Generate(0, width * height - 1);
    }
    for (i = 0; i < mPointRowCount; i++) {
        for (j = 0; j < mPointRows[i].mLength; j++) {
            if (mPointRows[i].mPoints[j].mZ < 0.0f)
                SetWaterColorSet(mPointRows[i].mStart + j, i);
        }
    }
}

// Two other triangles than GetMeshZ's: divided from the top left to the bottom
// right
bool GETerrainMesh::DoesLineIntersectTile(const GE3DLine &line, U32 x, U32 y, float &at) const
{
    GE3DPlane plane;
    GEVector first;
    GEVector second;
    GEVector normal;
    GE3DPoint corner;
    GE3DPoint point;
    const GETMPointRow *rows = &mPointRows[y];
    float left = (KEPT)x;
    float bottom = (KEPT)y;
    bool result = false;
    if (GetIsValidTile(x, y)) {
        corner.SetX(left);
        corner.SetY(bottom);
        corner.SetZ(rows[0].mPoints[x - rows[0].mStart].mZ);
        GE3DPoint middle(left, bottom + 1.0f, rows[1].mPoints[x - rows[1].mStart].mZ);
#ifdef PORT
        // from the lower left to the upper right, as GetMeshZ: the original does it the other way
        GE3DPoint last(left + 1.0f, bottom, rows[0].mPoints[x - rows[0].mStart + 1].mZ);
        bool isFixed = IsFixed(kFixTilesAreDividedAlike);
        if (isFixed)
            last = GE3DPoint(left + 1.0f, bottom + 1.0f, rows[1].mPoints[x - rows[1].mStart + 1].mZ);
#else
        GE3DPoint last(left + 1.0f, bottom, rows[0].mPoints[x - rows[0].mStart + 1].mZ);
#endif
        for (U32 i = 0; i < 2; i++) {
            first.SetX(corner.GetX() - middle.GetX());
            first.SetY(corner.GetY() - middle.GetY());
            first.SetZ(corner.GetZ() - middle.GetZ());
            second.SetX(middle.GetX() - last.GetX());
            second.SetY(middle.GetY() - last.GetY());
            second.SetZ(middle.GetZ() - last.GetZ());
            second.CrossProduct(first, normal);
            plane.Define(corner, normal);
            result = line.Intersects(plane, at);
            if (result) {
                // the place as corner + s * (middle - corner) + ... in x and y
                line.GetPointAt(at, point);
#ifdef PORT
                // all of it is in registers but the two x and, for the last product, everything
                KEPT insideX = point.GetX() - corner.GetX();
                KEPT insideY = point.GetY() - corner.GetY();
                KEPT exactAcrossY = last.GetY() - middle.GetY();
                KEPT exactBesideY = corner.GetY() - middle.GetY();
#endif
                GEVector inside(point.GetX() - corner.GetX(), point.GetY() - corner.GetY(), 0.0f);
                GEVector across(last.GetX() - middle.GetX(), last.GetY() - middle.GetY(), 0.0f);
#ifdef PORT
                KEPT determinant = exactAcrossY * insideX - insideY * across.GetX();
#else
                float determinant = across.GetY() * inside.GetX() - inside.GetY() * across.GetX();
#endif
                if (determinant != 0.0f) {
                    float scale = 1.0f / determinant;
                    GEVector beside(corner.GetX() - middle.GetX(), corner.GetY() - middle.GetY(), 0.0f);
#ifdef PORT
                    KEPT along = (exactBesideY * insideX - insideY * beside.GetX()) * (1.0f / determinant);
#else
                    float along = (beside.GetY() * inside.GetX() - inside.GetY() * beside.GetX()) * scale;
#endif
                    KEPT beyond = (beside.GetY() * across.GetX() - across.GetY() * beside.GetX()) * scale;
                    if (beyond >= 0.99999f && along >= -1e-5f && along <= 1.0001f) {
                        result = true;
                        break;
                    }
                    result = false;
                } else {
                    if (corner != point)
                        result = false;
                    if (result)
                        break;
                }
            }
#ifdef PORT
            if (isFixed) {
                middle = last;
                last.SetX(left + 1.0f);
                last.SetY(bottom);
                last.SetZ(rows[0].mPoints[x - rows[0].mStart + 1].mZ);
                continue;
            }
#endif
            corner.SetX(left);
            corner.SetY(bottom + 1.0f);
            corner.SetZ(rows[1].mPoints[x - rows[1].mStart].mZ);
            middle.SetX(left + 1.0f);
            middle.SetY(bottom + 1.0f);
            middle.SetZ(rows[1].mPoints[x - rows[1].mStart + 1].mZ);
        }
    }
    return result;
}

// Each point of the ground is as bright as the four tiles around it are seen
void GETerrainMesh::UpdateFogOfWar(bool isAllVisible)
{
    U32 right = mVisibleLeft + mVisibleWidth + 2;
    U32 top = mVisibleBottom + mVisibleHeight + 2;
    KEPT waterPoints = 0.0f;
    if (mVisibleTileRows.size() == 0)
        return;
    U32 x;
    U32 y;
    U32 column;
    U32 line;
    if (!isAllVisible) {
        for (y = mVisibleBottom, line = 0; y < top; y++, line++) {
#ifndef PORT
            const GETMTile *below = mTileRows[y - 1].mTiles - mTileRows[y - 1].mStart;
            const GETMTile *row = mTileRows[y].mTiles - mTileRows[y].mStart;
#else
            // the map's edges have a row less, which isn't looked at below either
            const GETMTile *below = y > 0 && y <= mTileRowCount ? mTileRows[y - 1].mTiles - mTileRows[y - 1].mStart : NULL;
            const GETMTile *row = y < mTileRowCount ? mTileRows[y].mTiles - mTileRows[y].mStart : NULL;
#endif
            for (x = mVisibleLeft, column = 0; x < right; x++, column++) {
                if (mTerrainPointVisibility[column][line]) {
                    KEPT visibility;
                    if (GetIsValidTile(x - 1, y)) {
                        S32 count = row[x - 1].mReferenceCount;
                        if (count > 1)
                            visibility = 0.25f;
                        else if (count == 1)
                            visibility = 0.125f;
                        else
                            visibility = 0.0f;
                    } else
                        visibility = 0.0f;
                    if (GetIsValidTile(x, y)) {
                        S32 count = row[x].mReferenceCount;
                        if (count > 1)
                            visibility += 0.25f;
                        else if (count == 1)
                            visibility += 0.125f;
                    }
                    if (GetIsValidTile(x - 1, y - 1)) {
                        S32 count = below[x - 1].mReferenceCount;
                        if (count > 1)
                            visibility += 0.25f;
                        else if (count == 1)
                            visibility += 0.125f;
                    }
                    if (GetIsValidTile(x, y - 1)) {
                        S32 count = below[x].mReferenceCount;
                        if (count > 1)
                            visibility += 0.25f;
                        else if (count == 1)
                            visibility += 0.125f;
                    }
                    mTerrainVertices[column][line].mVisibility = visibility;
                    if (mWaterPointVisibility[column][line]) {
                        mWaterVertices[column][line].mVisibility = visibility;
                        waterPoints += visibility;
                    }
                }
            }
        }
    } else {
        for (y = mVisibleBottom, line = 0; y < top; y++, line++) {
            for (x = mVisibleLeft, column = 0; x < right; x++, column++) {
                if (mTerrainPointVisibility[column][line]) {
                    mTerrainVertices[column][line].mVisibility = 1.0f;
                    if (mWaterPointVisibility[column][line]) {
                        mWaterVertices[column][line].mVisibility = 1.0f;
                        waterPoints += 1.0f;
                    }
                }
            }
        }
    }
    if (mVisibleTileCount != 0)
        mVisibleWaterTilePercentage = waterPoints / mVisibleTileCount;
    else
        mVisibleWaterTilePercentage = 0.0f;
}

static U32 sElapsedWaterTime;                       // since the last frame of the water
static U32 sLastWaterTime;

void GETerrainMesh::UpdateWaterAnimation()
{
    U32 count = mWaterMaterials.size();
    GETextureSet *textures = mTextureSets[mGlobalWaterSetID];
    sElapsedWaterTime = TMGetTime() - sLastWaterTime;
    if (sElapsedWaterTime >= mWaterFrameTime) {
        U32 frames = sElapsedWaterTime / mWaterFrameTime;
        mWaterFrame = (mWaterFrame + frames) % count;
        sLastWaterTime += frames * mWaterFrameTime;
        for (U32 i = 0; i < count; i++)
            mWaterMaterials[i].mTexture = textures->GetTexture((mWaterFrame + i) % count, 1);
    }
}

// What the frame needs of the ground and the water. Each tile is drawn with its
// own texture and, faded in over it, with those of the three tiles to its left
// and below: as each one of these comes before it, only its points on their side
// are opaque. The texture with the lowest address goes first, and fully.
void GETerrainMesh::GetTileRowsInVolume(const std::vector<GE3DPoint> &points, std::vector<TileRow> &rows,
                                        U2DPoint<S32> &bottomLeft, U2DPoint<S32> &topRight)
{
    std::map<S32, std::pair<S32, S32> > hullRows;
    U2DConvexHull<float> hull;
    std::vector<U2DPoint<float> > corners;
    U2DPoint<float> corner;
    S32 count = mTileRowCount;
    S32 left = INT_MAX;
    S32 bottom = INT_MAX;
    std::map<S32, std::pair<S32, S32> >::iterator row;
    S32 right = INT_MIN;
    S32 top = INT_MIN;
    for (U32 i = 0; i < points.size(); i++) {
        corner.SetX(points[i].GetX());
        corner.SetY(points[i].GetY());
        corners.push_back(corner);
    }
    hull.SetPoints(corners, false);
    hull.GetTileRows(hullRows);
    for (row = hullRows.begin(); row != hullRows.end() && (*row).first < count; ++row) {
        S32 y = (*row).first;
        if (y >= 0) {
            S32 first = (*row).second.first;
            S32 last = (*row).second.second;
            S32 start = mTileRows[y].mStart;
            S32 end = mTileRows[y].mStart + mTileRows[y].mLength - 1;
            if (last >= start && first <= end) {
                if (first <= start)
                    first = start;
                if (last >= end)
                    last = end;
                rows.push_back(std::make_pair(y, std::make_pair(first, last)));
                if (left >= first)
                    left = first;
                if (right <= last)
                    right = last;
                if (bottom >= y)
                    bottom = y;
                if (top <= y)
                    top = y;
            }
        }
    }
    bottomLeft.SetXY(left, bottom);
    topRight.SetXY(right, top);
}

void GETerrainMesh::UpdateVisibleTerrain(const GETransformation &, GEViewport &viewport, U32, U32, U32, bool orthographic)
{
    std::vector<GE3DPoint> worldPoints;
    GE3DPoint unused;                               // it has two that nothing uses
    GE3DPoint alsoUnused;
    GETMMaterial newMaterial;
    GETextureCoordinate bottomLeft;
    GETextureCoordinate topLeft;
    GETextureCoordinate bottomRight;
    GETextureCoordinate topRight;
    GETextureCoordinate waterBottomLeft(0.0f, 1.0f);
    GETextureCoordinate waterTopLeft(0.0f, 0.0f);
    GETextureCoordinate waterBottomRight(1.0f, 1.0f);
    GETextureCoordinate waterTopRight(1.0f, 0.0f);
    U2DPoint<S32> lowest;
    U2DPoint<S32> highest;
    U2DPoint<S32> front[2];                         // the ends of what's visible of the map's edges
    U2DPoint<S32> back[2];
    U2DPoint<S32> left[2];
    U2DPoint<S32> right[2];
    GETextureSet *leftTextures = 0;
    GETextureSet *belowLeftTextures = 0;
    GETextureSet *belowTextures = 0;
    std::map<GETexture *, U32 BY_TEXTURE>::iterator found;
    U32 firstEdgeVertex = 0;
    bool isFrontVisible = false;
    bool isBackVisible = false;
    bool isLeftVisible = false;
    bool isRightVisible = false;

    memset(mTerrainPointVisibility, 0, sizeof mTerrainPointVisibility);
    memset(mWaterPointVisibility, 0, sizeof mWaterPointVisibility);
    mVisiblePolyCount = 0;
    mVisibleTileCount = 0;
    mVisibleTileRows.clear();
    viewport.GetFrustrumWorldPoints(worldPoints, orthographic);
    GetTileRowsInVolume(worldPoints, mVisibleTileRows, lowest, highest);
    mVisibleLeft = lowest.GetX();
    mVisibleBottom = lowest.GetY();
    mVisibleWidth = highest.GetX() - lowest.GetX();
    mVisibleHeight = highest.GetY() - lowest.GetY();

    for (found = mTerrainMaterialMap.begin(); found != mTerrainMaterialMap.end(); ++found) {
        if ((*found).first != 0)
            (*found).first->Dereference();
    }
    mTerrainMaterialMap.clear();
    mTerrainMaterials.clear();
    for (U32 i = 0; i < mWaterMaterials.size(); i++) {
        mWaterMaterials[i].mPolygons.clear();
        mWaterMaterials[i].mClippedPolygons.clear();
        mWaterMaterials[i].mInsidePolygons.clear();
    }
    mEdgeWorldPoints.clear();
    for (S32 j = 0; j < (S32)mEdgeRenderVertices.size(); j++) {
        delete mEdgeRenderVertices[j];
    }
    mEdgeRenderVertices.clear();

    mTerrainMaterialMap.insert(std::pair<GETexture *const, U32>(0, 0));     // beyond the edges
    newMaterial.mTexture = 0;
    mTerrainMaterials.push_back(newMaterial);
    U32 materialCount = 1;
    U32 rowCount = mVisibleTileRows.size();
    GETMPolygon *polygon = mTerrainPolygons;
    GETMPolygon *waterPolygon = mWaterPolygons;
    if (rowCount > 0) {
        for (U32 row = 0; row < rowCount; row++) {
            mVisibleTileCount += mVisibleTileRows[row].second.second - mVisibleTileRows[row].second.first + 1;
            S32 y = mVisibleTileRows[row].first;
            for (S32 x = mVisibleTileRows[row].second.first; x <= mVisibleTileRows[row].second.second; x++) {
                U32 column = x - mVisibleLeft;
                U32 line = y - mVisibleBottom;
                GETMRenderVertex *bottomLeftVertex = &mTerrainVertices[column][line];
                GETMRenderVertex *topLeftVertex = &mTerrainVertices[column][line + 1];
                GETMRenderVertex *topRightVertex = &mTerrainVertices[column + 1][line + 1];
                GETMRenderVertex *bottomRightVertex = &mTerrainVertices[column + 1][line];
                mTerrainPointVisibility[column][line] = true;
                mTerrainPointVisibility[column + 1][line] = true;
                mTerrainPointVisibility[column][line + 1] = true;
                mTerrainPointVisibility[column + 1][line + 1] = true;
#ifdef PORT
                bool isBySpace = GetIsSpaceMap() && AddBySpace(x, y, polygon);
                materialCount = mTerrainMaterials.size();
                if (!isBySpace) {
#endif

                U32 textureSetID = GetTextureSetID(x, y);
                GETextureSet *textures = mTextureSets[textureSetID];
                GETexture *texture = textures->GetTexture(x, y);
                GETextureSet *baseTextures = textures;
                GETexture *baseTexture = texture;
                GETexture *leftTexture;
                GETexture *belowLeftTexture;
                GETexture *belowTexture;
                bool isLeftDone;
                bool isBelowLeftDone;
                bool isBelowDone;
                if (GetIsValidTile(x - 1, y) && mTileRows[y].mTiles[x - 1 - mTileRows[y].mStart].mTextureSetID != textureSetID) {
                    leftTextures = mTextureSets[mTileRows[y].mTiles[x - 1 - mTileRows[y].mStart].mTextureSetID];
                    leftTexture = leftTextures->GetTexture(x, y);
                    if (GEIsTextureBefore(leftTexture, baseTexture)) {
                        baseTexture = leftTexture;
                        baseTextures = leftTextures;
                    }
                    isLeftDone = false;
                } else {
                    isLeftDone = true;
                    leftTexture = texture;
                }
                if (GetIsValidTile(x - 1, y - 1) && mTileRows[y - 1].mTiles[x - 1 - mTileRows[y - 1].mStart].mTextureSetID != textureSetID) {
                    belowLeftTextures = mTextureSets[mTileRows[y - 1].mTiles[x - 1 - mTileRows[y - 1].mStart].mTextureSetID];
                    belowLeftTexture = belowLeftTextures->GetTexture(x, y);
                    if (GEIsTextureBefore(belowLeftTexture, baseTexture)) {
                        baseTexture = belowLeftTexture;
                        baseTextures = belowLeftTextures;
                    }
                    isBelowLeftDone = false;
                } else {
                    isBelowLeftDone = true;
                    belowLeftTexture = texture;
                }
                if (GetIsValidTile(x, y - 1) && mTileRows[y - 1].mTiles[x - mTileRows[y - 1].mStart].mTextureSetID != textureSetID) {
                    belowTextures = mTextureSets[mTileRows[y - 1].mTiles[x - mTileRows[y - 1].mStart].mTextureSetID];
                    belowTexture = belowTextures->GetTexture(x, y);
                    if (GEIsTextureBefore(belowTexture, baseTexture)) {
                        baseTexture = belowTexture;
                        baseTextures = belowTextures;
                    }
                    isBelowDone = false;
                } else {
                    isBelowDone = true;
                    belowTexture = texture;
                }

                U32 material;
                found = mTerrainMaterialMap.find(baseTexture);
                if (found != mTerrainMaterialMap.end())
                    material = (*found).second;
                else {
                    mTerrainMaterialMap.insert(std::pair<GETexture *const, U32>(baseTexture, materialCount));
                    newMaterial.mTexture = baseTexture;
                    mTerrainMaterials.push_back(newMaterial);
                    baseTexture->Reference();
                    material = materialCount++;
                }
                baseTextures->GetTextureCoordinate(x, y, bottomLeft);
                baseTextures->GetTextureCoordinate(x, y + 1, topLeft);
                baseTextures->GetTextureCoordinate(x + 1, y, bottomRight);
                baseTextures->GetTextureCoordinate(x + 1, y + 1, topRight);
                if (topLeft.GetV() == 0.0f) {
                    topLeft.SetV(1.0f);
                    topRight.SetV(1.0f);
                }
                if (bottomRight.GetU() == 0.0f) {
                    bottomRight.SetU(1.0f);
                    topRight.SetU(1.0f);
                }
                if (GetIsRightEdgeTile(x, y)) {
                    polygon->mVertices[0] = bottomLeftVertex;
                    polygon->mVertices[1] = topLeftVertex;
                    polygon->mVertices[2] = bottomRightVertex;
                    polygon->mCoordinates[0] = bottomLeft;
                    polygon->mCoordinates[1] = topLeft;
                    polygon->mCoordinates[2] = bottomRight;
                    polygon->mOpacity[0] = 1.0f;
                    polygon->mOpacity[1] = 1.0f;
                    polygon->mOpacity[2] = 1.0f;
                    mTerrainMaterials[material].mPolygons.push_back(polygon);
                    polygon++;
                    mVisiblePolyCount++;
                    if (isRightVisible) {
                        if (x < right[0].GetX()) {
                            right[0].SetX(x);
                            right[0].SetY(y + 1);
                        }
                        if (x + 1 > right[1].GetX()) {
                            right[1].SetX(x + 1);
                            right[1].SetY(y);
                        }
                    } else {
                        right[0].SetX(x);
                        right[0].SetY(y + 1);
                        right[1].SetX(x + 1);
                        right[1].SetY(y);
                        isRightVisible = true;
                    }
                } else if (GetIsLeftEdgeTile(x, y)) {
                    polygon->mVertices[0] = topLeftVertex;
                    polygon->mVertices[1] = topRightVertex;
                    polygon->mVertices[2] = bottomRightVertex;
                    polygon->mCoordinates[0] = topLeft;
                    polygon->mCoordinates[1] = topRight;
                    polygon->mCoordinates[2] = bottomRight;
                    polygon->mOpacity[0] = 1.0f;
                    polygon->mOpacity[1] = 1.0f;
                    polygon->mOpacity[2] = 1.0f;
                    mTerrainMaterials[material].mPolygons.push_back(polygon);
                    polygon++;
                    mVisiblePolyCount++;
                    if (isLeftVisible) {
                        if (x < left[0].GetX()) {
                            left[0].SetX(x);
                            left[0].SetY(y + 1);
                        }
                        if (x + 1 > left[1].GetX()) {
                            left[1].SetX(x + 1);
                            left[1].SetY(y);
                        }
                    } else {
                        left[0].SetX(x);
                        left[0].SetY(y + 1);
                        left[1].SetX(x + 1);
                        left[1].SetY(y);
                        isLeftVisible = true;
                    }
                } else {
                    if (!GetIsTopEdgeTile(x, y)) {
                        polygon->mVertices[0] = bottomLeftVertex;
                        polygon->mVertices[1] = topLeftVertex;
                        polygon->mVertices[2] = topRightVertex;
                        polygon->mCoordinates[0] = bottomLeft;
                        polygon->mCoordinates[1] = topLeft;
                        polygon->mCoordinates[2] = topRight;
                        polygon->mOpacity[0] = 1.0f;
                        polygon->mOpacity[1] = 1.0f;
                        polygon->mOpacity[2] = 1.0f;
                        mTerrainMaterials[material].mPolygons.push_back(polygon);
                        polygon++;
                        mVisiblePolyCount++;
                    } else {
                        if (isFrontVisible) {
                            if (x < front[0].GetX()) {
                                front[0].SetX(x);
                                front[0].SetY(y);
                            }
                            if (x + 1 > front[1].GetX()) {
                                front[1].SetX(x + 1);
                                front[1].SetY(y + 1);
                            }
                        } else {
                            front[0].SetX(x);
                            front[0].SetY(y);
                            front[1].SetX(x + 1);
                            front[1].SetY(y + 1);
                            isFrontVisible = true;
                        }
                    }
                    if (!GetIsBottomEdgeTile(x, y)) {
                        polygon->mVertices[0] = bottomLeftVertex;
                        polygon->mVertices[1] = topRightVertex;
                        polygon->mVertices[2] = bottomRightVertex;
                        polygon->mCoordinates[0] = bottomLeft;
                        polygon->mCoordinates[1] = topRight;
                        polygon->mCoordinates[2] = bottomRight;
                        polygon->mOpacity[0] = 1.0f;
                        polygon->mOpacity[1] = 1.0f;
                        polygon->mOpacity[2] = 1.0f;
                        mTerrainMaterials[material].mPolygons.push_back(polygon);
                        polygon++;
                        mVisiblePolyCount++;
                    } else {
                        if (isBackVisible) {
                            if (x < back[0].GetX()) {
                                back[0].SetX(x);
                                back[0].SetY(y);
                            }
                            if (x + 1 > back[1].GetX()) {
                                back[1].SetX(x + 1);
                                back[1].SetY(y + 1);
                            }
                        } else {
                            back[0].SetX(x);
                            back[0].SetY(y);
                            back[1].SetX(x + 1);
                            back[1].SetY(y + 1);
                            isBackVisible = true;
                        }
                    }
                }

                KEPT leftOpacity;
                float belowLeftOpacity;
                float belowOpacity;
                if (texture != baseTexture) {
                    found = mTerrainMaterialMap.find(texture);
                    if (found != mTerrainMaterialMap.end())
                        material = (*found).second;
                    else {
                        mTerrainMaterialMap.insert(std::pair<GETexture *const, U32>(texture, materialCount));
                        newMaterial.mTexture = texture;
                        mTerrainMaterials.push_back(newMaterial);
                        texture->Reference();
                        material = materialCount++;
                    }
                    textures->GetTextureCoordinate(x, y, bottomLeft);
                    textures->GetTextureCoordinate(x, y + 1, topLeft);
                    textures->GetTextureCoordinate(x + 1, y, bottomRight);
                    textures->GetTextureCoordinate(x + 1, y + 1, topRight);
                    if (topLeft.GetV() == 0.0f) {
                        topLeft.SetV(1.0f);
                        topRight.SetV(1.0f);
                    }
                    if (bottomRight.GetU() == 0.0f) {
                        bottomRight.SetU(1.0f);
                        topRight.SetU(1.0f);
                    }
                    if (leftTexture == texture) {
                        leftOpacity = 1.0f;
                        isLeftDone = true;
                    } else
                        leftOpacity = 0.0f;
                    if (belowLeftTexture == texture) {
                        belowLeftOpacity = 1.0f;
                        isBelowLeftDone = true;
                    } else
                        belowLeftOpacity = 0.0f;
                    if (belowTexture == texture) {
                        belowOpacity = 1.0f;
                        isBelowDone = true;
                    } else
                        belowOpacity = 0.0f;
                    if (GetIsRightEdgeTile(x, y)) {
                        polygon->mVertices[0] = bottomLeftVertex;
                        polygon->mVertices[1] = topLeftVertex;
                        polygon->mVertices[2] = bottomRightVertex;
                        polygon->mCoordinates[0] = bottomLeft;
                        polygon->mCoordinates[1] = topLeft;
                        polygon->mCoordinates[2] = bottomRight;
                        polygon->mOpacity[0] = belowLeftOpacity;
                        polygon->mOpacity[1] = leftOpacity;
                        polygon->mOpacity[2] = belowOpacity;
                        mTerrainMaterials[material].mPolygons.push_back(polygon);
                        polygon++;
                        mVisiblePolyCount++;
                    } else if (GetIsLeftEdgeTile(x, y)) {
                        polygon->mVertices[0] = topLeftVertex;
                        polygon->mVertices[1] = topRightVertex;
                        polygon->mVertices[2] = bottomRightVertex;
                        polygon->mCoordinates[0] = topLeft;
                        polygon->mCoordinates[1] = topRight;
                        polygon->mCoordinates[2] = bottomRight;
                        polygon->mOpacity[0] = leftOpacity;
                        polygon->mOpacity[1] = 1.0f;
                        polygon->mOpacity[2] = belowOpacity;
                        mTerrainMaterials[material].mPolygons.push_back(polygon);
                        polygon++;
                        mVisiblePolyCount++;
                    } else {
                        if (!GetIsTopEdgeTile(x, y)) {
                            polygon->mVertices[0] = bottomLeftVertex;
                            polygon->mVertices[1] = topLeftVertex;
                            polygon->mVertices[2] = topRightVertex;
                            polygon->mCoordinates[0] = bottomLeft;
                            polygon->mCoordinates[1] = topLeft;
                            polygon->mCoordinates[2] = topRight;
                            polygon->mOpacity[0] = belowLeftOpacity;
                            polygon->mOpacity[1] = leftOpacity;
                            polygon->mOpacity[2] = 1.0f;
                            mTerrainMaterials[material].mPolygons.push_back(polygon);
                            polygon++;
                            mVisiblePolyCount++;
                        }
                        if (!GetIsBottomEdgeTile(x, y)) {
                            polygon->mVertices[0] = bottomLeftVertex;
                            polygon->mVertices[1] = topRightVertex;
                            polygon->mVertices[2] = bottomRightVertex;
                            polygon->mCoordinates[0] = bottomLeft;
                            polygon->mCoordinates[1] = topRight;
                            polygon->mCoordinates[2] = bottomRight;
                            polygon->mOpacity[0] = belowLeftOpacity;
                            polygon->mOpacity[1] = 1.0f;
                            polygon->mOpacity[2] = belowOpacity;
                            mTerrainMaterials[material].mPolygons.push_back(polygon);
                            polygon++;
                            mVisiblePolyCount++;
                        }
                    }
                }
                if (leftTexture != baseTexture && !isLeftDone) {
                    found = mTerrainMaterialMap.find(leftTexture);
                    if (found != mTerrainMaterialMap.end())
                        material = (*found).second;
                    else {
                        mTerrainMaterialMap.insert(std::pair<GETexture *const, U32>(leftTexture, materialCount));
                        newMaterial.mTexture = leftTexture;
                        mTerrainMaterials.push_back(newMaterial);
                        leftTexture->Reference();
                        material = materialCount++;
                    }
                    leftTextures->GetTextureCoordinate(x, y, bottomLeft);
                    leftTextures->GetTextureCoordinate(x, y + 1, topLeft);
                    leftTextures->GetTextureCoordinate(x + 1, y, bottomRight);
                    leftTextures->GetTextureCoordinate(x + 1, y + 1, topRight);
                    if (topLeft.GetV() == 0.0f) {
                        topLeft.SetV(1.0f);
                        topRight.SetV(1.0f);
                    }
                    if (bottomRight.GetU() == 0.0f) {
                        bottomRight.SetU(1.0f);
                        topRight.SetU(1.0f);
                    }
                    if (belowLeftTexture == leftTexture) {
                        belowLeftOpacity = 1.0f;
                        isBelowLeftDone = true;
                    } else
                        belowLeftOpacity = 0.0f;
                    if (belowTexture == leftTexture) {
                        belowOpacity = 1.0f;
                        isBelowDone = true;
                    } else
                        belowOpacity = 0.0f;
                    if (GetIsRightEdgeTile(x, y)) {
                        polygon->mVertices[0] = bottomLeftVertex;
                        polygon->mVertices[1] = topLeftVertex;
                        polygon->mVertices[2] = bottomRightVertex;
                        polygon->mCoordinates[0] = bottomLeft;
                        polygon->mCoordinates[1] = topLeft;
                        polygon->mCoordinates[2] = bottomRight;
                        polygon->mOpacity[0] = belowLeftOpacity;
                        polygon->mOpacity[1] = 1.0f;
                        polygon->mOpacity[2] = belowOpacity;
                        mTerrainMaterials[material].mPolygons.push_back(polygon);
                        polygon++;
                        mVisiblePolyCount++;
                    } else if (GetIsLeftEdgeTile(x, y)) {
                        polygon->mVertices[0] = topLeftVertex;
                        polygon->mVertices[1] = topRightVertex;
                        polygon->mVertices[2] = bottomRightVertex;
                        polygon->mCoordinates[0] = topLeft;
                        polygon->mCoordinates[1] = topRight;
                        polygon->mCoordinates[2] = bottomRight;
                        polygon->mOpacity[0] = 1.0f;
                        polygon->mOpacity[1] = 0.0f;
                        polygon->mOpacity[2] = belowOpacity;
                        mTerrainMaterials[material].mPolygons.push_back(polygon);
                        polygon++;
                        mVisiblePolyCount++;
                    } else {
                        if (!GetIsTopEdgeTile(x, y)) {
                            polygon->mVertices[0] = bottomLeftVertex;
                            polygon->mVertices[1] = topLeftVertex;
                            polygon->mVertices[2] = topRightVertex;
                            polygon->mCoordinates[0] = bottomLeft;
                            polygon->mCoordinates[1] = topLeft;
                            polygon->mCoordinates[2] = topRight;
                            polygon->mOpacity[0] = belowLeftOpacity;
                            polygon->mOpacity[1] = 1.0f;
                            polygon->mOpacity[2] = 0.0f;
                            mTerrainMaterials[material].mPolygons.push_back(polygon);
                            polygon++;
                            mVisiblePolyCount++;
                        }
                        if (!GetIsBottomEdgeTile(x, y)) {
                            polygon->mVertices[0] = bottomLeftVertex;
                            polygon->mVertices[1] = topRightVertex;
                            polygon->mVertices[2] = bottomRightVertex;
                            polygon->mCoordinates[0] = bottomLeft;
                            polygon->mCoordinates[1] = topRight;
                            polygon->mCoordinates[2] = bottomRight;
                            polygon->mOpacity[0] = belowLeftOpacity;
                            polygon->mOpacity[1] = 0.0f;
                            polygon->mOpacity[2] = belowOpacity;
                            mTerrainMaterials[material].mPolygons.push_back(polygon);
                            polygon++;
                            mVisiblePolyCount++;
                        }
                    }
                }
                if (belowLeftTexture != baseTexture && !isBelowLeftDone) {
                    found = mTerrainMaterialMap.find(belowLeftTexture);
                    if (found != mTerrainMaterialMap.end())
                        material = (*found).second;
                    else {
                        mTerrainMaterialMap.insert(std::pair<GETexture *const, U32>(belowLeftTexture, materialCount));
                        newMaterial.mTexture = belowLeftTexture;
                        mTerrainMaterials.push_back(newMaterial);
                        belowLeftTexture->Reference();
                        material = materialCount++;
                    }
                    belowLeftTextures->GetTextureCoordinate(x, y, bottomLeft);
                    belowLeftTextures->GetTextureCoordinate(x, y + 1, topLeft);
                    belowLeftTextures->GetTextureCoordinate(x + 1, y, bottomRight);
                    belowLeftTextures->GetTextureCoordinate(x + 1, y + 1, topRight);
                    if (topLeft.GetV() == 0.0f) {
                        topLeft.SetV(1.0f);
                        topRight.SetV(1.0f);
                    }
                    if (bottomRight.GetU() == 0.0f) {
                        bottomRight.SetU(1.0f);
                        topRight.SetU(1.0f);
                    }
                    if (belowTexture == belowLeftTexture) {
                        belowOpacity = 1.0f;
                        isBelowDone = true;
                    } else
                        belowOpacity = 0.0f;
                    if (GetIsRightEdgeTile(x, y)) {
                        polygon->mVertices[0] = bottomLeftVertex;
                        polygon->mVertices[1] = topLeftVertex;
                        polygon->mVertices[2] = bottomRightVertex;
                        polygon->mCoordinates[0] = bottomLeft;
                        polygon->mCoordinates[1] = topLeft;
                        polygon->mCoordinates[2] = bottomRight;
                        polygon->mOpacity[0] = 1.0f;
                        polygon->mOpacity[1] = 0.0f;
                        polygon->mOpacity[2] = belowOpacity;
                        mTerrainMaterials[material].mPolygons.push_back(polygon);
                        polygon++;
                        mVisiblePolyCount++;
                    } else if (GetIsLeftEdgeTile(x, y)) {
                        polygon->mVertices[0] = topLeftVertex;
                        polygon->mVertices[1] = topRightVertex;
                        polygon->mVertices[2] = bottomRightVertex;
                        polygon->mCoordinates[0] = topLeft;
                        polygon->mCoordinates[1] = topRight;
                        polygon->mCoordinates[2] = bottomRight;
                        polygon->mOpacity[0] = 0.0f;
                        polygon->mOpacity[1] = 0.0f;
                        polygon->mOpacity[2] = belowOpacity;
                        mTerrainMaterials[material].mPolygons.push_back(polygon);
                        polygon++;
                        mVisiblePolyCount++;
                    } else {
                        if (!GetIsTopEdgeTile(x, y)) {
                            polygon->mVertices[0] = bottomLeftVertex;
                            polygon->mVertices[1] = topLeftVertex;
                            polygon->mVertices[2] = topRightVertex;
                            polygon->mCoordinates[0] = bottomLeft;
                            polygon->mCoordinates[1] = topLeft;
                            polygon->mCoordinates[2] = topRight;
                            polygon->mOpacity[0] = 1.0f;
                            polygon->mOpacity[1] = 0.0f;
                            polygon->mOpacity[2] = 0.0f;
                            mTerrainMaterials[material].mPolygons.push_back(polygon);
                            polygon++;
                            mVisiblePolyCount++;
                        }
                        if (!GetIsBottomEdgeTile(x, y)) {
                            polygon->mVertices[0] = bottomLeftVertex;
                            polygon->mVertices[1] = topRightVertex;
                            polygon->mVertices[2] = bottomRightVertex;
                            polygon->mCoordinates[0] = bottomLeft;
                            polygon->mCoordinates[1] = topRight;
                            polygon->mCoordinates[2] = bottomRight;
                            polygon->mOpacity[0] = 1.0f;
                            polygon->mOpacity[1] = 0.0f;
                            polygon->mOpacity[2] = belowOpacity;
                            mTerrainMaterials[material].mPolygons.push_back(polygon);
                            polygon++;
                            mVisiblePolyCount++;
                        }
                    }
                }
                if (belowTexture != baseTexture && !isBelowDone) {
                    found = mTerrainMaterialMap.find(belowTexture);
                    if (found != mTerrainMaterialMap.end())
                        material = (*found).second;
                    else {
                        mTerrainMaterialMap.insert(std::pair<GETexture *const, U32>(belowTexture, materialCount));
                        newMaterial.mTexture = belowTexture;
                        mTerrainMaterials.push_back(newMaterial);
                        belowTexture->Reference();
                        material = materialCount++;
                    }
                    belowTextures->GetTextureCoordinate(x, y, bottomLeft);
                    belowTextures->GetTextureCoordinate(x, y + 1, topLeft);
                    belowTextures->GetTextureCoordinate(x + 1, y, bottomRight);
                    belowTextures->GetTextureCoordinate(x + 1, y + 1, topRight);
                    if (topLeft.GetV() == 0.0f) {
                        topLeft.SetV(1.0f);
                        topRight.SetV(1.0f);
                    }
                    if (bottomRight.GetU() == 0.0f) {
                        bottomRight.SetU(1.0f);
                        topRight.SetU(1.0f);
                    }
                    if (GetIsRightEdgeTile(x, y)) {
                        polygon->mVertices[0] = bottomLeftVertex;
                        polygon->mVertices[1] = topLeftVertex;
                        polygon->mVertices[2] = bottomRightVertex;
                        polygon->mCoordinates[0] = bottomLeft;
                        polygon->mCoordinates[1] = topLeft;
                        polygon->mCoordinates[2] = bottomRight;
                        polygon->mOpacity[0] = 0.0f;
                        polygon->mOpacity[1] = 0.0f;
                        polygon->mOpacity[2] = 1.0f;
                        mTerrainMaterials[material].mPolygons.push_back(polygon);
                        polygon++;
                        mVisiblePolyCount++;
                    } else if (GetIsLeftEdgeTile(x, y)) {
                        polygon->mVertices[0] = topLeftVertex;
                        polygon->mVertices[1] = topRightVertex;
                        polygon->mVertices[2] = bottomRightVertex;
                        polygon->mCoordinates[0] = topLeft;
                        polygon->mCoordinates[1] = topRight;
                        polygon->mCoordinates[2] = bottomRight;
                        polygon->mOpacity[0] = 0.0f;
                        polygon->mOpacity[1] = 0.0f;
                        polygon->mOpacity[2] = 1.0f;
                        mTerrainMaterials[material].mPolygons.push_back(polygon);
                        polygon++;
                        mVisiblePolyCount++;
                    } else {
                        if (!GetIsTopEdgeTile(x, y)) {
                            polygon->mVertices[0] = bottomLeftVertex;
                            polygon->mVertices[1] = topLeftVertex;
                            polygon->mVertices[2] = topRightVertex;
                            polygon->mCoordinates[0] = bottomLeft;
                            polygon->mCoordinates[1] = topLeft;
                            polygon->mCoordinates[2] = topRight;
                            polygon->mOpacity[0] = 0.0f;
                            polygon->mOpacity[1] = 0.0f;
                            polygon->mOpacity[2] = 0.0f;
                            mTerrainMaterials[material].mPolygons.push_back(polygon);
                            polygon++;
                            mVisiblePolyCount++;
                        }
                        if (!GetIsBottomEdgeTile(x, y)) {
                            polygon->mVertices[0] = bottomLeftVertex;
                            polygon->mVertices[1] = topRightVertex;
                            polygon->mVertices[2] = bottomRightVertex;
                            polygon->mCoordinates[0] = bottomLeft;
                            polygon->mCoordinates[1] = topRight;
                            polygon->mCoordinates[2] = bottomRight;
                            polygon->mOpacity[0] = 0.0f;
                            polygon->mOpacity[1] = 0.0f;
                            polygon->mOpacity[2] = 1.0f;
                            mTerrainMaterials[material].mPolygons.push_back(polygon);
                            polygon++;
                            mVisiblePolyCount++;
                        }
                    }
                }
#ifdef PORT
                }
#endif

                if (GetIsWaterTile(x, y)) {
                    GETMRenderVertex *bottomLeftWater = &mWaterVertices[column][line];
                    GETMRenderVertex *topLeftWater = &mWaterVertices[column][line + 1];
                    GETMRenderVertex *topRightWater = &mWaterVertices[column + 1][line + 1];
                    GETMRenderVertex *bottomRightWater = &mWaterVertices[column + 1][line];
                    mWaterPointVisibility[column][line] = true;
                    mWaterPointVisibility[column + 1][line] = true;
                    mWaterPointVisibility[column][line + 1] = true;
                    mWaterPointVisibility[column + 1][line + 1] = true;
                    unsigned char waterInfo = GetWaterInfo(x, y);
                    float bottomLeftOpacity = waterInfo & kShoreBottomLeft ? 0.0f : 0.5f;
                    KEPT topLeftOpacity = waterInfo & kShoreTopLeft ? 0.0f : 0.5f;
                    float topRightOpacity = waterInfo & kShoreTopRight ? 0.0f : 0.5f;
                    float bottomRightOpacity = waterInfo & kShoreBottomRight ? 0.0f : 0.5f;
                    U32 image = mWaterPattern[x % kWaterPatternSize][y % kWaterPatternSize];
                    if (GetIsRightEdgeTile(x, y)) {
                        waterPolygon->mVertices[0] = bottomLeftWater;
                        waterPolygon->mVertices[1] = topLeftWater;
                        waterPolygon->mVertices[2] = bottomRightWater;
                        waterPolygon->mCoordinates[0] = waterBottomLeft;
                        waterPolygon->mCoordinates[1] = waterTopLeft;
                        waterPolygon->mCoordinates[2] = waterBottomRight;
                        waterPolygon->mOpacity[0] = bottomLeftOpacity;
                        waterPolygon->mOpacity[1] = topLeftOpacity;
                        waterPolygon->mOpacity[2] = bottomRightOpacity;
                        mWaterMaterials[image].mPolygons.push_back(waterPolygon);
                        waterPolygon++;
                        mVisiblePolyCount++;
                    } else if (GetIsLeftEdgeTile(x, y)) {
                        waterPolygon->mVertices[0] = topLeftWater;
                        waterPolygon->mVertices[1] = topRightWater;
                        waterPolygon->mVertices[2] = bottomRightWater;
                        waterPolygon->mCoordinates[0] = waterTopLeft;
                        waterPolygon->mCoordinates[1] = waterTopRight;
                        waterPolygon->mCoordinates[2] = waterBottomRight;
                        waterPolygon->mOpacity[0] = topLeftOpacity;
                        waterPolygon->mOpacity[1] = topRightOpacity;
                        waterPolygon->mOpacity[2] = bottomRightOpacity;
                        mWaterMaterials[image].mPolygons.push_back(waterPolygon);
                        waterPolygon++;
                        mVisiblePolyCount++;
                    } else {
                        if (!GetIsTopEdgeTile(x, y)) {
                            waterPolygon->mVertices[0] = bottomLeftWater;
                            waterPolygon->mVertices[1] = topLeftWater;
                            waterPolygon->mVertices[2] = topRightWater;
                            waterPolygon->mCoordinates[0] = waterBottomLeft;
                            waterPolygon->mCoordinates[1] = waterTopLeft;
                            waterPolygon->mCoordinates[2] = waterTopRight;
                            waterPolygon->mOpacity[0] = bottomLeftOpacity;
                            waterPolygon->mOpacity[1] = topLeftOpacity;
                            waterPolygon->mOpacity[2] = topRightOpacity;
                            mWaterMaterials[image].mPolygons.push_back(waterPolygon);
                            waterPolygon++;
                            mVisiblePolyCount++;
                        }
                        if (!GetIsBottomEdgeTile(x, y)) {
                            waterPolygon->mVertices[0] = bottomLeftWater;
                            waterPolygon->mVertices[1] = topRightWater;
                            waterPolygon->mVertices[2] = bottomRightWater;
                            waterPolygon->mCoordinates[0] = waterBottomLeft;
                            waterPolygon->mCoordinates[1] = waterTopRight;
                            waterPolygon->mCoordinates[2] = waterBottomRight;
                            waterPolygon->mOpacity[0] = bottomLeftOpacity;
                            waterPolygon->mOpacity[1] = topRightOpacity;
                            waterPolygon->mOpacity[2] = bottomRightOpacity;
                            mWaterMaterials[image].mPolygons.push_back(waterPolygon);
                            waterPolygon++;
                            mVisiblePolyCount++;
                        }
                    }
                }
            }
        }

#ifdef PORT
        if (GetIsSpaceMap())                    // the stars are around it, not its sides
            isFrontVisible = isBackVisible = isLeftVisible = isRightVisible = false;
#endif
        if (isFrontVisible)
            GenerateFrontEdgePolygons(viewport, front, polygon, firstEdgeVertex);
        if (isBackVisible)
            GenerateBackEdgePolygons(viewport, back, polygon, firstEdgeVertex);
        if (isLeftVisible)
            GenerateLeftEdgePolygons(viewport, left, polygon, firstEdgeVertex);
        if (isRightVisible)
            GenerateRightEdgePolygons(viewport, right, polygon, firstEdgeVertex);
    }
    GenerateCornerFrontLeftPolygons(viewport, front, isFrontVisible, left, isLeftVisible, polygon, firstEdgeVertex);
    GenerateCornerFrontRightPolygons(viewport, front, isFrontVisible, right, isRightVisible, polygon, firstEdgeVertex);
    GenerateCornerBackLeftPolygons(viewport, back, isBackVisible, left, isLeftVisible, polygon, firstEdgeVertex);
    GenerateCornerBackRightPolygons(viewport, back, isBackVisible, right, isRightVisible, polygon, firstEdgeVertex);

    U32 material;
    for (material = 0; material < mTerrainMaterials.size(); material++) {
        mTerrainMaterials[material].mClippedPolygons.resize(mTerrainMaterials[material].mPolygons.size() + 2);
        mTerrainMaterials[material].mInsidePolygons.resize(mTerrainMaterials[material].mPolygons.size() + 2);
    }
    for (material = 0; material < mWaterMaterials.size(); material++) {
        mWaterMaterials[material].mClippedPolygons.resize(mWaterMaterials[material].mPolygons.size() + 2);
        mWaterMaterials[material].mInsidePolygons.resize(mWaterMaterials[material].mPolygons.size() + 2);
    }
}

S32 GETerrainMesh::Load(U32, U32, FSFile &file)
{
    S32 result = file.Read(mPlayableWidth);
    if (result == 0)
        result = file.Read(mPlayableHeight);
    if (result != 0)
        return result;
    CreateFlatMesh(mPlayableWidth, mPlayableHeight);
    U32 i;
    unsigned char textureSet;
    for (i = 0; i < mTileRowCount; i++) {
        for (U32 j = 0; j < mTileRows[i].mLength; j++) {
            result = file.Read(textureSet);
            if (result == 0) {
                if (textureSet < mTextureSets.size() && mTextureSets[textureSet] != 0)
                    mTileRows[i].mTiles[j].mTextureSetID = textureSet;
                else
                    mTileRows[i].mTiles[j].mTextureSetID = 0;
                result = file.Read(mTileRows[i].mTiles[j].mWaterInfo);
                if (result != 0)
                    break;
#ifdef PORT
                if (mTileRows[i].mTiles[j].mWaterInfo & kTileSpace)
                    mSpaceTileCount++;
#endif
            }
        }
    }
    for (i = 0; i < mPointRowCount; i++) {
        for (U32 j = 0; j < mPointRows[i].mLength; j++) {
            float z;
            result = file.Read(z);
            if (result == 0) {
                mPointRows[i].mPoints[j].mZ = z;
                mMinimumZ = GetMinimumZ() < z ? GetMinimumZ() : z;
                mMaximumZ = GetMaximumZ() > z ? GetMaximumZ() : z;
                result = file.Read(mPointRows[i].mPoints[j].mColorIndex);
                if (result != 0)
                    break;
            }
        }
    }
    if (result == 0) {
        result = file.Read(mFractalSeed);
        mFractal->ComputeFractal(0.0f, 10.5f, mFractalSeed);
    }
    for (i = 0; i < mPointRowCount; i++) {
        for (U32 j = 0; j < mPointRows[i].mLength; j++)
            ComputeVertexNormal(mPointRows[i].mStart + j, i);
    }
    return result;
}

S32 GETerrainMesh::Save(FSFile &file) const
{
    S32 result = file.Write(mPlayableWidth);
    if (result != 0)
        return result;
    result = file.Write(mPlayableHeight);
    if (result != 0)
        return result;
    U32 i;
    for (i = 0; i < mTileRowCount; i++) {
        for (U32 j = 0; j < mTileRows[i].mLength; j++) {
            result = file.Write(mTileRows[i].mTiles[j].mTextureSetID);
            if (result != 0)
                goto points;
            result = file.Write(mTileRows[i].mTiles[j].mWaterInfo);
            if (result != 0)
                goto points;
        }
    }
points:
    for (i = 0; i < mPointRowCount; i++) {
        for (U32 j = 0; j < mPointRows[i].mLength; j++) {
            result = file.Write(mPointRows[i].mPoints[j].mZ);
            if (result != 0)
                break;
            result = file.Write(mPointRows[i].mPoints[j].mColorIndex);
            if (result != 0)
                break;
        }
        if (result != 0)
            break;
    }
    if (result == 0)
        result = file.Write(mFractalSeed);
    return result;
}
