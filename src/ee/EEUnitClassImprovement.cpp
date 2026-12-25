#include "EEUnitClassImprovement.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FSFile.h"
#include "../lle/UResourceFile.h"
#include "../lle/UWideString.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EmpireEarth.h"

#include <stdlib.h>

EEUnitClassImprovement::EEUnitClassImprovement()
{
    for (U32 i = 0; i < kUpgradeCount; i++)
        mLevels[i] = 1;
    mTotal = 0;
}

EEUnitClassImprovement::~EEUnitClassImprovement()
{
}

bool EEUnitClassImprovement::FUN_006266b5(EEUnitClass *unitClass, U32 kind)
{
    bool can;

    switch (kind) {
    case kUpgradeAreaEffect:
        can = unitClass->mField_1b4;
        break;
    case kUpgradeAttack:
        can = unitClass->mAttack > 0;
        break;
    case kUpgradeArrow:
        can = unitClass->mField_1b8;
        break;
    case kUpgradeGun:
        can = unitClass->mField_1ba;
        break;
    case kUpgradeLaser:
        can = unitClass->mField_1b9;
        break;
    case kUpgradeMissile:
        can = unitClass->mField_1bb;
        break;
    case kUpgradePierce:
        can = unitClass->mField_1b7;
        break;
    case kUpgradeShock:
        can = unitClass->mField_1b6;
        break;
    case kUpgradeFlightTime:
        if (unitClass->mFlightTime > 0 || unitClass->mPower > 0)
            can = true;
        else
            can = false;
        break;
    case kUpgradeHitPoints:
        can = unitClass->mHitPoints > 0;
        break;
    case kUpgradeLeadership:
        can = unitClass->mLeadership > 0;
        break;
    case kUpgradeRange:
        if (unitClass->GetRange() > 1.0f)
            can = true;
        else
            can = false;
        break;
    case kUpgradeRepair:
        can = unitClass->mField_1b5;
        break;
    case kUpgradeSpeed:
        if (unitClass->GetSpeed() > 0.0f)
            can = true;
        else
            can = false;
        break;
    case kUpgradeTransport:
        can = unitClass->mField_1b0 > 0;
        break;
    default:
        can = false;
        break;
    }
    return can;
}

void EEUnitClassImprovement::FUN_006267ee(EEUnitClassUpgrade *upgrade, EEUnitClassImprovement *to)
{
    for (U32 kind = 0; kind < kUpgradeCount; kind++) {
        for (S32 i = 0; i < mLevels[kind] - 1; i++)
            to->FUN_00627078(upgrade->mUnitClass, upgrade, kind, 1);
    }
}

float EEUnitClassImprovement::FUN_00626834(EEUnitClass *unitClass, U32 kind)
{
    float value;

    switch (kind) {
    case kUpgradeAreaEffect:
        value = unitClass->mAreaEffect;
        break;
    case kUpgradeAttack:
        value = (float)unitClass->mAttack;
        break;
    case kUpgradeArrow:
        value = (float)unitClass->mArmor[kArmorArrow];
        break;
    case kUpgradeGun:
        value = (float)unitClass->mArmor[kArmorGun];
        break;
    case kUpgradeLaser:
        value = (float)unitClass->mArmor[kArmorLaser];
        break;
    case kUpgradeMissile:
        value = (float)unitClass->mArmor[kArmorMissile];
        break;
    case kUpgradePierce:
        value = (float)unitClass->mArmor[kArmorPierce];
        break;
    case kUpgradeShock:
        value = (float)unitClass->mArmor[kArmorShock];
        break;
    case kUpgradeFlightTime:
        value = (float)(unitClass->mFlightTime > 0 ? unitClass->mFlightTime : unitClass->mPower);
        break;
    case kUpgradeHitPoints:
        value = (float)unitClass->mHitPoints;
        break;
    case kUpgradeLeadership:
        value = (float)unitClass->mLeadership;
        break;
    case kUpgradeRange:
        value = unitClass->mRange;
        break;
    case kUpgradeRepair:
        value = (float)unitClass->mRepairRate;
        break;
    case kUpgradeSpeed:
        value = unitClass->mSpeed;
        break;
    case kUpgradeTransport:
        value = (float)unitClass->mCarryAmount;
        break;
    default:
        value = 0.0f;
        break;
    }
    return value;
}

// What another level than the present one would change, as " + 3".
S32 EEUnitClassImprovement::FUN_00626954(U32 kind)
{
    return mLevels[kind];
}

void EEUnitClassImprovement::FUN_0062695f(EEUnitClassUpgrade *upgrade, S32 level, U32 kind, UWideString &text)
{
    EEUnitClass *unitClass = upgrade->mUnitClass;
    S32 difference = 0;
    S32 count = level - mLevels[kind] + 1;
    char digits[64];
    bool less;

    if (count < 0) {
        less = true;
        count = -count;
    } else
        less = false;
    if (unitClass->mUpgrade != NULL) {
        switch (kind) {
        case kUpgradeAreaEffect:
            difference = (S32)(FUN_00627030(unitClass, kUpgradeAreaEffect, upgrade->GetAreaEffect(), 0.1f, count, less) * 10.0f + 0.5001f);
            difference -= (S32)(FUN_00627030(unitClass, kUpgradeAreaEffect, upgrade->GetAreaEffect(), 0.1f, count - 1, less) * 10.0f + 0.5001f);
            break;
        case kUpgradeAttack:
            difference = (S32)(FUN_00627030(unitClass, kUpgradeAttack, upgrade->GetAttack(), 1.0f, count, less) + 0.5001f);
            difference -= (S32)(FUN_00627030(unitClass, kUpgradeAttack, upgrade->GetAttack(), 1.0f, count - 1, less) + 0.5001f);
            break;
        case kUpgradeArrow:
            difference = (S32)(FUN_00627030(unitClass, kUpgradeArrow, upgrade->GetArmor(kArmorArrow), 1.0f, count, less) + 0.5001f);
            difference -= (S32)(FUN_00627030(unitClass, kUpgradeArrow, upgrade->GetArmor(kArmorArrow), 1.0f, count - 1, less) + 0.5001f);
            break;
        case kUpgradeGun:
            difference = (S32)(FUN_00627030(unitClass, kUpgradeGun, upgrade->GetArmor(kArmorGun), 1.0f, count, less) + 0.5001f);
            difference -= (S32)(FUN_00627030(unitClass, kUpgradeGun, upgrade->GetArmor(kArmorGun), 1.0f, count - 1, less) + 0.5001f);
            break;
        case kUpgradeLaser:
            difference = (S32)(FUN_00627030(unitClass, kUpgradeLaser, upgrade->GetArmor(kArmorLaser), 1.0f, count, less) + 0.5001f);
            difference -= (S32)(FUN_00627030(unitClass, kUpgradeLaser, upgrade->GetArmor(kArmorLaser), 1.0f, count - 1, less) + 0.5001f);
            break;
        case kUpgradeMissile:
            difference = (S32)(FUN_00627030(unitClass, kUpgradeMissile, upgrade->GetArmor(kArmorMissile), 1.0f, count, less) + 0.5001f);
            difference -= (S32)(FUN_00627030(unitClass, kUpgradeMissile, upgrade->GetArmor(kArmorMissile), 1.0f, count - 1, less) + 0.5001f);
            break;
        case kUpgradePierce:
            difference = (S32)(FUN_00627030(unitClass, kUpgradePierce, upgrade->GetArmor(kArmorPierce), 1.0f, count, less) + 0.5001f);
            difference -= (S32)(FUN_00627030(unitClass, kUpgradePierce, upgrade->GetArmor(kArmorPierce), 1.0f, count - 1, less) + 0.5001f);
            break;
        case kUpgradeShock:
            difference = (S32)(FUN_00627030(unitClass, kUpgradeShock, upgrade->GetArmor(kArmorShock), 1.0f, count, less) + 0.5001f);
            difference -= (S32)(FUN_00627030(unitClass, kUpgradeShock, upgrade->GetArmor(kArmorShock), 1.0f, count - 1, less) + 0.5001f);
            break;
        case kUpgradeFlightTime:
            if (unitClass->mFlightTime > 0) {
                difference = FUN_00626ff3(unitClass, kUpgradeFlightTime, upgrade->GetFlightTime(), 1, count, less) / 1000;
                difference -= FUN_00626ff3(unitClass, kUpgradeFlightTime, upgrade->GetFlightTime(), 1, count - 1, less) / 1000;
            } else {
                difference = FUN_00626ff3(unitClass, kUpgradeFlightTime, upgrade->GetPower(), 1, count, less);
                difference -= FUN_00626ff3(unitClass, kUpgradeFlightTime, upgrade->GetPower(), 1, count - 1, less);
            }
            break;
        case kUpgradeHitPoints:
            difference = FUN_00626ff3(unitClass, kUpgradeHitPoints, upgrade->GetHitPoints(), 1, count, less);
            difference -= FUN_00626ff3(unitClass, kUpgradeHitPoints, upgrade->GetHitPoints(), 1, count - 1, less);
            break;
        case kUpgradeLeadership:
            difference = (S32)(FUN_00627030(unitClass, kUpgradeLeadership, upgrade->GetLeadership(), 1.0f, count, less) + 0.5001f);
            difference -= (S32)(FUN_00627030(unitClass, kUpgradeLeadership, upgrade->GetLeadership(), 1.0f, count - 1, less) + 0.5001f);
            break;
        case kUpgradeRange:
            difference = (S32)(FUN_00627030(unitClass, kUpgradeRange, upgrade->GetRange(), 1.0f, count, less) + 0.5001f);
            difference -= (S32)(FUN_00627030(unitClass, kUpgradeRange, upgrade->GetRange(), 1.0f, count - 1, less) + 0.5001f);
            break;
        case kUpgradeRepair:
            difference = FUN_00626ff3(unitClass, kUpgradeRepair, upgrade->GetRepairRate(), 1, count, less);
            difference -= FUN_00626ff3(unitClass, kUpgradeRepair, upgrade->GetRepairRate(), 1, count - 1, less);
            break;
        case kUpgradeSpeed:
            difference = (S32)(FUN_00627030(unitClass, kUpgradeSpeed, upgrade->GetSpeed(), 0.05f, count, less) * 20.0f + 0.5001f);
            difference -= (S32)(FUN_00627030(unitClass, kUpgradeSpeed, upgrade->GetSpeed(), 0.05f, count - 1, less) * 20.0f + 0.5001f);
            break;
        case kUpgradeTransport:
            difference = FUN_00626ff3(unitClass, kUpgradeTransport, upgrade->GetCarryAmount(), 1, count, less);
            difference -= FUN_00626ff3(unitClass, kUpgradeTransport, upgrade->GetCarryAmount(), 1, count - 1, less);
            break;
        }
    }
    text = " + ";
    _itoa(difference, digits, 10);
    text += digits;
}

void EEUnitClassImprovement::FUN_00626e74(EEUnitClass *unitClass, U32 kind, UWideString &text)
{
    switch (kind) {
    case kUpgradeAreaEffect:
        gResource->GetString(30007, text);
        break;
    case kUpgradeAttack:
        gResource->GetString(30000, text);
        break;
    case kUpgradeArrow:
        gResource->GetString(30010, text);
        break;
    case kUpgradeGun:
        gResource->GetString(30011, text);
        break;
    case kUpgradeLaser:
        gResource->GetString(30013, text);
        break;
    case kUpgradeMissile:
        gResource->GetString(30012, text);
        break;
    case kUpgradePierce:
        gResource->GetString(30009, text);
        break;
    case kUpgradeShock:
        gResource->GetString(30008, text);
        break;
    case kUpgradeFlightTime:
        gResource->GetString(unitClass->mFlightTime > 0 ? 30006 : 30024, text);
        break;
    case kUpgradeHitPoints:
        gResource->GetString(30002, text);
        break;
    case kUpgradeLeadership:
        gResource->GetString(30015, text);
        break;
    case kUpgradeRange:
        gResource->GetString(30001, text);
        break;
    case kUpgradeRepair:
        gResource->GetString(30014, text);
        break;
    case kUpgradeSpeed:
        gResource->GetString(30005, text);
        break;
    case kUpgradeTransport:
        gResource->GetString(30003, text);
        break;
    default:
        text = "";
        break;
    }
}

U32 EEUnitClassImprovement::FUN_00626f9a(U32 kind)
{
    U32 weight = 2;

    if (kind >= kUpgradeArrow && kind <= kUpgradeShock)
        weight = 1;
    return weight;
}

float EEUnitClassImprovement::FUN_00626fb0(EEUnitClass *unitClass, U32 kind)
{
    float step = 0.0f;

    if (kind != kUpgradeRepair) {
        step = unitClass->mUpgrade->mUpgrades[kind].mStep;
        if (step == 0.0f)
            step = 0.1f;
    }
    return FUN_00626834(unitClass, kind) * step;
}

S32 EEUnitClassImprovement::FUN_00626ff3(EEUnitClass *unitClass, U32 kind, S32 value, S32 least, S32 count, bool less)
{
    S32 step = (S32)FUN_00626fb0(unitClass, kind);

    if (step < least)
        step = least;
    step *= less ? -1 : 1;
    for (S32 i = 0; i < count; i++)
        value += step;
    return value;
}

float EEUnitClassImprovement::FUN_00627030(EEUnitClass *unitClass, U32 kind, float value, float least, S32 count,
                                           bool less)
{
    float step = FUN_00626fb0(unitClass, kind);

    if (step < least)
        step = least;
    step *= !less ? 1.0f : -1.0f;
    for (S32 i = 0; i < count; i++)
        value += step;
    return value;
}

void EEUnitClassImprovement::FUN_00627078(EEUnitClass *unitClass, EEUnitClassUpgrade *upgrade, U32 kind, S32 count)
{
    U32 weight = FUN_00626f9a(kind);
    bool less;

    if (unitClass->mUpgrade != NULL) {
        mLevels[kind] += count;
        mTotal += weight * count;
        if (count < 0) {
            less = true;
            count = -count;
        } else
            less = false;
        switch (kind) {
        case kUpgradeAreaEffect:
            upgrade->mAreaEffect = FUN_00627030(unitClass, kUpgradeAreaEffect, upgrade->GetAreaEffect(), 0.1f, count, less);
            break;
        case kUpgradeAttack:
            upgrade->mAttack = FUN_00627030(unitClass, kUpgradeAttack, upgrade->GetAttack(), 1.0f, count, less);
            break;
        case kUpgradeArrow:
            upgrade->mArmor[kArmorArrow] = FUN_00627030(unitClass, kUpgradeArrow, upgrade->GetArmor(kArmorArrow), 1.0f, count, less);
            break;
        case kUpgradeGun:
            upgrade->mArmor[kArmorGun] = FUN_00627030(unitClass, kUpgradeGun, upgrade->GetArmor(kArmorGun), 1.0f, count, less);
            break;
        case kUpgradeLaser:
            upgrade->mArmor[kArmorLaser] = FUN_00627030(unitClass, kUpgradeLaser, upgrade->GetArmor(kArmorLaser), 1.0f, count, less);
            break;
        case kUpgradeMissile:
            upgrade->mArmor[kArmorMissile] = FUN_00627030(unitClass, kUpgradeMissile, upgrade->GetArmor(kArmorMissile), 1.0f, count, less);
            break;
        case kUpgradePierce:
            upgrade->mArmor[kArmorPierce] = FUN_00627030(unitClass, kUpgradePierce, upgrade->GetArmor(kArmorPierce), 1.0f, count, less);
            break;
        case kUpgradeShock:
            upgrade->mArmor[kArmorShock] = FUN_00627030(unitClass, kUpgradeShock, upgrade->GetArmor(kArmorShock), 1.0f, count, less);
            break;
        case kUpgradeFlightTime:
            if (upgrade->mUnitClass->mFlightTime > 0)
                upgrade->mFlightTime = FUN_00626ff3(unitClass, kUpgradeFlightTime, upgrade->GetFlightTime(), 1, count, less);
            else
                upgrade->mPower = FUN_00626ff3(unitClass, kUpgradeFlightTime, upgrade->GetPower(), 1, count, less);
            break;
        case kUpgradeHitPoints: {
            S32 hitPoints = FUN_00626ff3(unitClass, kUpgradeHitPoints, upgrade->GetHitPoints(), 1, count, less);
            if (hitPoints <= 1)
                hitPoints = 1;
            upgrade->mHitPoints = hitPoints;
            break;
        }
        case kUpgradeLeadership:
            upgrade->mLeadership = FUN_00627030(unitClass, kUpgradeLeadership, upgrade->GetLeadership(), 1.0f, count, less);
            break;
        case kUpgradeRange:
            upgrade->FUN_0062814d(FUN_00627030(unitClass, kUpgradeRange, upgrade->GetRange(), 1.0f, count, less));
            upgrade->mLineOfSight = FUN_00627030(unitClass, kUpgradeRange, upgrade->GetLineOfSight(), 1.0f, count, less);
            break;
        case kUpgradeRepair:
            upgrade->mRepairRate = FUN_00626ff3(unitClass, kUpgradeRepair, upgrade->GetRepairRate(), 1, count, less);
            break;
        case kUpgradeSpeed:
            upgrade->FUN_00628051(FUN_00627030(unitClass, kUpgradeSpeed, upgrade->GetSpeed(), 0.05f, count, less));
            break;
        case kUpgradeTransport:
            upgrade->mCarryAmount = FUN_00626ff3(unitClass, kUpgradeTransport, upgrade->GetCarryAmount(), 1, count, less);
            break;
        }
    }
}

void EEUnitClassImprovement::FUN_00627412(EEUnitClass *unitClass, EEUnitClassUpgrade *upgrade)
{
    for (U32 kind = 0; kind < kUpgradeCount; kind++) {
        S32 level = mLevels[kind];
        if (level > 1) {
            mLevels[kind] = 1;
            FUN_00627078(unitClass, upgrade, kind, level - 1);
        }
    }
}

S32 EEUnitClassImprovement::FUN_00627452(EEUnitClass *unitClass, EEUnitClassUpgrade *upgrade, U32 major, U32 minor,
                                         FSFile &file)
{
    S32 levels[kUpgradeCount];
    S32 level;
    S32 result;
    U32 read;
    U32 kind;

    if (major == 0 && minor <= 23) {
        result = file.Read((char *)mLevels, sizeof mLevels, read);
        for (kind = 0; kind < kUpgradeCount; kind++) {
            if (kind != kUpgradeLeadership) {
                if (mLevels[kind] > 1)
                    FUN_00627078(unitClass, upgrade, kind, mLevels[kind] - 1);
                levels[kind] = mLevels[kind];
            } else
                mLevels[kUpgradeLeadership] = 1;
        }
    } else if (major == 0 && minor <= 41) {
        result = file.Read((char *)mLevels, sizeof mLevels, read);
        result = file.Read((char *)levels, sizeof levels, read);
        for (kind = 0; kind < kUpgradeCount; kind++) {
            if (kind != kUpgradeLeadership) {
                level = mLevels[kind];
                if (level > 1) {
                    mLevels[kind] = 1;
                    FUN_00627078(unitClass, upgrade, kind, level - 1);
                }
            } else
                mLevels[kUpgradeLeadership] = 1;
        }
    } else if (major == 0 && minor <= 106) {
        result = file.Read((char *)mLevels, sizeof mLevels, read);
        result = file.Read((char *)levels, sizeof levels, read);
        for (kind = 0; kind < kUpgradeCount; kind++) {
            if (kind != kUpgradeLeadership) {
                level = mLevels[kind];
                if (level > 1) {
                    mLevels[kind] = 1;
                    FUN_00627078(unitClass, upgrade, kind, level - 1);
                }
            } else
                mLevels[kUpgradeLeadership] = 1;
        }
    } else if (major == 0 && minor <= 160) {
        result = file.Read((char *)mLevels, sizeof mLevels, read);
        for (kind = 0; kind < kUpgradeCount; kind++) {
            if (kind != kUpgradeLeadership) {
                level = mLevels[kind];
                if (level > 1) {
                    mLevels[kind] = 1;
                    FUN_00627078(unitClass, upgrade, kind, level - 1);
                }
            } else
                mLevels[kUpgradeLeadership] = 1;
        }
    } else if (major == 0 && minor <= 216) {
        result = file.Read((char *)mLevels, sizeof mLevels, read);
        if (result == keseOK) {
            result = file.Read(mTotal);
            mTotal = 0;
        }
        for (kind = 0; kind < kUpgradeCount; kind++) {
            if (kind != kUpgradeLeadership) {
                level = mLevels[kind];
                if (level > 1) {
                    mLevels[kind] = 1;
                    FUN_00627078(unitClass, upgrade, kind, level - 1);
                }
            } else
                mLevels[kUpgradeLeadership] = 1;
        }
    } else {
        result = file.Read((char *)mLevels, sizeof mLevels, read);
        if (result == keseOK) {
            result = file.Read(mTotal);
            mTotal = 0;
        }
        for (kind = 0; kind < kUpgradeCount; kind++) {
            level = mLevels[kind];
            if (level > 1) {
                mLevels[kind] = 1;
                FUN_00627078(unitClass, upgrade, kind, level - 1);
            }
        }
    }
    return result;
}

S32 EEUnitClassImprovement::FUN_0062769b(U32 major, U32 minor, FSFile &file)
{
    U32 written;
    S32 result = file.Write((const char *)mLevels, sizeof mLevels, written);

    if (result == keseOK)
        result = file.Write(mTotal);
    return result;
}
