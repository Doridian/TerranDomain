// RTSMap: the engine's part of the map: the tiles, the ground's mesh, and raising
// and lowering it. "RTS Engine\Map\RTSMap.cpp" (docs/MAP.md).
#ifndef EE_RTSMAP_H
#define EE_RTSMAP_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/FSRestorable.h"
#include "../lle/GE2DPoint.h"
#include "../lle/GE3DLine.h"
#include "../lle/GE3DPoint.h"
#include "../lle/GEGridLine.h"
#include "../lle/GETerrainMesh.h"
#include "../lle/U2DPoint.h"
#include "../lle/U2DRectangle.h"
#include "RTSTile.h"

#include <stdio.h>
#include <vector>

// Colours that replace the ground's own for a while, as under a building's site: one for
// each corner in a rectangle. (The name and the members' are ours, after the critical section's.)
struct RTSColoredRectangle {
    ~RTSColoredRectangle() { delete[] mColors; }
    RTSColoredRectangle &operator=(const RTSColoredRectangle &other)
    {
        mTop = other.mTop;
        mLeft = other.mLeft;
        mBottom = other.mBottom;
        mRight = other.mRight;
        mColors = other.mColors;
        return *this;
    }

    S32 mBottom;                                // 0
    S32 mLeft;                                  // 4
    S32 mRight;                                 // 8 the first without
    S32 mTop;                                   // c the first without
    unsigned char *mColors;                     // 10 indices in the colour table, those the ground had
};

ASSERT_SIZE(RTSColoredRectangle, 0x14);

// A place on the ground that is shown in a colour. Nothing was found that adds one. (The names are ours.)
struct RTSHighlight {
    U2DRectangle<S32> mArea;                    // 0
    GEColor mColor;                             // 10
    float mOpacity;                             // 1c 0: take it away
    U32 mUnknown20;                             // 20
};

ASSERT_SIZE(RTSHighlight, 0x24);

class TSCriticalSection;

class RTSMap : public FSRestorable {
public:
    RTSMap(float height);
    virtual S32 Load(U32 major, U32 minor, FSFile *file);
    virtual S32 Save(U32 major, U32 minor, FSFile *file);
    virtual ~RTSMap();
    virtual void FUN_0051183b(S32 x, S32 y) = 0;                    // a corner has gone under water or come out
    virtual RTSTile *FUN_00511531(float height) = 0;                // the next tile
    virtual void FUN_00511577(U32 count) = 0;                       // makes so many
    virtual void FUN_005117e6(RTSUnit *unit) = 0;                   // the ground under a unit has moved
    virtual RTSTile *FUN_00512878(U32 major, U32 minor, FSFile *file, U32 x, U32 y) = 0;   // loads a tile

    RTSTile *GetTile(U32 x, U32 y)
    {
        return x < mSize && y < mSize ? mTiles[y * mSize + x] : NULL;
    }

    GETerrainMesh &GetTerrainMesh() { return mTerrainMesh; }
    std::vector<RTSHighlight> &GetHighlights() { return mHighlights; }      // (our name)
    float GetMeshZ(float x, float y) { return GetTerrainMesh().GetMeshZ(x, y); }        // (our name)
    bool IsOnEdge(S32 x, S32 y) const
    {
        return x + y == mLeftEdge || y - x == mPlayableHeight || x + y == mRightEdge || x - y == mPlayableHeight;
    }
    RTSTile *FUN_0040dd00(const U2DPoint<S32> &tile)            // NULL outside
    {
        return GetTile(tile.GetX(), tile.GetY());
    }
    U32 GetPlayerCount() const { return mPlayerCount; }
    float GetMaximumSlope() const { return mMaximumSlope; }         // (our name)
    S32 GetSize() const { return mSize; }               // (our name)
    const U32 &GetWidth() const { return *(const U32 *)&mSize; }          // (our name)
    const U32 &GetHeight() const { return *(const U32 *)&mSize; }         // (our name)

    // the change of a corner's height goes on outwards while the slope is too steep; each
    // of these four does one side and gives how far it got
    S32 FUN_005177a0(S32 left, S32 right, S32 y, float slope, float part);
    S32 FUN_005178cb(S32 left, S32 right, S32 y, float slope, float part);
    S32 FUN_005179f9(S32 x, S32 top, S32 bottom, float slope, float part);
    S32 FUN_00517b09(S32 x, S32 top, S32 bottom, float slope, float part);
    S32 FUN_00517c10(U32 x, U32 y);                     // how many of a tile's corners are much higher than its lowest
    void FUN_00517e3a();                                // nobody has seen anything
    void FUN_00517f12();                                // shows no areas any more
    void FUN_00517f1d(S32 x, S32 y);                    // the tiles around a corner whose height has changed
    S32 FUN_00518090(U32 x, U32 y, U32 fromX, U32 fromY, float slope);  // a corner after its neighbour: 1 lowered, -1 raised
    void FUN_005182e2(S32 width, S32 height, U32 playerCount, bool withTiles);
    void FUN_00518435();                                // gives the coloured rectangles their colours back
    RTSTile *FUN_005185ca(const GE3DPoint &point, S32 &x, S32 &y);  // the tile closest to a point
    bool FUN_00518610(U32 x, U32 y);                    // whether a tile is flat enough
    bool FUN_0051871b(U32 x, U32 y, U32 distance);      // whether it's that far from the map's edges
    RTSTile *FUN_00518817(const GE3DLine &line, U32 &x, U32 &y, bool waterToo);     // what a line meets first: the tile
    RTSTile *FUN_005189ac(const GE3DLine &line, GE3DPoint &point, bool waterToo);   // and the point
    const GEColor &FUN_00518b3c(U32 x, U32 y, S32 corner);
    void FUN_00518cb8(S32 &left, S32 &right, S32 &top, S32 &bottom, float z, float limit, float slope, float part, bool isSet);
    void FUN_00519015();                                // deletes the tiles' pointers
    void FUN_00519022(RTSPlayer *player);               // what it saw before is shown
    void FUN_005190ae(RTSPlayer *player);               // the player has seen all of it once
    void FUN_005191ec(const std::vector<U2DRectangle<S32> > &areas);    // shows the edge of all of them

    std::vector<RTSHighlight> mHighlights;      // 4 (our name)
    TSCriticalSection *mCriticalSectionForColoredRectangles;        // 14 the original's name (its check at 00517727)
    U32 mUnknown18;
    GETerrainMesh mTerrainMesh;         // 1c
    std::vector<RTSColoredRectangle> mColoredRectangles;            // 1816b0
    std::vector<GEGridLine<S32> > mUnknown1816c0;   // 1816c0 the edges of the areas shown
    U32 mUnknown1816d0;
    RTSTile **mTiles;                   // 1816d4 a row after the other
    float mMaximumSlope;                // 1816d8
    float mUnknown1816dc;               // 1816dc
    float mUnknown1816e0;               // 1816e0
    S32 mUnknown1816e4;                 // 1816e4 how far the last change went to the left
    S32 mUnknown1816e8;                 // 1816e8 and to the right
    // the map is a rhombus on its corner: x + y and x - y of its edges
    S32 mLeftEdge;                      // 1816ec x + y, one side
    S32 mRightEdge;                     // 1816f0 and the other
    S32 mPlayableHeight;                // 1816f4 the difference, both ways
    S32 mPlayableWidth;                 // 1816f8
    S32 mSize;                          // 1816fc in tiles, both ways: the sum of the two
    U32 mPlayerCount;                   // 181700
    bool mIsCreated;                    // 181704

    static const float DAT_0082c5f0;    // how much of mMaximumSlope a flat tile may have
    static float DAT_009130e4;          // the mMaximumSlope of the map

    // the names of what is saved
    static UString DAT_00913098;
    static UString DAT_00913080;
    static UString DAT_00913070;
};

ASSERT_SIZE(RTSMap, 0x181708);

#endif
