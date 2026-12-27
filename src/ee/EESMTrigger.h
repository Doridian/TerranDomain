// EESMTrigger: a scenario's trigger: conditions, and the effects that follow when they hold.
// (From RTTI. The names of fields are tools/scn.py's, from what the code does with them.)
#ifndef EE_EESMTRIGGER_H
#define EE_EESMTRIGGER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UWideString.h"

#include <map>
#include <vector>

class FSFile;

// One of a trigger's conditions
class EESMTConditionWrapper {
public:
    EESMTConditionWrapper() { mIsNegated = false; mCondition = 0; mConnective = 0; }
    bool FUN_005b95aa(bool &goesOn);            // whether it is met, and whether the next one matters
    virtual void FUN_005b986e(std::map<U32, U32> &places);    // conditions have moved in their list
    virtual void FUN_005b9838(U32 condition, U32 other);            // two changed places, or one is gone (-1)

    U32 mCondition;                             // 4
    U32 mConnective;                            // 8 to the next: 1 and, 2 or, 0 the last
    bool mIsNegated;                            // c
};

ASSERT_SIZE(EESMTConditionWrapper, 0x10);

// One of a trigger's effects
class EESMTEffectWrapper {
public:
    EESMTEffectWrapper() { mDelay = 0; mEffect = 0; mConnective = 0; }
    virtual void FUN_005b98b6(std::map<U32, U32> &places);    // effects have moved in their list
    virtual void FUN_005b9880(U32 effect, U32 other);

    U32 mConnective;                            // 4 as above; after "or" another group begins
    U32 mDelay;                                 // 8 seconds
    U32 mEffect;                                // c
};

ASSERT_SIZE(EESMTEffectWrapper, 0x10);

class EESMTrigger {
public:
    EESMTrigger();
    ~EESMTrigger();
    virtual S32 Load(U32 major, U32 minor, FSFile *file);
    virtual void FUN_005b9940(std::map<U32, U32> &places);    // conditions have moved in their list
    virtual void FUN_005b98c8(U32 condition, U32 other);            // two changed places, or one is gone (-1)
    virtual void FUN_005b9977(std::map<U32, U32> &places);    // the same for effects
    virtual void FUN_005b9904(U32 effect, U32 other);
    virtual S32 Save(U32 major, U32 minor, FSFile *file) const;

    void FUN_005b9261(const EESMTrigger *other);                    // copies it
    void FUN_005b92c2(U32 place);                                   // deletes one of its conditions
    void FUN_005b9339(U32 place);                                   // and of its effects
    void FUN_005b93b0(float time);                                  // tests it, and has its effects wait for their time
    EESMTConditionWrapper *FUN_005b9609(U32 place);
    EESMTEffectWrapper *FUN_005b962d(U32 place);
    void FUN_005b9b98(U32 place, bool isNegated, U32 condition);
    void FUN_005b9bbe(U32 place, U32 connective);                   // the last with one gets another behind it
    void FUN_005b9c2c(const std::vector<EESMTConditionWrapper *> &conditions);
    void FUN_005b9c96(U32 place, U32 delay, U32 effect);
    void FUN_005b9cbc(U32 place, U32 connective);
    void FUN_005b9d2a(const std::vector<EESMTEffectWrapper *> &effects);

    // how many it has
    U32 FUN_004a65a9() const { return mConditions.size(); }
    U32 FUN_00586bc9() const { return mEffects.size(); }

    UWideString mName;                          // 4
    UWideString mUnknown18;                     // 18
    std::vector<EESMTConditionWrapper *> mConditions;   // 2c
    std::vector<EESMTEffectWrapper *> mEffects;         // 3c
    U32 mHoldSeconds;                           // 4c how long they have to hold
    U32 mTrueSince;                             // 50 ms, 0 while they don't
    U32 mID;                                    // 54
    bool mIsEnabled;                            // 58
    bool mIsFired;                              // 59
    bool mRepeats;                              // 5a
    bool mUnknown5b;                            // 5b
};

ASSERT_SIZE(EESMTrigger, 0x5c);

#endif
