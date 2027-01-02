// A computer player's groups in space: ships, transports and fighters (names by RTTI).
#ifndef AOC_EECPASGSPACE_H
#define AOC_EECPASGSPACE_H

#include "../ee/EECPAttackSubGroup.h"
#include "../ee/EECPAttackSubGroupUnit.h"

// What ships in space do otherwise than those at sea (our name). The Art of Conquest has EECPASGSpaceship for it, a
// class next to EECPASGSea with copies of all of its other functions.
template <class Base> class SpaceGroup : public Base {
public:
    SpaceGroup(EECPAttackGroup *group, S32 kind) : Base(group, kind) {}
    virtual void FUN_0045bfc9(std::vector<EEComplexUnit *> &units);                 // aoc:0044f236
    virtual bool FUN_0045c8ba(const EECPILocation &place);                          // aoc:0044f5b7
    virtual bool FUN_0045eb9b(const EECPAGTask &task);                              // aoc:0044fabf
    virtual bool FUN_0045bd56();                                                    // aoc:0044f153
    virtual bool FUN_0045ccc3() { return false; }
    virtual void Slot178(const U2DPoint<S32> &from, const U2DPoint<S32> &to);       // aoc:0044fafa
};

// Capital ships, corvettes and carriers
class EECPASGSpaceship : public SpaceGroup<EECPASGSea> {
public:
    EECPASGSpaceship(EECPAttackGroup *group, S32 kind) : SpaceGroup<EECPASGSea>(group, kind) {}
};

class EECPASGSpaceTransport : public SpaceGroup<EECPASGSeaTransport> {
public:
    EECPASGSpaceTransport(EECPAttackGroup *group, S32 kind) : SpaceGroup<EECPASGSeaTransport>(group, kind) {}
};

// Fighters: they take off and land as planes do
class EECPASGSpaceFighter : public EECPASGSpaceship {
public:
    EECPASGSpaceFighter(EECPAttackGroup *group, S32 kind) : EECPASGSpaceship(group, kind) {}
    virtual void FUN_00459ca3(EECPAttackSubGroupUnit *unit, EEComplexUnit *target, const U2DPoint<S32> &from);  // aoc:0044fda4
    virtual void FUN_0045b4fb();                                                    // aoc:00441d2f
    virtual bool FUN_0045cbea(EEComplexUnit *unit, EEUnitGoal *goal, bool isBefore, U32 state);     // aoc:00442220
    virtual void FUN_0045e6d1(U32 state, U32 time);                                 // aoc:004500d8
    virtual void FUN_0045d53b(const EECPILocation &place);                          // aoc:00450433
    virtual void FUN_0045d55b(EECPAttackSubGroupUnit *unit, const EECPILocation &place, bool isForced);     // aoc:0045072c
    virtual void FUN_0045cc81();                                                    // aoc:004423d4
    virtual void FUN_0045eb89(U32 time);                                            // aoc:0045019d

private:
    void Go(EECPAttackSubGroupUnit *unit, const GE2DPoint &point, bool isForced);   // (our names)
    void GoToTask(U32 time);                                                        // aoc:00441ef8
    void TakeNewUnits();                                                            // aoc:0044fffb
};

// What is in space, fighters included
class EECPASGUSpace : public EECPAttackSubGroupUnit {
public:
    EECPASGUSpace(EEComplexUnit *unit, EECPAttackSubGroup *group);
    EECPASGUSpace(EECPAttackSubGroup *group);
    virtual void FUN_004637de(U32 time);                                            // aoc:0040d294
};

// A carrier, which attacks by its fighters
class EECPASGUSpaceCarrier : public EECPAttackSubGroupUnit {
public:
    EECPASGUSpaceCarrier(EEComplexUnit *unit, EECPAttackSubGroup *group);
    EECPASGUSpaceCarrier(EECPAttackSubGroup *group);
    virtual bool FUN_0046286f();                                                    // aoc:0040d43f
};

// (our names)
inline bool IsSpaceGroup(S32 kind) { return kind >= kSubGroupSpace && kind <= kSubGroupSpaceFighter; }
EECPAttackSubGroup *MakeSpaceGroup(EECPAttackGroup *group, S32 kind);               // NULL if the kind is none of these

#endif
