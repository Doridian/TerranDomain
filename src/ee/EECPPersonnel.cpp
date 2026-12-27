// EECPPersonnelRequest and EECPPersonnel: the units that the computer player's
// managers ask for and are given. ee:0048199a to 00483eb3; not all of it is here.
#include "EECPPersonnel.h"

#include "EEComplexUnit.h"
#include "EEUnitClass.h"

EEComplexUnit *EECPPersonnelRequest::FUN_00444760() const
{
    return mUnits.back().mUnit;
}

bool EECPPersonnelRequest::FUN_00444767() const
{
    return mUnits.size() == 0;
}

void EECPPersonnelRequest::FUN_00481857()
{
    std::vector<EEComplexUnit *> units;
    S32 i;

    for (i = mUnits.size() - 1; i >= 0; i--)
        if (mUnits[i].mUnit != NULL) {
            if (mUnits[i].mUnit->mHitPoints > 0) {
                mUnits[i].mUnit->Reference();
                units.push_back(mUnits[i].mUnit);
            }
            mUnits[i].mUnit->FUN_004fcad3();
        }
    mUnits.clear();
    for (i = units.size() - 1; i >= 0; i--) {
        mPersonnel->FUN_00483c59(units[i]);
        units[i]->FUN_004fcad3();
    }
}

S32 EECPPersonnelRequest::FUN_00481c10()
{
    S32 result = 0;

    for (S32 i = mUnits.size() - 1; i >= 0; i--) {
        EEUnitClass *unitClass;

        if (mUnits[i].mUnit != NULL)
            unitClass = mUnits[i].mUnit->mClass;
        else
            unitClass = EEUnitClass::DAT_009418a0[mUnits[i].mUnitClass];

        if (unitClass != NULL)
            result += unitClass->FUN_00605692();
    }
    return result;
}
