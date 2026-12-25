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
#include "../lle/U2DPoint.h"
#include "../lle/UList.h"
#include "EEGoalQueueContainer.h"
#include "EEUnit.h"
#include "EEUnitAction.h"
#include "EEUnitAreaEffectList.h"

#include <deque>
#include <vector>

class EEActiveGroup;
class EEHerd;
class EEOrbital;
class EEUnitBehavior;
class EEUnitGoal;
class EEUnitSet;
class EEWheel;
class EEPPatrolGroup;
class EETown;
class SESMInstanceNode;

// A place on the way of a unit.
struct EEWaypoint {
    GE3DPoint mLocation;
    float mUnknownc;
    float mUnknown10;
};

// A unit that this one didn't get to, and until when it won't try again.
struct EEUnreachedUnit {
    S32 mTileX;                         // of this unit
    S32 mTileY;
    S32 mOtherTileX;
    S32 mOtherTileY;
    U32 mUnitID;
    U32 mUntil;
};

class EEComplexUnit : public EEUnit {
public:
    EEComplexUnit();
    virtual ~EEComplexUnit();
    virtual void FUN_00628b8e();
    virtual void FUN_006163f3(RTSUnit *other);
    virtual void FUN_005f3467();
    virtual void FUN_00628bf7(UWideString &text);
    virtual void FUN_00628c45(UWideString &text);
    virtual S32 FUN_00628d9e(U32 major, U32 minor, FSFile &file);
    virtual void FUN_00628f9a();
    virtual void FUN_005f34b5();
    virtual S32 FUN_00628e89(U32 major, U32 minor);
    virtual S32 FUN_00628e8e(U32 major, U32 minor, FSFile &file);
    virtual void FUN_00628bc6();
    virtual void FUN_00628d98();
    virtual void FUN_005ea210(S32 x, S32 y);
    virtual S32 FUN_0061648e();
    virtual void FUN_005eb579(FILE *file, S32);
    virtual bool FUN_006167c7(EEUnit *other);
    virtual S32 FUN_00616808(EEUnit *other);
    virtual void FUN_00616a49(U2DPoint<S32> &tile, bool isWater, S32 distance);
    virtual EEGraphicObject *FUN_006178fb();
    virtual bool FUN_005f3487();
    virtual void FUN_00616b0c(GE3DPoint &location);
    virtual void FUN_00616c31(bool isSeen, bool, bool);
    virtual void FUN_00616bf5(bool isPreloading);
    virtual void FUN_005ef0e4(S32 x, S32 y);
    virtual S32 FUN_00616e4d(U32 major, U32 minor);
    virtual void FUN_006178f0(S32 x, S32 y, S32 newX, S32 newY);
    virtual bool FUN_005ecc45(S32 x, S32 y);                        // whether it's on or next to a tile
    virtual bool FUN_005ed8c3(EEPlayer *player, EEUnitClass *unitClass, S32 x, S32 y, bool);
    virtual void FUN_005f34eb(bool value);
    virtual void FUN_005f1182(EEComplexUnit *from, EEComplexUnit *to);

    static EEUnitBehavior *FUN_005e7c01(S32 index);

    float GetX() const { return mModel.GetLocation().GetX(); }
    float GetY() const { return mModel.GetLocation().GetY(); }
    EEPPatrolGroup *GetPatrolGroup() const { return mUnknown1c4; }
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
    void SetFlightTime(S32 time)
    {
        if (mFlightTime != time)
            mFlightTime = time;
    }
    U32 GetState() const { return mAction != NULL ? mAction->mState : 0; }     // of its script, 0 without

    void SetReloadTime(S32 time)
    {
        if (mReloadTime != time)
            mReloadTime = time;
    }

    EEComplexUnit *GetFirstPart()                                   // of a gate or a wall (our name)
    {
        EEComplexUnit *first = this;
        while (first->mUnknown1cc != NULL)
            first = first->mUnknown1cc;
        return first;
    }
    void SetUnknown2b8(S32 time)
    {
        if (mUnknown2b8 != time)
            mUnknown2b8 = time;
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
    float GetCruiseAltitude() const { return mCruiseAltitude; }
    void SetPhysicsAction(U32 action)
    {
        if (mCurrentPhysicsAction != action)
            mCurrentPhysicsAction = action;
    }
    void FUN_005e7c72(U32 frame);
    float FUN_00406d5e(EEComplexUnit *other);                       // the same as FUN_00489d06, exactly
    float FUN_005ffec0(const GE2DPoint &point);                     // the square of how far it is from it
    void FUN_0054a55b(float velocity);                              // its velocity, and mUnknown21c
    float FUN_0060a845(const U2DPoint<S32> &tile);                  // the square of how far a tile's corner is
    float FUN_00489d06(EEUnit *other);                              // the square of how far away it is
    void FUN_005ec443(float &x, float &y);                          // from its tile's corner to its middle
    bool FUN_0044e4e0(EEComplexUnit *unit);                         // whether the unit is in it
    S32 FUN_005e8715(EEComplexUnit *unit, bool);                    // takes the unit in: 7 if it can't
    bool FUN_005e8830(EEComplexUnit *unit);                         // spends the unit on its garrison
    bool FUN_005e911a(EEUnit *unused, U32 resource);                // whether it carries none or this one
    void FUN_005e8651(EEComplexUnit *unit);                         // remembers that it didn't get to it
    void FUN_005e15a6(EEActiveGroup *group);                        // mActiveGroup; inline in EEActiveGroup.h
    void ClearActiveGroup();                                        // the same
    bool FUN_004c02a3(EEUnitClass *unitClass);                      // whether it can do damage to it
    void FUN_005e9412();
    void FUN_005e95d2();                                            // empties mCitizenBuildQueue
    void FUN_005e960d();                                            // empties mUnknownc4
    void FUN_005e9664(U32 queue);                                   // empties a queue of orders
    U32 FUN_0042e347() const { return mUnknown6c.size(); }          // how many units are in it
    EEComplexUnit *GetPassenger(U32 index) const { return mUnknown6c[index]; }
    EEUnitGoal *GetUnknown1ec() const { return mUnknown1ec; }
    void FUN_005e974d();                                            // drops what mUnknown2c0 stands for
    bool FUN_005edc82();                                            // whether it's hurt, and not being built
    void FUN_005e9770();                                            // it stops
    void FUN_005ea12d(U32 count);                                   // makes mUnknown204
    bool FUN_005ec9bb(EEComplexUnit *unit, bool);                   // whether it didn't get to it lately
    bool FUN_005ecad0(EEUnit *target);
    void FUN_005eae25(U32 queue);
    bool FUN_005ec2c3();                                            // whether it may be killed by its player
    void FUN_005ef6a7();
    void FUN_005ef738(S32 technology, bool);                        // doesn't have a technology any more
    void FUN_005f0c73();                                            // stops
    void FUN_005ecd26(U32 queues, bool isRandom);                   // starts anew
    void FUN_005edca4(S32 damage, S32 &result);                     // damage as it is for this unit
    void FUN_005edf6b(const std::vector<GE3DPoint> &way);           // places to go to on the way of its order
    void FUN_005efc7c();                                            // finds mCurrentGoal
    bool FUN_005eeeb8(EEComplexUnit *unit);                         // one gets out
    float FUN_004446ae(S32 x, S32 y);                               // the distance to a tile's corner, squared
    EETown *FUN_005ecb95();                                         // the town it's in, or the nearest
    void FUN_005efc8e();                                            // finds mUnknown1ec
    void FUN_005efcf0(S32 state);                                   // puts it in a state of its script
    void FUN_005ec237();                                            // it shows its tile to its player
    void FUN_005eff65(bool, bool, bool);                            // it's built
    void FUN_005efd6d(U32 animation, S32 time, bool);
    void FUN_005eff14(EEUnit *unit);                                // mUnknown1fc
    void FUN_005eff37(EEUnit *unit);                                 // mUnknown20c
    void FUN_005f007a(EEUnit *unit);                                // mUnknown1f8
    void FUN_005f0224(EEUnit *unit);                                // mUnknown1f4
    void FUN_005f043b(const GETransformation &location, bool isInWorld);   // puts it there
    void FUN_005f0599(EEPPatrolGroup *group);                       // mUnknown1c4
    void FUN_004412d4(EEUnitGoal *goal, U32 queue);                 // an order at the end of a queue
    void FUN_005f05bd(EEUnitGoal *goal, bool, U32 queue);           // gives it an order
    void FUN_005f0b9c(EEUnit *unit);                                // turns to it
    void FUN_005f0755(EEComplexUnit *unit);                         // mUnknown1d4
    bool FUN_005f0ce8(EEUnit *target);                              // whether it's in range
    bool FUN_005f0e42(S32 x, S32 y);                                // whether a tile is
    bool FUN_005f1089(EEUnit *target);                              // whether it's nearer than the range begins
    void FUN_005f077c(S32 value);                                   // mUnknown25c
    void FUN_005f34c1();                                            // lets go of mUnknown258
    void FUN_005f351d(EEComplexUnit *unit);                         // mUnknown1e0
    void FUN_005f3542(SESMInstanceNode *node);                      // mUnknown258
    EEUnitGoal *FUN_005e154f(U32 queue);                            // the first of a queue, or NULL
    // ee:00617917, in EEUnit.cpp
    void FUN_00617917(EEComplexUnit *target);                       // mTarget

    std::vector<S32> mBuildingQueue;                        // 48  "Blg Queue"
    std::deque<EEComplexUnit *> mCitizenBuildQueue;         // 58  "Cit Build Que"
    std::vector<EEComplexUnit *> mUnknown6c;                // 6c  the units in it
    std::deque<EEWaypoint> mWaypoints;                      // 7c
    std::vector<EEGoalQueueContainer> mGoalQueues;          // 90
    std::deque<EEUnreachedUnit> mUnknowna0;                 // a0
    std::vector<EEComplexUnit *> mUnknownb4;                // b4
    UList<EEComplexUnit *> mUnknownc4;                      // c4
    std::vector<S32> mUnknowncc;                            // cc  three
    float mUnknowndc[2];                                    // dc  -10000 for none
    EEUnitAreaEffectList mUnknowne4;                        // e4  the area effects it makes
    EEUnitAreaEffectList mUnknownf8;                        // f8  those it's affected by
    GE3DPoint mProjectileStart;                             // 10c
    GE3DPoint mUnknown118;                                  // 118
    GE3DPoint mUnknown124;                                  // 124
    GEPhysicalModel mModel;                                 // 130
    GEOrientation mAngularVelocity;                         // 17c "Yaw Velocity" etc.
    GEOrientation mUnknown188;                              // 188
    std::vector<U2DPoint<S32> > mUnknown194;                // 194 tiles
    S32 mCollisionTileX;                                    // 1a4
    S32 mCollisionTileY;                                    // 1a8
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
    float mUnknown240;                                      // 240 1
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
    bool mUnknown346;                                       // 346
    bool mUnknown347;                                       // 347
};

ASSERT_SIZE(EEComplexUnit, 0x348);

#endif
