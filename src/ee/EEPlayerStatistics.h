// EEPlayerStatistics: what a player has done, for the charts at the end.
#ifndef EE_EEPLAYERSTATISTICS_H
#define EE_EEPLAYERSTATISTICS_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/U2DPoint.h"
#include "../lle/UWideString.h"

#include <vector>

class FSFile;

// One number over time.
struct EEPlayerStatistic {
    EEPlayerStatistic() { FUN_0055e3da(); }

    void FUN_0055e3da();

    std::vector<U2DPoint<S32> > mUnknown0;      // 0  the time and the number, each time it changes
    U32 mUnknown10;                             // 10
    bool mUnknown14;                            // 14
};

class EEPlayerStatistics {
public:
    EEPlayerStatistics();
    virtual ~EEPlayerStatistics();
    virtual S32 FUN_0055de34(U32 major, U32 minor, FSFile &file);
    virtual S32 FUN_0055df33(U32 major, U32 minor, FSFile &file);

    void FUN_0055db8e(U32 kind, U32 count);                 // subtracts
    void FUN_0055dbcf(U32 kind, U32 count);                 // adds
    void FUN_0055dc0d(U32 kind, U32 value);                 // sets
    void FUN_0055d876(UWideString name);
    void FUN_0055dde0();

    UWideString mName;                          // 4  the player's
    EEPlayerStatistic mUnknown18[31];           // 18
    U32 mUnknown300;                            // 300
};

ASSERT_SIZE(EEPlayerStatistics, 0x304);

#endif
