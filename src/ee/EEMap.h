// EEMap: the map. It isn't decompiled yet: this is only what units need of it.
#ifndef EE_EEMAP_H
#define EE_EEMAP_H

#include "../common/Types.h"
#include "../lle/U2DRectangle.h"
#include "RTSMap.h"
#include "RTSRegionTable.h"

#include <vector>

class EEComplexUnit;

class EEMap : public RTSMap {
public:
    RTSTile *FUN_004039ac(U32 x, U32 y);                // the same as GetTile, but never inline
    void FUN_00517f12();                                // shows no areas any more
    void FUN_005191ec(const std::vector<U2DRectangle<S32> > &areas);    // shows the edge of all of them

    unsigned char mUnknown181700[0x24];
    RTSRegionTable<EEComplexUnit *> *mUnitRegions;      // 181724
};

#endif
