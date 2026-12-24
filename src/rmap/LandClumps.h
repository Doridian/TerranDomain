// EELandClumps: the land of a player or a neutral.
#ifndef RMAP_LANDCLUMPS_H
#define RMAP_LANDCLUMPS_H

#include "Clumps.h"

class EELandClumps : public EEClumps {
public:
    EELandClumps(RandomMap &map, BoolGrid &taken, std::vector<S32> &radii, U32 count, float chaos, U32 tiles,
                 U32 tilesPerClump, S32 area, bool isNeutral);
    virtual ~EELandClumps();

    virtual bool IsAvailable(S32 x, S32 y);         // keeps off the map's edge, more or less
    virtual bool StartClump(const GE2DPoint &center);
    virtual bool IsTaken(U32 x, U32 y);
    virtual bool IsFree(U32 x, U32 y);
    virtual void AddTile(S32 x, S32 y, bool take);
    virtual void AddClump();

protected:
    OwnerGrid *mLand;                               // 9c
    S32 mWaterBorder;
    S32 mNumber;                                    // the area's
    U32 mArea;                                      // its index
    S32 mTeam;                                      // ac
    bool mIsNeutral;
};

#endif
