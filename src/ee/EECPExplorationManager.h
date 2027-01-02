// EECPExplorationManager: a computer player's scouts: so many on land, at sea
// and in the air as its behavior says. It asks the personnel for each, then
// has it explore, and gives it back once a newer one is there.
#ifndef EE_EECPEXPLORATIONMANAGER_H
#define EE_EECPEXPLORATIONMANAGER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "EEAIFOUnitSelectionScreener.h"

#include <vector>

class EECPPersonnelRequest;
class EEComplexUnit;
class EEComputerPlayer;
class FSFile;
struct EEReplacedUnit;

// What it can make now: no other test for a scout.
class EEAIFOAcceptableComputerPlayerExplorerUnitScreener : public EEAIFOCurrentlyBuildableUnitScreener {
public:
    EEAIFOAcceptableComputerPlayerExplorerUnitScreener(EEComputerPlayer *player)
        : EEAIFOCurrentlyBuildableUnitScreener(player) {}
    virtual ~EEAIFOAcceptableComputerPlayerExplorerUnitScreener() {}
    virtual bool FUN_0042d99d(EEUnitClass *unitClass) const;    // ee:0042db66
};

class EECPExplorationManager {
public:
    // (our names) where a scout goes
#ifdef PORT
    enum { kOnLand, kAtSea, kInAir, kInSpace };
#else
    enum { kOnLand, kAtSea, kInAir };
#endif

    EECPExplorationManager(EEComputerPlayer *player);
    virtual ~EECPExplorationManager();
    virtual bool FUN_0047af54(U32 unit);                            // whether a unit is one, by its ID
    virtual S32 FUN_0047afa9(U32 major, U32 minor, FSFile &file);   // loads it
    virtual S32 FUN_0047b157(U32 major, U32 minor);                 // after loading everything
    virtual S32 FUN_0047b257(U32 major, U32 minor, FSFile &file);   // saves it
    virtual void FUN_0047b395(U32 time);                            // its update, every 30 s

    void FUN_0047ac74(S32 where);                                   // asks for the fastest that can be made
    void FUN_0047b072(std::vector<EEReplacedUnit> &units);          // units become others
    void FUN_0047b2f9(EEComplexUnit *unit, bool isKilled);          // one is gone

    std::vector<U32> mScouts;                           // 4    their IDs (our name)
    std::vector<EECPPersonnelRequest *> mRequests;      // 14   for more (our name)
    EEComputerPlayer *mPlayer;                          // 24
    U32 mNextUpdate;                                    // 28   (our name)
    bool mUnknown2c;                                    // 2c   only saved
    bool mIsActive;                                     // 2d   it has chosen the task
};

ASSERT_SIZE(EECPExplorationManager, 0x30);

#endif
