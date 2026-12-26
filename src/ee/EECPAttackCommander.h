// EECPAttackCommander: the groups that a computer player attacks with. It isn't
// decompiled yet: this is only what units need of it.
#ifndef EE_EECPATTACKCOMMANDER_H
#define EE_EECPATTACKCOMMANDER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/U2DPoint.h"

#include <deque>
#include <vector>

class EECPAGTask;
class EECPASGTransport;
class EECPAttackSubGroup;
class EECPAttackSubGroupUnit;
class EEComplexUnit;
class EECPIntelligence;
class EECPPersonnel;
class EECPPersonnelRequest;
class EEComputerPlayer;
class EEUnit;
struct EEReplacedUnit;

// Groups that go together (EECPAttackGroup, as its RTTI has it).
class EECPAttackGroup {
public:
    virtual ~EECPAttackGroup();

    U32 FUN_0040dd91() const { return mSubGroups.size(); }

    std::vector<EECPAttackSubGroup *> mSubGroups;       // 4
    unsigned char mUnknown14[0x54];
    U16 mUnknown68;                     // 68   0 when others may take its units
};

// EECPAttackSubGroup::mState, two of them (our names)
const S32 kGroupState2006 = 2006;
const S32 kGroupState8001 = 8001;

// A group of a group: its members (EECPAttackSubGroup, as its RTTI has it).
class EECPAttackSubGroup {
public:
    virtual ~EECPAttackSubGroup();
    virtual void Slot4();               // slots that aren't decompiled yet
    virtual void Slot8();
    virtual void SlotC();
    virtual void Slot10();
    virtual void Slot14(const EECPAGTask &task);    // it gets a task

    EECPAttackSubGroupUnit *FUN_0045c44b(EEComplexUnit *unit);      // what it has for a unit, or NULL

    unsigned char mUnknown4[0x108];
    U32 mArea;                          // 10c  where it goes (our names)
    unsigned char mUnknown110[8];
    EEComplexUnit *mTarget;             // 118
    unsigned char mUnknown11c[0x10];
    bool mIsOrdered;                    // 12c  until what it does is called off
    unsigned char mUnknown12d[0x5f];
    EECPAttackGroup *mGroup;            // 18c
    unsigned char mUnknown190[0x40];
    S32 mState;                         // 1d0
    S32 mUnknown1d4;                    // 1d4
    S32 mUnknown1d8;                    // 1d8
};

// One that goes over land (its RTTI's name).
class EECPASGLand : public EECPAttackSubGroup {
public:
    unsigned char mUnknown1dc[0x34];
    U2DPoint<S32> mWhere;               // 210  (our name)
    unsigned char mUnknown218[0x24];
    EECPASGTransport *mTransport;       // 23c  the group that takes it across, or NULL (our name)
};

// Those that take others across: by air (their RTTI's names).
class EECPASGTransport : public EECPAttackSubGroup {
};

class EECPASGAirTransport : public EECPASGTransport {
};

// (our name) which parts of its groups can take a task about a wonder
struct EECPWonderScreen {
    EECPWonderScreen()
    {
        mIsNearWater = false;
        mUnknown0 = false;
    }
    bool FUN_00473b26(EECPAttackSubGroup *group);

    bool mUnknown0;                     // 0
    bool mIsNearWater;                  // 1    the wonder's town is near water
};

class EECPAttackCommander {
public:
    EECPAttackCommander(EEComputerPlayer *player, EECPPersonnel *personnel, EECPIntelligence *intelligence);
    virtual ~EECPAttackCommander();

    bool FUN_00450dc2(EECPPersonnelRequest *request, EEComplexUnit *unit);
    void FUN_004510f2(EEPlayer *, S32);
    void FUN_004511ce();
    EECPAttackSubGroup *FUN_0045125d(EEComplexUnit *unit);          // the group that a unit is in, or NULL
    void FUN_00451334(std::vector<EEComplexUnit *> &units);
    bool FUN_00451391(EEComplexUnit *unit);
    void FUN_004514a5();
    void FUN_004514de(std::vector<EEReplacedUnit> &units);
    void FUN_00451557(U32 request);
    bool FUN_00451684(EEUnit *unit);                                // a unit leaves its group
    void FUN_004516c6(U32 time);                                    // its update
    void FUN_00450f36(const EECPAGTask &task, S32 kind);            // a new group for a task
    // adds the parts of its groups that can take another task now
    void FUN_004738d6(std::vector<EECPAttackSubGroup *> &groups, EECPWonderScreen &screen);

    // (our name)
    EECPAttackGroup *GetGroup(U32 group) { return group < mGroups.size() ? mGroups[group] : NULL; }

    std::deque<EECPAttackGroup *> mGroups;      // 4
    unsigned char mUnknown18[0x24];
};

ASSERT_SIZE(EECPAttackCommander, 0x3c);

#endif
