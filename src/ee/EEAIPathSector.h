// EEAIPathSector: one of the squares that the path finding divides the map into,
// each in turn into subsectors. docs/PATHFINDING.md.
#ifndef EE_EEAIPATHSECTOR_H
#define EE_EEAIPATHSECTOR_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/U2DPoint.h"
#include "../lle/U2DRectangle.h"

#include <map>
#include <vector>

class EEAIContinent;
class EEAIPathArea;
class EEAIPathSubSector;

class EEAIPathSector {
public:
    EEAIPathSector();
    virtual ~EEAIPathSector();

    void FUN_0042e564(EEAIContinent *continent);                // a continent is in it, too
    void FUN_0042e5c1(U16 area);                                // a path area is
    EEAIPathArea *FUN_0042e63f(const U2DPoint<S32> &tile);      // which of its path areas a tile is in, or NULL
    void FUN_0042e696();                                        // deletes its subsectors
    void FUN_0042e6d8(U16 area);                                // a path area is no longer in it

    void SetPlace(const U2DPoint<S32> &place, const U2DRectangle<S32> &tiles)
    {
        mPlace = place;
        mTiles = tiles;
    }

    std::map<U16, EEAIPathSubSector *> mSubSectors;     // 4   by their ids
    std::vector<EEAIContinent *> mContinents;           // 10  the subsectors'
    std::vector<U16> mAreas;                            // 20  the ids of the subsectors' path areas, in order
    U2DRectangle<S32> mTiles;                           // 30
    U2DPoint<S32> mPlace;                               // 40  its place among the squares
    U16 mNumber;                                        // 48
};

ASSERT_SIZE(EEAIPathSector, 0x4c);

#endif
