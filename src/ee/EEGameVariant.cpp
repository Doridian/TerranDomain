#include "EEGameVariant.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FSFileSpec.h"
#include "DbRowReader.h"
#include "DbRows.h"
#include "EEUnitSet.h"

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
                variant->mShares[0] = row.field_6c;
                variant->mShares[1] = row.field_74;
                variant->mShares[2] = row.field_7c;
                variant->mShares[3] = row.field_84;
                variant->mShares[4] = row.field_8c;
                variant->mShares[5] = row.field_94;
                variant->mShares[6] = row.field_9c;
                variant->mShares[7] = row.field_a4;
                variant->mShares[8] = row.field_ac;
                variant->mShares[9] = row.field_b4;
                variant->mSets[0] = row.field_70;
                variant->mSets[1] = row.field_78;
                variant->mSets[2] = row.field_80;
                variant->mSets[3] = row.field_88;
                variant->mSets[4] = row.field_90;
                variant->mSets[5] = row.field_98;
                variant->mSets[6] = row.field_a0;
                variant->mSets[7] = row.field_a8;
                variant->mSets[8] = row.field_b0;
                variant->mSets[9] = row.field_b8;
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

float EEGameVariant::FUN_0040f834(S32 unitClass) const
{
    float share = 0.0f;

    for (U32 i = 0; i < kSetCount; i++) {
        if (mSets[i] > 0) {
            EEUnitSet *set = DAT_00917570.FUN_0040dd73(mSets[i]);

            if (set->FUN_0052bfa4(unitClass)) {
                share = mShares[i];
                break;
            }
        }
    }
    return share;
}
