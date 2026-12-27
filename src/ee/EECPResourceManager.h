// EECPResourceManager: which citizen of a computer player gathers what: how many
// each resource is to have, by what the player lacks, and where they go.
// docs/COMPUTERPLAYER.md, "Economy".
#ifndef EE_EECPRESOURCEMANAGER_H
#define EE_EECPRESOURCEMANAGER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UString.h"

#include <deque>
#include <vector>

class EEComplexUnit;
class EECPCivilizationManager;
class EETechTreeNode;
class EEUnit;
class FSFile;
struct EEReplacedUnit;

const U32 kResourceCount = 7;           // from 2, kFood; 0 stands for none

class EECPResourceManager {
public:
    EECPResourceManager(EECPCivilizationManager *civilization);
    virtual ~EECPResourceManager();

    // The first group finds work for those left over, whatever is short
    void FUN_0048a1ae(std::deque<EEComplexUnit *> &idle);   // citizens
    void FUN_0048a2b9(std::deque<EEComplexUnit *> &idle);   // fishing boats
    void FUN_0048a382(std::vector<EEComplexUnit *> &citizens, EEUnit *resource);   // sends them there by ship
    void FUN_0048a4ec(EEComplexUnit *unit, U32 resource);   // one more gathers it
    void FUN_0048a554();                            // gives the idle ones work
    void FUN_0048b2d5(EEComplexUnit *citizen);      // a citizen is gone: it needs what another costs
    void FUN_0048b344(EEComplexUnit *unit);         // one does nothing now
    bool FUN_0048b367(EEComplexUnit *unit);         // has a settlement built, if a citizen has far to go
    void FUN_0048b662(EEComplexUnit *unit);         // one doesn't gather any more
    void FUN_0048b6e8(S32 resource, U32 amount);    // the player has more of a resource
    void FUN_0048b705();                            // finds the idle ones again
    void FUN_0048b778();                            // makes mForests, mAnimals and mFish
    void FUN_0048b9e9(EETechTreeNode *technology, S32 count);       // it needs what so many of one cost
    // up to so many animals to hunt near its town
    void FUN_0048ba3b(U32 count, bool isNear, std::vector<EEUnit *> &animals);
    // food to pick, for a citizen or for one at its start
    EEUnit *FUN_0048bba8(bool hasDropOff, bool isNear, EEUnit *citizen);
    EEUnit *FUN_0048bd93(EEUnit *dock);             // the best fish for a dock
    void FUN_0048bf4f(U32 count, std::vector<EEUnit *> &farms);     // up to so many farms not built yet
    void FUN_0048bfd0(U32 count, std::vector<EEUnit *> &farms);     // up to so many that nobody works on
    EEUnit *FUN_0048c060(S32 count, EEUnit *citizen);               // a tree for so many
    EEUnit *FUN_0048c204(U32 resource, EEUnit *citizen, bool isFarthest);   // stone, gold or iron
    EEComplexUnit *FUN_0048c424(EEUnit *unit);      // the nearest of its docks
    EEComplexUnit *FUN_0048c4d0(EEUnit *unit);      // the nearest of its settlements and town centres
    void FUN_0048c595(S32 resource, U32 amount);    // it's to have paid as much
    S32 FUN_0048c5b2(U32 major, U32 minor, FSFile &file);           // loads it
    bool FUN_0048c748(U32 resource);                // whether a settlement is to be built already
    void FUN_0048c75b();                            // the resources have changed
    void FUN_0048c760(std::vector<EEReplacedUnit> &units);          // units become others
    void FUN_0048c81c(EEComplexUnit *unit, EEUnit *resource, EEComplexUnit *storage);   // sends it there
    void FUN_0048c95a();                            // forgets how many it wants
    S32 FUN_0048c977(U32 major, U32 minor);         // after loading everything
    S32 FUN_0048ca54(U32 major, U32 minor, FSFile &file);           // saves it
    bool FUN_0048cc10(std::vector<EEComplexUnit *> &citizens, EEComplexUnit *transport, EEUnit *resource);
    void FUN_0048ce8f(EEComplexUnit *transport);    // one that carries citizens is attacked
    void FUN_0048d050(EETechTreeNode *technology, S32 count);       // it doesn't need that any more
    bool FUN_0048d0a2();                            // chooses mWanted: whether it's another
    void FUN_0048d263(U32 time);                    // plays

    std::vector<U32> mStorages[kResourceCount];     // 4    the classes to store it at; nothing uses them
    std::vector<U16> mForests;                      // 74   numbers of path areas, nearest first
    std::vector<EEComplexUnit *> mAnimals;                 // 84   those to hunt; both with a reference
    std::vector<EEUnit *> mFish;                    // 94
    std::deque<EEComplexUnit *> mGatherers[kResourceCount];     // a4   for each, with a reference; 0 the idle
    EECPCivilizationManager *mCivilization;         // 130
    S32 mNeeded[kResourceCount];                    // 134  what it has asked for and not gathered yet
    U32 mWanted[kResourceCount];                    // 150  how many are to gather it
    U32 mBoatTime;                                  // 16c  when it may ask for a fishing boat again
    U32 mUnknown170;                                // 170
    U32 mBalanceTime;                               // 174
    U32 mGatherTime;                                // 178
    U32 mCleanTime;                                 // 17c
    bool mUnknown180[kResourceCount];               // 180
    bool mHasStarted;                               // 187
    bool mIsActive;                     // 188  it has chosen the task
    unsigned char mUnknown189[3];

    static const UString DAT_008cf698;            // the names of what it saves
};

ASSERT_SIZE(EECPResourceManager, 0x18c);

#endif
