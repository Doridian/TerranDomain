// EEColorTable: the players' colours, db\dbcolortable.dat.
#ifndef EE_EECOLORTABLE_H
#define EE_EECOLORTABLE_H

#include "../common/StaticAssert.h"
#include "../lle/GEColor.h"

#include <vector>

class FSFileSpec;

class EEColorTable {
public:
    EEColorTable() {}
    virtual ~EEColorTable() {}

    static S32 Create(FSFileSpec &file);
    static void DeleteAll();
    static const GEColor &FUN_00526b85(U32 index);      // the default without such a row
    // the index of the row with this color, or 0
    static U32 FUN_004d063f(const GEColor &color);

private:
    GEColor mColor04;
    GEColor mColor10;
    GEColor mColor1c;               // mColor10, darker
    GEColor mColor28;

    static std::vector<EEColorTable *> DAT_008cfa70;
    static GEColor DAT_008cfa60;
};

ASSERT_SIZE(EEColorTable, 0x34);

#endif
