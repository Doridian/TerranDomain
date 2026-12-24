#include "EEUCUpgradeTable.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FSFileSpec.h"
#include "DbRowReader.h"
#include "DbRows.h"

std::vector<EEUCUpgradeTable *> EEUCUpgradeTable::DAT_008d2028;

EEUCUpgradeTable::EEUCUpgradeTable()
{
    for (U32 i = 0; i < kUpgradeCount; i++) {
        mUpgrades[i].mCost = 1.0f;
        mUpgrades[i].mStep = 0.0f;
    }
    mField_d8 = 0;
}

S32 EEUCUpgradeTable::Create(FSFileSpec &file)
{
    U32 count = 0;
    U32 read = 0;
    S32 result;

    file.Open(kfsaRead);
    result = file.Read(count);
    if (result == keseOK) {
        DAT_008d2028.resize(count);
        for (U32 i = 0; i < count; i++) {
            DbUpgradeRow row;
            result = DbReadRow(file, row, read);
            if (row.index >= 0) {
                EEUCUpgradeTable *table = new EEUCUpgradeTable;
                table->mField_d8 = row.field_d8;
                table->mUpgrades[kUpgradeAreaEffect].mCost = row.costAreaEffect;
                table->mUpgrades[kUpgradeAreaEffect].mStep = row.stepAreaEffect;
                table->mUpgrades[kUpgradeAttack].mCost = row.costAttack;
                table->mUpgrades[kUpgradeAttack].mStep = row.stepAttack;
                table->mUpgrades[kUpgradeArrow].mCost = row.costArrow;
                table->mUpgrades[kUpgradeArrow].mStep = row.stepArrow;
                table->mUpgrades[kUpgradeGun].mCost = row.costGun;
                table->mUpgrades[kUpgradeGun].mStep = row.stepGun;
                table->mUpgrades[kUpgradeLaser].mCost = row.costLaser;
                table->mUpgrades[kUpgradeLaser].mStep = row.stepLaser;
                table->mUpgrades[kUpgradeMissile].mCost = row.costMissile;
                table->mUpgrades[kUpgradeMissile].mStep = row.stepMissile;
                table->mUpgrades[kUpgradePierce].mCost = row.costPierce;
                table->mUpgrades[kUpgradePierce].mStep = row.stepPierce;
                table->mUpgrades[kUpgradeShock].mCost = row.costShock;
                table->mUpgrades[kUpgradeShock].mStep = row.stepShock;
                table->mUpgrades[kUpgradeFlightTime].mCost = row.costFlightTime;
                table->mUpgrades[kUpgradeFlightTime].mStep = row.stepFlightTime;
                table->mUpgrades[kUpgradeHitPoints].mCost = row.costHitPoints;
                table->mUpgrades[kUpgradeHitPoints].mStep = row.stepHitPoints;
                table->mUpgrades[kUpgradeLeadership].mCost = row.costLeadership;
                table->mUpgrades[kUpgradeLeadership].mStep = row.stepLeadership;
                table->mUpgrades[kUpgradeRange].mCost = row.costRange;
                table->mUpgrades[kUpgradeRange].mStep = row.stepRange;
                table->mUpgrades[kUpgradeRepair].mCost = row.costRepair;
                if (row.field_ec == true)
                    table->mUpgrades[kUpgradeRepair].mStep = 1.0f;
                else
                    table->mUpgrades[kUpgradeRepair].mStep = 0.0f;
                table->mUpgrades[kUpgradeSpeed].mCost = row.costSpeed;
                table->mUpgrades[kUpgradeSpeed].mStep = row.stepSpeed;
                table->mUpgrades[kUpgradeTransport].mCost = row.costTransport;
                table->mUpgrades[kUpgradeTransport].mStep = row.stepTransport;
                DAT_008d2028[i] = table;
            } else {
                DAT_008d2028[i] = NULL;
            }
        }
    }
    file.Close();
    return result;
}

void EEUCUpgradeTable::DeleteAll()
{
    for (U32 i = 0; i < DAT_008d2028.size(); i++)
        delete DAT_008d2028[i];
    DAT_008d2028.resize(0);
}
