#include "EESavedGroup.h"

#include "EEComplexUnit.h"
#include "EESelectedGroup.h"
#include "EEPlayer.h"
#include "EEUserInterface.h"
#include "EmpireEarth.h"

EESavedGroup::EESavedGroup(EEPlayer *player, U32 number)
    : EEGroup(player)
{
    mNumber = number;
}

EESavedGroup::~EESavedGroup()
{
    EEGroup::FUN_005f6dfc();
}

void EESavedGroup::FUN_005f62fd(EEComplexUnit *unit)
{
    if (unit->mHitPoints > 0) {
        EEGroup::FUN_005f62fd(unit);
        if (unit == FUN_004039d7() && gUserInterfaceThread != NULL)
            gUserInterfaceThread->FUN_00662088(mNumber);
    }
}

void EESavedGroup::FUN_005f9097(EESelectedGroup *selection)
{
    selection->FUN_005f95d3();
    FUN_005f652a(selection);
    if (gUserInterfaceThread != NULL)
        gUserInterfaceThread->FUN_00662088(mNumber);
    selection->mSavedGroup = this;
}

S32 EESavedGroup::FUN_005f667d(U32 major, U32 minor, FSFile &file)
{
    return EEGroup::FUN_005f667d(major, minor, file);
}

void EESavedGroup::FUN_005f6e9e(EEComplexUnit *unit)
{
    if (unit == FUN_004039d7() && gUserInterfaceThread != NULL)
        gUserInterfaceThread->FUN_00662088(mNumber);
    EEGroup::FUN_005f6e9e(unit);
}

S32 EESavedGroup::FUN_005f6f62(U32 major, U32 minor)
{
    return EEGroup::FUN_005f6f62(major, minor);
}

S32 EESavedGroup::FUN_005f6fea(U32 major, U32 minor, FSFile &file) const
{
    return EEGroup::FUN_005f6fea(major, minor, file);
}

void EESavedGroup::FUN_005f912f()
{
    bool isChanged = false;
    U32 i = 0;

    while (i < FUN_0055d82a()) {
        if (FUN_0055d81b(i)->mIsValid && FUN_0055d81b(i)->mHitPoints > 0 && FUN_0055d81b(i)->mPlayer == mPlayer) {
            i++;
        } else {
            FUN_005f6e9e(FUN_0055d81b(i));
            if (i == 0)
                isChanged = true;
        }
    }
    if (isChanged == true && gUserInterfaceThread != NULL)
        gUserInterfaceThread->FUN_00662088(mNumber);
}
