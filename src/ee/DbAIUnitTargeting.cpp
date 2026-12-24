#include "DbAIUnitTargeting.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FSFileSpec.h"
#include "DbRowReader.h"
#include "DbRows.h"

AIUnitTargeting_008cfa28 **DAT_008cfa28 = NULL;

S32 FUN_004cef72(FSFileSpec &file)
{
    U32 count = 0;
    U32 read = 0;
    S32 result;

    if (DAT_008cfa28 != NULL)
        FUN_004cf0a9();
    file.Open(kfsaRead);
    result = file.Read(count);
    if (result == keseOK && count == kAIUnitTargetingCount) {
        DAT_008cfa28 = new AIUnitTargeting_008cfa28 *[kAIUnitTargetingCount];
        for (U32 i = 0; i < count; i++) {
            DbAIUnitTargetingRow row;
            DAT_008cfa28[i] = (AIUnitTargeting_008cfa28 *)new S32[10];
            result = DbReadRow(file, row, read);
            DAT_008cfa28[i]->mField_6c = row.field_6c;
            DAT_008cfa28[i]->mField_70 = row.field_70;
            DAT_008cfa28[i]->mField_74 = row.field_74;
            DAT_008cfa28[i]->mField_78 = row.field_78;
            DAT_008cfa28[i]->mField_7c = row.field_7c;
            DAT_008cfa28[i]->mField_80 = row.field_80;
            DAT_008cfa28[i]->mField_84 = row.field_84;
            DAT_008cfa28[i]->mField_88 = row.field_88;
            DAT_008cfa28[i]->mField_8c = row.field_8c;
            DAT_008cfa28[i]->mField_9c = row.field_9c;
        }
    }
    file.Close();
    return result;
}

void FUN_004cf0a9()
{
    if (DAT_008cfa28 != NULL) {
        for (S32 i = 0; i < (S32)kAIUnitTargetingCount; i++) {
            if (DAT_008cfa28[i] != NULL)
                delete[] DAT_008cfa28[i];
        }
        delete[] DAT_008cfa28;
    }
    DAT_008cfa28 = NULL;
}
