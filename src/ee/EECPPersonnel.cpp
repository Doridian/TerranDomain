// EECPPersonnelRequest, the units that a group of the computer player has asked
// for. Only what the groups call of it so far.
#include "EEComplexUnit.h"
#include "EECPPersonnel.h"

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
