#include "EEUGAttackGround.h"

#include "../lle/FSFile.h"
#include "../lle/UMath.h"
#include "../lle/UWideString.h"
#include "EEActiveGroup.h"
#include "EEGraphicObject.h"
#include "EEUnitClassUpgrade.h"
#ifdef PORT
#include "../aoc/Paratroopers.h"
#endif

const UString EEUGAttackGround::sDataStringID("EEUGAttackGround-Data");

void EEUGAttackGround::FUN_006283f8(EEComplexUnit *unit, GE3DPoint &location)
{
    std::vector<U2DPoint<S32> > unused1;
    std::vector<U2DPoint<S32> > unused2;
    std::vector<U2DPoint<S32> > unused3;

    if (unit->FUN_005f0e42(UMFloor(mLocation.GetX()), UMFloor(mLocation.GetY())))
        unit->mModel.GetLocation().GetPosition(location);
    else
        location = mLocation;
    if (unit->mActiveGroup != NULL)
        unit->mActiveGroup->FUN_005df33d(unit, location);
}

EEUnitGoal *EEUGAttackGround::FUN_0060a9cf()
{
    return new EEUGAttackGround(mLocation, GetUnknown1c());
}

void EEUGAttackGround::DumpOOSInformation(FILE *file)
{
    fprintf(file, "OUT OF SYNCH DUMP:  Attack Ground Location(%6.6f, %6.6f, %6.6f)\n", mLocation.GetX(),
            mLocation.GetY(), mLocation.GetZ());
}

S32 EEUGAttackGround::FUN_0060aa2a()
{
    float value;
    S32 sum;

    value = mLocation.GetX();
    sum = *(S32 *)&value;
    value = mLocation.GetY();
    sum += *(S32 *)&value;
    value = mLocation.GetZ();
    sum += *(S32 *)&value + EEUnitGoal::FUN_0060aa2a();
    return sum;
}

void EEUGAttackGround::FUN_0060aa52(UWideString &text)
{
    UWideString line;

    sprintf(line, " attack grnd %.2f,%.2f:", mLocation.GetX(), mLocation.GetY());
    text += line;
}

void EEUGAttackGround::FUN_0060aaa1(UWideString &text)
{
    UWideString line;

    sprintf(line, "Attack Ground %.2f,%.2f\n", mLocation.GetX(), mLocation.GetY());
    text += line;
}

void EEUGAttackGround::FUN_0060aaf0(GE3DPoint &location)
{
    location = mLocation;
}

void EEUGAttackGround::FUN_0060ab08(EEComplexUnit *unit)
{
    switch (unit->GetState()) {
    case kStateAttackEnemyUnit:
    case kStateAttackLocation: {
        if (unit->mCurrentPhysicsAction != 1)
            unit->mCurrentPhysicsAction = 1;
        U32 animation = SHOT_ANIMATION(unit);
        U32 frame = unit->FUN_006178fb()->mField_90[animation];
        unit->FUN_005efd6d(animation, -1, false);
        if (frame == unit->mModel.GetFrame())
            unit->mClass->FUN_0061e11c(unit);
        else
#ifdef PORT
            unit->StartReload(unit->mUpgrade->mReloadTime);
#else
            unit->SetReloadTime(unit->mUpgrade->mReloadTime);
#endif
        if (unit->mUnknown2ac != 0)
            unit->mUnknown2ac = 0;
        unit->FUN_005e9770();
        FUN_004c2085(0);
        break;
    }
    case kStateFaceLocation:
        if (unit->mCurrentPhysicsAction != 1)
            unit->mCurrentPhysicsAction = 1;
        unit->FUN_005e9770();
        break;
    }
}

S32 EEUGAttackGround::FUN_006285c3(U32 major, U32 minor, FSFile &file)
{
    S32 result = EEUnitGoal::FUN_006285c3(major, minor, file);
    if (result == keseOK)
        result = mLocation.Load(file);
    return result;
}

void EEUGAttackGround::FUN_00628690(EEComplexUnit *unit)
{
    unit->FUN_005efcf0(kStateInitialAttackState);
    unit->mClass->FUN_0061ad41(unit);
}

S32 EEUGAttackGround::FUN_006286af(U32 major, U32 minor, FSFile &file)
{
    S32 result = EEUnitGoal::FUN_006286af(major, minor, file);
    if (result == keseOK)
        result = mLocation.Save(file);
    return result;
}

bool EEUGAttackGround::FUN_0062871e(EEComplexUnit *unit, U32 trigger)
{
    bool result;

    switch (trigger) {
    case kTriggerReadyToFireAgain:
        result = unit->mReloadTime == 0;
        break;
    case kTriggerAttackerIsRangedUnit:
        result = unit->mUpgrade->mRange > 1.0f;
        break;
    case kTriggerLocationInsideFiringArch:
        result = unit->GetClass()->FUN_0061fcaf(unit, mLocation, true);
        break;
    case kTriggerLocationInWeaponRange:
        result = unit->FUN_005f0e42(UMFloor(mLocation.GetX()), UMFloor(mLocation.GetY()));
        break;
#ifdef PORT
    case kTriggerFlyOffMapAfterAttack:
        result = IsParatrooperPlane(unit->mClass);
        break;
#endif
    default:
        result = EEUnitGoal::FUN_0062871e(unit, trigger);
        break;
    }
    return result;
}
