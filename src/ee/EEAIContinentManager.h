// EEAIContinentManager: the map as the path finding sees it: continents and
// their parts. What finds them isn't decompiled yet.
// docs/PATHFINDING.md.
#ifndef EE_EEAICONTINENTMANAGER_H
#define EE_EEAICONTINENTMANAGER_H

#include "../common/Types.h"
#include "../lle/U2DPoint.h"
#include "EEAIChokePoint.h"
#include "EEAIContinent.h"
#include "EEAIForest.h"
#include "EEAIHill.h"
#include "EEAIPathSectorRegionInformation.h"
#include "EEAIPathArea.h"
#include "EEAIRectangleArea.h"
#include "EEUnit.h"

class EEAIPathSector;
class EEAIArea;
class EEAIPathSubSector;
class EEComplexUnit;
class EEUnit;
class RTSMap;
class URandom;

class EEAIContinentManager {
public:
    EEAIContinentManager();
    virtual ~EEAIContinentManager();

    bool IsOnMap(U32 x, U32 y) const { return x < mWidth && y < mHeight; }

    EEAIContinent *FUN_0042c48a(U16 number) const;                         // by its number
    EEAIContinent *GetContinent(U16 number) { return mContinents[number]; }     // the same, inline (our name)
    EEAIContinent *FindContinent(U16 number) const { return mContinents[number]; }  // the same, const (our name)
    // whether there's a way from one continent to another (our name)
    bool IsConnected(U16 from, U16 to) const { return (mUnknownfc + from * mContinentCount)[to]; }

    EEAIArea *FUN_004111f6(U32 id)                              // an area by its mID, or NULL
    {
        std::map<U32, EEAIArea *>::iterator area = mAreasByID.find(id);
        return area != mAreasByID.end() ? (*area).second : NULL;
    }
    U32 GetNextID() { return ++mLastID; }                       // (our name)
    bool FUN_004264bc(S32 x, S32 y, U16 continent) const;             // whether a tile is beside a continent, or in it
    void FUN_0042559f(std::vector<U16> &continents, U16 continent) const; // those that one gets to from one
    void FUN_00425541(std::vector<U16> &continents, U16 continent) const; // the same with itself
    static void FUN_00422af4();                                 // forgets everything, for the end of a game
    void FUN_00422d7b(EEAIChokePoint *chokePoint);              // one more choke point
    void FUN_00422f63(EEAIRectangleArea *area);                         // and rectangle
    bool FUN_00425601(const std::vector<U2DPoint<S32> > &tiles) const;    // whether one of them is in mUnknown1c
    bool FUN_0042566f(const std::vector<U2DPoint<S32> > &tiles) const;    // whether a ship gets from each to each
    EEAIChokePoint *FUN_004257c2(const U2DPoint<S32> &tile) const;    // that a tile is in, or NULL
    void FUN_00425834(std::vector<EEAIChokePoint *> &chokePoints, U16 number, bool isCleared) const;  // a continent's; 0: all
    U2DPoint<S32> FUN_004258f9(const U2DPoint<S32> &tile) const;      // the land that's nearest to a tile
    void FUN_00425be4(U16 number, U2DPoint<S32> &center) const;       // the middle of a continent
    void FUN_00425c0e(U16 number, std::vector<U2DPoint<S32> > &tiles) const;  // and its tiles
    U16 FUN_00425c31(U32 x, U32 y) const;                             // these look through a square for a tile's continent
    EEAIContinent *FUN_00425c50(U32 x, U32 y) const;
    EEAIHill *FUN_00425d38(const U2DPoint<S32> &tile) const;          // that a tile is in, or NULL
    U16 FUN_00425db0(unsigned char kind);                       // the largest continent of a kind; 0: of all
    U16 FUN_00425e8d();                                         // an id for a new subsector
    U16 FUN_00425ece();                                         // and for a new path area
    EEAIPathSubSector *FUN_0042602d(U32 x, U32 y) const;              // these look through a square for a tile's subsector
    U16 FUN_0042609f(U32 x, U32 y) const;
    // any area of a type, on a continent (0: wherever)
    EEAIArea *FUN_004260bb(U32 type, URandom &random, U16 continent) const;
    EEAIContinent *FUN_00426168(unsigned char kind, URandom &random);   // any continent of a kind; 0: of all
    EEAIRectangleArea *FUN_00426254(const U2DPoint<S32> &tile) const; // that a tile is in, or NULL
    U16 FUN_004262b5(EEUnit *unit) const;                             // the number of the continent it's on
    bool FUN_004262ff(S32 x, S32 y, std::vector<U2DPoint<S32> > &tiles, U16 continent) const;  // 004264bc, with those tiles
    bool FUN_004264fc(U16 number, unsigned char kind) const;          // whether all beside a continent are of a kind
    bool FUN_0042c4f6(S32 x, S32 y) const;                            // whether a tile is in mUnknown1c
    EEAIPathSector *FUN_0042c51f(U16 number) const;                   // by its number
    U16 FUN_0042c557(U32 x, U32 y) const;                             // the id of a tile's subsector, or 0
    void FUN_0042c59a(EEAIPathSector *sector);                  // one more square
    S32 FUN_00425632(U32 x, U32 y) const;                             // a tile's mUnknown14, 0 outside
    unsigned short FUN_00412f4c(U32 x, U32 y) const;                  // the number of a tile's continent, or 0
    void FUN_00427d42(RTSMap *map);                             // for a new game
    void FUN_00426a47(RTSMap *map);                             // finds them all anew
    EEAIContinent *FUN_0041c537(U32 x, U32 y) const;                  // the continent a tile is in, or NULL
    EEAIContinent *GetContinentAt(U32 x, U32 y) const                 // our name for the inline one
    {
        U16 number = FUN_00412f4c(x, y);
        return number != 0 ? FUN_0042c48a(number) : NULL;
    }
    EEAIContinent *FUN_0042c4c2(const U2DPoint<S32> &tile) const;     // the same
    EEAIContinent *FUN_0042c49a(EEUnit *unit) const;                  // that a unit is in
    EEAIForest *FUN_0042c4d5(EEUnit *unit) const;                     // the forest that a unit is in, or NULL
    U16 FUN_0041e111(EEUnit *unit) const;                             // the number of the continent it's on, or 0
    EEAIPathArea *FUN_00425f16(const U2DPoint<S32> &tile) const;     // the area that a tile is in
    EEAIPathSubSector *FUN_0042c52f(U32 x, U32 y) const;              // the subsector that a tile is in
    EEAIPathArea *FUN_00492948(EEUnit *unit) const                    // that a unit is in
    {
        return FUN_00425f16(U2DPoint<S32>(unit->mTileX, unit->mTileY));
    }
    U16 FUN_005f84d8(const U2DPoint<S32> &tile) const     // the id of the tile's area, or 0
    {
        EEAIPathArea *area = FUN_00425f16(tile);
        if (area != NULL)
            return area->mID;
        return 0;
    }

    EEAIPathSector *FUN_00425fd4(const U2DPoint<S32> &tile) const;    // the square that a tile is in, or NULL
    EEAIPathSector *FUN_004612ce(EEUnit *unit);                 // that a unit is in

    // whether there's a way from one continent to another
    bool IsConnected(EEAIContinent *from, EEAIContinent *to) const
    {
        return mUnknownfc[from->GetNumber() * mContinentCount + to->GetNumber()];
    }
    bool FUN_004256be(EEComplexUnit *unit, S32 x, S32 y) const;       // whether the unit can get to a tile
    U16 FUN_00425f9f(const U2DPoint<S32> &tile, S32 which) const;     // 1 or 2: of the area of the tile

    EEAIPathSubSector *GetSubSectorAt(const U2DPoint<S32> &tile) const { return FUN_0042c52f(tile.GetX(), tile.GetY()); }
    EEAIForest *FUN_00425cc3(const U2DPoint<S32> &tile) const;        // that a tile is in, or NULL
    U16 FUN_006129b1(const U2DPoint<S32> &tile) const                 // its number, or 0
    {
        EEAIForest *forest = FUN_00425cc3(tile);
        return forest != NULL ? forest->mNumber : 0;
    }
    // whether two tiles are on the same continent (our name)
    bool IsSameArea(U32 x, U32 y, U32 otherX, U32 otherY) const
    {
        U16 area = FUN_00412f4c(otherX, otherY);
        return FUN_00412f4c(x, y) == area;
    }
    bool FUN_0061296a(EEUnit *unit, EEUnit *other) const              // whether both are on the same continent
    {
        S32 y = unit->mTileY;
        S32 x = unit->mTileX;
        U16 area = FUN_00412f4c(other->GetTileX(), other->GetTileY());
        return FUN_00412f4c(x, y) == area;
    }

    EEAIForest *GetForest(U16 number) const { return mForests[number]; }           // (our names)
    U32 GetForestCount() const { return mForests.size(); }

    void FUN_0042823e(EEAIArea *area);                          // forgets an area
    void FUN_004285c6(EEUnit *unit);
    void FUN_004288a7(EEUnit *unit, bool isGate);               // a building stands in the way
    void FUN_0042c464(EEAIArea *area);                          // knows an area

    EEAIPathSubSector *FUN_004a66e7(U16 id) const { return mSubSectors[id]; }
    U32 FUN_004a66f7() const { return mSubSectors.size(); }
    std::vector<EEAIPathSubSector *> &GetSubSectors() { return mSubSectors; }   // (our name)
    bool FUN_004278c3();                                        // changes the graph; false when it can't now

    std::map<U32, EEAIArea *> mAreasByID;                       // 4   all of them, by their mID (our name)
    std::map<U16, std::vector<U2DPoint<S32> > > mChangedTiles;  // 10  by the number of their sector (our name)
    std::vector<U2DPoint<S32> > mUnknown1c;                     // 1c  in order
    std::vector<U2DPoint<S32> > mUnknown2c;                     // 2c
    std::vector<EEAIContinent *> mContinents;                   // 3c  these by their numbers, 0 isn't used (our names)
    std::vector<EEAIPathSector *> mSectors;                     // 4c
    std::vector<EEAIPathSubSector *> mSubSectors;               // 5c
    std::vector<EEAIForest *> mForests;                         // 6c
    std::vector<EEAIPathArea *> mAreas;                         // 7c
    std::vector<EEAIHill *> mHills;                             // 8c
    std::vector<EEAIChokePoint *> mChokePoints;                 // 9c
    std::vector<EEAIRectangleArea *> mRectangleAreas;           // ac
    std::vector<U16> mFreeSubSectorIDs;                         // bc  given back (our names)
    std::vector<U16> mFreeAreaIDs;                              // cc
    EEAIPathSectorRegionInformation mSectorRegions;             // dc  the squares
    S32 *mUnknownf0;                                            // f0  for each tile
    // for each tile, x * mWidth + y; NULL while they are being looked for (our names)
    U16 *mTileContinents;                                       // f4
    U16 *mTileSubSectors;                                       // f8
    bool *mUnknownfc;                                           // fc  for each two continents
    U32 mState;                                                 // 100 2: the subsectors aren't there yet (our name)
    U32 mLastID;                                                // 104 an area's
    U32 mUnknown108;                                            // 108
    U16 mNextAreaID;                                            // 10c (our names)
    U16 mLastSubSectorID;                                       // 10e
    U32 mUnknown110;                                            // 110 its checksum
    U32 mUnknown114;                                            // 114
    U32 mUnknown118;                                            // 118
    U32 mWaterTileCount;                                        // 11c (our names)
    U32 mLandTileCount;                                         // 120
    S32 mContinentCount;                                        // 124 with the 0 that isn't one
    U32 mWidth;                                                 // 128 in tiles
    U32 mHeight;                                                // 12c
    bool mUnknown130;                                           // 130
};

extern EEAIContinentManager DAT_00917bc8;

#endif
