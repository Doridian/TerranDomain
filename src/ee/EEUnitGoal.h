// EEUnitGoal: what a unit is told to do, an order: go there, attack that. A
// unit has a queue of them (EEGoalQueueContainer). The kinds are the EEUG*
// classes, which the state scripts work with (docs/UNITAI.md).
// "Units\EEUnitGoal.cpp".
#ifndef EE_EEUNITGOAL_H
#define EE_EEUNITGOAL_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/ErrorSystem.h"
#include "../lle/UString.h"
#include "UnitAIWords.h"

#include <stdio.h>

class EEComplexUnit;
class EEUnit;
class FSFile;
class GE3DPoint;
class UWideString;

// The kinds, in the order of the factory's switch.
enum EEUnitGoalKind {
    kGoalLocation = 1,
    kGoalAttackUnit,
    kGoalAttackGround,
    kGoalBuildRepair,
    kGoalGather = 6,
    kGoalLoadTransport,
    kGoalUnloadTransport,
    kGoalPatrol,
    kGoalExplore,
    kGoalCastCalamity,
    kGoalLoadGarrison,
    kGoalHealUnit = 15
};

class EEUnitGoal {
public:
    EEUnitGoal(unsigned char kind, bool unknown1c);
    virtual ~EEUnitGoal() {}
    virtual void FUN_00614060(EEComplexUnit *unit) {}               // one more unit has the same goal
    virtual void FUN_006283f8(EEComplexUnit *unit, GE3DPoint &location);    // where the unit has to go for it
    virtual bool FUN_004c207b(S32 *state) { return mUnknown4; }     // whether to; if not, perhaps a state instead
    virtual EEUnitGoal *FUN_0060a9cf() = 0;                         // a copy
    virtual void DumpOOSInformation(FILE *file);
    virtual S32 FUN_0060aa2a();                                    // its share of a checksum
    virtual void FUN_0060aa52(UWideString &text) {}                 // adds what it is, for a log
    virtual void FUN_0060aaa1(UWideString &text) {}                 // the same for a person
    virtual bool Slot24() { return false; }
    virtual void FUN_0060aaf0(GE3DPoint &location) = 0;             // where it is
    virtual S32 FUN_006285bf();                                     // 3
    virtual S32 FUN_004c2099() { return kStateInvalid; }               // the state it starts with
    virtual U32 FUN_004c2081() { return mUnknownc; }
    virtual U32 FUN_004a8a2c() { return mUnknown10; }
    virtual void FUN_0060b380(EEComplexUnit *unit) {}               // it's now in the unit's queue
    virtual void FUN_0060ab08(EEComplexUnit *unit) {}               // the unit is in a new state of its script
    virtual S32 FUN_006285c3(U32 major, U32 minor, FSFile &file);   // loads it
    virtual void FUN_00611065(EEComplexUnit *unit) {}
    virtual void FUN_0060cace(EEComplexUnit *unit) {}
    virtual S32 FUN_0060b3ee(U32 major, U32 minor) { return keseOK; }   // after loading everything
    virtual void FUN_00628690(EEComplexUnit *unit);                 // starts it
    virtual S32 FUN_006286af(U32 major, U32 minor, FSFile &file);   // saves it
    virtual void FUN_004c2085(U32 value) { mUnknown18 = value; }
    virtual void FUN_004c208f(U32 value) { mUnknownc = value; }
    virtual bool FUN_0062871e(EEComplexUnit *unit, U32 trigger);    // whether a trigger of the script is so
    virtual void Slot68(EEComplexUnit *unit) {}                     // it leaves the unit's queue
    virtual void FUN_0060b931(EEComplexUnit *unit, EEComplexUnit *other, EEComplexUnit *by) = 0;     // a unit has become another
    virtual bool FUN_004c209f(EEComplexUnit *unit) = 0;             // whether the unit can do it
    virtual void FUN_0060d7a5(EEComplexUnit *unit) {}

    static EEUnitGoal *FUN_0062841c(unsigned char kind);            // an empty one, to load

    static const UString sDataStringID;
    static U32 DAT_009424d8;            // the ids given out

    bool GetUnknown1c() const { return mUnknown1c; }
    void SetUnknown1d(bool unknown1d) { mUnknown1d = unknown1d; }

    bool mUnknown4;                     // 4  true
    unsigned char mKind;                // 5
    U32 mUnknown8;                      // 8  5000
    U32 mUnknownc;                      // c
    U32 mUnknown10;                     // 10  when it was made
    U32 mUnknown14;                     // 14  its id
    U32 mUnknown18;                     // 18
    bool mUnknown1c;                    // 1c
    bool mUnknown1d;                    // 1d
};

ASSERT_SIZE(EEUnitGoal, 0x20);

#endif
