// EEInfluenceTable: how strong each player is in each region of the map. It isn't
// decompiled yet: this is only what units need of it.
#ifndef EE_EEINFLUENCETABLE_H
#define EE_EEINFLUENCETABLE_H

#include "../common/Types.h"
#include "RTSRegionTable.h"

#include <map>

class EEUnit;
class RTSMap;

class EEInfluenceTable : public RTSRegionTable<std::pair<U32, S32> > {
public:
    EEInfluenceTable(RTSMap *map, U32 playerCount);
    virtual ~EEInfluenceTable();

    void FUN_004a04fd(EEUnit *unit, S32 x, S32 y);      // a unit enters a region
    void FUN_004a056b(EEUnit *unit, S32 x, S32 y);      // and leaves it

    U32 mUnknown18;
};

#endif
