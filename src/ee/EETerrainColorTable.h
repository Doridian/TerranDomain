// EETerrainColorTable: the colors of the ground, db\dbterraincolor.dat.
#ifndef EE_EETERRAINCOLORTABLE_H
#define EE_EETERRAINCOLORTABLE_H

#include "../common/StaticAssert.h"
#include "../lle/GEColor.h"

#include <vector>

class EETerrainColorTable {
public:
    EETerrainColorTable() {}
    virtual ~EETerrainColorTable() {}

    static void DeleteAll();

private:
    GEColor mColor;

    static std::vector<EETerrainColorTable *> DAT_008d1fa8;
};

ASSERT_SIZE(EETerrainColorTable, 0x10);

#endif
