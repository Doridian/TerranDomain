// EEAIArea: some tiles that belong together: a continent, a part of one, a town,
// a herd's. docs/PATHFINDING.md.
#ifndef EE_EEAIAREA_H
#define EE_EEAIAREA_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/U2DConvexHull.h"
#include "../lle/U2DPoint.h"
#include "../lle/U2DSparseArray.h"

class EEComplexUnit;
class EEInfluenceTable;

// what an area is (our names)
enum {
    kAreaContinent = 1,
    kAreaChokePoint = 2,
    kAreaForest = 3,
    kAreaTown = 5,
    kAreaHill = 7,
    kAreaRectangle = 8,
    kAreaHerd = 9,
    kAreaPath = 10
};

class EEAIArea {
public:
    EEAIArea();
    virtual ~EEAIArea();
    virtual void FUN_00411220(const std::vector<U2DPoint<S32> > &tiles, bool isUpdated);    // adds some
    virtual void FUN_00411242(const std::vector<U2DPoint<S32> > &tiles);        // has only these from now on
    virtual void FUN_00411396(std::vector<EEComplexUnit *> &units);             // adds the units on its tiles
    virtual void FUN_004113bc(std::vector<EEComplexUnit *> &units);             // and those in its hull
    virtual U2DPoint<S32> FUN_00411423(const U2DPoint<S32> &tile);  // its tile that's nearest
    virtual U2DPoint<S32> FUN_004113e2(const U2DPoint<S32> &tile);  // the same of its hull
    // where it and another are nearest to each other: a tile of this one, a place of the other's hull
    virtual bool FUN_0041143b(EEAIArea *other, U2DPoint<S32> &tile, U2DPoint<S32> &othersTile);
    virtual U2DPoint<S32> FUN_004115b4();                           // any of its tiles
    virtual void FUN_0041166f();                                    // its hull anew, from its tiles
    virtual bool FUN_004116bc(const U2DPoint<S32> &tile);           // takes one away

    U32 GetUniqueID() const { return mID; }                         // (our name)
    void FUN_004112a0(EEInfluenceTable *table);                     // the regions of the map it's in
    float FUN_0041135b(EEAIArea *other);                            // the square of the distance of the two hulls
    void FUN_004115eb(std::vector<U2DPoint<S32> > &tiles);          // the tiles its hull's edge goes through
    // whether a tile is in it
    bool FUN_0040dd2e(const U2DPoint<S32> &tile);
    bool GetIsInHull(const U2DPoint<S32> &tile) const { return mHull.FUN_0040dda4(tile); }      // (our name)

    U2DSparseArrayPointContainer mTiles;                        // 4
    U2DConvexHull<S32> mHull;                                   // 20
    U2DRectangle<S32> mRegions;                                 // 50  of the influence table
    U32 mID;                                                    // 60
    U32 mType;                                                  // 64  kAreaContinent and so on
};

ASSERT_SIZE(EEAIArea, 0x68);

#endif
