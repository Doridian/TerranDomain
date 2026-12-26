// EEAIContinentManager: the map as the path finding sees it: continents and
// their parts. It isn't decompiled yet: this is only what units need of it.
// docs/PATHFINDING.md.
#ifndef EE_EEAICONTINENTMANAGER_H
#define EE_EEAICONTINENTMANAGER_H

#include "../common/Types.h"
#include "../lle/U2DPoint.h"
#include "EEAIContinent.h"
#include "EEAIPathArea.h"
#include "EEUnit.h"

class EEAIPathSector;
class EEAIArea;
class EEAIPathSubSector;
class EEComplexUnit;
class EEAIPathArea;
class EEUnit;
class RTSMap;

class EEAIContinentManager {
public:
    bool IsOnMap(U32 x, U32 y) const { return x < mWidth && y < mHeight; }

    EEAIContinent *GetContinent(U16 number) { return mContinents[number]; }     // (our name)
    // whether there's a way from one continent to another (our name)
    bool IsConnected(U16 from, U16 to) const { return (mUnknownfc + from * mUnknown124)[to]; }

    U32 GetNextID() { return ++mLastID; }                       // (our name)
    bool FUN_004264bc(S32 x, S32 y, U16 continent);             // whether a tile is beside a continent, or in it
    void FUN_0042559f(std::vector<U16> &continents, U16 continent); // those that one gets to from one
    S32 FUN_00425632(U32 x, U32 y);                             // a tile's mUnknown14, 0 outside
    unsigned short FUN_00412f4c(U32 x, U32 y);                  // the id of a tile's area, or 0
    void FUN_00427d42(RTSMap *map);                             // for a new game
    void FUN_00426a47(RTSMap *map);                             // finds them all anew
    EEAIContinent *FUN_0041c537(U32 x, U32 y);                  // the continent a tile is in, or NULL
    EEAIContinent *FUN_0042c4c2(const U2DPoint<S32> &tile);     // the same
    EEAIContinent *FUN_0042c49a(EEUnit *unit);                  // that a unit is in
    EEAIPathArea *FUN_0042c4d5(EEUnit *unit);                   // the area of it that a unit is in
    U16 FUN_0041e111(EEUnit *unit);                  // the id of that area, or 0
    EEAIPathArea *FUN_00425f16(const U2DPoint<S32> &tile);     // the area that a tile is in
    EEAIPathSubSector *FUN_0042c52f(U32 x, U32 y);              // the subsector that a tile is in
    U16 FUN_005f84d8(const U2DPoint<S32> &tile)     // the id of the tile's area, or 0
    {
        EEAIPathArea *area = FUN_00425f16(tile);
        if (area != NULL)
            return area->mID;
        return 0;
    }

    EEAIPathSector *FUN_00425fd4(const U2DPoint<S32> &tile);    // the square that a tile is in, or NULL
    EEAIPathSector *FUN_004612ce(EEUnit *unit);                 // that a unit is in

    // whether there's a way from one continent to another
    bool IsConnected(EEAIContinent *from, EEAIContinent *to) const
    {
        return mUnknownfc[from->GetNumber() * mUnknown124 + to->GetNumber()];
    }
    bool FUN_004256be(EEComplexUnit *unit, S32 x, S32 y);       // whether the unit can get to a tile
    U16 FUN_00425f9f(const U2DPoint<S32> &tile, S32 which);     // 1 or 2: of the area of the tile

    EEAIPathSubSector *FUN_0042c52f(const U2DPoint<S32> &tile) { return FUN_0042c52f(tile.GetX(), tile.GetY()); }
    U16 FUN_00425db0(unsigned char kind);           // the number of the biggest continent of a kind
    EEAIArea *FUN_004257c2(const U2DPoint<S32> &tile);          // these two find an area of the tile's continent
    EEAIArea *FUN_00425d38(const U2DPoint<S32> &tile);          // of two other kinds that the tile is in, or NULL
    void FUN_00425834(std::vector<EEAIPathArea *> &areas, U16 continent, bool);     // a continent's path areas
    EEAIPathArea *FUN_00425cc3(const U2DPoint<S32> &tile);      // that a tile is in, or NULL
    U16 FUN_006129b1(const U2DPoint<S32> &tile)                 // the same by looking for it
    {
        EEAIPathArea *area = FUN_00425cc3(tile);
        return area != NULL ? area->mNumber : 0;
    }
    // whether two tiles are in the same area (our name)
    bool IsSameArea(U32 x, U32 y, U32 otherX, U32 otherY)
    {
        U16 area = FUN_00412f4c(otherX, otherY);
        return FUN_00412f4c(x, y) == area;
    }
    bool FUN_0061296a(EEUnit *unit, EEUnit *other)              // whether both are in the same path area
    {
        S32 y = unit->mTileY;
        S32 x = unit->mTileX;
        U16 area = FUN_00412f4c(other->GetTileX(), other->GetTileY());
        return FUN_00412f4c(x, y) == area;
    }

    EEAIPathArea *GetPathArea(U16 number) { return mPathAreas[number]; }     // (our names)
    U32 GetPathAreaCount() const { return mPathAreas.size(); }

    void FUN_0042823e(EEAIArea *area);                          // forgets an area
    void FUN_004285c6(EEUnit *unit);
    void FUN_004288a7(EEUnit *unit, bool isGate);               // a building stands in the way
    void FUN_0042c464(EEAIArea *area);                          // knows an area

    EEAIPathSubSector *FUN_004a66e7(U16 id) const { return mSubSectors[id]; }
    U32 FUN_004a66f7() const { return mSubSectors.size(); }
    std::vector<EEAIPathSubSector *> &GetSubSectors() { return mSubSectors; }   // (our name)
    bool FUN_004278c3();                                        // changes the graph; false when it can't now

    unsigned char mUnknown0[0x3c];
    std::vector<EEAIContinent *> mContinents;                   // 3c by their numbers (our name)
    unsigned char mUnknown4c[0x10];
    std::vector<EEAIPathSubSector *> mSubSectors;               // 5c by their ids
    std::vector<EEAIPathArea *> mPathAreas;                     // 6c by their numbers
    unsigned char mUnknown7c[0x80];
    bool *mUnknownfc;                                           // fc  for each two continents
    unsigned char mUnknown100[4];
    U32 mLastID;                                                // 104 an area's
    unsigned char mUnknown108[8];
    U32 mUnknown110;                                            // 110 its checksum
    unsigned char mUnknown114[0x10];
    S32 mUnknown124;                                            // 124
    U32 mWidth;                                                 // 128 in tiles
    U32 mHeight;                                                // 12c
};

extern EEAIContinentManager DAT_00917bc8;

#endif
