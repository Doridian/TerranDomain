// EETreeClumps: the forests of a land area, all of one of the map's forests.
#ifndef RMAP_TREECLUMPS_H
#define RMAP_TREECLUMPS_H

#include "Clumps.h"

class EETreeClumps : public EEClumps {
public:
    EETreeClumps(RandomMap &map, BoolGrid &taken, float chaos, U32 count, U32 tiles, U32 tilesPerClump,
                 std::vector<S32> &radii, S32 owner, bool isNeutral);
    virtual ~EETreeClumps();

    virtual bool IsAvailable(S32 x, S32 y);
    virtual void AddTile(S32 x, S32 y, bool take);  // and a tree there

private:
    bool FUN_10009b9d(const GE2DPoint &tile);       // is no player's position near

    std::vector<GE2DPoint> mPlayers;                // 9c their positions
    OwnerGrid *mLand;
    BoolGrid *mFlat;                                // b0
    std::vector<RandomMapResource> *mResources;
    FloatGrid *mHeights;
    float mLandElevationThreshold;
    float mFreeRadiusSquared;                       // c0
    S32 mOwner;
    S32 mToWaterDistance;
    S32 mToEdgeDistance;
    S32 mForest;                                    // d0
    bool mIsNeutral;
};

#endif
