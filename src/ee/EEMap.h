// EEMap: the map. It isn't decompiled yet: this is only what units need of it.
#ifndef EE_EEMAP_H
#define EE_EEMAP_H

#include "../common/Types.h"
#include "RTSMap.h"
#include "RTSRegionTable.h"

class EEComplexUnit;

class EEMap : public RTSMap {
public:
    RTSTile *FUN_004039ac(U32 x, U32 y);                // the same as GetTile, but never inline

    unsigned char mUnknown181700[0x24];
    RTSRegionTable<EEComplexUnit *> *mUnitRegions;      // 181724
};

#endif
