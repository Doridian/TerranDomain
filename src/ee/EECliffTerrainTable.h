// EECliffTerrainTable: a kind of cliff, db\dbcliffterrain.dat.
#ifndef EE_EECLIFFTERRAINTABLE_H
#define EE_EECLIFFTERRAINTABLE_H

#include "../common/StaticAssert.h"
#include "../lle/UString.h"

#include <vector>

class FSFileSpec;

class EECliffTerrainTable {
public:
    EECliffTerrainTable();
    virtual ~EECliffTerrainTable() {}

    static S32 Create(FSFileSpec &file);
    static S32 DeleteAll();
    static U32 FUN_00513b94() { return DAT_008d1fc0.size(); }

private:
    UString mName;
    S32 mField_6c;
    S32 mField_70;
    S32 mField_74;
    bool mField_78;

    static std::vector<EECliffTerrainTable *> DAT_008d1fc0;     // NULL for a deleted row
    static U32 DAT_008d1fe8;                                    // the first that isn't deleted
};

ASSERT_SIZE(EECliffTerrainTable, 0x24);

#endif
