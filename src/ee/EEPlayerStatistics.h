// EEPlayerStatistics: what a player has done, for the charts at the end.
#ifndef EE_EEPLAYERSTATISTICS_H
#define EE_EEPLAYERSTATISTICS_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UString.h"
#include "../lle/UWideString.h"

#include <vector>

class FSFile;

class EEUnit;

const U32 kStatisticCount = 31;

// What the statistics count, as far as it's known.
enum {
    kStatisticFood = 7,                 // what The Art of Conquest's robotic farm adds to
    kStatisticEpoch = 12,
    kStatisticMilitary = 13,            // units that move, by FUN_0055dd66
    kStatisticCitizens = 14,
    kStatisticHeroes = 15,              // units of family 8
    kStatisticWonders = 16,
    kStatisticTributePaid = 17,
    kStatisticTributeReceived = 18,
    kStatisticTechnologies = 19,
    kStatisticTechnologiesReady = 22,   // that could be researched
    kStatisticTilesSeen = 24
};

// A number, and since when it has been that.
struct EEPlayerStatisticValue {
    EEPlayerStatisticValue() : mValue(0), mTime(0) {}
    EEPlayerStatisticValue &operator=(const EEPlayerStatisticValue &other);

    U32 mValue;
    U32 mTime;                                  // the game's, in ms
};

// One number over time.
struct EEPlayerStatistic {
    EEPlayerStatistic() { FUN_0055e3da(); }
    EEPlayerStatistic &operator=(const EEPlayerStatistic &other);

    void FUN_0055e3da()                                     // back to 0
    {
        mValues.clear();
        mValues.resize(1);
        mHighest = 0;
        mIsWhole = false;
    }

    std::vector<EEPlayerStatisticValue> mValues;            // 0  each time it changes
    U32 mHighest;                               // 10
    bool mIsWhole;                              // 14  every change is kept, not only the last
};

ASSERT_SIZE(EEPlayerStatistic, 0x18);

class EEPlayerStatistics {
public:
    EEPlayerStatistics();
    virtual ~EEPlayerStatistics();
    virtual S32 FUN_0055de34(U32 major, U32 minor, FSFile &file);   // loads them
    virtual S32 FUN_0055df33(U32 major, U32 minor, FSFile &file);   // saves them

    EEPlayerStatistics &operator=(const EEPlayerStatistics &other);
    void FUN_0055d876(UWideString name) { mName = name; }
    void FUN_0055db8e(U32 kind, U32 count);                 // subtracts, if there's that much
    void FUN_0055dbcf(U32 kind, U32 count);                 // adds
    void FUN_0055dc0d(U32 kind, U32 value);                 // sets
    U32 FUN_0055dcc5(U32 kind);                             // the highest it was
    U32 FUN_0055dcd3(U32 kind);                             // what it is
    U32 FUN_0055dd02(U32 kind);                             // how often it rose
    static U32 FUN_0055dd66(EEUnit *unit);                  // which kind a unit counts as, 0 for none
    EEPlayerStatistic GetStatistic(U32 kind) { return mStatistics[kind]; }     // a copy (our name)
    void FUN_0055dde0();                                    // all back to 0
    void FUN_0055e022();                                    // drops values of number 12 that say nothing new

    UWideString mName;                          // 4  the player's
    EEPlayerStatistic mStatistics[kStatisticCount];         // 18
    U32 mUnknown300;                            // 300

    // the name of what is saved
    static const UString DAT_00919d30;
};

ASSERT_SIZE(EEPlayerStatistics, 0x304);

#endif
