// EEGraphicalGoal: a mark on the map for where a unit goes: a flag, or a line
// from one place to the next. EEGraphicalGoalManager has those of all players;
// they are effects (docs/GRAPHICS.md). Each player sees his own.
#ifndef EE_EEGRAPHICALGOAL_H
#define EE_EEGRAPHICALGOAL_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/GE3DPoint.h"

#include <map>
#include <vector>

// The names are ours, by what EEGraphicalGoalManager::FUN_004fcdf9 shows with them
enum {
    kGoalLine = 0,                                  // from place to place; the others are flags at one
    kGoalKindCount = 6
};

class FSFile;
class EEGraphicalGoal {
public:
    EEGraphicalGoal(U32 kind, U32 player);
    virtual ~EEGraphicalGoal();

    void FUN_004fcc1a();                            // ends its effect
    void FUN_004fcc29();                            // tells its effect where it is, if that has changed

    void SetFrom(const GE3DPoint &from) { mFrom = from; mHasMoved = true; }     // these two are our names
    void SetTo(const GE3DPoint &to) { mTo = to; mHasMoved = true; }

private:
    GE3DPoint mFrom;                                // 4
    GE3DPoint mTo;                                  // 10
    U32 mEffect;                                    // 1c its number in EEEffectManager
    U32 mKind;                                      // 20
    bool mHasMoved;                                 // 24 (our name)
};

ASSERT_SIZE(EEGraphicalGoal, 0x28);

class EEGraphicalGoalManager {
public:
    typedef std::map<U32, std::vector<EEGraphicalGoal> > Kinds;     // these two are our names
    typedef std::map<U32, Kinds> Players;

    EEGraphicalGoalManager();
    virtual ~EEGraphicalGoalManager();

    S32 FUN_004e2e19(U32 major, U32 minor, FSFile *file);   // to load them: there is nothing to load
    S32 FUN_00628e89(U32 major, U32 minor);       // after loading everything
    void FUN_004fcd9c(U32 player, U32 index, U32 kind);     // makes one of a kind, if there aren't more than index
    void FUN_004fcdf9(U32 player);                  // those of the units he has selected
    void FUN_004fd659(U32 player, U32 count, U32 kind);     // ends those of a kind after so many
    void FUN_004fd6c5();                            // a tick

    std::vector<EEGraphicalGoal> &FUN_004fe020(U32 player, U32 kind) { return mGoals[player][kind]; }
    U32 FUN_004fe03c(U32 player, U32 kind) { return FUN_004fe020(player, kind).size(); }

private:
    Players mGoals;                                 // 4

    static const float DAT_0082c238;                // how far the flags of one place are from each other
    static const float DAT_0082c23c;                // and how high above the ground
};

ASSERT_SIZE(EEGraphicalGoalManager, 0x10);

#endif
