// EEUCUpgradeTable: what improving a unit costs and gives, db\dbupgrade.dat.
#ifndef EE_EEUCUPGRADETABLE_H
#define EE_EEUCUPGRADETABLE_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"

#include <vector>

class FSFileSpec;

// The improvements, in the order in which 00626e74 finds their names.
enum {
    kUpgradeAreaEffect,
    kUpgradeAttack,
    kUpgradeArrow,
    kUpgradeGun,
    kUpgradeLaser,
    kUpgradeMissile,
    kUpgradePierce,
    kUpgradeShock,
    kUpgradeFlightTime,                 // or power
    kUpgradeHitPoints,
    kUpgradeLeadership,
    kUpgradeRange,
    kUpgradeRepair,
    kUpgrade13,                         // the table has none; its name is empty, too
    kUpgradeSpeed,
    kUpgradeTransport,
    kUpgradeCount
};

class EEUCUpgradeTable {
public:
    EEUCUpgradeTable();
    virtual ~EEUCUpgradeTable() {}

    static S32 Create(FSFileSpec &file);
    static void DeleteAll();

    float GetCost(S32 kind) const { return mUpgrades[kind].mCost; }
    float GetStep(S32 kind) const { return kind != kUpgradeRepair ? mUpgrades[kind].mStep : 0.0f; }

    struct Upgrade {
        float mCost;                    // times the cost of the unit's technology
        float mStep;                    // what one adds
    };
    Upgrade mUpgrades[kUpgradeCount];
    S32 mField_d8;

    static std::vector<EEUCUpgradeTable *> DAT_008d2028;
};

ASSERT_SIZE(EEUCUpgradeTable, 0x88);

#endif
