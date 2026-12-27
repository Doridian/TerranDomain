#include "EEGraphicEffect.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FSFileSpec.h"
#include "../lle/GEPolygon.h"
#include "../lle/TMTimer.h"
#include "../lle/TSScheduler.h"
#include "DbRowReader.h"
#include "DbRows.h"
#include "EEGraphicObject.h"
#include "EmpireEarth.h"
#include "EEPhysics.h"

std::vector<EEGraphicEffect *> EEGraphicEffect::DAT_008d1d40;
std::vector<EEGraphicObject *> EEGraphicEffect::DAT_008d18d8[kGraphicSetCount];
std::set<U32> EEGraphicEffect::DAT_008d18c8;

EEGraphicEffect::EEGraphicEffect(DbGfxEffectRow &row)
{
    mGraphic = EEGraphicObject::FUN_00406a4f(row.graphic);
    mField_80 = row.field_80;
    mField_7c = row.field_7c;
    mField_78 = row.field_78;
    mField_6c = row.field_6c;
    mField_70 = row.field_70;
    mField_84 = row.field_84;
    mField_88 = row.field_88;
    mField_8c = row.field_8c;
    mIndex = row.index;
    mField_9c.mIndex = row.field_9c;
    mField_a0.mIndex = row.field_a0;
    mField_a4.mIndex = row.field_a4;
    mField_90 = row.field_90;
    mField_94 = row.field_94;
    mField_98 = row.field_98;
    mField_ac = row.field_ac;
    mField_b0 = row.field_b0;
    mField_b4 = row.field_b4;
    mField_b8 = row.field_b8;
    mField_bc = row.field_bc;
    mField_c0 = row.field_c0;
    mField_c4 = row.field_c4;
    mField_c8 = row.field_c8;
    mField_cc = row.field_cc;
    mField_d0 = row.field_d0;
    mField_d4 = row.field_d4;
    mField_d8 = row.field_d8;
    mField_dc = row.field_dc;
    mField_dd = row.field_dd;
    mField_e0 = row.field_e0;
    mField_df = row.field_df;
    mField_de = row.field_de;
    mNameString = row.nameString;
    mField_e4 = row.field_e4;
    mUseCount = 0;
}

EEGraphicEffect::~EEGraphicEffect()
{
}

S32 EEGraphicEffect::Create(FSFileSpec &file)
{
    S32 result;

    file.Open(kfsaRead);
    U32 count = 0;
    U32 read = 0;
    result = file.Read(count);
    if (result == keseOK) {
        DAT_008d1d40.resize(count);
        for (U32 i = 0; i < count; i++) {
            DbGfxEffectRow row;
            result = DbReadRow(file, row, read);
            DAT_008d1d40[i] = row.index > 0 ? new EEGraphicEffect(row) : NULL;
        }
    }
    for (U32 j = 0; j < DAT_008d1d40.size(); j++) {
        EEGraphicEffect *effect = DAT_008d1d40[j];
        if (effect != NULL) {
            U32 index;
            index = effect->mField_9c.mIndex;
            if (index < DAT_008d1d40.size())
                effect->mField_9c.mEffect = DAT_008d1d40[index];
            else
                effect->mField_9c.mEffect = NULL;
            index = effect->mField_a0.mIndex;
            if (index < DAT_008d1d40.size())
                effect->mField_a0.mEffect = DAT_008d1d40[index];
            else
                effect->mField_a0.mEffect = NULL;
            index = effect->mField_a4.mIndex;
            if (index < DAT_008d1d40.size())
                effect->mField_a4.mEffect = DAT_008d1d40[index];
            else
                effect->mField_a4.mEffect = NULL;
        }
    }
    file.Close();
    return result;
}

void EEGraphicEffect::FUN_004d1488(FSFileSpec &file)
{
    std::set<U32>::iterator i;

    fprintf(file, "\n\nMEDIA DUMP OF ALL GRAPHIC EFFECTS THAT WERE NOT LOADED CORRECTLY\n\n");
    for (i = DAT_008d18c8.begin(); i != DAT_008d18c8.end(); ++i)
        fprintf(file, "The Graphic Effect %d (name not available in release) was used without being preloaded, notify a programmer about this.\n", DAT_008d1d40[*i]->mIndex);
}

void EEGraphicEffect::DeleteAll()
{
    for (std::vector<EEGraphicEffect *>::iterator i = DAT_008d1d40.begin(); i != DAT_008d1d40.end(); ++i) {
        if (*i != NULL)
            (*i)->Dereference();
    }
    DAT_008d1d40.clear();
}

EEGraphicObject *EEGraphicEffect::FUN_004d1516()
{
    EEGraphicObject *graphic = mGraphic;

    if (graphic == NULL) {
        S32 set = mField_6c;
        graphic = DAT_008d18d8[set][gPhysicsThread->FUN_005531c2(0, DAT_008d18d8[set].size() - 1)];
    }
    return graphic;
}

void EEGraphicEffect::FUN_004d1559()
{
    U32 count = EEGraphicObject::FUN_004d1708();

    for (U32 i = 0; i < count; i++) {
        EEGraphicObject *graphic = EEGraphicObject::FUN_00406a4f(i);
        if (graphic != NULL && (U32)graphic->mField_2ac < kGraphicSetCount)
            DAT_008d18d8[graphic->mField_2ac].push_back(graphic);
    }
}

void EEGraphicEffect::FUN_004d15a2(bool used)
{
    U32 start = TMGetTime();

    mUseCount++;
    if (mGraphic != NULL) {
        if (used == true)
            FUN_004d16d8();
        mGraphic->FUN_004d29bc();
    } else {
        for (U32 i = 0; i < DAT_008d18d8[mField_6c].size(); i++)
            DAT_008d18d8[mField_6c][i]->FUN_004d29bc();
    }
    if (mField_9c.mEffect != NULL)
        mField_9c.mEffect->FUN_004d15a2(used);
    if (mField_a0.mEffect != NULL)
        mField_a0.mEffect->FUN_004d15a2(used);
    if (mField_a4.mEffect != NULL)
        mField_a4.mEffect->FUN_004d15a2(used);
    // what a debug build writes
    if (TMGetTime() - start > 1) {
        TSScheduler::GetCurrentThreadIndex();
        TMGetTime();
    }
}

void EEGraphicEffect::FUN_004d164b()
{
    U32 start = TMGetTime();

    mUseCount--;
    if (mGraphic != NULL) {
        mGraphic->FUN_004d343b();
    } else {
        for (U32 i = 0; i < DAT_008d18d8[mField_6c].size(); i++)
            DAT_008d18d8[mField_6c][i]->FUN_004d343b();
    }
    if (mField_9c.mEffect != NULL)
        mField_9c.mEffect->FUN_004d164b();
    if (mField_a0.mEffect != NULL)
        mField_a0.mEffect->FUN_004d164b();
    if (mField_a4.mEffect != NULL)
        mField_a4.mEffect->FUN_004d164b();
    if (TMGetTime() - start > 1) {
        TSScheduler::GetCurrentThreadIndex();
        TMGetTime();
    }
}

void EEGraphicEffect::FUN_004d16d8()
{
    if (mGraphic != NULL && mGraphic->mReferenceCount == 0)
        DAT_008d18c8.insert(mIndex);
}
