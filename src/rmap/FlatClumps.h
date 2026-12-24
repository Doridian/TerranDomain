// EEFlatClumps: the flat parts of a land area.
#ifndef RMAP_FLATCLUMPS_H
#define RMAP_FLATCLUMPS_H

#include "Clumps.h"

class EEFlatClumps : public EEClumps {
public:
    EEFlatClumps(RandomMap &map, std::vector<S32> &radii, U32 count, float chaos, U32 tiles, U32 tilesPerClump,
                 S32 owner, bool isNeutral);
    virtual ~EEFlatClumps();

    virtual bool IsAvailable(S32 x, S32 y);
    // a player's first clump gets the tiles of the start units
    virtual bool StartClump(const GE2DPoint &center);

private:
    std::vector<RandomMapLandArea> *mAreas;         // 9c
    S32 mOwner;
    bool mIsNeutral;
};

#endif
