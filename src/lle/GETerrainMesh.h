// GETerrainMesh: the ground and the water on it: heights, colours and normals
// of its points, textures and water of its tiles, and what of it the camera
// sees, ready for the renderer (lle's exports). docs/ENGINE.md has how it's
// drawn, docs/FORMATS.md how it's stored.
//
// The map is a diamond in x and y: each row of tiles, and of points, starts
// somewhere else. "Left" and "bottom" of an array are its lowest x and y.
#ifndef LLE_GETERRAINMESH_H
#define LLE_GETERRAINMESH_H

#include "GE3DPlane.h"
#include "GEColor.h"
#include "GETextureCoordinate.h"
#include "U2DPoint.h"
#include "GETextureOrder.h"

#include <map>
#include <vector>

class FSFile;
class GETexture;
class GETextureSet;
class GETransformation;
class GEViewport;
class U2DFractal;
class UString;

enum {                                          // our names
#ifdef PORT
    kVisiblePoints = 257,                       // room for a wide picture
    kTerrainPolygons = 64000,
    kWaterPolygons = 26000,
#else
    kVisiblePoints = 101,                       // the most in a row that are drawn, and the most rows
    kTerrainPolygons = 12000,                   // the most triangles. Nothing checks these limits
    kWaterPolygons = 5000,
#endif
    kTerrainColors = 256,
    kWaterPatternSize = 33
};

// A tile's water, from ComputeShorelines: which of its corners are at the shore
enum {                                          // our names
    kWater = 1,
    kShoreBottomLeft = 2,                       // x, y
    kShoreTopLeft = 4,                          // x, y + 1
    kShoreTopRight = 8,                         // x + 1, y + 1
    kShoreBottomRight = 0x10                    // x + 1, y
#ifdef PORT
    , kTileSpace = 0x80                             // The Art of Conquest's: not ground nor water. The corners are those that have ground
#endif
};
#ifdef PORT
const float kHidesUnseen = -1.0f;               // an opacity: black, as much as the point isn't seen
#endif

class LLE_API GETerrainMesh {
public:
    // The names of these four are the original's, those of their members ours.
    struct GETMRenderVertex {
        GETMRenderVertex();

        GE3DPoint mPoint;                       // in the camera's space
        GEColor mColor;                         // the light on it, times its own colour
        float mVisibility;                      // 1, less in the fog of war: times the colour
        U32 mUnused;
        U32 mClipFlags;                         // of the planes it's outside of
#ifdef PORT
        const GETMRenderVertex *mSeenAs = nullptr;  // whose visibility it has, if not its own
#endif
    };
    struct GETMPolygon {
        GETMRenderVertex *mVertices[3];
        float mOpacity[3];
        GETextureCoordinate mCoordinates[3];
    };
    struct GETMMaterial {
        GETMMaterial() { mTexture = 0; }
        ~GETMMaterial() { mPolygons.clear(); }

        GETexture *mTexture;
        std::vector<GETMPolygon *> mPolygons;
        // the renderer sorts them into these: room for a 0 at the end, and the
        // count in the last place
        std::vector<GETMPolygon *> mInsidePolygons;
        std::vector<GETMPolygon *> mClippedPolygons;
    };

    struct GETMPoint {
        GETMPoint() { mNormal = 0; mColorIndex = 0; mZ = 0.0f; }

        float mZ;
        GEVector *mNormal;                      // one of GEVector's quantized ones
        unsigned char mColorIndex;              // in the colour table
    };
    struct GETMTile {
        GETMTile() { mReferenceCount = 0; mTextureSetID = 0; mWaterInfo = 0; }

        unsigned short mReferenceCount;         // 0 unexplored, 1 explored, more: how many see it, and 1
        unsigned char mTextureSetID;
        unsigned char mWaterInfo;
    };
    struct LLE_API GETMPointRow {
        GETMPointRow() { mPoints = 0; mStart = 0; mLength = 0; }
        ~GETMPointRow() { DeallocateInternalData(); }

        void DeallocateInternalData();
        void Initialize(U32 first, U32 last, GEVector *normal);

        U32 mStart;                             // the first one's x
        U32 mLength;
        GETMPoint *mPoints;
    };
    struct LLE_API GETMTileRow {
        GETMTileRow() { mTiles = 0; mStart = 0; mLength = 0; }
        ~GETMTileRow() { DeallocateInternalData(); }

        void DeallocateInternalData();
        void Initialize(U32 first, U32 last);

        U32 mStart;
        U32 mLength;
        GETMTile *mTiles;
    };

    typedef std::pair<S32, std::pair<S32, S32> > TileRow;       // y, the first and the last x

    GETerrainMesh();
    virtual ~GETerrainMesh();                   // the texture sets are the mesh's, too

    // a diamond, width along its front, height along its left side
    void CreateFlatMesh(S32 width, S32 height);
    S32 Load(U32 version, U32 size, FSFile &file);
    S32 Save(FSFile &file) const;

    // points
    unsigned char GetColorTableIndex(U32 x, U32 y) const { const GETMPointRow &row = mPointRows[y]; return row.mPoints[x - row.mStart].mColorIndex; }
    bool GetIsValidPoint(U32 x, U32 y) const
    {
        return y < mPointRowCount && x - mPointRows[y].mStart < mPointRows[y].mLength;
    }
    float GetMaximumZ() const { return mMaximumZ; }
    float GetMinimumZ() const { return mMinimumZ; }
    const GEColor &GetVertexColor(U32 x, U32 y) const { const GETMPointRow &row = mPointRows[y]; return mColorTable[row.mPoints[x - row.mStart].mColorIndex]; }
    GEVector *GetVertexNormal(U32 x, U32 y) const { const GETMPointRow &row = mPointRows[y]; return row.mPoints[x - row.mStart].mNormal; }
    const GEColor &GetWaterColor(U32, U32) const { return mWaterColor; }
    KEPT GetZ(U32 x, U32 y) const { const GETMPointRow &row = mPointRows[y]; return row.mPoints[x - row.mStart].mZ; }
    void SetZ(U32 x, U32 y, float z)
    {
        mPointRows[y].mPoints[x - mPointRows[y].mStart].mZ = z;
        mMinimumZ = GetMinimumZ() < z ? GetMinimumZ() : z;
        mMaximumZ = GetMaximumZ() > z ? GetMaximumZ() : z;
    }
    void ComputeVertexNormal(U32 x, U32 y);     // after the heights around it changed
    void SetColorFromColorTableIndex(U32 x, U32 y, unsigned char index);
    void SetColorSet(U32 x, U32 y, U32 colorSet);       // one of the set's, by the fractal
    void SetWaterColorSet(U32 x, U32 y);                // one of the water's, by the depth
    void SetColorTable(std::vector<GEColor> &colors);

    // tiles
    __forceinline void DereferenceTile(U32 x, U32 y)
    {
#ifdef PORT
        if (!GetIsValidTile(x, y))              // what is off the map: the original counts beside its rows
            return;
#endif
        GETMTileRow &row = mTileRows[y];
        row.mTiles[x - row.mStart].mReferenceCount--;
    }
    bool GetIsValidTile(U32 x, U32 y) const
    {
        return y < mTileRowCount && x - mTileRows[y].mStart < mTileRows[y].mLength;
    }
#ifdef PORT
    bool GetIsWaterTile(U32 x, U32 y) const { U32 info = GetWaterInfo(x, y); return info > 0 && (info & kTileSpace) == 0; }
    // space, as The Art of Conquest has it (src/aoc/GETerrainMeshSpace.cpp)
    bool GetIsSpaceMap() const { return mSpaceTileCount != 0; }
    bool GetIsSpaceTile(U32 x, U32 y) const;
    void SetIsSpace(U32 x, U32 y, bool isSpace);
    U32 NumSpaceCliffTextures() const { return mSpaceCliffTextures.size(); }
    void SetSpaceCliffTextures(const std::vector<GETexture *> &textures);   // 8 cliffs, 5 edges, of which the last is rock
#else
    bool GetIsWaterTile(U32 x, U32 y) const { return mTileRows[y].mTiles[x - mTileRows[y].mStart].mWaterInfo > 0; }
#endif
    bool GetIsEdgeTile(S32 x, S32 y) const
    {
        return x + y == mLeftEdge || y - x == mTopEdge || x + y == mRightEdge || x - y == mBottomEdge;
    }
    bool GetIsLeftEdgeTile(S32 x, S32 y) const { return x + y == mLeftEdge; }
    bool GetIsTopEdgeTile(S32 x, S32 y) const { return y - x == mTopEdge; }
    bool GetIsRightEdgeTile(S32 x, S32 y) const { return x + y == mRightEdge; }
    bool GetIsBottomEdgeTile(S32 x, S32 y) const { return x - y == mBottomEdge; }
    U32 GetTextureSetID(U32 x, U32 y) const { const GETMTileRow &row = mTileRows[y]; return row.mTiles[x - row.mStart].mTextureSetID; }
    unsigned char GetWaterInfo(U32 x, U32 y) const { const GETMTileRow &row = mTileRows[y]; return row.mTiles[x - row.mStart].mWaterInfo; }
    __forceinline void ReferenceTile(U32 x, U32 y)
    {
#ifdef PORT
        if (!GetIsValidTile(x, y))
            return;
#endif
        GETMTile &tile = mTileRows[y].mTiles[x - mTileRows[y].mStart];
        if (tile.mReferenceCount > 0)
            tile.mReferenceCount++;
        else
            tile.mReferenceCount = 2;
    }
#ifdef PORT
    void SetIsWater(U32 x, U32 y, bool isWater) { if (!GetIsSpaceTile(x, y)) SetWaterInfo(x, y, isWater ? kWater : 0); }
#else
    void SetIsWater(U32 x, U32 y, bool isWater) { GETMTileRow &row = mTileRows[y]; row.mTiles[x - row.mStart].mWaterInfo = isWater ? kWater : 0; }
#endif
    void SetTextureSet(U32 x, U32 y, U32 id) { GETMTileRow &row = mTileRows[y]; row.mTiles[x - row.mStart].mTextureSetID = (unsigned char)id; }
    void SetTileReferenceCount(U32 x, U32 y, U32 count) { GETMTileRow &row = mTileRows[y]; row.mTiles[x - row.mStart].mReferenceCount = (unsigned short)count; }
    void SetWaterInfo(U32 x, U32 y, unsigned char info) { GETMTileRow &row = mTileRows[y]; row.mTiles[x - row.mStart].mWaterInfo = info; }
    void ComputeShorelines(U32 x, U32 y);       // after the water around it changed

    // sets of textures and of colours; they give an ID and 0
    GETextureSet *GetRegisteredTextureSet(U32 id) const { return mTextureSets[id]; }
    S32 RegisterColorSet(std::vector<U32> &colors, U32 &id);
    S32 RegisterTextureSet(GETextureSet *textures, U32 &id);

    // The water, one for the whole map
    U32 GetGlobalWaterSetID() const { return mGlobalWaterSetID; }
    void SetGlobalWaterState(U32 textureSet, U32 colorSet, U32 frameTime, float depth);
    void UpdateWaterAnimation();

    // anywhere on the ground
    void GetMeshNormal(float x, float y, GEVector &normal) const;
    KEPT GetMeshZ(float x, float y) const;
    void GetClosestTile(const GE3DLine &line, S32 &x, S32 &y) const;
    void GetClosestTile(const GE3DPoint &point, S32 &x, S32 &y) const;
    bool Intersects(const GE3DLine &line, float &at) const;
    void GetTileRowsInVolume(const std::vector<GE3DPoint> &points, std::vector<TileRow> &rows,
                             U2DPoint<S32> &bottomLeft, U2DPoint<S32> &topRight);

    // vertical, along the map's edges, and they look inwards
    const GE3DPlane &GetBackPlane() const { return mBackPlane; }
    const GE3DPlane &GetFrontPlane() const { return mFrontPlane; }
    const GE3DPlane &GetLeftPlane() const { return mLeftPlane; }
    const GE3DPlane &GetRightPlane() const { return mRightPlane; }

    // what the camera sees
    void UpdateVisibleTerrain(const GETransformation &camera, GEViewport &viewport, U32, U32, U32, bool orthographic);
    void UpdateFogOfWar(bool isAllVisible);
    std::vector<GETMRenderVertex *> &GetEdgeRenderVertices() { return mEdgeRenderVertices; }
    std::vector<GE3DPoint> &GetEdgeWorldPoints() { return mEdgeWorldPoints; }
    U32 GetNumVisibleTiles() const { return mVisibleTileCount; }
    U32 GetNumVisibleTileRows() const { return mVisibleTileRows.size(); }
    U32 GetNumVisibleUnitTiles() const { return mVisibleTileCount; }
    U32 GetTerrainMaterialCount() const { return mTerrainMaterials.size(); }
    std::vector<GETMMaterial> &GetTerrainMaterialList() { return mTerrainMaterials; }
    std::map<GETexture *, U32 BY_TEXTURE> &GetTerrainMaterialMap() { return mTerrainMaterialMap; }
    bool (&GetTerrainPointVisibilityArray())[kVisiblePoints][kVisiblePoints] { return mTerrainPointVisibility; }
    GETMRenderVertex (&GetTerrainRenderVertexArray())[kVisiblePoints][kVisiblePoints] { return mTerrainVertices; }
    void GetTerrainVisibleBottomLeftIndices(U32 &x, U32 &y) const { x = mVisibleLeft; y = mVisibleBottom; }
    void GetTerrainVisibleTileDimensions(U32 &width, U32 &height) const
    {
        width = mVisibleWidth;
        height = mVisibleHeight;
    }
    U32 GetVisiblePolyCount() const { return mVisiblePolyCount; }
    void GetVisibleTileRow(U32 index, S32 &y, S32 &first, S32 &last) const
    {
        y = mVisibleTileRows[index].first;
        first = mVisibleTileRows[index].second.first;
        last = mVisibleTileRows[index].second.second;
    }
    // to the visible tiles, it's the points of water that are
    float GetVisibileWaterTilePercentage() const { return mVisibleWaterTilePercentage; }
    void SetVisibileWaterTilePercentage(float percentage) { mVisibleWaterTilePercentage = percentage; }
    U32 GetWaterMaterialCount() const { return mWaterMaterials.size(); }
    std::vector<GETMMaterial> &GetWaterMaterialList() { return mWaterMaterials; }
    bool (&GetWaterPointVisibilityArray())[kVisiblePoints][kVisiblePoints] { return mWaterPointVisibility; }
    GETMRenderVertex (&GetWaterRenderVertexArray())[kVisiblePoints][kVisiblePoints] { return mWaterVertices; }

private:
    void InitializePlanes();
    // The ground goes on in black beyond the map's edges
    void CreateNewEdgeVertex(S32 x, S32 y, float z);
    void DefineNewEdgePolygon(U32 firstVertex, U32 first, U32 second, U32 third, GETMPolygon *&polygon);
    void GenerateBackEdgePolygons(const GEViewport &viewport, U2DPoint<S32> (&ends)[2], GETMPolygon *&polygon,
                                  U32 &firstVertex);
    void GenerateFrontEdgePolygons(const GEViewport &viewport, U2DPoint<S32> (&ends)[2], GETMPolygon *&polygon,
                                   U32 &firstVertex);
    void GenerateLeftEdgePolygons(const GEViewport &viewport, U2DPoint<S32> (&ends)[2], GETMPolygon *&polygon,
                                  U32 &firstVertex);
    void GenerateRightEdgePolygons(const GEViewport &viewport, U2DPoint<S32> (&ends)[2], GETMPolygon *&polygon,
                                   U32 &firstVertex);
    void GenerateCornerBackLeftPolygons(const GEViewport &viewport, U2DPoint<S32> (&backEnds)[2], bool isBackVisible,
                                        U2DPoint<S32> (&leftEnds)[2], bool isLeftVisible, GETMPolygon *&polygon,
                                        U32 &firstVertex);
    void GenerateCornerBackRightPolygons(const GEViewport &viewport, U2DPoint<S32> (&backEnds)[2], bool isBackVisible,
                                         U2DPoint<S32> (&rightEnds)[2], bool isRightVisible, GETMPolygon *&polygon,
                                         U32 &firstVertex);
    void GenerateCornerFrontLeftPolygons(const GEViewport &viewport, U2DPoint<S32> (&frontEnds)[2],
                                         bool isFrontVisible, U2DPoint<S32> (&leftEnds)[2], bool isLeftVisible,
                                         GETMPolygon *&polygon, U32 &firstVertex);
    void GenerateCornerFrontRightPolygons(const GEViewport &viewport, U2DPoint<S32> (&frontEnds)[2],
                                          bool isFrontVisible, U2DPoint<S32> (&rightEnds)[2], bool isRightVisible,
                                          GETMPolygon *&polygon, U32 &firstVertex);
    void AddDenormalizedPointToList(const GEViewport &viewport, GE3DPoint &point, std::vector<U2DPoint<float> > &points,
                                    bool orthographic);
    bool DoesLineIntersectTile(const GE3DLine &line, U32 x, U32 y, float &at) const;
#ifdef PORT
    void ComputeSpaceEdges(U32 x, U32 y);
    bool AddBySpace(U32 x, U32 y, GETMPolygon *&polygon);
    void AddSpaceTile(U32 x, U32 y, GETMPolygon *&polygon);
    void AddTilePolygons(U32 x, U32 y, const GETextureCoordinate *coordinates, const float *opacities, U32 material, GETMPolygon *&polygon);
    void AddCliffPolygons(U32 x, U32 y, const float *line, GETexture *texture, GETMPolygon *&polygon);
    GETMRenderVertex *AddCliffVertex(float x, float y, float z, const GETMRenderVertex *ground);
    U32 GetMaterialOf(GETexture *texture);
#endif

    std::map<GETexture *, U32 BY_TEXTURE> mTerrainMaterialMap;     // a texture's place in the next
    std::vector<GETMMaterial> mTerrainMaterials;        // the first one has no texture: beyond the edges
    std::vector<TileRow> mVisibleTileRows;
    std::vector<GETMMaterial> mWaterMaterials;          // the images of the water's texture set
    std::vector<GETextureSet *> mTextureSets;
    std::vector<std::vector<U32> > mColorSets;          // indices in the colour table
    std::vector<GETMRenderVertex *> mEdgeRenderVertices;
    std::vector<GE3DPoint> mEdgeWorldPoints;
    GEColor mWaterColor;                                // stays white
    GEColor mColorTable[kTerrainColors];
    GE3DPlane mFrontPlane;
    GE3DPlane mBackPlane;
    GE3DPlane mLeftPlane;
    GE3DPlane mRightPlane;
    GETMPolygon mTerrainPolygons[kTerrainPolygons];
    GETMRenderVertex mTerrainVertices[kVisiblePoints][kVisiblePoints];  // [x - left][y - bottom]
    GETMPolygon mWaterPolygons[kWaterPolygons];
    GETMRenderVertex mWaterVertices[kVisiblePoints][kVisiblePoints];
    U2DFractal *mFractal;
    GETMPointRow *mPointRows;
    GETMTileRow *mTileRows;
    float mInverseWaterDepth;                           // z times this: the place in the water's colours
    float mVisibleWaterTilePercentage;                  // 0 to 1, or more
    float mMinimumZ;
    float mMaximumZ;
    S32 mPlayableWidth;
    S32 mPlayableHeight;
    S32 mLeftEdge;                                      // x + y
    S32 mTopEdge;                                       // y - x
    S32 mRightEdge;                                     // x + y
    S32 mBottomEdge;                                    // x - y
    U32 mWaterPattern[kWaterPatternSize][kWaterPatternSize];    // which image starts where
    U32 mVisibleWidth;
    U32 mVisibleHeight;
    U32 mVisibleLeft;
    U32 mVisibleBottom;
    U32 mWaterFrame;
    U32 mGlobalWaterSetID;
    U32 mWaterColorSetID;
    U32 mWaterFrameTime;                                // in milliseconds
    U32 mPointRowCount;
    U32 mTileRowCount;
    U32 mVisiblePolyCount;
    U32 mVisibleTileCount;
    U32 mFractalSeed;
    bool mTerrainPointVisibility[kVisiblePoints][kVisiblePoints];
    bool mWaterPointVisibility[kVisiblePoints][kVisiblePoints];
#ifdef PORT
    U32 mSpaceTileCount = 0;
    std::vector<GETexture *> mSpaceCliffTextures;
#endif

    static const UString sPlayableWidthID;
    static const UString sPlayableHeightID;
    static const UString sTextureSetID;
    static const UString sWaterInfoID;
    static const UString sZID;
    static const UString sFractalSeedID;
    static const UString sColorLookupID;
};

ASSERT_SIZE(GETerrainMesh, 0x181694);

#endif
