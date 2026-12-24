// EEIslandClumps: land with water (or, with TeamGrowth, only land of its own
// team) between it and the others'.
#ifndef RMAP_ISLANDCLUMPS_H
#define RMAP_ISLANDCLUMPS_H

#include "LandClumps.h"

class EEIslandClumps : public EELandClumps {
public:
    EEIslandClumps(RandomMap &map, BoolGrid &taken, std::vector<S32> &radii, U32 count, float chaos, U32 tiles,
                   U32 tilesPerClump, S32 area, bool isNeutral, bool isWithTeams);
    virtual ~EEIslandClumps();

    virtual bool IsAvailable(S32 x, S32 y);

private:
    bool FUN_10008bb2(U32 x, U32 y);                // is another's clump too near

    U32 mRiverWidth;                                // b4
    bool mIsWithTeams;
};

#endif
