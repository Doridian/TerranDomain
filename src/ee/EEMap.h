// EEMap: the game's map: what the ground is made of, where the water is, the cliffs,
// and which units and effects are where. docs/MAP.md.
#ifndef EE_EEMAP_H
#define EE_EEMAP_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/FSPersistent.h"
#include "../lle/U2DRectangle.h"
#include "../lle/URandom.h"
#include "EETile.h"
#include "RTSMap.h"
#include "RTSRegionTable.h"
#ifdef PORT
#include "../common/Edition.h"
#include "../common/RandomMap.h"
#endif

#include <stdio.h>
#include <vector>

class EECliffTerrainTable;
class EEComplexUnit;
class EEEffect;
class EEPlayer;
class GE2DPoint;
class GE3DPoint;

// The effects by where they are
class EEEffectsTable : public RTSRegionTable<EEEffect *> {
public:
    EEEffectsTable(RTSMap *map, S32 tilesPerRegion) : RTSRegionTable<EEEffect *>(map, tilesPerRegion) {}
    virtual ~EEEffectsTable() {}
};

ASSERT_SIZE(EEEffectsTable, 0x18);

class EEMap : public RTSMap, public FSPersistent {
public:
#ifdef PORT
    virtual void GetChecksum(ESChecksum &checksum) const { RTSMap::GetChecksum(checksum); }    // both bases have it
#else
    using RTSMap::GetChecksum;                          // both bases have it
#endif

    EEMap();
    EEMap(S32 width, S32 height, U32 playerCount, S32 terrain);
    virtual S32 Load(U32 major, U32 minor, FSFile *file);
    virtual S32 Save(U32 major, U32 minor, FSFile *file);
    virtual ~EEMap();
    virtual void FUN_0051183b(S32 x, S32 y);
    virtual RTSTile *FUN_00511531(float height);
    virtual void FUN_00511577(U32 count);
    virtual void FUN_005117e6(RTSUnit *unit);
    virtual RTSTile *FUN_00512878(U32 major, U32 minor, FSFile *file, U32 x, U32 y);
    virtual void FUN_00512928(FILE *file);              // all of it, for the out of sync dump
    virtual FSPersistent *CreateDefault() const;

    void FUN_005119db(S32 width, S32 height, U32 playerCount);      // makes it anew, flat
    void FUN_005123b3();                                // clears the members, and registers the textures and colours
    void FUN_0051371f();                                // gives the mesh all terrains' textures and colours
    U32 FUN_00511de6();                                 // a part of it for the checksum, another each time
    bool FUN_0051200b(U32 x, U32 y, GE3DPoint &location); // the middle of a tile
    RTSTile *FUN_004039ac(const U2DPoint<S32> &tile) { return FUN_004039ac(tile.GetX(), tile.GetY()); }   // our name for the inline one
    RTSTile *FUN_004039ac(U32 x, U32 y);                // the same as GetTile, but never inline
    RTSTile *FUN_0040dd00(const U2DPoint<S32> &at);
    KEPT FUN_006040f1(U32 x, U32 y);                   // a tile's highest corner
    KEPT FUN_0060427f(U32 x, U32 y);                   // and its lowest
    RTSTile *GetClosestTile(const GE3DPoint &point, S32 &x, S32 &y) { return FUN_005185ca(point, x, y); }
    S32 FUN_00513ae5() const                            // how many tiles it has, those in the rhombus
    {
        S32 width = mPlayableWidth - 1;
        S32 height = mPlayableHeight - 1;
        return mSize * mSize - 2 * ((S32)(height * (height + 1) * 0.5f) + (S32)(width * (width + 1) * 0.5f));
    }

    // what is at a point of the screen
    void FUN_00512075(const GE2DPoint &screen, GE3DLine &line);     // the line through it
    RTSTile *FUN_00511f4d(const GE2DPoint &screen, S32 &x, S32 &y); // the closest tile
    RTSTile *FUN_00512344(const GE2DPoint &screen, U32 &x, U32 &y, bool waterToo);  // the tile that is seen there
    RTSTile *FUN_0051237d(const GE2DPoint &screen, GE3DPoint &point, bool waterToo);    // and the point

    // the point on the ground below or above another
    void FUN_004c0201(const GE3DPoint &point, GE3DPoint &ground);
    KEPT FUN_0051216a(const GETransformation &location);           // how the ground slopes there, ahead
    KEPT FUN_00512257(const GETransformation &location);           // and to the side

    // a player sees what water is in the radius, once or as long as a unit is there
    void FUN_005129ce(EEPlayer *player, float x, float y, float radius, bool isOnce);
    KEPT GetMiddle(S32 tile) const { return tile + 0.5f; }          // (our name)
    void FUN_00511b5b(EEPlayer *player, float x, float y, float radius, bool isOnce);  // the counterpart
    void FUN_00511694(U32 playerCount);                 // for so many

    // what the ground is. A rectangle has its sides, and corners in the colours of a row of
    // dbterraintype except on the outside
    void FUN_00513941(U32 x, U32 y, U32 terrain, bool hasOld);      // a tile's textures, a row of dbterrain
    void FUN_00512c6a(S32 left, S32 right, S32 top, S32 bottom, U32 terrain, U32 colors);
    void FUN_00512d13(S32 x, S32 y, U32 terrain);       // around one corner, and the tile
    void FUN_00512dfb(S32 left, S32 right, S32 top, S32 bottom, U32 colors);        // only the colours
    // the steep tiles in a part of the map (the last without) become cliffs, and those that aren't
    // any more get the usual ground
    void FUN_00512fb0(U32 left, U32 right, U32 bottom, U32 top);
    void FUN_0051357b(U32 left, U32 right, U32 bottom, U32 top);
    void FUN_00513923(S32 cliffTerrain);                // another kind of cliffs, everywhere

    bool FUN_00492878(S32 x, S32 y) const;                      // whether a tile is on the edge of it
    bool FUN_00492878(const U2DPoint<S32> &tile) const { return FUN_00492878(tile.GetX(), tile.GetY()); }   // our name for the inline one
    bool FUN_0063a412(const U2DPoint<S32> &tile) const          // the same
    {
        S32 y = tile.GetY();
        S32 x = tile.GetX();
        return x + y == mLeftEdge || y - x == mPlayableHeight || x + y == mRightEdge || x - y == mPlayableHeight;
    }
    bool GetIsIslands() const { return (mUnknown181730 & 1) == 1; }     // these two (our names)
    bool GetIsWithoutSea() const { return (mUnknown181730 & 2) == 2; }
    // whether players start apart from each other: what the computer player asks. In The Art of Conquest planets are
    // as good as islands (aoc:0042ed4b)
#ifdef PORT
    bool GetIsPlanets() const { return IsConquest() && (mUnknown181730 & kPlanetsMap) != 0; }      // (our name)
    bool GetIsApart() const { return GetIsIslands() || (IsConquest() && (mUnknown181730 & kPlanetsMap) != 0); }
#else
    bool GetIsApart() const { return GetIsIslands(); }
#endif

    URandom mRandom;                                    // 181710
    EEEffectsTable *mEffectRegions;                     // 181720 squares of 10 tiles
    RTSRegionTable<EEComplexUnit *> *mUnitRegions;      // 181724 and of 3
    EETile *mTileArray;                                 // 181728 all tiles, mTiles points to them
    U32 *mSeenBy;                                       // 18172c and what they have as theirs
    U32 mUnknown181730;                                 // 181730 flags of the kind of map
    U32 mDefaultTerrain;                                // 181734 a row of dbterrain, as are the tiles' texture sets
    U32 mNextTile;                                      // 181738 the first in mTileArray that isn't used
    U32 mTileCount;                                     // 18173c
    U32 mCliffTerrain;                                  // 181740 a row of dbcliffterrain
    U32 mChecksumPosition;                              // 181744

    static const float DAT_0082c550;                    // how steep the ground can be: mMaximumSlope
};

ASSERT_SIZE(EEMap, 0x181748);

// the tiles that a circle touches: ee:00635288, another file's
void FUN_00635288(const GE3DPoint &center, float radius, std::vector<U2DPoint<S32> > &tiles);

extern bool DAT_009128cb;                               // false once the ground has changed

#endif
