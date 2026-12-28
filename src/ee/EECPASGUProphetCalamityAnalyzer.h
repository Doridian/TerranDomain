// EECPASGUProphetCalamityAnalyzer*: what a computer player's prophet thinks of
// each calamity that it can cast: whether it has the power, on whom, and how
// good that would be. One class for each kind; the names are the RTTI's.
// docs/COMPUTERPLAYER.md has the numbers.
#ifndef EE_EECPASGUPROPHETCALAMITYANALYZER_H
#define EE_EECPASGUPROPHETCALAMITYANALYZER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/U2DPoint.h"
#include "EECalamityClass.h"
#include "EECPAttackSubGroupUnit.h"
#include "EECPASTargetUnit.h"
#include "EEUnitSet.h"

#include <vector>

class EEComplexUnit;
class EECPASGUPCTargetIsUnitSetScreenBase;

class EECPASGUProphetCalamityAnalyzerBase {
public:
    EECPASGUProphetCalamityAnalyzerBase(EECPASGUProphet *prophet, S32 technology);
    virtual ~EECPASGUProphetCalamityAnalyzerBase() { ClearTarget(); }
    virtual float FUN_00409d13(float value);                    // times the power it has, by what this takes: 0.25 to 2
    virtual bool FUN_00409d66();                                // whether the prophet has the power for it
    virtual void FUN_00409d7d();                                // forgets what it found
    virtual EEComplexUnit *FUN_00409dac();                      // whom to cast it on, and mTile, or NULL
    virtual float Slot14() = 0;                                 // looks for a target: how good it is, mValue
    virtual bool Slot18() { return true; }                      // whether it's worth looking
    virtual void Slot1c() {}

    // its targets that are as the screen says
    void FUN_00409e5f(std::vector<EECPASTargetUnit *> &found, const EECPASGUPCTargetIsUnitSetScreenBase &screen);
    void FUN_004098ed(EEComplexUnit *target);                   // mTarget
    void ClearTarget();                                         // it has none (our name)
    EEUnitSet *GetSet() const { return mSet; }                              // (our name)
    float GetValue() const { return mValue; }                               // (our name)
    S32 GetTechnology() const { return mTechnology; }                       // (our name)
    EEComplexUnit *GetTarget() const { return mTarget; }                    // (our name)
    bool IsInSet(S32 unitClass) const { return mSet->FUN_0052bfa4(unitClass); }     // (our name)

    U2DPoint<S32> mTile;                            // 4    where to cast it (these are our names)
    EECPASGUProphet *mProphet;                      // c
    EECalamityClass *mClass;                        // 10
    EEUnitSet *mSet;                                // 14   the units that it does something to, or NULL
    S32 mTechnology;                                // 18
    S32 mCalamity;                                  // 1c   its row
    float mValue;                                   // 20
    S32 mPower;                                     // 24   that it takes
    S32 mUnknown28;                                 // 28   nothing uses these three
    S32 mUnknown2c;                                 // 2c
    S32 mUnknown30;                                 // 30
    bool mFoundNone;                                // 34   the last time: the prophet doesn't get away then
    bool mUnknown35;                                // 35   never set
    EEComplexUnit *mTarget;                         // 38   it holds a reference
};

ASSERT_SIZE(EECPASGUProphetCalamityAnalyzerBase, 0x3c);

// Which targets a calamity is for. The base takes those of its set of units, or
// all with isInSet false.
class EECPASGUPCTargetIsUnitSetScreenBase {
public:
    EECPASGUPCTargetIsUnitSetScreenBase(EECPASGUProphet *prophet, EECPASGUProphetCalamityAnalyzerBase *analyzer, bool isInSet);
    virtual ~EECPASGUPCTargetIsUnitSetScreenBase() {}
    virtual bool FUN_00409c5b(EECPASTargetUnit *target) const;

    EECPASGUProphet *mProphet;                      // 4
    EECPASGUProphetCalamityAnalyzerBase *mAnalyzer; // 8
    bool mIsInSet;                                  // c
};

ASSERT_SIZE(EECPASGUPCTargetIsUnitSetScreenBase, 0x10);

// (our name) one with nothing of its own but its function
#define TARGET_SCREEN(name) \
class name : public EECPASGUPCTargetIsUnitSetScreenBase { \
public: \
    name(EECPASGUProphet *prophet, EECPASGUProphetCalamityAnalyzerBase *analyzer, bool isInSet) \
        : EECPASGUPCTargetIsUnitSetScreenBase(prophet, analyzer, isInSet) {} \
    virtual bool FUN_00409c5b(EECPASTargetUnit *target) const; \
}

TARGET_SCREEN(EECPASGUPCTargetIsUnitSetScreenOnlySplashUnits);          // with others next to them
TARGET_SCREEN(EECPASGUPCTargetIsUnitSetScreenRangedOrSpecialUnits);     // siege weapons too
TARGET_SCREEN(EECPASGUPCTargetIsUnitSetScreenRangedUnits);
TARGET_SCREEN(EECPASGUPCTargetIsUnitSetScreenOnlyBuildings);
TARGET_SCREEN(EECPASGUPCTargetIsUnitSetScreenOnlyWonders);

// (our name) one that only says when, on whom and how good
#define CALAMITY_ANALYZER(name) \
class name : public EECPASGUProphetCalamityAnalyzerBase { \
public: \
    name(EECPASGUProphet *prophet, S32 technology) : EECPASGUProphetCalamityAnalyzerBase(prophet, technology) {} \
    virtual EEComplexUnit *FUN_00409dac(); \
    virtual float Slot14(); \
    virtual bool Slot18(); \

CALAMITY_ANALYZER(EECPASGUProphetCalamityAnalyzerVolcano)
    float FUN_0040a3a0(float value);                // less in a town of its own player's
    // more in a choke point, with mTile in it; 0 if it can't be cast there
    float FUN_00409ec0(float value, bool isToFind, bool &isFound);
};

CALAMITY_ANALYZER(EECPASGUProphetCalamityAnalyzerEarthquake)
    float FUN_00407f7b(float value);
    float FUN_0040a3cf(float value);                // more in the enemy's largest town
};

CALAMITY_ANALYZER(EECPASGUProphetCalamityAnalyzerFire)
    float FUN_00407f7b(float value);
    float FUN_0040ac9d(float value);                // more for units that stand together
};

CALAMITY_ANALYZER(EECPASGUProphetCalamityAnalyzerPlague)
    float FUN_0040b0ef(float value);
    float FUN_0040b0c0(float value);
    float FUN_0040b115(float value);                // more for each citizen
    float FUN_0040b186(float value);
};

CALAMITY_ANALYZER(EECPASGUProphetCalamityAnalyzerFamine)
    float FUN_00407f7b(float value);
    float FUN_0040b5f7(float value);
    float FUN_0040b668(float value);
};

CALAMITY_ANALYZER(EECPASGUProphetCalamityAnalyzerHurricane)
    float FUN_0040b710(float value);                // more for each level of the ships
    float FUN_0040b813(float value);                // times how many there are
};

CALAMITY_ANALYZER(EECPASGUProphetCalamityAnalyzerInferno)
    float FUN_00407f7b(float value);
    float FUN_00408105(float value);
    float FUN_00407faa(float value);
};

CALAMITY_ANALYZER(EECPASGUProphetCalamityAnalyzerAntiMatterStorm)
    float FUN_00408550(float value);                // more for each aircraft
    float FUN_00408176(float value);
};

CALAMITY_ANALYZER(EECPASGUProphetCalamityAnalyzerNanoVirus)
    float FUN_00407f7b(float value);
    float FUN_00407faa(float value);
};

// These are for one unit, the best by a value of its own.
CALAMITY_ANALYZER(EECPASGUProphetCalamityAnalyzerNegativeMorale)
    virtual ~EECPASGUProphetCalamityAnalyzerNegativeMorale() {}
    virtual float Slot20(EEComplexUnit *&target);   // the best and its value
    virtual float Slot24(EEComplexUnit *target);    // how good one is
};

CALAMITY_ANALYZER(EECPASGUProphetCalamityAnalyzerTimeWarp)
    virtual ~EECPASGUProphetCalamityAnalyzerTimeWarp() {}
    virtual float Slot20(EEComplexUnit *&target);
    virtual float Slot24(EEComplexUnit *target);
};

// (our name) those two for one of its own units, chosen by which enemy it's for
#define CALAMITY_ANALYZER_FOR_OWN(name) \
class name : public EECPASGUProphetCalamityAnalyzerBase { \
public: \
    name(EECPASGUProphet *prophet, S32 technology) \
        : EECPASGUProphetCalamityAnalyzerBase(prophet, technology), mOwn(NULL) {} \
    virtual ~name() { ClearOwn(); } \
    virtual void FUN_00409d7d(); \
    virtual EEComplexUnit *FUN_00409dac(); \
    virtual float Slot14(); \
    virtual float Slot20(EEComplexUnit *&target);   /* the best enemy */ \
    virtual float Slot24(EEComplexUnit *&target);   /* the best of its own */ \
\
    void FUN_00408794(EEComplexUnit *unit);         /* mOwn */ \
    void ClearOwn();                                /* (our name) */ \

CALAMITY_ANALYZER_FOR_OWN(EECPASGUProphetCalamityAnalyzerShieldBattery)
    virtual float Slot28(EEComplexUnit *target);
    virtual float Slot2c(EECPAttackSubGroupUnit *unit);
    bool FUN_004087bb(EECPAttackSubGroupUnit *unit);    // whether it can be protected

    EEComplexUnit *mOwn;                            // 3c   (our name)
};

ASSERT_SIZE(EECPASGUProphetCalamityAnalyzerShieldBattery, 0x40);

CALAMITY_ANALYZER_FOR_OWN(EECPASGUProphetCalamityAnalyzerTeleport)
    virtual bool Slot18();
    virtual bool Slot28(EEComplexUnit *unit);       // whether there's room for it where the enemy is
    virtual float Slot2c(EEComplexUnit *target);
    virtual float Slot30(EEComplexUnit *unit);
    bool FUN_0040772a(EECPAttackSubGroupUnit *unit);    // whether it can be sent there

    EEComplexUnit *mOwn;                            // 3c   (our name)
};

ASSERT_SIZE(EECPASGUProphetCalamityAnalyzerTeleport, 0x40);

inline void EECPASGUProphetCalamityAnalyzerBase::ClearTarget()
{
    if (mTarget != NULL)
        mTarget->FUN_004fcad3();
    mTarget = NULL;
}

inline void EECPASGUProphetCalamityAnalyzerShieldBattery::ClearOwn()
{
    if (mOwn != NULL)
        mOwn->FUN_004fcad3();
    mOwn = NULL;
}

inline void EECPASGUProphetCalamityAnalyzerTeleport::ClearOwn()
{
    if (mOwn != NULL)
        mOwn->FUN_004fcad3();
    mOwn = NULL;
}

// (our name) most neighbours first, of those the farthest: the best ones are at
// the front, but they are taken from the back (docs/BUGS.md). Kind says whose
// copy it is: the original sorts with it twice over, once for the analyzers of
// each prophet.
template <class Kind>
class SplashSorter {
public:
    SplashSorter(const U2DPoint<S32> &tile) { mTile = tile; }
    bool operator()(EECPASTargetUnit *first, EECPASTargetUnit *second) const;

    U2DPoint<S32> mTile;
};

#endif
