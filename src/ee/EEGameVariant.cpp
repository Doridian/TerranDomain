#include "EEGameVariant.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FSFileSpec.h"
#include "DbRowReader.h"
#include "DbRows.h"

std::vector<EEGameVariant *> EEGameVariant::DAT_008cf528;

EEGameVariant::EEGameVariant()
{
}

EEGameVariant::~EEGameVariant()
{
}

S32 EEGameVariant::Create(FSFileSpec &file)
{
    U32 count = 0;
    U32 read = 0;
    S32 result;

    file.Open(kfsaRead);
    result = file.Read(count);
    if (result == keseOK) {
        for (U32 i = 0; i < count; i++) {
            DbGameVariantRow row;
            result = DbReadRow(file, row, read);
            if (row.index >= 0) {
                EEGameVariant *variant = new EEGameVariant;
                variant->mField_6c = row.field_6c;
                variant->mField_74 = row.field_74;
                variant->mField_7c = row.field_7c;
                variant->mField_84 = row.field_84;
                variant->mField_8c = row.field_8c;
                variant->mField_94 = row.field_94;
                variant->mField_9c = row.field_9c;
                variant->mField_a4 = row.field_a4;
                variant->mField_ac = row.field_ac;
                variant->mField_b4 = row.field_b4;
                variant->mField_70 = row.field_70;
                variant->mField_78 = row.field_78;
                variant->mField_80 = row.field_80;
                variant->mField_88 = row.field_88;
                variant->mField_90 = row.field_90;
                variant->mField_98 = row.field_98;
                variant->mField_a0 = row.field_a0;
                variant->mField_a8 = row.field_a8;
                variant->mField_b0 = row.field_b0;
                variant->mField_b8 = row.field_b8;
                variant->mField_bc = row.field_bc;
                variant->mField_c0 = row.field_c0;
                variant->mField_c4 = row.field_c4;
                variant->mField_c8 = row.field_c8;
                variant->mIndex = row.index;
                variant->mField_cc = row.field_cc;
                variant->mField_d0 = row.field_d0;
                variant->mField_d4 = row.field_d4;
                variant->mField_10c = row.field_10c;
                variant->mField_d8 = row.field_d8;
                variant->mField_dc = row.field_dc;
                variant->mField_e0 = row.field_e0;
                DAT_008cf528.push_back(variant);
            }
        }
    }
    file.Close();
    return result;
}

void EEGameVariant::DeleteAll()
{
    for (U32 i = 0; i < DAT_008cf528.size(); i++) {
        delete DAT_008cf528[i];
        DAT_008cf528[i] = NULL;
    }
    DAT_008cf528.clear();
}
