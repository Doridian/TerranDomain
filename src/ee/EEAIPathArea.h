// EEAIPathArea: an area of a continent that the path finding treats as one: all of
// it is of one kind. docs/PATHFINDING.md.
#ifndef EE_EEAIPATHAREA_H
#define EE_EEAIPATHAREA_H

#include "EEAIArea.h"

// what the tiles of a path area are (our names). The shore's shallow water, and the deep
// water beside it, are apart by the sign of RTSTile::mUnknown14.
enum {
    kPathAreaLand = 1,
    kPathAreaDeepWater = 2,
    kPathAreaCliff = 3,
    kPathAreaForest = 4,
    kPathAreaBuilding5 = 5,             // a building of player 0
    kPathAreaOutside = 6,               // beyond the map's edge
    kPathAreaShallow = 7,
    kPathAreaShallowNegative = 8,
    kPathAreaShallowPositive = 9,
    kPathAreaDeepNegative = 10,
    kPathAreaDeepPositive = 11,
    kPathAreaBuilding = 12,
    kPathAreaWall = 13,
    kPathAreaGate = 14,
#ifdef PORT
    kPathAreaSpace = 15                 // The Art of Conquest's
#endif
};

class EEAIPathArea : public EEAIArea {
public:
    EEAIPathArea();
    virtual ~EEAIPathArea() {}

    U16 GetID() const { return mID; }           // (our names)
    U16 GetContinent() const { return mContinent; }
    void FUN_0042e3e6(U16 sector);              // it's in one more sector

    std::vector<U16> mSectors;                  // 68  the numbers of the sectors it has subsectors in, in order (our name)
    U16 mContinent;                             // 78  its number
    U16 mID;                                    // 7a
    S32 mKind;                                  // 7c  kPathAreaLand and so on, as EEAIContinentManager::FUN_00422934 says
    S32 mUnitID;                                // 80  the building's that it's under, or -1 (our name)
    U16 mShipArea;                              // 84  the same for all that a ship gets to from it, or 0 (our name)
    U16 mLandArea;                              // 86  and for what walks (our name)
};

ASSERT_SIZE(EEAIPathArea, 0x88);

#endif
