// EEPGSFormManager: what the form of the statistics after a game knows (from RTTI).
#ifndef EE_EEPGSFORMMANAGER_H
#define EE_EEPGSFORMMANAGER_H

#include "../common/StaticAssert.h"
#include "../lle/UGraph.h"
#include "../lle/UIFormManager.h"

class EEPGSFormManager : public UIFormManager {
public:
    EEPGSFormManager();
    virtual ~EEPGSFormManager();

    // Graphs of one point for each player, for the tables (the names are ours)
    UGraph mResourcePoints;         // 4 the score for resources
    UGraph mCollected;              // 60 all resources, tributes received included
    UGraph mSpent;                  // bc and what of them was used
    UGraph mEpochPoints;            // 118
    UGraph mFightingPoints;         // 174
    UGraph mUnknown1d0;             // 1d0
    UGraph mEfficiency;             // 22c by statistics 20 and 21, for the time
    UGraph mSocietyPoints;          // 288
    UGraph mPoints;                 // 2e4 the whole score
    U32 mFirstEpoch;                // 340 the lowest that a player began in
    U32 mLastEpoch;                 // 344 the highest that one reached
    S32 mUnknown348;                // 348
    U32 mUnknown34c;                // 34c
};

ASSERT_SIZE(EEPGSFormManager, 0x350);

#endif
