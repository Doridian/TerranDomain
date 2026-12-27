#define U2DPOINT_INLINE
#include "EECPAttackSubGroup.h"

#include "../lle/FSFile.h"
#include "../lle/GETransformation.h"
#include "../lle/UMath.h"
#include "EECPAttackCommander.h"
#include "EECPAttackFormation.h"
#include "EECPAttackGroup.h"
#include "EECPAttackSubGroupUnit.h"
#include "EEComplexUnit.h"
#include "EEComputerPlayer.h"
#include "EEPhysics.h"
#include "EEShuffle.h"
#include "EETown.h"
#include "EEUGLocation.h"
#include "EEUGLoadTransport.h"
#include "EEUGUnloadTransport.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "UnitAIWords.h"
#include "UnitFunctions.h"

const float kFullShare = 0.75f;
const U32 kTransportUpdateTime = 2000;
const U32 kSet36 = 36;                          // of unit classes: where ships are at home

// calls that take from what the compiler inlines in the rest of a function
#define SPEND4(items) (items).size(), (items).size(), (items).size(), (items).size()

EECPASGTransport::EECPASGTransport() : mUnknown4(NULL), mUnknown8(NULL), mUnknownc(kTransportNew)
{
}

EECPASGTransport::~EECPASGTransport()
{
}

S32 EECPASGTransport::FUN_00450bf5(U32 major, U32 minor, FSFile &file)
{
    U32 number = 0;
    S32 result = file.Read(number);

    mUnknown4 = (EECPASGLand *)number;
    if (result == 0)
        result = file.Read(mUnknownc);
    return result;
}

S32 EECPASGTransport::FUN_00450c2a(U32 major, U32 minor)
{
    EECPAttackSubGroup *group = dynamic_cast<EECPAttackSubGroup *>(this);
    U32 number = (U32)mUnknown4;

    if (number != 0) {
        mUnknown4 = dynamic_cast<EECPASGLand *>(group->mGroup->mCommander->FUN_004512f3(number));
        if (mUnknown4 != NULL)
            mUnknown4->Reference();
    }
    return 0;
}

void EECPASGTransport::FUN_00450c80()
{
    EECPASGLand *group = mUnknown4;

    if (group != NULL) {
        mUnknown4 = NULL;
        if (group->mTransport == this)
            group->FUN_00447079();
        group->Dereference();
    }
}

S32 EECPASGTransport::FUN_00450ca5(U32 major, U32 minor, FSFile &file)
{
    S32 group = mUnknown4 != NULL ? mUnknown4->mNumber : 0;
    U32 number = group;
    S32 result = file.Write(number);

    if (result == 0)
        result = file.Write(mUnknownc);
    return result;
}

void EECPASGTransport::FUN_00450cea(EECPASGLand *group)
{
    if (mUnknown4 != group) {
        FUN_00450c80();
        mUnknown4 = group;
        if (group != NULL)
            group->Reference();
    }
}

EECPASGAirTransport::EECPASGAirTransport(EECPAttackGroup *group, S32 kind) : EECPASGAir(group, kind)
{
    mUnknown4 = NULL;
    EECPASGTransport::mUnknown8 = this;
}

EECPASGAirTransport::~EECPASGAirTransport()
{
}

void EECPASGAirTransport::FUN_00459b93(const EECPAGTask &task)
{
    EECPASGAir::FUN_00459b93(task);
    for (S32 i = mUnits.size() - 1; i >= 0; i--)
        mUnits[i]->mUnknown81 = true;
}

void EECPASGAirTransport::FUN_00459ca3(EECPAttackSubGroupUnit *unit, EEComplexUnit *target, const U2DPoint<S32> &from)
{
}

void EECPASGAirTransport::FUN_0045a1b0()
{
    FUN_00450c80();
    EECPAttackSubGroup::FUN_0045a1b0();
}

float EECPASGAirTransport::FUN_0045abc1(EECPAttackSubGroup *other)
{
    float share = 0.0f;
    S32 count = 0;
    S32 passengers = 0;
    S32 all = 0;

    if (mState != kGroupState8003) {
        for (S32 i = mUnits.size() - 1; i >= 0; i--) {
            all += mUnits[i]->mUnit->FUN_0042e347();
            if (mUnits[i]->FUN_00463b77()) {
                count++;
                passengers += mUnits[i]->mUnit->FUN_0042e347();
            }
        }
        if (count > 0) {
            share = (float)count / mUnits.size();
            if (passengers > 0 && kFullShare > share)
                share = kFullShare;
        }
    }
    return share;
}

S32 EECPASGAirTransport::FUN_0044f7c4()
{
    S32 count = 0;

    for (S32 i = mUnits.size() - 1; i >= 0; i--)
        count += mUnits[i]->mUnit->FUN_0042e347();
    return count;
}

S32 EECPASGAirTransport::FUN_00444f7c()
{
    S32 room = 0;

    for (S32 i = mUnits.size() - 1; i >= 0; i--)
        room += mUnits[i]->mUnit->mClass->mField_1b0;
    return room;
}

void EECPASGAirTransport::FUN_00445554()
{
    std::vector<EEComplexUnit *> transports;

    for (S32 i = mUnits.size() - 1; i >= 0; i--)
        if (!mUnits[i]->FUN_004447a1())
            transports.push_back(mUnits[i]->GetUnit());
    if (transports.size() > 0 && mUnknown4 != NULL)
        mUnknown4->FUN_0044ac8e(transports);
    mUnknownc = kTransportLoads;
}

void EECPASGAirTransport::FUN_00445838()
{
    std::vector<EEComplexUnit *> units;

    if (mUnknown4 != NULL && mUnits.size() > 0) {
        mUnknown4->FUN_00448b46(units);
        if (units.size() > 0)
            FUN_0045e6d1(kGroupState8000, gPhysicsThread->mTime);
    }
}

S32 EECPASGAirTransport::FUN_0045da13(U32 major, U32 minor)
{
    S32 result = EECPAttackSubGroup::FUN_0045da13(major, minor);

    if (result == 0)
        result = EECPASGTransport::FUN_00450c2a(major, minor);
    return result;
}

S32 EECPASGAirTransport::FUN_0045dc5c(U32 major, U32 minor, FSFile &file)
{
    S32 result = EECPAttackSubGroup::FUN_0045dc5c(major, minor, file);

    if (result == 0)
        result = EECPASGTransport::FUN_00450ca5(major, minor, file);
    return result;
}

bool EECPASGAirTransport::FUN_0045ef36(EEComplexUnit *unit)
{
    bool isSo = EECPAttackSubGroup::FUN_0045ef36(unit);

    if (isSo && mUnknownc == kTransportLoads && gPhysicsThread != NULL)
        for (U32 i = 0; i < mUnits.size(); i++)
            if (!mUnits[i]->FUN_004447a1() && !EEWorld::DAT_00918300.mUnknownb99 && !EEWorld::DAT_00918300.mUnknownb98)
                FUN_00445838();
    return isSo;
}

void EECPASGAirTransport::FUN_00445a0f(EECPILocation &place)
{
    U2DRectangle<S32> area;

    area.SetTopLeft(place.mTile);
    area.SetBottomRight(place.mTile);

    std::vector<EEComplexUnit *> others;
    S32 i;

    for (i = mUnits.size() - 1; i >= 0; i--) {
        EEComplexUnit *unit = mUnits[i]->mUnit;
        EEUGUnloadTransport *goal = new EEUGUnloadTransport(unit, place.mTile.GetX(), place.mTile.GetY(), true);

        if (unit->FUN_0042e347() != 0) {
            if (goal->FUN_00615cbc()) {
                if (!FUN_0045cbea(unit, goal, false, kStatePrepareToMove))
                    delete goal;
                continue;
            }
            if (mUnknown4 != NULL)
                mUnknown4->FUN_00446bb6(place.mTile);
        }
        delete goal;
        others.push_back(unit);
    }
    // those that are empty go somewhere near it
    if (!others.empty()) {
        area.FUN_0041da0d(7, true);
        for (i = others.size() - 1; i >= 0; i--) {
            EEComplexUnit *unit = others.begin()[i];
            EEUGLocation *goal = new EEUGLocation((float)gPhysicsThread->FUN_005531c2(area.GetLeft(), area.GetRight()),
                                                  (float)gPhysicsThread->FUN_005531c2(area.GetTop(), area.GetBottom()), 0.0f, true,
                                                  true, false, 0.0f, false, 0);

            if (!FUN_0045cbea(unit, goal, false, kStatePrepareToMove))
                delete goal;
        }
    }
    mUnknownc = kTransportUnloads;
}

U2DPoint<S32> EECPASGAirTransport::FUN_0045b1dc(bool isAnyAlly)
{
    std::vector<EEPlayer *> players;
    std::vector<EETown *> towns;

    SPEND4(mUnits), SPEND4(mUnits), SPEND4(mUnits), SPEND4(mUnits), SPEND4(mUnits), SPEND4(mUnits), mUnits.size(), mUnits.size(), mUnits.size();
    players.push_back(mUnknown190);
    if (isAnyAlly == true)
        for (S32 i = mUnknown190->mAllies.size() - 1; i >= 0; i--)
            if (mUnknown190->mAllies[i] != NULL && !mUnknown190->mAllies[i]->mUnknown467
                && mUnknown190->mAllies[i]->mTowns.size() > 0)
                players.push_back(mUnknown190->mAllies[i]);
    // meant to be any number, but it's 0 or 1: docs/BUGS.md
    FUN_0040cfc7(players, URound(gPhysicsThread->mRandom.Generate()));
    towns = players.begin()[0]->mTowns;
    if (towns.size() != 0) {
        FUN_0040cfc7(towns, URound(gPhysicsThread->mRandom.Generate()));
        if (towns.begin()[0] != NULL) {
            U2DPoint<S32> at = towns.begin()[0]->FUN_004115b4();

            if (at.GetX() != 0 || at.GetY() != 0)
                mUnknowne4.mTile = at;
        }
    }
    return mUnknowne4.mTile;
}

void EECPASGAirTransport::FUN_004427cb(U32 time)
{
    for (S32 i = mUnits.size() - 1; i >= 0; i--) {
        mUnits[i]->mUnknown78 = time;
        mUnits[i]->mUnknown81 = true;
    }
    if (mTask.mUnknown30)
        switch (mTask.mUnknown28) {
        case kTaskGuard:
        case kTaskGuardPlace:
        case kTaskGuardUnit:
        case kTaskKillUnit:
            FUN_0045d53b(mTask.mLocation);
        }
    FUN_0045f154(time);
}

void EECPASGAirTransport::FUN_00442b2b()
{
    bool isNew = mUnknown188 != NULL;

    if (mUnknown188 != NULL) {
        FUN_0045bd56();
        EECPASGAir::FUN_0045ad9b();
    }
    SPEND4(mUnits), SPEND4(mUnits), mUnits.size();
    if (!mTask.mUnknown30)
        for (S32 i = mUnits.size() - 1; i >= 0; i--) {
            EEComplexUnit *unit = mUnits[i]->mUnit;

            mUnits[i]->FUN_00406d8f();
            mUnits[i]->mUnknown81 = true;
            if (!isNew && EEWorld::DAT_00918300.GetMap()->GetTile(unit->mTileX, unit->mTileY) != NULL)
                unit->SetFlightTime(0);
        }
}

void EECPASGAirTransport::FUN_0045cc81()
{
    SPEND4(mUnits), mUnits.size(), mUnits.size();
    for (S32 i = mUnits.size() - 1; i >= 0; i--)
        if (!mUnits[i]->FUN_004447a1() && mUnits[i]->mUnit->mClass->mFlightTime != 0) {
            if (mUnits[i]->mUnit->mUnknown1d8 == NULL)
                mUnits[i]->mUnit->SetFlightTime(0);
            else
                mUnits[i]->mUnit->mUnknown1d8->FUN_005e9664(0);
            mUnits[i]->mUnit->FUN_005e9664(0);
        }
    EECPAttackSubGroup::FUN_0045cc81();
}

void EECPASGAirTransport::FUN_0045e6d1(U32 state, U32 time)
{
    U32 old = mState;

    mState = state;
    switch (state) {
    case kGroupLeaves:
        FUN_0045df96();
        FUN_0045cc81();
        break;
    case kGroupState8000:
        FUN_00445554();
        break;
    case kGroupState8001:
        break;
    case kGroupState8002:
        if (mUnknown4 != NULL) {
            if (mUnknown4->mTransport == this)
                mUnknown4->FUN_00447079();
            FUN_00450c80();
        }
        FUN_0045b1dc(gPhysicsThread->FUN_005531c2(0, 1) != 0);
        FUN_0045df96();
        mTask.mLocation = mUnknowne4;
        mTask.mUnknown28 = kTaskReturn;
        mTask.mUnknown30 = true;
        break;
    case kGroupState8003:
        break;
    default:
        mState = old;
        EECPASGAir::FUN_0045e6d1(state, time);
    }
}

void EECPASGAirTransport::FUN_0045eb89(U32 time)
{
    if (mNextTargets <= time && mUnits.size() > 0)
        FUN_0045be53(true);
    FUN_0045f154(time);
    switch (mState) {
    case kGroupIdle:
        if (!FUN_0045e888(kGroupIfAnyUnitToo, time))
            FUN_0045e6d1(kGroupAsks, time);
        else if (FUN_0045e888(kGroupIfReturns, time))
            FUN_0045e6d1(kGroupLeaves, time);
        else if (FUN_0045e888(kGroupIfTaskGoesOn, time))
            FUN_0045e6d1(kGroupState4001, time);
        else
            FUN_0045e6d1(kGroupIdle, time);
        break;
    case kGroupAsks:
        if (FUN_0045e888(kGroupIfNoneCame, time))
            FUN_0045e6d1(kGroupLeaves, time);
        else if (FUN_0045e888(kGroupIfHasUnits, time))
            FUN_0045e6d1(kGroupIdle, time);
        break;
    case kGroupLeaves:
        break;
    case kGroupState4001:
        if (!FUN_0045e888(kGroupIfTaskGoesOn, time))
            FUN_0045e6d1(kGroupLeaves, time);
        else if (FUN_0045e888(kGroupIfTaskGoesOn, time))
            FUN_0045e6d1(kGroupState8000, time);
        break;
    case kGroupReturns:
        break;
    case kGroupState8000:
        if (!FUN_0045e888(kGroupIfTakesGroup, time))
            FUN_0045e6d1(kGroupIdle, time);
        else if (FUN_0045e888(kGroupIfAllAboard, time))
            FUN_0045e6d1(kGroupState8001, time);
        break;
    case kGroupState8001:
    case kGroupState8003:
        if (!FUN_0045e888(kGroupIfTakesGroup, time))
            FUN_0045e6d1(kGroupIdle, time);
        else if (FUN_0045e888(kGroupIfNoneAboard, time))
            FUN_0045e6d1(kGroupState8002, time);
        break;
    case kGroupState8002:
        if (FUN_0045e888(kGroupIfReturns, time))
            FUN_0045e6d1(kGroupLeaves, time);
        else
            FUN_0045e6d1(kGroupIdle, time);
        break;
    }
    mNextUpdate = time + kTransportUpdateTime;
}

S32 EECPASGAirTransport::FUN_0045cfea(U32 major, U32 minor, FSFile &file)
{
    S32 result = EECPASGAir::FUN_0045cfea(major, minor, file);

    if (result == 0)
        result = EECPASGTransport::FUN_00450bf5(major, minor, file);
    return result;
}

bool EECPASGAirTransport::FUN_0045e888(U32 condition, U32 time)
{
    bool isSo = false;

    switch (condition) {
    case kGroupIfHasUnits:
        isSo = FUN_00459aad();
        break;
    case kGroupIfTaskGoesOn:
    case kGroupIf2000:
    case kGroupIf2003:
    case kGroupIfTakesGroup:
        isSo = mUnknown4 != NULL && mUnknown4->FUN_00409870() > 0;
        break;
    case kGroupIf2002:
        isSo = mUnknown4 == NULL;
        break;
    case kGroupIfReturns:
        isSo = mUnknown4 == NULL || mUnits.empty() || (mTask.mUnknown30 && mTask.mUnknown28 == kTaskReturn);
        break;
    case kGroupIfAllAboard:
        isSo = mUnknown4 != NULL && mUnknown4->FUN_00447a2a() == (S32)mUnknown4->FUN_00409870();
        break;
    case kGroupIf4001:
        break;
    case kGroupIfNoneAboard:
        isSo = mUnknown4 == NULL || (mUnknown4->FUN_00447a2a() == 0 && mUnknownc == kTransportUnloads);
        break;
    case kGroupIfAnyAboard:
        break;
    default:
        isSo = EECPAttackSubGroup::FUN_0045e888(condition, time);
    }
    return isSo;
}

EECPASGSeaTransport::EECPASGSeaTransport(EECPAttackGroup *group, S32 kind) : EECPASGSea(group, kind)
{
    mUnknown4 = NULL;
    EECPASGTransport::mUnknown8 = this;
}

EECPASGSeaTransport::~EECPASGSeaTransport()
{
}

void EECPASGSeaTransport::FUN_00459b93(const EECPAGTask &task)
{
    EECPAttackSubGroup::FUN_00459b93(task);
    for (S32 i = mUnits.size() - 1; i >= 0; i--)
        mUnits[i]->mUnknown81 = true;
}

void EECPASGSeaTransport::FUN_00459ca3(EECPAttackSubGroupUnit *unit, EEComplexUnit *target, const U2DPoint<S32> &from)
{
}

void EECPASGSeaTransport::FUN_0045a1b0()
{
    FUN_00450c80();
    EECPAttackSubGroup::FUN_0045a1b0();
}

float EECPASGSeaTransport::FUN_0045abc1(EECPAttackSubGroup *other)
{
    float share = 0.0f;
    S32 count = 0;
    S32 passengers = 0;
    S32 all = 0;

    if (mState != kGroupState8003) {
        for (S32 i = mUnits.size() - 1; i >= 0; i--) {
            all += mUnits[i]->mUnit->FUN_0042e347();
            if (mUnits[i]->FUN_00463b77()) {
                count++;
                passengers += mUnits[i]->mUnit->FUN_0042e347();
            }
        }
        if (count > 0) {
            share = (float)count / mUnits.size();
            if (passengers > 0 && kFullShare > share)
                share = kFullShare;
        }
    }
    return share;
}

S32 EECPASGSeaTransport::FUN_0044f7c4()
{
    S32 count = 0;

    for (S32 i = mUnits.size() - 1; i >= 0; i--)
        count += mUnits[i]->mUnit->FUN_0042e347();
    return count;
}

S32 EECPASGSeaTransport::FUN_00444f7c()
{
    S32 room = 0;

    for (S32 i = mUnits.size() - 1; i >= 0; i--)
        room += mUnits[i]->mUnit->mClass->mField_1b0;
    return room;
}

void EECPASGSeaTransport::FUN_00445554()
{
    std::vector<EEComplexUnit *> transports;

    for (S32 i = mUnits.size() - 1; i >= 0; i--)
        if (!mUnits[i]->FUN_004447a1())
            transports.push_back(mUnits[i]->GetUnit());
    if (transports.size() > 0 && mUnknown4 != NULL)
        mUnknown4->FUN_0044ac8e(transports);
    mUnknownc = kTransportLoads;
}

void EECPASGSeaTransport::FUN_00445838()
{
    std::vector<EEComplexUnit *> units;

    if (mUnknown4 != NULL && mUnits.size() > 0) {
        mUnknown4->FUN_00448b46(units);
        if (units.size() > 0)
            FUN_0045e6d1(kGroupState8000, gPhysicsThread->mTime);
    }
}

S32 EECPASGSeaTransport::FUN_0045da13(U32 major, U32 minor)
{
    S32 result = EECPAttackSubGroup::FUN_0045da13(major, minor);

    if (result == 0)
        result = EECPASGTransport::FUN_00450c2a(major, minor);
    return result;
}

S32 EECPASGSeaTransport::FUN_0045dc5c(U32 major, U32 minor, FSFile &file)
{
    S32 result = EECPAttackSubGroup::FUN_0045dc5c(major, minor, file);

    if (result == 0)
        result = EECPASGTransport::FUN_00450ca5(major, minor, file);
    return result;
}

bool EECPASGSeaTransport::FUN_0045ef36(EEComplexUnit *unit)
{
    bool isSo = EECPAttackSubGroup::FUN_0045ef36(unit);

    if (isSo && mUnknownc == kTransportLoads && gPhysicsThread != NULL)
        for (U32 i = 0; i < mUnits.size(); i++)
            if (!mUnits[i]->FUN_004447a1() && !EEWorld::DAT_00918300.mUnknownb99 && !EEWorld::DAT_00918300.mUnknownb98)
                FUN_00445838();
    return isSo;
}

void EECPASGSeaTransport::FUN_00445a0f(EECPILocation &place)
{
    U2DRectangle<S32> area;

    area.SetTopLeft(place.mTile);
    area.SetBottomRight(place.mTile);

    std::vector<EEComplexUnit *> others;
    S32 i;

    for (i = mUnits.size() - 1; i >= 0; i--) {
        EEComplexUnit *unit = mUnits[i]->mUnit;
        EEUGUnloadTransport *goal = new EEUGUnloadTransport(unit, place.mTile.GetX(), place.mTile.GetY(), true);

        if (unit->FUN_0042e347() != 0) {
            if (goal->FUN_00615cbc()) {
                if (!FUN_0045cbea(unit, goal, false, kStatePrepareToMove))
                    delete goal;
                continue;
            }
            if (mUnknown4 != NULL)
                mUnknown4->FUN_00446bb6(place.mTile);
        }
        delete goal;
        others.push_back(unit);
    }
    // those that are empty go somewhere near it
    if (!others.empty()) {
        area.FUN_0041da0d(7, true);
        for (i = others.size() - 1; i >= 0; i--) {
            EEComplexUnit *unit = others.begin()[i];
            EEUGLocation *goal = new EEUGLocation((float)gPhysicsThread->FUN_005531c2(area.GetLeft(), area.GetRight()),
                                                  (float)gPhysicsThread->FUN_005531c2(area.GetTop(), area.GetBottom()), 0.0f, true,
                                                  true, false, 0.0f, false, 0);

            if (!FUN_0045cbea(unit, goal, false, kStatePrepareToMove))
                delete goal;
        }
    }
    mUnknownc = kTransportUnloads;
}

U2DPoint<S32> EECPASGSeaTransport::FUN_0045b1dc(bool isAnyAlly)
{
    std::vector<EEUnit *> homes;

    if (!mUnits.empty()) {
        FUN_006363cd(kSet36, mUnknown190->mPlayerNumber, homes);
        if (homes.size() > 0) {
            GETransformation location;
            GE3DPoint from(0.0f, 0.0f, 0.0f);

            FUN_0040cfc7(homes, URound(gPhysicsThread->mRandom.Generate()));
            if (FUN_0062d91e(from, mUnits.begin()[0]->mUnit->mClass, homes.begin()[0], false, location))
                mUnknowne4.mTile = U2DPoint<S32>(UMFloor(location.GetX()), UMFloor(location.GetY()));
        }
    }
    return mUnknowne4.mTile;
}

void EECPASGSeaTransport::FUN_0045bcea(EECPILocation &place)
{
    U2DPoint<S32> at;

    FUN_0045a524(at, true, true);

    float facing = FUN_0062d563(at, place.mTile);

    mFormation->FUN_0045206d();
    mFormation->mUnknown18 = false;
    for (S32 i = mFormation->FUN_0040dd91() - 1; i >= 0; i--)
        mFormation->mNodes[i]->mUnknown6c = 2.0f;
    mFormation->FUN_00452c88(place, facing);
}

void EECPASGSeaTransport::FUN_0045cc81()
{
    FUN_0045df96();
    if (mUnknown4 != NULL)
        FUN_00450c80();
    EECPAttackSubGroup::FUN_0045cc81();
}

void EECPASGSeaTransport::FUN_0045e6d1(U32 state, U32 time)
{
    U32 old = mState;

    mState = state;
    switch (state) {
    case kGroupIdle:
        if (mUnits.size() > 0 && !mTask.mUnknown30)
            mGroup->FUN_004564fb(this);
        break;
    case kGroupLeaves:
        FUN_0045cc81();
        break;
    case kGroupGoes:
        mUnknowncc = mTask.mLocation;
        FUN_0045d347();
        break;
    case kGroupState8000:
        FUN_00445554();
        break;
    case kGroupState8001:
        if (mUnknown4 != NULL && mUnknown4->mState != kGroupState2006)
            mUnknown4->FUN_0045e6d1(kGroupState2006, time);
        break;
    case kGroupState8002:
        if (mUnknown4 != NULL) {
            if (mUnknown4->mTransport == this)
                mUnknown4->FUN_00447079();
            FUN_00450c80();
        }
        FUN_0045b1dc(false);
        FUN_0045df96();
        mTask.mLocation = mUnknowne4;
        mTask.mUnknown28 = kTaskReturn;
        mTask.mUnknown30 = true;
        break;
    case kGroupState8003:
        break;
    case kGroupState9003:
        FUN_0044fe53();
        break;
    default:
        mState = old;
        EECPASGSea::FUN_0045e6d1(state, time);
    }
}

void EECPASGSeaTransport::FUN_0045eb89(U32 time)
{
    S32 wait = kTransportUpdateTime;

    if (mNextTargets <= time && mUnits.size() > 0)
        FUN_0045be53(true);
    FUN_0045f154(time);
    switch (mState) {
    case kGroupIdle:
        if (!FUN_0045e888(kGroupIfAnyUnitToo, time))
            FUN_0045e6d1(kGroupAsks, time);
        else if (FUN_0045e888(kGroupIfReturns, time))
            FUN_0045e6d1(kGroupLeaves, time);
        else if (FUN_0045e888(kGroupIfTaskGoesOn, time))
            FUN_0045e6d1(kGroupGoes, time);
        else
            FUN_0045e6d1(kGroupIdle, time);
        break;
    case kGroupAsks:
        if (FUN_0045e888(kGroupIfNoneCame, time))
            FUN_0045e6d1(kGroupLeaves, time);
        else if (FUN_0045e888(kGroupIfHasUnits, time))
            FUN_0045e6d1(kGroupGathers, time);
        break;
    case kGroupGathers:
        if (FUN_0045e888(kGroupIfAnyUnitToo, time))
            FUN_0045e6d1(kGroupIdle, time);
        else
            FUN_0045e6d1(kGroupReturns, time);
        break;
    case kGroupLeaves:
        break;
    case kGroupGoes:
        if (!FUN_0045e888(kGroupIfTaskGoesOn, time))
            FUN_0045e6d1(kGroupLeaves, time);
        else if (FUN_0045e888(kGroupIfTaskGoesOn, time))
            FUN_0045e6d1(kGroupState8000, time);
        break;
    case kGroupReturns:
        break;
    case kGroupState8000:
        if (!FUN_0045e888(kGroupIfTakesGroup, time))
            FUN_0045e6d1(kGroupIdle, time);
        else if (FUN_0045e888(kGroupIfAllAboard, time))
            FUN_0045e6d1(kGroupState8001, time);
        else if (FUN_0045e888(kGroupIfStuck, time)) {
            FUN_0045e6d1(kGroupState9003, time);
            wait = 5000;
        }
        break;
    case kGroupState8001:
    case kGroupState8003:
        if (!FUN_0045e888(kGroupIfTakesGroup, time))
            FUN_0045e6d1(kGroupIdle, time);
        else if (FUN_0045e888(kGroupIfNoneAboard, time))
            FUN_0045e6d1(kGroupState8002, time);
        break;
    case kGroupState8002:
        if (FUN_0045e888(kGroupIfReturns, time))
            FUN_0045e6d1(kGroupLeaves, time);
        else
            FUN_0045e6d1(kGroupIdle, time);
        break;
    case kGroupState9003:
        if (FUN_0045e888(kGroupIfTakesGroup, time))
            FUN_0045e6d1(kGroupState8000, time);
        else
            FUN_0045e6d1(kGroupIdle, time);
        break;
    default:
        FUN_0045e6d1(kGroupIdle, time);
    }
    mNextUpdate = wait + time;
}

S32 EECPASGSeaTransport::FUN_0045cfea(U32 major, U32 minor, FSFile &file)
{
    S32 result = EECPASGSea::FUN_0045cfea(major, minor, file);

    if (result == 0)
        result = EECPASGTransport::FUN_00450bf5(major, minor, file);
    return result;
}

void EECPASGSeaTransport::FUN_0044fe53()
{
    U2DRectangle<S32> area;
    U2DPoint<S32> at;

    FUN_0045a524(at, true, true);
    area.SetTopLeft(at);
    area.SetBottomRight(at);
    area.FUN_0041da0d(5, true);
    mUnknowncc.mTile = U2DPoint<S32>(gPhysicsThread->FUN_005531c2(area.GetLeft(), area.GetRight()),
                                     gPhysicsThread->FUN_005531c2(area.GetTop(), area.GetBottom()));
    FUN_0045d347();
}

void EECPASGSeaTransport::FUN_0045d347()
{
    EECPILocation place;
    GE3DPoint point(0.0f, 0.0f, 0.0f);

    if (mUnknowncc.mTile.GetX() == 0 && mUnknowncc.mTile.GetY() == 0)
        mUnknowncc = mTask.mLocation;
    if (EEWorld::DAT_00918300.GetMap()->FUN_0040dd00(mUnknowncc.mTile) == NULL)
        mUnknowncc.mTile = mUnknowne4.mTile;
    point.SetX((float)mUnknowncc.mTile.GetX());
    point.SetY((float)mUnknowncc.mTile.GetY());
    if (EEWorld::DAT_00918300.GetMap()->FUN_004039ac(mUnknowncc.mTile.GetX(), mUnknowncc.mTile.GetY()) == NULL) {
        S32 x;
        S32 y;

        EEWorld::DAT_00918300.GetMap()->FUN_005185ca(point, x, y);
        if (EEWorld::DAT_00918300.GetMap()->GetTile(x, y) != NULL) {
            point.SetX((float)x);
            point.SetY((float)y);
        }
    }
    place.mTile.SetX((S32)point.GetX());
    place.mTile.SetY((S32)point.GetY());
    FUN_0045bcea(place);
}

void EECPASGSeaTransport::FUN_0045d55b(EECPAttackSubGroupUnit *unit, const EECPILocation &place, bool isForced)
{
    GE2DPoint point(0.0f, 0.0f);
    EECPILocation there(place);

    if (EEWorld::DAT_00918300.GetMap()->FUN_0040dd00(there.mTile) == NULL)
        there.FUN_0047c879();
    if (unit != NULL && EEWorld::DAT_00918300.GetMap()->FUN_0040dd00(there.mTile) != NULL) {
        point.SetX((float)there.mTile.GetX());
        point.SetY((float)there.mTile.GetY());

        EEUGLocation *goal = new EEUGLocation(point, true, isForced, false, 0.0f, false, 0);

        EEComplexUnit *its = unit->mUnit;

        if (!FUN_0045cbea(its, goal, isForced, kStatePrepareToMove) && goal != NULL)
            delete goal;
    }
}

bool EECPASGSeaTransport::FUN_004500dc()
{
    U2DPoint<S32> tile;
    bool isStuck = false;

    SPEND4(mUnits), SPEND4(mUnits), SPEND4(mUnits), SPEND4(mUnits), SPEND4(mUnits);
    for (S32 i = mUnits.size() - 1; i >= 0 && !isStuck; i--) {
        EEComplexUnit *ship = mUnits[i]->mUnit;

        if (!mUnits[i]->FUN_004447a1() && !ship->mUnknown33b && ship->mHitPoints > 0 && ship->mWaypoints.empty()
            && ship->mUnknown1ec != NULL && ship->mUnknown1ec->mKind == kGoalLoadTransport) {
            EEUGLoadTransport *goal = (EEUGLoadTransport *)ship->mUnknown1ec;

            for (S32 j = goal->mLoadableUnits.FUN_0040dd91() - 1; j >= 0 && !isStuck; j--) {
                EEComplexUnit *unit = goal->mLoadableUnits[j];

                if (unit != NULL && unit->mTileX != kOffTheMap && !unit->mUnknown33b && unit->mHitPoints > 0
                    && UMAbs(ship->mTileX - unit->mTileX) <= 1 && UMAbs(ship->mTileY - unit->mTileY) <= 1) {
                    S32 direction = FUN_0045049e(ship, unit);

                    FUN_00632f42(ship->GetTilePoint(), tile, FUN_00637ab9(direction, 1, true), 1);
                    if (!FUN_0062c7c8(tile, unit)) {
                        FUN_00632f42(ship->GetTilePoint(), tile, FUN_00637ab9(direction, 1, false), 1);
                        isStuck = !FUN_0062c7c8(tile, unit);
                    }
                }
            }
        }
    }
    return isStuck;
}

// (our name) the direction between two tiles
inline S32 GetDirection(S32 x, S32 y, S32 toX, S32 toY)
{
    return FUN_0062f451(x, y, toX, toY);
}

S32 FUN_0045049e(EEUnit *from, EEUnit *to)
{
    return GetDirection(from->mTileX, from->mTileY, to->mTileX, to->mTileY);
}

bool EECPASGSeaTransport::FUN_0045e888(U32 condition, U32 time)
{
    bool isSo = false;

    switch (condition) {
    case kGroupIfHasUnits:
        isSo = FUN_00459aad();
        break;
    case kGroupIfTaskGoesOn:
    case kGroupIfTakesGroup:
        isSo = mUnknown4 != NULL && mUnknown4->FUN_00409870() > 0;
        break;
    case kGroupIf2002:
        isSo = mUnknown4 == NULL;
        break;
    case kGroupIfReturns:
        isSo = mUnknown4 == NULL || mUnits.empty() || (mTask.mUnknown30 && mTask.mUnknown28 == kTaskReturn);
        break;
    case kGroupIfAllAboard:
        isSo = mUnknown4 != NULL && mUnknown4->FUN_00447a2a() == (S32)mUnknown4->FUN_00409870();
        break;
    case kGroupIf4001:
        break;
    case kGroupIfNoneAboard:
        isSo = mUnknown4 == NULL || (mUnknown4->FUN_00447a2a() == 0 && mUnknownc == kTransportUnloads);
        break;
    case kGroupIfAnyAboard:
        break;
    case kGroupIfStuck:
        isSo = FUN_004500dc();
        break;
    default:
        isSo = EECPASGSea::FUN_0045e888(condition, time);
    }
    return isSo;
}
