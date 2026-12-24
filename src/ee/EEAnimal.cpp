#include "EEAnimal.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FSFileSpec.h"
#include "DbRowReader.h"
#include "DbRows.h"
#include "EEGraphicObject.h"
#include "EEUnitClass.h"

std::vector<EEAnimal *> EEAnimal::DAT_008cfa38;

EEAnimal::EEAnimal()
{
    mField_9c = 0.0f;
    mIndex = 0;
    mObject = 0;
    mField_70 = 0;
    mField_74 = 0;
    mField_7c = 0;
    mField_80 = 0;
    mField_a0 = 0;
    mField_a4 = 0;
    mField_a8 = 0;
    mField_ac = 0;
    mField_b0 = 0;
    mField_b4 = 0;
    mGraphic = NULL;
    mField_b8 = false;
    mField_78 = false;
    mField_b9 = false;
    mField_84 = false;
    mField_85 = false;
    mField_98 = false;
}

EEAnimal::~EEAnimal()
{
    FUN_004cf1f3();
    if (mGraphic != NULL)
        mGraphic->FUN_004d343b();
}

void EEAnimal::FUN_004cf1f3()
{
    for (S32 i = mGraphics.size() - 1; i >= 0; i--)
        mGraphics[i]->FUN_004d343b();
    mGraphics.clear();
}

S32 EEAnimal::Create(FSFileSpec &file)
{
    U32 count = 0;
    U32 read = 0;
    S32 result;

    if (DAT_008cfa38.size() > 0)
        DeleteAll();
    file.Open(kfsaRead);
    result = file.Read(count);
    if (result == keseOK) {
        DAT_008cfa38.resize(count);
        for (U32 i = 0; i < count; i++) {
            DbAnimalRow row;
            EEGraphicObject *graphic;
            result = DbReadRow(file, row, read);
            DAT_008cfa38[i] = new EEAnimal;
            DAT_008cfa38[i]->mField_9c = row.field_9c;
            DAT_008cfa38[i]->mIndex = row.index;
            DAT_008cfa38[i]->mObject = row.object;
            DAT_008cfa38[i]->mField_70 = row.field_70;
            DAT_008cfa38[i]->mField_74 = row.field_74;
            DAT_008cfa38[i]->mField_7c = row.field_7c * 1000;
            DAT_008cfa38[i]->mField_80 = row.field_80 * 1000;
            DAT_008cfa38[i]->mField_a0 = row.field_a0 * 1000;
            DAT_008cfa38[i]->mField_a4 = row.field_a4 * 1000;
            DAT_008cfa38[i]->mField_a8 = row.field_a8;
            DAT_008cfa38[i]->mField_ac = row.field_ac;
            DAT_008cfa38[i]->mField_b0 = row.field_b0 * 1000;
            DAT_008cfa38[i]->mField_b4 = row.field_b4 * 1000;
            DAT_008cfa38[i]->mField_b8 = row.field_b8;
            DAT_008cfa38[i]->mField_78 = row.field_78;
            DAT_008cfa38[i]->mField_b9 = row.field_b9;
            DAT_008cfa38[i]->mField_84 = row.field_84;
            DAT_008cfa38[i]->mField_85 = row.field_85;
            DAT_008cfa38[i]->mField_98 = row.field_98;
            DAT_008cfa38[i]->mField_ba = row.field_ba;
            DAT_008cfa38[i]->mField_bb = row.field_bb;
            DAT_008cfa38[i]->mField_bc = row.field_bc;
            DAT_008cfa38[i]->mField_bd = row.field_bd;
            DAT_008cfa38[i]->mField_c0 = row.field_c0;
            DAT_008cfa38[i]->mField_c4 = row.field_c4;
            DAT_008cfa38[i]->mField_c8 = row.field_c8 * 1000;
            DAT_008cfa38[i]->mField_cc = row.field_cc;
            DAT_008cfa38[i]->mField_d0 = row.field_d0 * 1000;
            DAT_008cfa38[i]->mField_d4 = row.field_d4 * 1000;
            DAT_008cfa38[i]->mField_d8 = row.field_d8;
            DAT_008cfa38[i]->mField_dc = row.field_dc * 1000;
            DAT_008cfa38[i]->mField_e0 = row.field_e0 * 1000;
            if (row.field_e4 >= 0) {
                DAT_008cfa38[i]->mGraphic = EEGraphicObject::FUN_00406a4f(row.field_e4);
                if (DAT_008cfa38[i]->mGraphic != NULL)
                    DAT_008cfa38[i]->mGraphic->FUN_004d29bc();
            }
            if (row.field_e8 >= 0) {
                graphic = EEGraphicObject::FUN_00406a4f(row.field_e8);
                if (graphic != NULL) {
                    graphic->FUN_004d29bc();
                    DAT_008cfa38[i]->mGraphics.push_back(graphic);
                }
            }
            if (row.field_ec >= 0) {
                graphic = EEGraphicObject::FUN_00406a4f(row.field_ec);
                if (graphic != NULL) {
                    graphic->FUN_004d29bc();
                    DAT_008cfa38[i]->mGraphics.push_back(graphic);
                }
            }
            if (row.field_f0 >= 0) {
                graphic = EEGraphicObject::FUN_00406a4f(row.field_f0);
                if (graphic != NULL) {
                    graphic->FUN_004d29bc();
                    DAT_008cfa38[i]->mGraphics.push_back(graphic);
                }
            }
            if (row.field_88 > 0)
                DAT_008cfa38[i]->mField_88.push_back(row.field_88);
            if (row.field_8c > 0)
                DAT_008cfa38[i]->mField_88.push_back(row.field_8c);
            if (row.field_90 > 0)
                DAT_008cfa38[i]->mField_88.push_back(row.field_90);
            if (row.field_94 > 0)
                DAT_008cfa38[i]->mField_88.push_back(row.field_94);
        }
    }
    file.Close();
    return result;
}

void EEAnimal::DeleteAll()
{
    for (S32 i = DAT_008cfa38.size() - 1; i >= 0; i--)
        delete DAT_008cfa38[i];
    DAT_008cfa38.clear();
}

EEUnitClass *EEAnimal::FUN_004cfac7()
{
    return EEUnitClass::DAT_009418a0[mObject];
}

EEAnimal *EEAnimal::FUN_004cfad2(S32 object)
{
    EEAnimal *animal = NULL;

    for (S32 i = DAT_008cfa38.size() - 1; i >= 0; i--) {
        if (DAT_008cfa38[i] != NULL && DAT_008cfa38[i]->mObject == object) {
            animal = DAT_008cfa38[i];
            break;
        }
    }
    return animal;
}
