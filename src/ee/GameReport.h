// What WON's server was told of a game's players (EEUIEPostGameSummaryEvents.cpp; the names are ours)
#ifndef EE_GAMEREPORT_H
#define EE_GAMEREPORT_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UWideString.h"

struct GameReportPlayer {
    GameReportPlayer() {}

    UWideString mName;
    U32 mGame;                                  // 14 as in the report
    U32 mUnitsLost;                             // 18
    U32 mUnitsKilled;                           // 1c
    U32 mResult;                                // 20 Class_00532ba5's mUnknown324
    bool mIsPerson;                             // 24
    U32 mUnknown28;                             // 28
};

ASSERT_SIZE(GameReportPlayer, 0x2c);

#endif
