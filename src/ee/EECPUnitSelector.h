// EECPUnitSelector: chooses of what a computer player's group of soldiers is
// to be: how many, how many of them fly, are at sea or on land, and which
// classes, by what the enemy has. "EECPUnitSelector" by its RTTI; described in
// docs/COMPUTERPLAYER.md.
#ifndef EE_EECPUNITSELECTOR_H
#define EE_EECPUNITSELECTOR_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"

#include <map>
#include <vector>

class EEAIFOPAvailablePersonnelGatherer;
class EEComplexUnit;
class EEComputerPlayer;
class EECPUnitRequirement;
class EECPUnitSelectionGroup;
class EEUnitClass;

// Which units a new group can take from others.
class EEAIFOGatherUnits {
public:
    virtual ~EEAIFOGatherUnits() {}
    virtual bool FUN_00495a59(EEComplexUnit *unit) const = 0;
};

// Those that defend, and have nothing to do.
class EECPUSGatherUnitsFromDefendingGroups : public EEAIFOGatherUnits {
public:
    EECPUSGatherUnitsFromDefendingGroups(EEComputerPlayer *player, bool forAttack, bool forDefense)
        : mPlayer(player), mForAttack(forAttack), mForDefense(forDefense)
    {
    }
    virtual bool FUN_00495a59(EEComplexUnit *unit) const;

    EEComputerPlayer *mPlayer;          // 4
    bool mForAttack;                    // 8    only what can attack
    bool mForDefense;                   // 9    only what can defend
};

class EECPUnitSelector {
public:
    typedef std::map<U32, std::vector<U32> *> Classes;      // by their mField_224 (our name)

    EECPUnitSelector(EEComputerPlayer *player);
    virtual ~EECPUnitSelector();

    void FUN_00494f0d(EECPUnitSelectionGroup *group);       // chooses: all of it

private:
    // these find what is asked for, by the kind of the requirement
    void FUN_004929ab(EECPUnitSelectionGroup *group, EECPUnitRequirement *wanted);  // specified
    void FUN_00492bae(EECPUnitSelectionGroup *group, EECPUnitRequirement *wanted);  // the most numerous
    void FUN_0049352a(EECPUnitSelectionGroup *group, EECPUnitRequirement *wanted);  // what counters the enemy's
    void FUN_0049400d(EECPUnitSelectionGroup *group, EECPUnitRequirement *wanted);  // special
    void FUN_00492faa(EECPUnitSelectionGroup *group);       // fills it up with favourites
    void FUN_00493494(EECPUnitSelectionGroup *group);       // all requirements
    void FUN_00494b46(EECPUnitSelectionGroup *group);       // what can't be made is made up for elsewhere
    // the classes there are for soldiers, by where they go
    void FUN_00494d39(EECPUnitSelectionGroup *group, std::vector<U32> &air, std::vector<U32> &naval,
                      std::vector<U32> &land);
#ifdef PORT
    void GatherSpaceClasses(EECPUnitSelectionGroup *group, std::vector<U32> &space);        // (our name)
#endif
    void FUN_00494e6c(EECPUnitSelectionGroup *group);       // lets go of the lists
    void FUN_00494ebf(Classes &classes);
    void FUN_00495033(EECPUnitSelectionGroup *group);       // the shares of air, sea and land
#ifdef PORT
    void ChooseConquestShares(EECPUnitSelectionGroup *group);           // the same in The Art of Conquest
    float ShareOfShips(EECPUnitSelectionGroup *group, bool isInSpace);
    float ShareOfAircraft(EECPUnitSelectionGroup *group);
#endif
    void FUN_00495569(EECPUnitSelectionGroup *group);       // the size
    void FUN_00495935(EECPUnitSelectionGroup *group);       // what it can take from groups that defend
    void FUN_00495adb(EECPUnitSelectionGroup *group);       // what there is
    // adds to the weights of the kinds that counter a class
    void FUN_00495b40(EEUnitClass *unitClass, std::map<U32, S32> &weights, Classes &classes);
    void FUN_00495c89(EECPUnitSelectionGroup *group);       // counts both players' units anew
    bool FUN_00495cec(U32 unitClass, Classes &classes);     // whether a class is among them
    // whether one of the class is free, and can still be made
    bool FUN_00495d5b(U32 unitClass, EEAIFOPAvailablePersonnelGatherer &units);
    void FUN_00495dbc(Classes &classes);                    // leaves the newest of each kind
    U32 FUN_00496002(U32 family, Classes &classes);         // any class of a kind, 0 without
    U32 FUN_00496056(S32 classType, Classes &classes);      // of a type of class
    void FUN_00496134(EECPUnitSelectionGroup *group);       // drops the classes that aren't fit for it

    EEComputerPlayer *mPlayer;          // 4
};

ASSERT_SIZE(EECPUnitSelector, 0x8);

#endif
