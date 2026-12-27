#include "EEUnitBehavior.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FSFileSpec.h"
#include "DbRowReader.h"
#include "DbRows.h"
#include "EEComplexUnit.h"
#include "EEUnitClass.h"

std::vector<EEUnitBehavior *> EEUnitBehavior::DAT_008d2040;

EEUnitBehavior::EEUnitBehavior()
{
    mField_6c = false;
    mField_71 = false;
    mField_72 = false;
    mField_6d = false;
    mField_6e = false;
    mField_6f = false;
    mField_70 = false;
}

EEUnitBehavior::~EEUnitBehavior() {}

S32 EEUnitBehavior::Create(FSFileSpec &file)
{
    U32 count = 0;
    U32 read = 0;
    S32 result;

    file.Open(kfsaRead);
    result = file.Read(count);
    if (result == keseOK) {
        DAT_008d2040.resize(count);
        for (U32 i = 0; i < count; i++) {
            DbUnitBehaviorRow row;
            EEUnitBehavior *behavior;
            result = DbReadRow(file, row, read);
            if (row.index >= 0) {
                behavior = new EEUnitBehavior;
                behavior->mField_6c = row.field_6c;
                behavior->mField_6d = row.field_6d;
                behavior->mField_6e = row.field_6e;
                behavior->mField_6f = row.field_6f;
                behavior->mField_70 = row.field_70;
                behavior->mField_71 = row.field_71;
                behavior->mField_72 = row.field_72;
            } else {
                behavior = NULL;
            }
            DAT_008d2040[i] = behavior;
        }
    }
    file.Close();
    return result;
}

void EEUnitBehavior::DeleteAll()
{
    for (U32 i = 0; i < DAT_008d2040.size(); i++) {
        delete DAT_008d2040[i];
        DAT_008d2040[i] = NULL;
    }
    DAT_008d2040.clear();
}

bool EEUnitBehavior::FUN_004d6b5b(EEComplexUnit *unit)
{
return (mField_6c || (unit->mClass->mField_3b0 && mField_71) || (!unit->mClass->mField_3b0 && mField_72)) ? 1 : 0;
}
