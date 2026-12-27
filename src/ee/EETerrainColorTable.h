// EETerrainColorTable: the colors of the ground, db\dbterraincolor.dat.
#ifndef EE_EETERRAINCOLORTABLE_H
#define EE_EETERRAINCOLORTABLE_H

#include "../common/StaticAssert.h"
#include "../lle/GEColor.h"

#include <vector>

class EETerrainColorTable {
public:
    EETerrainColorTable();
    virtual ~EETerrainColorTable() {}

    static S32 Create();                            // from a picture's 16 by 16 pixels
    static void DeleteAll();
    static U32 FUN_00513bac() { return DAT_008d1fa8.size(); }
    static EETerrainColorTable *FUN_00513bc4(U32 index)
    {
        return index < DAT_008d1fa8.size() ? DAT_008d1fa8[index] : NULL;
    }
    const GEColor &GetColor() const { return mColor; }              // (our name)

private:
    GEColor mColor;

    static std::vector<EETerrainColorTable *> DAT_008d1fa8;
};

ASSERT_SIZE(EETerrainColorTable, 0x10);

#endif
