// EETerrainTypeTable: db\dbterraintype.dat.
#ifndef EE_EETERRAINTYPETABLE_H
#define EE_EETERRAINTYPETABLE_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"

#include <vector>

class FSFileSpec;

class EETerrainTypeTable {
public:
    EETerrainTypeTable();
    virtual ~EETerrainTypeTable() {}

    static S32 Create(FSFileSpec &file);
    static void DeleteAll();
    static EETerrainTypeTable *FUN_00513be7(U32 index)
    {
        return index < DAT_008d1ff8.size() ? DAT_008d1ff8[index] : NULL;
    }
    static U32 FUN_00513c0a() { return DAT_008d1ff8.size(); }

private:
    S32 mUnknown04;                     // never set
    S32 mIndex;
    S32 mField_6c;
    S32 mField_70;
    S32 mNameString;                    // a string of Language.dll
    S32 mField_78;
    bool mField_7c;

    static std::vector<EETerrainTypeTable *> DAT_008d1ff8;
};

ASSERT_SIZE(EETerrainTypeTable, 0x20);

#endif
