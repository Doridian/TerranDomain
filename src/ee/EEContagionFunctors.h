// What the calamities that go from unit to unit do: the fire of a building,
// leprosy and the plague.
#ifndef EE_EECONTAGIONFUNCTORS_H
#define EE_EECONTAGIONFUNCTORS_H

#include "../common/StaticAssert.h"
#include "EEContagionFunctor.h"

class EEGraphicEffect;

class EEFireFunctor : public EEContagionFunctor {
public:
    EEFireFunctor(EEGraphicEffect *effect, S32 firstDamage, float reach, float probability, S32 damage, U32 interval,
                  S32 unitSet, S32 damageKind);
    virtual ~EEFireFunctor();
    virtual bool FUN_004a75f6(S32 classType, U32 unitClass);
    virtual S32 Slot0c() { return mUnitSet; }
    virtual float FUN_004a7428() { return mReach; }
    virtual float Slot14() { return mProbability; }
    virtual U32 Slot18() { return mInterval; }
    virtual void Slot24(float milliseconds, EECalamity *calamity);
    virtual void Slot28(EEComplexUnit *unit, EECalamity *calamity);
    virtual void Slot2c(EEComplexUnit *unit, EECalamity *calamity);
    virtual void Slot30(EEComplexUnit *unit, float milliseconds, EECalamity *calamity);

    EEGraphicEffect *mEffect;           // 4  what's drawn at a unit that begins to burn
    float mReach;                       // 8
    float mProbability;                 // c
    S32 mFirstDamage;                   // 10 percent of its class's hit points, when it begins
    S32 mDamage;                        // 14 in a step
    U32 mInterval;                      // 18
    S32 mUnitSet;                       // 1c
    S32 mDamageKind;                    // 20
    U32 mSteps;                         // 24 in this tick
};

ASSERT_SIZE(EEFireFunctor, 0x28);

class EELeprosyFunctor : public EEContagionFunctor {
public:
    EELeprosyFunctor(S32 damage, U32 interval, S32 unitSet, S32 damageKind);
    virtual ~EELeprosyFunctor();
    virtual bool FUN_004a75f6(S32 classType, U32 unitClass);
    virtual S32 Slot0c() { return mUnitSet; }
    virtual bool Slot1c() { return true; }
    virtual void Slot20(std::vector<EEComplexUnit *> &units) {}
    virtual void Slot24(float milliseconds, EECalamity *calamity);
    virtual void Slot28(EEComplexUnit *unit, EECalamity *calamity);
    virtual void Slot30(EEComplexUnit *unit, float milliseconds, EECalamity *calamity);

    U32 mUnknown4;                      // 4
    S32 mDamage;                        // 8  in a step; it leaves a unit its last hit point
    U32 mInterval;                      // c
    S32 mUnitSet;                       // 10
    S32 mDamageKind;                    // 14
    U32 mSteps;                         // 18
};

ASSERT_SIZE(EELeprosyFunctor, 0x1c);

class EEPlagueFunctor : public EEContagionFunctor {
public:
    EEPlagueFunctor(float reach, float probability, S32 damage, U32 interval, S32 unitSet, S32 damageKind);
    virtual ~EEPlagueFunctor();
    virtual bool FUN_004b129c() { return false; }
    virtual bool FUN_004a75f6(S32 classType, U32 unitClass);
    virtual S32 Slot0c() { return mUnitSet; }
    virtual float FUN_004a7428() { return mReach; }
    virtual float Slot14() { return mProbability; }
    virtual U32 Slot18() { return 1000; }
    virtual void Slot24(float milliseconds, EECalamity *calamity);
    virtual void Slot28(EEComplexUnit *unit, EECalamity *calamity);
    virtual void Slot2c(EEComplexUnit *unit, EECalamity *calamity);
    virtual void Slot30(EEComplexUnit *unit, float milliseconds, EECalamity *calamity);

    float mReach;                       // 4
    float mProbability;                 // 8
    S32 mDamage;                        // c  in a step
    U32 mInterval;                      // 10
    S32 mUnitSet;                       // 14
    S32 mDamageKind;                    // 18
    U32 mSteps;                         // 1c
};

ASSERT_SIZE(EEPlagueFunctor, 0x20);

#endif
