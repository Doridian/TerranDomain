// EECPAttackGroup: units of a computer player that were gathered for a task
// (EECPAGTask): an attack, or the defence of a place. They go in parts, those
// that go the same way together (EECPAttackSubGroup). The name is its RTTI's.
#ifndef EE_EECPATTACKGROUP_H
#define EE_EECPATTACKGROUP_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "EECPAGOrder.h"
#include "EECPAGTask.h"

#include <deque>
#include <vector>

class EECPAttackCommander;
#ifdef PORT
class EECPASGLand;
#endif
class EECPASGTransport;
class EECPAttackSubGroup;
class EECPCombatStrategy;
class EECPPersonnelRequest;
class EECPUnitSelectionGroup;
class EEComplexUnit;
class EEPlayer;
class EEUnit;
class EEUnitClass;
class FSFile;
struct EECPCountScreen;
struct EECPDefenseScreen;
struct EECPGroupScreen;
struct EECPWonderScreen;

class EECPAttackGroup {
public:
    EECPAttackGroup(EECPAttackCommander *commander);
    virtual ~EECPAttackGroup();
    virtual S32 FUN_00455a2f(U32 major, U32 minor, FSFile &file);   // loads it
    virtual void FUN_00456154();                                    // counts everything anew
    virtual S32 FUN_004563d1(U32 major, U32 minor);                 // after loading everything
    virtual S32 FUN_00456d76(U32 major, U32 minor, FSFile &file);   // saves it

    U32 FUN_0040dd91() const { return mSubGroups.size(); }
    bool FUN_004518a2() const { return mIsDone || mSubGroups.empty(); }     // whether it can go

    bool FUN_00453cf1(EEComplexUnit *from, EEComplexUnit *unit);  // whether one of it that's near takes a unit
    bool FUN_00453e10(EEComplexUnit *unit);                 // takes a unit to guard its continent
    void FUN_00454b90(EEPlayer *player, bool isGone);       // a player is no more, or no enemy any more
    EECPAttackSubGroup *FUN_00455834(EEComplexUnit *unit);  // the one that a unit is in, or NULL
    S32 FUN_0045587e(EEComplexUnit *unit, std::vector<EECPAttackSubGroup *> &groups);   // all that a unit is in
    void FUN_004558cd(std::vector<EEComplexUnit *> &units); // adds those that can leave it
    EECPAttackSubGroup *FUN_00455944(U32 number);           // one by its number, or NULL
    bool FUN_00455a16(EEComplexUnit *unit);                 // whether a unit guards with it
    void FUN_00456077(const EECPCombatStrategy &strategy, const std::vector<U32> &units);  // finds its units
    bool FUN_0045636d(EEUnit *unit);                        // the same as FUN_004570e5
    bool FUN_004570a3(EEComplexUnit *old, EEComplexUnit *unit);     // a unit became another
    bool FUN_004570e5(EEUnit *unit);                        // a unit leaves it; whether it was in it
    void FUN_0045717d(U32 time);                            // its update
    // new tasks for a subgroup whose own is done: aircraft, those on land, ships
    void FUN_004543bc(EECPAttackSubGroup *group);
    void FUN_00454485(EECPAttackSubGroup *group);
    void FUN_0045462a(EECPAttackSubGroup *group);
    void FUN_004564fb(EECPAttackSubGroup *group);           // the one of these that's right for it
    bool FUN_00454c08(EECPAttackSubGroup *group, EECPAttackSubGroup *other);    // the other's units go to it
    void FUN_00454c70(const EECPUnitSelectionGroup &units, std::vector<EECPAttackSubGroup *> &groups);  // makes them
    void FUN_00455251(const EECPUnitSelectionGroup &units);     // makes its subgroups
    void FUN_00455790(EECPAttackSubGroup *group);           // one of it is given up
    void FUN_0045590b(std::vector<EECPILocation> &places);  // where its enemy is
    S32 FUN_00455986(EEUnitClass *unitClass);               // the kind of subgroup for units of a class
    void FUN_006048ab(std::vector<EECPILocation> &places);  // does nothing
    void FUN_00455c90(EECPAttackSubGroup *group);           // its orders are void
    // where one goes next, from a place; false for nowhere
    bool FUN_00455d09(EECPAttackSubGroup *group, const EECPILocation &from, EECPILocation &place);
    bool FUN_00455ecf(EECPAttackSubGroup *group, const EECPILocation &from, EECPILocation &place);
    bool FUN_00456069(EECPAttackSubGroup *group, const EECPILocation &from, EECPILocation &place);  // never any
    bool FUN_004562c0(EECPAGOrder *order, U32 time);
    void FUN_00456379(EECPAGOrder *order);                  // kOrderLoseUnit
    EECPASGTransport *FUN_0045656e(EECPAttackSubGroup *group);  // asks for transports for it
#ifdef PORT
    EECPASGTransport *MakeSpaceTransport(EECPASGLand *land, S32 needed);    // the same in space
#endif
    void FUN_00456e92(EECPAttackSubGroup *group);           // kOrderSplit
    void FUN_0045720d(EECPUnitSelectionGroup &units);       // improves the classes of its units
    // these add those of it that fit
    void FUN_00473a06(std::vector<EECPAttackSubGroup *> &groups, EECPCountScreen &screen);
    void FUN_00473a8c(std::vector<EECPAttackSubGroup *> &groups, EECPGroupScreen &screen);
    void FUN_00473ad9(std::vector<EECPAttackSubGroup *> &groups, EECPWonderScreen &screen);
    void FUN_004792ed(std::vector<EECPAttackSubGroup *> &groups, EECPDefenseScreen &screen);

    EEPlayer *FUN_00461319() const { return (EEPlayer *)EEWorld::DAT_00918300.mPlayers[mTask.GetPlayerNumber()]; }     // whom it attacks

    std::vector<EECPAttackSubGroup *> mSubGroups;       // 4
    std::deque<EECPAGOrder> mOrders;                    // 14   for its next update (our name)
    EECPAGTask mTask;                                   // 28   (our name)
    EECPAttackCommander *mCommander;                    // 5c
    U32 mNumber;                                        // 60   (our name)
    S32 mUnknown64;                                     // 64
    U16 mContinent;                                     // 68   the one that it guards, 0 for a group with a task (our name)
    bool mIsDone;                                       // 6a   (our name)
};

ASSERT_SIZE(EECPAttackGroup, 0x6c);

#endif
