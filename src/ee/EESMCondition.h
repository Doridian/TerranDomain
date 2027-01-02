// EESMCondition: one test of a scenario's trigger. (From RTTI. The names of fields are
// tools/scn.py's, from what the code does with them.)
#ifndef EE_EESMCONDITION_H
#define EE_EESMCONDITION_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UWideString.h"

#include <map>

class FSFile;

// EESMCondition::mKind (our names)
enum {
    kConditionAlways,
    kConditionObject,
    kConditionQuantity,
    kConditionTech,
    kConditionTrigger,
    kConditionDiplomacy,
    kConditionTime,
    kConditionChat
};

#ifdef PORT
// What a player has (EESMCondition::mQuantity, EESMEffect's too): up to here statistics, and then The Art of Conquest's one
const U32 kStatisticsEnd = 61;
const U32 kMostGatherers = 61;                  // at a mine, a herd...
#endif

class EESMCondition {
public:
    EESMCondition();
    ~EESMCondition();
    virtual S32 Load(U32 major, U32 minor, FSFile *file);
    virtual void FUN_005ab0c0(std::map<U32, U32> &places);    // objects have moved in their list
    virtual void FUN_005ab054(U32 object, U32 other);               // two changed places, or one is gone (-1)
    virtual void FUN_005ab0d2(std::map<U32, U32> &places);    // the same for triggers
    virtual void FUN_005ab08a(U32 trigger, U32 other);
    virtual S32 Save(U32 major, U32 minor, FSFile *file);

    bool FUN_005aa6e4(U32 value, U32 comparison, U32 other);
    void FUN_005aa733(const EESMCondition *other);                  // copies all but the vtable
    bool FUN_005aa80b();                                            // whether it is met
    U32 FUN_005aacc4(U32 player, U32 quantity);                     // how much a player has of something

    UWideString mName;                          // 4
    UWideString mUnknown18;                     // 18
    UWideString mChat;                          // 2c
    U32 mKind;                                  // 40
    U32 mComparison;                            // 44
    U32 mDifficulty;                            // 48
    U32 mRelation;                              // 4c
    U32 mQuantity;                              // 50
    U32 mOtherQuantity;                         // 54
    S32 mTech;                                  // 58
    U32 mValue;                                 // 5c
    U32 mObject;                                // 60
    U32 mPlayers;                               // 64
    U32 mOtherPlayers;                          // 68
    U32 mTimeFrom;                              // 6c
    U32 mTimeTo;                                // 70
    U32 mHour;                                  // 74
    U32 mTrigger;                               // 78
    U32 mID;                                    // 7c
    bool mIsEnabled;                            // 80
    bool mIsFired;                              // 81
    bool mTestDifficulty;                       // 82
    bool mTestTime;                             // 83
    bool mTestHour;                             // 84
    bool mWithOtherPlayers;                     // 85
};

ASSERT_SIZE(EESMCondition, 0x88);

#endif
