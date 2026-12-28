#include "EEUGLoadTransport.h"

#include "../lle/FSFile.h"
#include "../lle/UMath.h"
#include "../lle/UWideString.h"
#include "EEComplexUnit.h"
#include "EESoundObject.h"
#include "EEUCTransport.h"

const UString EEUGLoadTransport::sDataStringID("EEUGLoadTransport-Data");

EEUGLoadTransport::EEUGLoadTransport(EEComplexUnit *container, const UReferenceContainer<EEComplexUnit *> &units,
                                     const U2DPoint<S32> &containerTile, const U2DPoint<S32> &unitTile, float distance,
                                     bool unknown1c)
    : EEUGLoadContainer(kGoalLoadTransport, container, units, containerTile, unitTile, distance, unknown1c)
{
}

EEUGLoadTransport::EEUGLoadTransport(EEComplexUnit *container, std::vector<EEComplexUnit *> &units, bool unknown1c)
    : EEUGLoadContainer(kGoalLoadTransport, container, units, unknown1c)
{
    FUN_006141b6();
    FUN_0061416e();
}

EEUGLoadTransport::EEUGLoadTransport(bool unknown1c) : EEUGLoadContainer(kGoalLoadTransport, unknown1c)
{
}

EEUGLoadTransport::~EEUGLoadTransport()
{
}

void EEUGLoadTransport::FUN_0061416e()
{
    float distance = 0.0f;
    if (mLoadableUnits.FUN_0040dd91() > 0)
        distance = (*mLoadableUnits.mItems.begin())->mClass->mInnerCollisionSphere * 0.5f;
    float field_3a4 = mContainer->mClass->mField_3a4;
    float theTotal = field_3a4 + distance;
    float total = theTotal;
    mMinimumLoadingDistanceSquared = UMCeil(total * total);
}

void EEUGLoadTransport::FUN_006141b6()
{
    std::vector<EEComplexUnit *> *units = &mLoadableUnits.mItems;
    EEUCTransport *transport = dynamic_cast<EEUCTransport *>(mContainer->GetClass());
    if (mLoadableUnits.FUN_0040dd91() > 0)
        transport->FUN_00608e30((std::vector<EEUnit *> *)units, mContainer, &mContainerRendezvousTile,
                                &mLoadableUnitRendezvousTile);
    else
        transport->EEUCTransport::FUN_00608e30((std::vector<EEUnit *> *)units, mContainer, &mContainerRendezvousTile,
                                               &mLoadableUnitRendezvousTile);
}

EEUnitGoal *EEUGLoadTransport::FUN_0060a9cf()
{
    return new EEUGLoadTransport(mContainer, mLoadableUnits, mContainerRendezvousTile, mLoadableUnitRendezvousTile,
                                 mMinimumLoadingDistanceSquared, GetUnknown1c());
}

void EEUGLoadTransport::DumpOOSInformation(FILE *file)
{
    EEUGLoadContainer::DumpOOSInformation(file);
}

S32 EEUGLoadTransport::FUN_0060aa2a()
{
    return EEUGLoadContainer::FUN_0060aa2a();
}

void EEUGLoadTransport::FUN_0060aa52(UWideString &text)
{
    text += "Load Transport";
}

void EEUGLoadTransport::FUN_0060aaa1(UWideString &text)
{
    text += "Load Transport. Part of ";
    EEUGLoadContainer::FUN_0060aaa1(text);
}

bool EEUGLoadTransport::FUN_00614a1f(EEComplexUnit *unit)
{
    bool result = false;
    if (mContainer != NULL)
        result = mContainer->FUN_0044e4e0(unit);
    return result;
}

S32 EEUGLoadTransport::FUN_006143ca()
{
    S32 result = 0;
    for (std::vector<EEComplexUnit *>::iterator unit = mLoadableUnits.mItems.begin();
         unit != mLoadableUnits.mItems.end(); ++unit)
        result += (*unit)->mClass->mField_1ac;
    return result;
}

S32 EEUGLoadTransport::FUN_006285c3(U32 major, U32 minor, FSFile &file)
{
    return FUN_0061382c(major, minor, file, sDataStringID);
}

bool EEUGLoadTransport::FUN_00614484(EEComplexUnit *unit)
{
    EEComplexUnit *container = mContainer;
    bool result = false;
    std::vector<EEComplexUnit *>::iterator where;

    if (unit != NULL && container != NULL && mLoadableUnits.FUN_00664fda(unit, where)) {
        EEUGLoadTransport *goal = dynamic_cast<EEUGLoadTransport *>(mContainer->GetCurrentGoal());
        if (goal != NULL)
            goal->FUN_00613a4c(unit);
        if (mContainer->FUN_005e8715(unit, false) == 7) {
            unit->FUN_005efcf0(kStateIdle);
            unit->mClass->FUN_0061ad41(unit);
        } else {
            result = true;
            EESoundObject *sound = EESoundObject::FUN_00405a58(387);
            if (sound != NULL) {
                float volume;
                float pan;
                float pitch;
                container->mClass->FUN_0061e737(container, sound, &volume, &pan, &pitch);
                sound->FUN_004d4a69(volume, pan, pitch);
            }
        }
    }
    return result;
}

S32 EEUGLoadTransport::FUN_006286af(U32 major, U32 minor, FSFile &file)
{
    return FUN_00613a5c(major, minor, file, sDataStringID);
}

bool EEUGLoadTransport::FUN_0062871e(EEComplexUnit *unit, U32 trigger)
{
    bool result;
    EEUCTransport *transport = NULL;

    if (mContainer != NULL && mContainer->mHitPoints > 0)
        transport = dynamic_cast<EEUCTransport *>(mContainer->GetClass());
    switch (trigger) {
    case kTriggerGoalIsLoadContainer:
        result = mKind == kGoalLoadTransport;
        break;
    case kTriggerContainerInRange:
        if (unit != mContainer && mContainer->mHitPoints > 0 && FUN_00613666(unit) &&
            transport->FUN_006090ed(mContainer, unit))
            result = true;
        else
            result = false;
        break;
    case kTriggerLoadableUnitLoaded:
        if (mContainer->mHitPoints > 0 && FUN_00614a1f(unit))
            result = true;
        else
            result = false;
        break;
    default:
        result = EEUGLoadContainer::FUN_0062871e(unit, trigger);
        break;
    }
    return result;
}

S32 EEUGLoadTransport::FUN_006147d9()
{
    return mContainer->mClass->mField_1b0 - mContainer->mUnknown2a4;
}

S32 EEUGLoadTransport::FUN_006147e3()
{
    return mContainer->mClass->mField_1b0;
}

S32 EEUGLoadTransport::FUN_006143d7()
{
    return mContainer->mUnknown2a4;
}
