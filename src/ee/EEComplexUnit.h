// EEComplexUnit: a unit that lives: with a model that moves, orders, a state of
// its script, weapons and what it's building. "Units\EEComplexUnit.cpp".
//
// The names are from the messages of FUN_005eb579, which writes a unit down
// when the players' games have come apart ("OUT OF SYNCH DUMP"), and from the
// database's columns. How to add one: docs/GAMECODE.md.
#ifndef EE_EECOMPLEXUNIT_H
#define EE_EECOMPLEXUNIT_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/GE3DPoint.h"
#include "../lle/GEColor.h"
#include "../lle/GEOrientation.h"
#include "../lle/GEPhysicalModel.h"
#include "../lle/SESMInstanceNode.h"
#include "../lle/U2DPoint.h"
#include "../lle/UList.h"
#include "../lle/UMemoryPool.h"
#include "DbFamily.h"
#include "EEFleeFromLocationScreen.h"
#include "EEGoalQueueContainer.h"
#include "EEUnit.h"
#include "EEUnitAction.h"
#include "EEUnitAreaEffectList.h"
#include "EEUnitBehavior.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEWheel.h"
#include "UnitAIWords.h"

#include <algorithm>
#include <deque>
#include <vector>

class FSFileSpec;
class EEActiveGroup;
class EETown;
class EEHerd;
class EEOrbital;
class EEUnitBehavior;
class EEUGLocation;
class EEUnitGoal;
class EEUnitSet;
class EEPPatrolGroup;
class EETown;
class SESMInstanceNode;

// A place on the way of a unit.
struct EEWaypoint {
    EEWaypoint() : mUnknownc(0.0f), mUnknown10(0.0f) {}

    GE3DPoint mLocation;
    float mUnknownc;
    float mUnknown10;
};

// A unit that this one didn't get to, and until when it won't try again.
struct EEUnreachedUnit {
    EEUnreachedUnit()
        : mUnitID(0), mUntil(0)
    {
    }
    bool operator==(U32 unitID) const { return mUnitID == unitID; }

    U2DPoint<S32> mTile;                // of this unit
    U2DPoint<S32> mOtherTile;
    U32 mUnitID;
    U32 mUntil;
};

// A unit that has become another.
struct EEReplacedUnit {
    EEReplacedUnit() {}
    EEReplacedUnit(EEComplexUnit *from, EEComplexUnit *to) : mFrom(from), mTo(to) {}

    EEComplexUnit *mFrom;
    EEComplexUnit *mTo;
};

#ifdef PORT
// What a building makes, or improves: a tech. The Art of Conquest notes with it whether its player had something when it was
// asked for (aoc:005f5f97, its field_b4e). It's used as the number that it is in the original
struct EEQueuedTechnology {
    EEQueuedTechnology(S32 technology = 0, U32 mark = 0) : mTechnology(technology), mMark(mark) {}
    operator S32() const { return mTechnology; }

    S32 mTechnology;
    U32 mMark;
};
const U32 kQueuedInHurry = 1;           // made at once: Just In Time Manufacturing
#else
typedef S32 EEQueuedTechnology;
#endif

class EEComplexUnit : public EEUnit {
public:
    EEComplexUnit();
    virtual ~EEComplexUnit();
    virtual void FUN_00628b8e();
    virtual void FUN_006163f3(RTSUnit *other);
    virtual void FUN_005f3467() { FUN_005ea210(mTileX, mTileY); }
    virtual void FUN_00628bf7(UWideString &text);
    virtual void FUN_00628c45(UWideString &text);
    virtual S32 FUN_00628d9e(U32 major, U32 minor, FSFile &file);
    virtual void FUN_00628f9a()                                     // before it goes back to the pool
    {
        FUN_005ecd26(1, false);
        FUN_00616bdd();
        FUN_00628cdd();
        mIsValid = false;
    }
    virtual void FUN_005f34b5() { FUN_005ef0e4(mTileX, mTileY); }
    virtual S32 FUN_00628e89(U32 major, U32 minor);
    virtual S32 FUN_00628e8e(U32 major, U32 minor, FSFile &file);
    virtual void FUN_00628bc6();
    virtual void FUN_00628d98();
    virtual void FUN_005ea210(S32 x, S32 y);
    virtual bool FUN_0061648e();
    virtual void FUN_005eb579(FILE *file, S32);
    virtual bool FUN_006167c7(EEUnit *other);
    virtual S32 FUN_00616808(U32 parts);
    virtual U2DPoint<S32> FUN_00616a49(bool isLand, S32 distance);
    virtual EEGraphicObject *FUN_006178fb();
    virtual bool FUN_005f3487() { return mUnknown345; }
    virtual void FUN_00616b0c(GE3DPoint &location);
    virtual void FUN_00616c31(bool isSeen, bool, bool);
    virtual void FUN_00616bf5(bool isPreloading);
    virtual void FUN_005ef0e4(S32 x, S32 y);
    virtual S32 FUN_00616e4d(U32 major, U32 minor);
    virtual void FUN_006178f0(S32 x, S32 y, S32 newX, S32 newY);
    virtual bool FUN_005ecc45(S32 x, S32 y);                        // whether it's on or next to a tile
    virtual bool FUN_005ed8c3(EEPlayer *player, EEUnitClass *unitClass, S32 x, S32 y, bool);
    virtual void FUN_005f34eb(bool value) { mUnknown345 = value; }
    virtual void FUN_005f1182(EEComplexUnit *from, EEComplexUnit *to);

    EEUnitBehavior *GetBehavior() const { return mBehavior; }       // (our name)
    static EEUnitBehavior *FUN_005e7c01(S32 index) { return EEUnitBehavior::DAT_008d2040[index]; }

    KEPT GetX() const { return mModel.GetLocation().GetX(); }
    U32 GetAnimation() const { return mAnimation; }
    KEPT GetY() const { return mModel.GetLocation().GetY(); }
    KEPT GetZ() const { return mModel.GetLocation().GetZ(); }
    EEPPatrolGroup *GetPatrolGroup() const { return mUnknown1c4; }
    bool GetUnknown340() const { return mUnknown340; }
    bool GetUnknown338() const { return mUnknown338; }
    S32 GetPower() const { return mPower; }
    EEUnitGoal *GetCurrentGoal() const { return mCurrentGoal; }
    EEGoalQueueContainer &GetGoalQueue(U32 index) { return mGoalQueues[index]; }
    std::vector<EEGoalQueueContainer> &GetGoalQueues() { return mGoalQueues; }
    void SetUnknown33c(bool unknown33c)
    {
        if (mUnknown33c != unknown33c)
            mUnknown33c = unknown33c;
    }
    void SetBehavior(EEUnitBehavior *behavior)
    {
        if (mBehavior != behavior)
            mBehavior = behavior;
    }
    void SetUnknown324(U32 time)
    {
        if (mUnknown324 != time)
            mUnknown324 = time;
    }
    void SetUnknown328(U32 unknown328)
    {
        if (mUnknown328 != unknown328)
            mUnknown328 = unknown328;
    }
    void SetUnknown32c(U32 unknown32c)
    {
        if (mUnknown32c != unknown32c)
            mUnknown32c = unknown32c;
    }
    void SetFlightTime(S32 time)
    {
        if (mFlightTime != time)
            mFlightTime = time;
    }
    void SetUnknown33e(bool unknown33e)
    {
        if (mUnknown33e != unknown33e)
            mUnknown33e = unknown33e;
    }
    void SetUnknown2d4(S32 unknown2d4)
    {
        if (mUnknown2d4 != unknown2d4)
            mUnknown2d4 = unknown2d4;
    }
    void EnterState(S32 state)                                      // (our name)
    {
        FUN_005efcf0(state);
        GetClass()->FUN_0061ad41(this);
    }
    EEComplexUnit *GetUnknown1d4() const { return mUnknown1d4; }
    EEComplexUnit *GetUnknown1d8() const { return mUnknown1d8; }
    KEPT GetVelocity() const { return mVelocity; }
    bool GetUnknown335() const { return mUnknown335; }
    bool GetUnknown341() const { return mUnknown341; }
    bool IsIdle() const { return mAction != NULL && mAction->mState == kStateIdle; }    // (our name)
    U32 GetState() const { return mAction != NULL ? mAction->mState : 0; }     // of its script, 0 without

    void SetReloadTime(S32 time)
    {
        if (mReloadTime != time)
            mReloadTime = time;
    }
#ifdef PORT
    void StartReload(S32 time);                     // it varies in The Art of Conquest. aoc:005fea22 (our name)
#endif

    void SetUnknown298(S32 index)
    {
        if (mUnknown298 != index)
            mUnknown298 = index;
    }
    void SetUnknown2dc(S32 quarter) { mUnknown2dc = quarter; }
    void SetAmmunition(U32 ammunition)
    {
        if (mAmmunition != ammunition)
            mAmmunition = ammunition;
    }
    void SetUnknown1c0(EEUnitClass *unitClass)
    {
        if (mUnknown1c0 != unitClass)
            mUnknown1c0 = unitClass;
    }
    void SetCruiseAltitude(float altitude)
    {
        if (mCruiseAltitude != altitude)
            mCruiseAltitude = altitude;
    }
    void SetUnknown22c(float unknown22c)
    {
        if (mUnknown22c != unknown22c)
            mUnknown22c = unknown22c;
    }
    void SetUnknown29c(S32 hitPoints)
    {
        if (mUnknown29c != hitPoints)
            mUnknown29c = hitPoints;
    }
    KEPT GetTurretAngle(U32 index) const { return mUnknown204[index]; }    // (our name)
    void SetTurretAngle(U32 index, float angle)                     // (our name)
    {
        if (mUnknown204[index] != angle)
            mUnknown204[index] = angle;
    }
    void SetUnknown339(bool unknown339)
    {
        if (mUnknown339 != unknown339)
            mUnknown339 = unknown339;
    }
    void SetUnknown33a(bool unknown33a)
    {
        if (mUnknown33a != unknown33a)
            mUnknown33a = unknown33a;
    }
    void SetUnknown23c(float unknown23c)
    {
        if (mUnknown23c != unknown23c)
            mUnknown23c = unknown23c;
    }
    void SetUnknown308(U32 frame)
    {
        if (mUnknown308 != frame)
            mUnknown308 = frame;
    }
    void SetUnknown280(S32 time)
    {
        if (mUnknown280 != time)
            mUnknown280 = time;
    }
    void SetUnknown2b4(S32 time)
    {
        if (mUnknown2b4 != time)
            mUnknown2b4 = time;
    }
    bool IsVisible(const GEViewport &viewport, bool isOrthographic)     // (our name)
    {
        return mModel.Intersects(viewport, isOrthographic);
    }
    void SetRottingAwayTime(S32 time)
    {
        if (mRottingAwayTime != time)
            mRottingAwayTime = time;
    }
    void FUN_006009e7(const GE3DPoint &location)                    // where a projectile starts
    {
        if (mProjectileStart != location)
            mProjectileStart = location;
    }
    void SetUnknown294(S32 unitID)
    {
        if (mUnknown294 != unitID)
            mUnknown294 = unitID;
    }
    void SetUnknown290(S32 time)
    {
        if (mUnknown290 != time)
            mUnknown290 = time;
    }
    void SetUnknown218(float unknown218)
    {
        if (mUnknown218 != unknown218)
            mUnknown218 = unknown218;
    }
    void SetUnknown214(float yaw)
    {
        if (mUnknown214 != yaw)
            mUnknown214 = yaw;
    }
    void FUN_004ad296(const GEColor &color)
    {
        if (mUnknown1ac != color)
            mUnknown1ac = color;
    }
    void SetUnknown33d(bool unknown33d)
    {
        if (mUnknown33d != unknown33d)
            mUnknown33d = unknown33d;
    }
    void SetUnknown270(U32 direction)
    {
        if (mUnknown270 != direction)
            mUnknown270 = direction;
    }
    void SetUnknown228(float opening)
    {
        if (mUnknown228 != opening)
            mUnknown228 = opening;
    }
    void SetUnknown26c(U32 direction)
    {
        if (mUnknown26c != direction)
            mUnknown26c = direction;
    }
    void FUN_005248d4();                                            // does nothing: EEPlayerOptions' is the same code
    void SetUnknown2b8(S32 time)
    {
        if (mUnknown2b8 != time)
            mUnknown2b8 = time;
    }
    void SetUnknown2ac(S32 time)
    {
        if (mUnknown2ac != time)
            mUnknown2ac = time;
    }
    void SetUnknown310(U32 time)
    {
        if (mUnknown310 != time)
            mUnknown310 = time;
    }
    void SetUnknown314(U32 time)
    {
        if (mUnknown314 != time)
            mUnknown314 = time;
    }
    KEPT GetGrowthRate() const { return mGrowthRate; }
    void LetGoOfUnknown1dc()
    {
        if (mUnknown1dc != NULL)
            mUnknown1dc->FUN_004fcad3();
        mUnknown1dc = NULL;
    }
    void SetHerd(EEHerd *herd)                                      // (our name)
    {
        if (mUnknown200 != herd)
            mUnknown200 = herd;
    }
    void SetUnknown2bc(S32 effect)
    {
        if (mUnknown2bc != effect)
            mUnknown2bc = effect;
    }
    void SetUnknown2cc(S32 time)
    {
        if (mUnknown2cc != time)
            mUnknown2cc = time;
    }
    void SetUnknown300(U32 time)
    {
        if (mUnknown300 != time)
            mUnknown300 = time;
    }
    void SetUnknown27c(S32 time)
    {
        if (mUnknown27c != time)
            mUnknown27c = time;
    }
    void RemoveBuilder()                                            // (our name)
    {
        if (mUnknown274 > 0)
            mUnknown274--;
    }
    void SetPower(S32 power)
    {
        if (mPower != power)
            mPower = power;
    }
    void FUN_005fe8e6(const GE3DPoint &place)
    {
        if (mUnknown118 != place)
            mUnknown118 = place;
    }
    KEPT FUN_0060a86b(const GE3DPoint &location);  // the square of how far it is from it
    bool GetIsWithin(EEComplexUnit *other, float range) { return FUN_00406d5e(other) < range; }     // (our name)
    KEPT GetCruiseAltitude() const { return mCruiseAltitude; }
    void SetPhysicsOrder(U32 order)                                 // (our name)
    {
        if (mCurrentPhysicsOrder != order)
            mCurrentPhysicsOrder = order;
    }
    void SetPhysicsAction(U32 action)
    {
        if (mCurrentPhysicsAction != action)
            mCurrentPhysicsAction = action;
    }
    KEPT FUN_00406d5e(EEComplexUnit *other);                       // the same as FUN_00489d06, exactly
    KEPT FUN_005ffec0(const GE2DPoint &point)                      // the square of how far it is from it
    {
        KEPT y = GetY() - point.GetY();
        KEPT x = GetX() - point.GetX();
        return x * x + y * y;
    }
    void FUN_0054a55b(float velocity);                              // its velocity, and mUnknown21c
    // its numbers, or its group's while that goes by one speed; inline in EEActiveGroup.h
    KEPT FUN_0046123f();                                           // speed
    KEPT FUN_00626391();                                           // 1 / speed
    KEPT FUN_0054a4ca();                                           // acceleration
    KEPT FUN_0054a4e7();                                           // angular velocity
    KEPT FUN_0054a504();                                           // angular acceleration
    KEPT FUN_0054a521();                                           // 1 / acceleration
    KEPT FUN_0054a53e();                                           // 1 / angular acceleration
    void SetAngularVelocity(const GEOrientation &angularVelocity) { mAngularVelocity = angularVelocity; }    // (our name)
    const GEOrientation &GetUnknown188() const { return mUnknown188; }
    void SetUnknown188(const GEOrientation &unknown188) { mUnknown188 = unknown188; }
    void SetUnknown118(const GE3DPoint &location) { mUnknown118 = location; }
    KEPT GetYawVelocity() const { return mAngularVelocity.GetYaw(); }                  // (our name)
    KEPT GetCollisionResolutionCount() const { return mCollisionResolutionCount; }     // (our name)
    KEPT GetUnknown220() const { return mUnknown220; }
    void SetUnknown220(float unknown220)
    {
        if (mUnknown220 != unknown220)
            mUnknown220 = unknown220;
    }
    KEPT GetUnknown24c() const { return mUnknown24c; }
    unsigned char GetCurrentGoalKind() const { return mCurrentGoal != NULL ? mCurrentGoal->mKind : 0; }     // (our name)
    void SetVelocity(float velocity)                                // (our name)
    {
        if (mVelocity != velocity)
            mVelocity = velocity;
    }
    KEPT GetUnknown228() const { return mUnknown228; }
    KEPT GetUnknown230() const { return mUnknown230; }
    KEPT GetUnknown234() const { return mUnknown234; }
    void SetUnknown230(float x)
    {
        if (mUnknown230 != x)
            mUnknown230 = x;
    }
    void SetUnknown234(float y)
    {
        if (mUnknown234 != y)
            mUnknown234 = y;
    }
    void SetCollisionState(U16 state)                               // (our name)
    {
        if (mCollisionState != state)
            mCollisionState = state;
    }
    void SetUnknown2fc(U32 unknown2fc)
    {
        if (mUnknown2fc != unknown2fc)
            mUnknown2fc = unknown2fc;
    }
    void SetUnknown337(bool unknown337)
    {
        if (mUnknown337 != unknown337)
            mUnknown337 = unknown337;
    }
    void SetUnknown335(bool unknown335)
    {
        if (mUnknown335 != unknown335)
            mUnknown335 = unknown335;
    }
    void SetUnknown33f(bool unknown33f)
    {
        if (mUnknown33f != unknown33f)
            mUnknown33f = unknown33f;
    }
    const GETransformation &GetLocation() const { return mModel.GetLocation(); }
    S32 GetWaypointCount() const { return mWaypoints.size(); }      // (our name)
    KEPT FUN_0060a845(const U2DPoint<S32> &tile);                  // the square of how far a tile's corner is
    KEPT FUN_00489d06(EEUnit *other);                              // the square of how far away it is
    S32 FUN_005e8715(EEComplexUnit *unit, bool);                    // takes the unit in: 7 if it can't
    bool FUN_005e8830(EEComplexUnit *unit);                         // spends the unit on its garrison
    void FUN_005e15a6(EEActiveGroup *group);                        // mActiveGroup; inline in EEActiveGroup.h
    void ClearActiveGroup();                                        // the same
    bool FUN_004c02a3(EEUnitClass *unitClass)                       // whether it can do damage to it
    {
        S32 ammoType;
        S32 family;

        return mUpgrade->GetAttack() > 0.0f
            && (ammoType = mClass->mAmmoType, family = unitClass->mFamily, unitClass->FUN_00605664())
            && DAT_008d200c[family][ammoType] > 0.0f;
    }
    EEComplexUnit *GetFirstPart()                                   // of a gate or a wall (our name)
    {
        EEComplexUnit *first = this;
        while (first->mUnknown1cc != NULL)
            first = first->mUnknown1cc;
        return first;
    }
    bool GetIsPart() const { return mUnknown1cc != NULL || mUnknown1d0 != NULL; }      // of one (our name)
    EEComplexUnit *GetUnknown1cc() const { return mUnknown1cc; }    // (our name)
    EEComplexUnit *const &GetNextPart() const { return mUnknown1d0; }  // (our name)
    void SetClearanceGranted(bool value) { if (mClearanceGranted != value) mClearanceGranted = value; }    // (our name)
    void SetUnknown334(bool value) { if (mUnknown334 != value) mUnknown334 = value; }         // (our name)
    EEUnitAction *GetAction() const { return mAction; }

    void FUN_006635b6(bool isCloaked);                              // mUnknown339; not mUnknown33a without
    bool FUN_005f348e() const { return mUnknown343; }
    bool IsHidden() const { return mUnknown339 ? mUnknown33a : false; }     // (our name)
    void FUN_005e7c38() { mUnknown214 = DAT_00831478; }
    void FUN_005e7c44()                                             // lets go of mUnknown1dc
    {
        if (mUnknown1dc != NULL)
            mUnknown1dc->FUN_004fcad3();
        mUnknown1dc = NULL;
    }
    void FUN_005e7c5b()                                             // lets go of mUnknown1e0
    {
        if (mUnknown1e0 != NULL)
            mUnknown1e0->FUN_004fcad3();
        mUnknown1e0 = NULL;
    }
    void LetGoOfUnknown1e4()                                             // lets go of mUnknown1e4
    {
        if (mUnknown1e4 != NULL)
            mUnknown1e4->FUN_004fcad3();
        mUnknown1e4 = NULL;
    }
    void FUN_005e7c72(U32 frame);
    S32 GetUnknowncc(S32 index) { return mUnknowncc[index]; }        // (our name)
    void FUN_005e7ca3(S32 index, S32 value) { mUnknowncc[index] = value; }
    void FUN_005e85f1(EEComplexUnit *unit);                         // one more of mUnknownb4
    void FUN_005e8651(EEUnit *unit);                                // it can't get to a unit
    bool FUN_005e88c6(S32 size, S32);
    EEComplexUnit *FUN_00652690(U32 index) const { return mCitizenBuildQueue[index]; }
    U32 FUN_0049290c() const { return mBuildingQueue.size(); }
    S32 GetQueued(U32 index) const { return mBuildingQueue[index]; }    // (our name)
    S32 GetUnknown25c() const { return mUnknown25c; }
    void SetUnknown338(bool unknown338)                             // (our name)
    {
        if (mUnknown338 != unknown338)
            mUnknown338 = unknown338;
    }
    void SetUnknown341(bool unknown341)
    {
        if (mUnknown341 != unknown341)
            mUnknown341 = unknown341;
    }
    bool FUN_004928b7(S32 technology)                               // whether it's in it
    {
        return std::find(mBuildingQueue.begin(), mBuildingQueue.end(), technology) != mBuildingQueue.end();
    }
    void ClearBuildingQueue() { mBuildingQueue.clear(); }           // (our name)
    void FUN_0049291f() { mBuildingQueue.erase(mBuildingQueue.begin()); }   // forgets the first
    void FUN_005e8908(S32 technology, bool isFirst);                // into mBuildingQueue, and pays
    void FUN_005e8a3b(EEComplexUnit *building);                     // is to build this first
    void FUN_005e8b19(EEComplexUnit *building);                     // and this last
    void FUN_005e8b77(EEComplexUnit *unit);                         // adds to mUnknownc4
    void FUN_005e8bac(const GE3DPoint &location, bool);             // adds a waypoint
    void FUN_005e8f0e();                                            // finds those near it: mUnknownc4
    bool FUN_005e911a(EEUnit *unused, U32 resource);               // whether it carries none or this one
    bool FUN_005e9131(EEComplexUnit *unit, U32 *);
    void FUN_005e9412();                                            // lets go of mUnknownb4
    void FUN_005e948a();                                            // of mUnknownf8
    void FUN_005e94c1();                                            // of what it's building, and gets it paid back
    void FUN_005e95d2();                                            // empties mCitizenBuildQueue
    void FUN_005e960d();                                            // empties mUnknownc4
    void FUN_005e9641();                                            // ends the effect mUnknown2bc
    void FUN_005e9664(U32 queue);                                   // empties a queue of orders
    void FUN_005e974d();                                            // ends the effect mUnknown2c0
    U32 FUN_0042e347() const;                                       // how many units are in it
    EEComplexUnit *GetPassenger(U32 index) const { return mUnknown6c[index]; }
    const std::vector<EEComplexUnit *> &GetCargo() const { return mUnknown6c; }                    // (our name)
    U32 GetPassengerCount() const { return mUnknown6c.size(); }    // (our name)
    EEUnitGoal *GetUnknown1ec() const { return mUnknown1ec; }
    void FUN_005e9770();                                            // it stops
    static EEComplexUnit *FUN_005ea0af();                           // from the pool
    static void FUN_005ea0d9(U32 itemsPerChunk, U32 maximumChunks); // the pool's size
    static EEComplexUnit *FUN_005ea105(EEUnitClass *unitClass, const GETransformation &location, EEPlayer *player,
                                       U32 queues);
    void FUN_005ea12d(U32 count);                                   // makes mUnknown204
    void FUN_005eae25(U32 queue);                                   // on to the next order of a queue
    void FUN_005ea17a(bool isOnTile);                               // mUnknown2e0, by the tile or the class
    void FUN_005eb000();                                            // the units in it die
    void FUN_005eb0c4();                                            // its garrison is gone
    static void FUN_005eb0d3();                                     // frees the pool
    void FUN_005eb119();                                            // drops the searches for its ways
    static void FUN_005eb15f();                                     // tells of units that weren't freed
    static void FUN_005eb368(FSFileSpec &file);                     // the same, into a file
    void FUN_005ec018();                                            // moves its area effects along
    EEUnit *FUN_005ec0b8(S32 x, S32 y);                             // the waypoint shown for it on a tile, or NULL
    // a place that suits, on the side of from: angles in percent of a turn
    bool FUN_005ec141(const GE3DPoint &from, GE3DPoint &location, S32 tries, float leastAngle, float mostAngle,
                      float leastDistance, float mostDistance, EEFleeFromLocationScreenBase &test);
    void FUN_005ec237();                                            // it's in another place
    bool FUN_005ec271(S32 kind);                                    // whether an area effect of a kind affects it
    bool FUN_005ec289(S32 kind, EEGraphicEffect *&graphic);          // and what is shown at it
    bool FUN_005ec2c3();
    EEComplexUnit *FUN_005ec40d(U32 unitID) const;                  // the unit in it with an id, or NULL
    S32 FUN_005ec49b(GE3DPoint &location, float &distance);         // the next waypoint, and the way: 7 without
    S32 FUN_005ec655(float &distance);
    S32 FUN_005ec69d(GE3DPoint &location);
    KEPT FUN_005ec90c(bool isByFrame);                             // how high its model is
    bool FUN_005ec9bb(EEUnit *unit, bool evenIfMoved);              // whether it didn't get to it lately
    bool FUN_005ecab9();                                            // whether it gathers
    bool FUN_005ecad0(EEUnit *other);                               // whether there's a way to it
    U16 FUN_005ecb38();
    EETown *FUN_005ecb95();                                         // the town it's in, or the nearest one
    bool FUN_0044e4e0(EEComplexUnit *unit);                   // whether the unit is one of mUnknown6c
    void SetUnknownb4(S32 index, EEComplexUnit *unit) { mUnknownb4[index] = unit; }
    U32 FUN_004446d3() const { return mGoalQueues.size(); }
    std::deque<EEUnitGoal *> &FUN_005f3473(U32 queue);              // the orders of a queue
    void SetWheelAngle(U32 index, float angle)                      // (our name)
    {
        if (index < mWheelCount)
            mWheels[index]->SetAngle(angle);
    }
    void FUN_005331a9();                                            // it doesn't collide
    void FUN_005ec443(float &x, float &y);                          // from its first tile to its middle
    void FUN_005ecd26(U32 queues, bool isRandom);                   // starts anew
    void FUN_005edca4(S32 damage, S32 &result);                     // damage as it is for this unit
    bool FUN_005edb5e(U32 x, U32 y, EEWaypoint *&waypoint);         // finds its waypoint on a tile
    bool FUN_005edc82() const;                                      // whether it's to be repaired
    S32 FUN_005edcf4();                                             // drops the first waypoint: 7 without one
    S32 FUN_005eddf2(GE3DPoint &location);                          // the second waypoint: 7 without one
    EEComplexUnit *FUN_005ede39();                                  // the next that it's to build; the caller lets go
    void FUN_005ede89(U32 queue);                                   // drops the orders that it can't follow
    void FUN_005edf00(U32);                                         // it's done
    void FUN_005edf6b(const std::vector<GE3DPoint> &path);          // goes along a way
    void FUN_005ee3d2();                                            // its last waypoint is where its order is
    void FUN_005ee4e6(std::vector<GE3DPoint> &path, bool);          // a new way
    // units have become others: of its orders, of those in it and of what it builds
    void FUN_005ee5b3(std::vector<EEReplacedUnit> &units);
    void FUN_005ee7d7(const GE3DPoint &location);                   // puts its model on the ground there
    void FUN_005eec61();                                            // drops all it's making, and gets it paid back
    void FUN_005ee9e3(EEComplexUnit *unit);                         // a unit in it is gone
    void FUN_005eeae8(S32 x, S32 y, bool);                          // the units in it get out
    EEComplexUnit *FUN_005eed30(U32 index, const GETransformation &location);   // one gets out there; NULL if gone
    bool FUN_005eeeb8(EEComplexUnit *unit);                         // one gets out
    EEComplexUnit *FUN_005ef068(U32 unitID, const GETransformation &location);  // the same by its id
    bool FUN_005ee8ec(EEComplexUnit *unit);                         // one less of mUnknownb4
    void FUN_005ee965(bool all);                                    // drops the way of its order
#ifdef PORT
    void DropAutoWaypoints();                               // the places that the graph put before the goal
    bool GetMoveOrder(EEUGLocation *&order);                // the place it was sent to, if that is all it was told
    // It stands still without having got there: it will try again, as long as that brings it nearer
    void TryAgainLater(const GE3DPoint &to, bool isForced);
    void TryAgain();                                        // each tick
    void ForgetToTryAgain() { mTryTime = 0; }
    void Decide();                                          // what its script says, as in 005f0f7e
    void WatchProgress();                                   // each tick: whether it's held up by others
    bool IsPassing(const EEComplexUnit *other) const;       // through another one of its side, as one of them is held up
#endif
    void FUN_005ef0ad(EEComplexUnit *unit);                         // one less of mUnknownc4
    void FUN_005ef8a8();                                            // it leaves the map, into another unit
    void FUN_005ef9e0(S32 x, S32 y);                                // the waypoint shown for it on a tile is gone
    void FUN_005f09bb(EEComplexUnit *unit, EEComplexUnit *other);   // another in the place of a unit in it
    void FUN_00600822();                                            // runs mUnknown22c down
    void FUN_0060086a();                                            // turns its turrets, each tick
    void FUN_005fe930();                                            // these run its times down: mReloadTime
    void FUN_005fe95c();
    void FUN_005fe985();
#ifdef PORT
    void RechargePower();
#endif
    void FUN_006054ad();                                            // its wheels turn
    void FUN_006055bb();
    void FUN_005ed24b(EEUnitClass *unitClass, const GETransformation &location, EEPlayer *player, U32 queues);
    void FUN_005ef6a7();                                            // not mUnknown25c any more; gets it paid back
    void FUN_005ef738(S32 technology, bool all);                    // a technology of its queue, the first or all
    void FUN_005ef9ff();                                            // makes the next one of its queue
    EEUnitGoal *FUN_005efc7c();                                     // finds mCurrentGoal
    void FUN_005f0c73();                                            // stops
    KEPT FUN_004446ae(S32 x, S32 y);                               // the distance to a tile's corner, squared
    void FUN_005efc8e();                                            // finds mUnknown1ec
    void FUN_005efcf0(S32 state);                                   // puts it in a state of its script
    void FUN_005eff65(bool, bool, bool);                            // it's built
    void FUN_005efd6d(U32 animation, S32 time, bool);
    void FUN_005eff14(EEUnit *unit);                                // mUnknown1fc
    void FUN_005eff37(EEUnit *unit);                                 // mUnknown20c
    void FUN_005f010d(GEModel *model);
    void FUN_005f0133(float growth);                                // mGrowthRate, and the sizes by it
    void FUN_004ac71b(const U2DPoint<float> &place)                 // mUnknowndc
    {
        if (mUnknowndc != place)
            mUnknowndc = place;
    }
#ifdef PORT
    void FUN_005f01cf(bool value, U32 reason = 0);                  // mUnknown33b, mConquest358
#else
    void FUN_005f01cf(bool value);                                  // mUnknown33b
#endif
    void FUN_005f0252(float x, float y, bool isInWorld);            // to another place
    void FUN_005f033a(const GE3DPoint &location, bool isInWorld);
    void FUN_005f0533(EEComplexUnit *unit);                         // the part before it: mUnknown1cc and 1d0
    bool FUN_005f0844();                                            // whether it goes on from its waypoint already
    void FUN_005f0a7b(GE3DPoint location);                          // turns to a place
    void FUN_005f0ade(S32 x, S32 y, S32 size);                      // to the middle of some tiles
    void FUN_005f0b9c(EEUnit *unit);                                // to a unit
    bool FUN_005f0ce8(EEUnit *target);                              // whether it's in range
    bool FUN_005f0e42(S32 x, S32 y);                                // whether a tile is
    void FUN_00547e0e();                                            // a tick
    void FUN_005f0f7e();                                            // the next state of its script
    bool FUN_005f1089(EEUnit *target);                              // whether it's next to it, of a range of 1
    EEComplexUnit *FUN_005f1214();                                  // mUnknown1dc, NULL if it attacks no more
    void FUN_005f133d(U32 height);                                  // moves its area effects along
    void FUN_005f1463(EEGraphicObject *from, EEGraphicObject *to);  // another graphic
    void FUN_005f16fd(S32 technology, S32 other);                   // a technology it makes has become another
    void FUN_005f17af();                                            // makes its area effects anew
    void FUN_005f007a(EEUnit *unit);                                // mUnknown1f8
    void FUN_005f0224(EEUnit *unit);                                // mUnknown1f4
    void FUN_005f043b(const GETransformation &location, bool isInWorld);   // puts it there
    void FUN_005f0599(EEPPatrolGroup *group);                       // mUnknown1c4
    void FUN_004412d4(EEUnitGoal *goal, U32 queue)                  // an order at the end of a queue
    {
        mGoalQueues[queue].FUN_005e152f(goal);
        FUN_005efc7c();
        FUN_005efc8e();
    }
    void FUN_005f05bd(EEUnitGoal *goal, bool, U32 queue);           // gives it an order
    void FUN_005f0755(EEComplexUnit *unit);                         // mUnknown1d4
    void FUN_005f077c(S32 value);                                   // mUnknown25c
    void FUN_005f34c1()                                             // lets go of mUnknown258
    {
        if (mUnknown258 != NULL)
            mUnknown258->Dereference();
        mUnknown258 = NULL;
    }
    void FUN_005f34f8(EEComplexUnit *unit)                          // sets mUnknown1e4
    {
        if (mUnknown1e4 != unit) {
            if (mUnknown1e4 != NULL)
                mUnknown1e4->FUN_004fcad3();
            mUnknown1e4 = unit;
            unit->Reference();
        }
    }
    void FUN_005f351d(EEComplexUnit *unit)                          // sets mUnknown1e0
    {
        if (mUnknown1e0 != unit) {
            if (mUnknown1e0 != NULL)
                mUnknown1e0->FUN_004fcad3();
            mUnknown1e0 = unit;
            unit->Reference();
        }
    }
    void FUN_005f3542(SESMInstanceNode *node);                      // sets mUnknown258
    EEUnitGoal *FUN_005e154f(U32 queue)                             // the first of a queue, or NULL
    {
        return mGoalQueues.size() > queue && mGoalQueues[queue].mGoals.size() > 0 ? mGoalQueues[queue].mGoals.front() : NULL;
    }
    // ee:00617917, in EEUnit.cpp
    void FUN_00617917(EEComplexUnit *target);                       // mTarget

    static const UString sDataStringID;
    static const UString sCloakableOpacityStringID;
    static const UString sIsCloakedStringID;
    static const UString sDrawAreaEffectsStringID;
    static const UString sAreaEffectsTickStringID;
    static UMemoryPool<EEComplexUnit> DAT_009413b0;
    static bool DAT_00941440;                               // shows the waypoints, for debugging
    static bool DAT_008b0fa8;                               // units see: set as a game starts
    static const float DAT_00831478;          // -10000
    static const float DAT_0083147c;          // the same
    static const float DAT_00831480;          // 1
    static const float DAT_00831484;          // 5

    std::vector<EEQueuedTechnology> mBuildingQueue;         // 48  "Blg Queue"
    std::deque<EEComplexUnit *> mCitizenBuildQueue;         // 58  "Cit Build Que"
    std::vector<EEComplexUnit *> mUnknown6c;                // 6c  the units in it
    std::deque<EEWaypoint> mWaypoints;                      // 7c
    std::vector<EEGoalQueueContainer> mGoalQueues;          // 90
    std::deque<EEUnreachedUnit> mUnknowna0;                 // a0
    std::vector<EEComplexUnit *> mUnknownb4;                // b4
    UList<EEComplexUnit *> mUnknownc4;                      // c4
    std::vector<S32> mUnknowncc;                            // cc  three
    U2DPoint<float> mUnknowndc;                             // dc  -10000 for none
    EEUnitAreaEffectList mUnknowne4;                        // e4  the area effects it makes
    EEUnitAreaEffectList mUnknownf8;                        // f8  those it's affected by
    GE3DPoint mProjectileStart;                             // 10c
    GE3DPoint mUnknown118;                                  // 118
    GE3DPoint mUnknown124;                                  // 124
    GEPhysicalModel mModel;                                 // 130
    GEOrientation mAngularVelocity;                         // 17c "Yaw Velocity" etc.
    GEOrientation mUnknown188;                              // 188
    std::vector<U2DPoint<S32> > mUnknown194;                // 194 tiles
    U2DPoint<S32> mCollisionTile;                           // 1a4
    GEColor mUnknown1ac;                                    // 1ac
    EEOrbital **mOrbitals;                                  // 1b8
    EEWheel **mWheels;                                      // 1bc
    EEUnitClass *mUnknown1c0;                               // 1c0
    EEPPatrolGroup *mUnknown1c4;                            // 1c4
    EEActiveGroup *mActiveGroup;                            // 1c8 "This unit has an active group"
    EEComplexUnit *mUnknown1cc;                             // 1cc the unit it's in
    EEComplexUnit *mUnknown1d0;                             // 1d0
    EEComplexUnit *mUnknown1d4;                             // 1d4
    EEComplexUnit *mUnknown1d8;                             // 1d8
    EEComplexUnit *mUnknown1dc;                             // 1dc the unit that attacks it
    EEComplexUnit *mUnknown1e0;                             // 1e0 of a projectile: who fired it
    EEComplexUnit *mUnknown1e4;                             // 1e4
    EEUnitAction *mAction;                                  // 1e8 its state
    EEUnitGoal *mUnknown1ec;                                // 1ec
    EEUnitGoal *mCurrentGoal;                               // 1f0 the first of the first queue
    EEUnit *mUnknown1f4;                                    // 1f4
    EEUnit *mUnknown1f8;                                    // 1f8
    EEUnit *mUnknown1fc;                                    // 1fc
    EEHerd *mUnknown200;                                    // 200 an animal's
    float *mUnknown204;                                     // 204 one for each turret of the model
    EEUnitBehavior *mBehavior;                              // 208
    EEUnit *mUnknown20c;                                    // 20c what's in its way
    float mCruiseAltitude;                                  // 210
    float mUnknown214;                                      // 214
    float mUnknown218;                                      // 218
    float mUnknown21c;                                      // 21c
    float mUnknown220;                                      // 220 random, up to a full turn
    float mUnknown224;                                      // 224
    float mUnknown228;                                      // 228
    float mUnknown22c;                                      // 22c
    float mUnknown230;                                      // 230 what pushes it, both ways (docs/PATHFINDING.md)
    float mUnknown234;                                      // 234
    float mVelocity;                                        // 238
    float mUnknown23c;                                      // 23c
    float mGrowthRate;                                      // 240 1; "growth rate"
    float mUnknown244;                                      // 244 its diameter
    float mCollisionResolutionCount;                        // 248 "Coll Resolut Cnt"
    float mUnknown24c;                                      // 24c
    U32 mUnknown250;                                        // 250
    S32 mUnknown254;                                        // 254 -1
    SESMInstanceNode *mUnknown258;                          // 258 the sound it makes
    S32 mUnknown25c;                                        // 25c 100000 for none
    U32 mAnimation;                                         // 260
    U32 mCurrentPhysicsAction;                              // 264
    U32 mCurrentPhysicsOrder;                               // 268
    U32 mUnknown26c;                                        // 26c
    U32 mUnknown270;                                        // 270
    S32 mUnknown274;                                        // 274 how many build or repair it
    S32 mCrewHitPoints;                                     // 278
    S32 mUnknown27c;                                        // 27c
    S32 mUnknown280;                                        // 280
    S32 mUnknown284;                                        // 284
    S32 mUnknown288;                                        // 288
    S32 mFlightTime;                                        // 28c
    S32 mUnknown290;                                        // 290
    S32 mUnknown294;                                        // 294 -1
    S32 mUnknown298;                                        // 298 1
    S32 mUnknown29c;                                        // 29c out of the class's hit points
    S32 mReloadTime;                                        // 2a0 the class's mReloadTime, running out
    S32 mUnknown2a4;                                        // 2a4
    S32 mRottingAwayTime;                                   // 2a8
    S32 mUnknown2ac;                                        // 2ac
    S32 mUnknown2b0;                                        // 2b0
    S32 mUnknown2b4;                                        // 2b4
    S32 mUnknown2b8;                                        // 2b8
    S32 mUnknown2bc;                                        // 2bc -1
    S32 mUnknown2c0;                                        // 2c0 -1
    S32 mUnknown2c4;                                        // 2c4
    S32 mUnknown2c8;                                        // 2c8
    S32 mUnknown2cc;                                        // 2cc
    S32 mPower;                                             // 2d0
    S32 mUnknown2d4;                                        // 2d4
    S32 mUnknown2d8;                                        // 2d8 1
    S32 mUnknown2dc;                                        // 2dc
    S32 mUnknown2e0;                                        // 2e0
    U32 mAmmunition;                                        // 2e4
    U32 mUnknown2e8;                                        // 2e8
    U32 mOrbitalCount;                                      // 2ec
    U32 mWheelCount;                                        // 2f0
    U32 mUnknown2f4;                                        // 2f4
    U32 mUnknown2f8;                                        // 2f8
    U32 mUnknown2fc;                                        // 2fc
    U32 mUnknown300;                                        // 300
    U32 mTimesUpdated;                                      // 304
    U32 mUnknown308;                                        // 308
    U32 mUnknown30c;                                        // 30c
    U32 mUnknown310;                                        // 310
    U32 mUnknown314;                                        // 314
    U32 mUnknown318;                                        // 318 how many attack it
    U32 mUnknown31c;                                        // 31c
    U32 mUnknown320;                                        // 320
    U32 mUnknown324;                                        // 324 300000
    U32 mUnknown328;                                        // 328
    U32 mUnknown32c;                                        // 32c
    U16 mCollisionState;                                    // 330
    U16 mUnknown332;                                        // 332
    bool mUnknown334;                                       // 334 true
    bool mUnknown335;                                       // 335 true
    bool mClearanceGranted;                                 // 336
    bool mUnknown337;                                       // 337
    bool mUnknown338;                                       // 338
    bool mUnknown339;                                       // 339
    bool mUnknown33a;                                       // 33a
    bool mUnknown33b;                                       // 33b
    bool mUnknown33c;                                       // 33c
    bool mUnknown33d;                                       // 33d
    bool mUnknown33e;                                       // 33e true
    bool mUnknown33f;                                       // 33f
    bool mUnknown340;                                       // 340 true; not while it's being built
    bool mUnknown341;                                       // 341
    bool mUnknown342;                                       // 342
    bool mUnknown343;                                       // 343
    bool mUnknown344;                                       // 344
    bool mUnknown345;                                       // 345
#ifdef PORT
    // The Art of Conquest's, by where they are in its class (saved only so far)
    U32 mConquest328;
    U32 mConquest32c;
    bool mConquest355;
    U32 mConquest358;
    U16 mConquest35c;
    float mConquest250;
#endif
    bool mUnknown346;                                       // 346
    bool mUnknown347;                                       // 347
#ifdef PORT
    // none of it is saved: what is loaded begins anew
    float mRoll;                                            // of a ship in space that was hit: aoc 360
    GE2DPoint mTryTo;                                       // where it will go again
    float mTryLeft;                                         // how far that was the last time
    U32 mTryTime;                                           // when, or 0
    U32 mTries;                                             // that brought it no nearer
    bool mIsTryForced;
    GE2DPoint mHeldUpAt;                                    // where it has been
    U32 mHeldUpSince;                                       // from this time on, while it wanted to go
    U32 mPassesUntil;
#endif
};

#ifdef PORT
bool IsHacked(const EEComplexUnit *unit);                   // aoc/Calamities.h
bool IsPilum(const EEComplexUnit *unit);
bool HasSpecialShot(const EEUnitClass *unitClass);
#endif

// Whether nothing can be done to a unit: not so in The Art of Conquest when it's only hacked (our names)
#ifdef PORT
#define IS_UNTOUCHABLE(unit) ((unit)->mUnknown33b && !IsHacked(unit))
#else
#define IS_UNTOUCHABLE(unit) (unit)->mUnknown33b
#endif

// Whether the next shot is a pilum, which flies farther than a sword reaches (our names)
#ifdef PORT
#define IS_PILUM(unit) IsPilum(unit)
#define RANGE_NOW(unit) (IsPilum(unit) ? (unit)->mClass->mField_39c : (unit)->mUpgrade->mRange)
#else
#define IS_PILUM(unit) false
#define RANGE_NOW(unit) (unit)->mUpgrade->mRange
#endif

// The animation of a unit that shoots: a special shot has its own in The Art of Conquest (our names)
#ifdef PORT
inline U32 SHOT_ANIMATION(const EEComplexUnit *unit)
{
    if (unit->mConquest355 && HasSpecialShot(unit->mClass))
        return 11;
    return unit->mUpgrade->mField_219 && unit->mUnknown342 ? 8 : 0;
}
#else
#define SHOT_ANIMATION(unit) ((unit)->mUpgrade->mField_219 && (unit)->mUnknown342 ? 8 : 0)
#endif

ASSERT_SIZE(EEComplexUnit, 0x348);

#endif
