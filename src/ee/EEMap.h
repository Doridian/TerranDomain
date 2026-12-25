// EEMap: the map. It isn't decompiled yet: this is only what units need of it.
#ifndef EE_EEMAP_H
#define EE_EEMAP_H

#include "../common/Types.h"
#include "../lle/U2DRectangle.h"
#include "RTSMap.h"
#include "RTSRegionTable.h"

#include <vector>

class EEComplexUnit;
class EEPlayer;
class GE3DPoint;

class EEMap : public RTSMap {
public:
    void FUN_0051200b(U32 x, U32 y, GE3DPoint &location); // the middle of a tile
    RTSTile *FUN_004039ac(const U2DPoint<S32> &tile) { return FUN_004039ac(tile.GetX(), tile.GetY()); }   // our name for the inline one
    RTSTile *FUN_004039ac(U32 x, U32 y);                // the same as GetTile, but never inline
    RTSTile *FUN_0040dd00(const U2DPoint<S32> &at);

    RTSTile *FUN_005185ca(const GE3DPoint &point, S32 &x, S32 &y);  // the tile closest to a point
    RTSTile *GetClosestTile(const GE3DPoint &point, S32 &x, S32 &y) { return FUN_005185ca(point, x, y); }

    // the point on the ground below or above another
    void FUN_004c0201(const GE3DPoint &point, GE3DPoint &ground);
    float FUN_0051216a(const GETransformation &location);           // how the ground slopes there, ahead
    float FUN_00512257(const GETransformation &location);           // and to the side

    // a player sees what is in the radius, once or as long as a unit is there
    void FUN_005129ce(EEPlayer *player, float x, float y, float radius, bool isOnce);
    float GetMiddle(S32 tile) const { return tile + 0.5f; }          // (our name)
    void FUN_00511b5b(EEPlayer *player, float x, float y, float radius, bool isOnce);  // the counterpart
    void FUN_00517f12();                                // shows no areas any more
    void FUN_005191ec(const std::vector<U2DRectangle<S32> > &areas);    // shows the edge of all of them

    unsigned char mUnknown181700[0x24];
    RTSRegionTable<EEComplexUnit *> *mUnitRegions;      // 181724
};

#endif
