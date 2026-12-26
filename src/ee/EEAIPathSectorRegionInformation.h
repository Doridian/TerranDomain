// EEAIPathSectorRegionInformation: how the map is divided into the squares of the
// path finding (EEAIPathSector). docs/PATHFINDING.md.
#ifndef EE_EEAIPATHSECTORREGIONINFORMATION_H
#define EE_EEAIPATHSECTORREGIONINFORMATION_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/U2DPoint.h"

class RTSMap;

class EEAIPathSectorRegionInformation {
public:
    EEAIPathSectorRegionInformation();
    virtual ~EEAIPathSectorRegionInformation() {}

    U2DPoint<S32> FUN_0042c294(const U2DPoint<S32> &place);     // a square's last tile, by its place
    void FUN_0042e476();                        // there are none
    void FUN_0042e485(RTSMap *map, S32 size);   // divides a map into squares of so many tiles

    S32 mSize;                                  // 4   in tiles, both ways (our names)
    S32 mTileCount;                             // 8
    S32 mCountX;                                // c   how many squares
    S32 mCountY;                                // 10
};

ASSERT_SIZE(EEAIPathSectorRegionInformation, 0x14);

#endif
