// EECPExplorationManager: a computer player's scouts. It isn't decompiled yet:
// this is only what EEComputerPlayer needs of it.
#ifndef EE_EECPEXPLORATIONMANAGER_H
#define EE_EECPEXPLORATIONMANAGER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "EEUnit.h"

#include <vector>

class EEComplexUnit;
class EEComputerPlayer;
class FSFile;
struct EEReplacedUnit;

class EECPExplorationManager {
public:
    EECPExplorationManager(EEComputerPlayer *player);
    virtual ~EECPExplorationManager();
    virtual void FUN_0047af54(U32);
    virtual S32 FUN_0047afa9(U32 major, U32 minor, FSFile &file);   // loads it
    virtual S32 FUN_0047b157(U32 major, U32 minor);                        // after loading everything
    virtual S32 FUN_0047b257(U32 major, U32 minor, FSFile &file);         // saves it
    virtual void FUN_0047b395(U32 time);                            // its update

    void FUN_0047b072(std::vector<EEReplacedUnit> &units);          // units become others
    void FUN_0047b2f9(EEComplexUnit *unit, bool);                   // one is gone

    std::vector<EEUnit *> mUnknown4;    // 4
    std::vector<EEUnit *> mUnknown14;   // 14
    EEComputerPlayer *mPlayer;          // 24
    U32 mUnknown28;                     // 28
    bool mUnknown2c;                    // 2c
    bool mIsActive;                     // 2d   it has chosen the task
};

ASSERT_SIZE(EECPExplorationManager, 0x30);

#endif
