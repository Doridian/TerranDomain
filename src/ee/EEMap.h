// EEMap: the map. It isn't decompiled yet: this is only what units need of it.
#ifndef EE_EEMAP_H
#define EE_EEMAP_H

#include "../common/Types.h"
#include "../lle/U2DRectangle.h"
#include "RTSMap.h"
#include "RTSRegionTable.h"

#include <vector>

class EEComplexUnit;
class GE3DPoint;

class EEMap : public RTSMap {
public:
    void FUN_0051200b(U32 x, U32 y, GE3DPoint &location); // the middle of a tile
    RTSTile *FUN_004039ac(const U2DPoint<S32> &tile) { return FUN_004039ac(tile.GetX(), tile.GetY()); }   // our name for the inline one
    RTSTile *FUN_004039ac(U32 x, U32 y);                // the same as GetTile, but never inline
    RTSTile *FUN_005185ca(const GE3DPoint &point, S32 *x, S32 *y);  // the tile nearest a place outside the map
    void FUN_00517f12();                                // shows no areas any more
    void FUN_005191ec(const std::vector<U2DRectangle<S32> > &areas);    // shows the edge of all of them

    unsigned char mUnknown181700[0x24];
    RTSRegionTable<EEComplexUnit *> *mUnitRegions;      // 181724
};

#endif
