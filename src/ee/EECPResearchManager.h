// EECPResearchManager: what a computer player researches: what its epochs
// need, what others ask it for and, from time to time, something of its own
// choice. "EECPResearchManager" by its messages; docs/COMPUTERPLAYER.md.
#ifndef EE_EECPRESEARCHMANAGER_H
#define EE_EECPRESEARCHMANAGER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "EETechTree.h"

#include <map>
#include <vector>

class EECPCivilizationManager;
class EEComputerPlayer;
class FSFile;

class EECPResearchManager {
public:
    // (our name) one that it chose by itself: how many had been chosen by then, and it
    typedef std::pair<U32, S32> Chosen;

    EECPResearchManager(EECPCivilizationManager *civilization);
    virtual ~EECPResearchManager();

    void FUN_004858d9();                            // chooses one that it can pay
    void FUN_00485c17();                            // makes mCandidates anew
    bool FUN_00485c8f(EETechTreeNode *node, S32 &cost);     // whether only the resources are missing, and how many
    S32 FUN_00485d95(U32 major, U32 minor, FSFile &file);   // loads it
    bool FUN_00485ef7();                            // whether it is to research one of a later epoch
    void FUN_00485f32(S32 unitClass);               // researches what makes a unit class
    void FUN_00485f57(S32 technology);              // researches one, or first builds where
    void FUN_004860d6(U32 count);                   // researches so many, for the next epoch to be possible
#ifdef PORT
    bool MayBePlaced(S32 building);                 // (our name)
#endif
    void FUN_00486511();                            // others in place of those that can't be researched
    S32 FUN_004865bc(U32 major, U32 minor);         // after loading everything
    bool FUN_004865d3(S32 technology);              // begins it: whether it does
    S32 FUN_00486808(U32 major, U32 minor, FSFile &file);           // saves it
    void SetNextRandomResearchTime(U32 time);       // 00486924
    void FUN_00486977(S32 technology);              // the player has a technology
    bool FUN_004869b1(S32 technology);              // whether it's one to be researched in a building
    void Update(U32 time);                          // 00486a74
    void FUN_00486b90(S32 technology);              // notes that it chose one

    std::vector<S32> mCandidates;                   // 4    what it can choose from
    std::vector<S32> mToResearch[kEpochRoom];      // 14   by epoch
    std::vector<Chosen> mChosen;                    // f4   the last five, the latest first
    EECPCivilizationManager *mCivilization;         // 104
    EEComputerPlayer *mPlayer;                      // 108
    EETechTree *mTechTree;                          // 10c
    U32 mNextTime;                                  // 110  when it chooses the next one
    S32 mEpoch;                                     // 114  of mCandidates; -1 before
    bool mHasStarted;                               // 118
    bool mIsFirst;                                  // 119  its player is the first computer player
    bool mIsActive;                                 // 11a  it has chosen the task
    unsigned char mUnknown11b;

    static const UString DAT_008cf660;            // the names of what it saves
};

ASSERT_SIZE(EECPResearchManager, 0x11c);

#endif
