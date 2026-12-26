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

    U32 GetColorSet() const { return mUnknown04; }                  // (our name)
    static S32 Create(FSFileSpec &file);
    static void DeleteAll();
    static EETerrainTypeTable *FUN_00513be7(U32 index)
    {
        return index < DAT_008d1ff8.size() ? DAT_008d1ff8[index] : NULL;
    }
    static U32 FUN_00513c0a() { return DAT_008d1ff8.size(); }

    U32 mUnknown04;                     // the colour set of the map's mesh, which sets it
    S32 mIndex;
    S32 mField_6c;                      // its colours: the first row of EETerrainColorTable
    S32 mField_70;                      // and the last
    S32 mNameString;                    // a string of Language.dll
    S32 mField_78;
    bool mField_7c;

    static std::vector<EETerrainTypeTable *> DAT_008d1ff8;
};

ASSERT_SIZE(EETerrainTypeTable, 0x20);

#endif
