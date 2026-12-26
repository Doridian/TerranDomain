// EECPAttackSubGroup: soldiers of a computer player that go together: those of
// a group that go the same way, on land, at sea or in the air. A state machine
// with a task (EECPAGTask); what it knows of each unit is an
// EECPAttackSubGroupUnit. The names are the RTTI's. It isn't decompiled yet:
// this is what its groups and commanders need. The virtual functions' names
// are their places; one without a comment may have arguments.
#ifndef EE_EECPATTACKSUBGROUP_H
#define EE_EECPATTACKSUBGROUP_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/U2DPoint.h"
#include "../lle/U2DRectangle.h"
#include "../lle/UReferenceCounter.h"
#include "EECPAGTask.h"
#include "EECPILocation.h"

#include <deque>
#include <vector>

class EECPAttackFormation;
class EECPAttackGroup;
class EECPAttackSubGroupUnit;
class EECPASGLand;
class EECPASGTransport;
class EECPPersonnelRequest;
class EEComplexUnit;
class EEComputerPlayer;
class EEPlayer;
class FSFile;

// EECPAttackSubGroup::mKind (our names)
enum {
    kSubGroupLand = 0,
    kSubGroupSea = 1,
    kSubGroupAir = 2,
    kSubGroupSeaTransport = 3,
    kSubGroupAirTransport = 4,
    kSubGroupHelicopter = 5,
    kSubGroupSubmarine = 6,
    kSubGroupHurricane = 7,             // each of these alone
    kSubGroupAntiMatterStorm = 8,
    kSubGroupNone = 100                 // for units that go in none
};

// EECPAttackSubGroup::mRole
enum {
    kRoleNone = 0,
    kRoleDefense = 1,
    kRoleAttack = 2
};

// EECPAttackSubGroup::mState, two of them (our names)
const S32 kGroupState2006 = 2006;
const S32 kGroupState8001 = 8001;

// (its RTTI's name) numbers about its units: how many of what
class EECPASGStats {
public:
    virtual ~EECPASGStats();

    unsigned char mUnknown4[0x44];
};

class EECPAttackSubGroup : public UReferenceCounter {
public:
    EECPAttackSubGroup(EECPAttackGroup *group, S32 kind);
    virtual ~EECPAttackSubGroup();
    virtual void Slot4(EEComplexUnit *unit);    // it has a unit more
    // asks for its units
    virtual void Slot8(const std::vector<U32> &classes, const std::vector<U32> &units, U16 area, S32 kind);
    virtual void SlotC();
    virtual void Slot10();
    virtual void Slot14(const EECPAGTask &task);    // it gets a task
    virtual void Slot18();
    virtual void Slot1C();
    virtual void Slot20();
    virtual void Slot24(bool);              // its enemy is no more
    virtual void Slot28();
    virtual void Slot2C();
    virtual void Slot30();                  // it's given up
    virtual void Slot34();
    virtual void Slot38();
    virtual void Slot3C();
    virtual bool Slot40(U2DPoint<S32> &tile, bool, bool);    // where it is
    virtual void Slot44();
    virtual void Slot48(EECPILocation &place);  // where it is, to plan from
    virtual void Slot4C();
    virtual void Slot50();
    virtual void Slot54();
    virtual void Slot58();
    virtual bool Slot5C(EECPAttackSubGroup *other, std::vector<EEComplexUnit *> &units);    // gives some to another
    virtual void Slot60();
    virtual void Slot64();
    virtual void Slot68();
    virtual void Slot6C();
    virtual void Slot70();
    virtual void Slot74();
    virtual void Slot78();
    virtual void Slot7C();
    virtual void Slot80();
    virtual void Slot84();
    virtual void Slot88();
    virtual bool Slot8C(EEComplexUnit *unit);    // whether a unit is one of it
    virtual void Slot90();
    virtual void Slot94(std::vector<EEComplexUnit *> &units);    // those that are to leave it
    virtual void Slot98();
    virtual void Slot9C();
    virtual void SlotA0();
    virtual void SlotA4();
    virtual void SlotA8();
    virtual void SlotAC();
    virtual void SlotB0();
    virtual void SlotB4();
    virtual U16 SlotB8();                   // the path area it's in
    virtual void SlotBC();
    virtual void SlotC0();
    virtual void SlotC4();
    virtual bool SlotC8(const EECPILocation &place);    // whether it can go there
    virtual void SlotCC();
    virtual void SlotD0();
    virtual U2DPoint<S32> SlotD4();         // the same, now
    virtual void SlotD8();
    virtual void SlotDC();
    virtual void SlotE0();
    virtual void SlotE4();
    virtual void SlotE8();
    virtual void SlotEC(S32 state, U32 time);    // another state
    virtual bool SlotF0(EECPAGTask &task);    // its task, if it has one
    virtual void SlotF4();
    virtual S32 SlotF8(U32 major, U32 minor, FSFile &file);    // loads it
    virtual void SlotFC();
    virtual void Slot100();
    virtual void Slot104();                 // counts its units
    virtual void Slot108();
    virtual void Slot10C();
    virtual S32 Slot110(U32 major, U32 minor);    // after loading everything
    virtual S32 Slot114(U32 major, U32 minor, FSFile &file);    // saves it
    virtual void Slot118();
    virtual void Slot11C();
    virtual void Slot120();
    virtual void Slot124();
    virtual bool Slot128(EEComplexUnit *old, EEComplexUnit *unit);    // a unit became another
    virtual void Slot12C();
    virtual bool Slot130(EEComplexUnit *unit);    // a unit is gone
    virtual bool Slot134(U32 time);         // whether it can do its task
    virtual void Slot138();
    virtual void Slot13C();
    virtual void Slot140();
    virtual void Slot144();
    virtual void Slot148();
    virtual void Slot14C();
    virtual void Slot150();
    virtual void Slot154();
    virtual void Slot158();
    virtual void Slot15C();
    virtual void Slot160();
    virtual void Slot164();
    virtual void Slot168(U32 time);         // its update
    virtual void Slot16C();
    virtual void Slot170();
    virtual void Slot174();
    virtual void Slot178();
    virtual void Slot17C();
    virtual void Slot180();
    virtual void Slot184();
    virtual void Slot188();
    virtual void Slot18C();
    virtual void Slot190();
    virtual void Slot194();
    virtual void Slot198();
    virtual void Slot19C();
    virtual void Slot1A0();
    virtual void Slot1A4();
    virtual void Slot1A8();
    virtual void Slot1AC();
    virtual void Slot1B0();
    virtual void Slot1B4();
    virtual void Slot1B8();
    virtual void Slot1BC();
    virtual void Slot1C0();
    virtual void Slot1C4();
    virtual void Slot1C8();
    virtual void Slot1CC();
    virtual void Slot1D0();
    virtual void Slot1D4();
    virtual void Slot1D8();

    // (our name) those of a class that it asked for
    struct Wanted {
        unsigned char mUnknown0[0xc];
    };

    U32 FUN_00409870() const { return mUnits.size(); }
    EEComplexUnit *FUN_00409883(U32 index);                         // one of its units, NULL if there's none
    S32 FUN_0045bc8c(EEComplexUnit *unit, std::vector<EECPAttackSubGroup *> &groups);   // adds itself if it has it
    EECPAttackSubGroupUnit *FUN_0045c44b(EEComplexUnit *unit);      // what it has for a unit, or NULL
    void FUN_0045c702(std::vector<EEComplexUnit *> &units);         // adds its units that can leave it

    // (our names)
    S32 GetKind() const { return mKind; }

    unsigned char mUnknown8[0x48];                  // 8    two maps and three vectors
    std::vector<EECPAttackSubGroupUnit *> mUnits;   // 50
    std::deque<Wanted> mUnknown60;                  // 60
    U2DRectangle<S32> mBounds;                      // 74   where its units are (our name)
    EECPASGStats mStats;                            // 84
    EECPILocation mUnknowncc;                       // cc
    EECPILocation mUnknowne4;                       // e4   where it gathers
    EECPAGTask mTask;                               // fc   (our name)
    unsigned char mUnknown130[0x48];                // 130
    U2DPoint<S32> mUnknown178;                      // 178  where it was
    EEComputerPlayer *mPlayer;                      // 180
    EECPAttackFormation *mFormation;                // 184
    EECPPersonnelRequest *mUnknown188;              // 188  the units it asked for
    EECPAttackGroup *mGroup;                        // 18c
    EEComputerPlayer *mUnknown190;                  // 190  the same as mPlayer
    U32 mUnknown194;                                // 194
    S32 mUnknown198;                                // 198
    float mUnknown19c;                              // 19c
    U32 mNumber;                                    // 1a0  its own (our name)
    U32 mUnknown1a4;                                // 1a4
    U32 mNextUpdate;                                // 1a8  (our name)
    U32 mUnknown1ac[4];                             // 1ac
    U32 mUnknown1bc;                                // 1bc
    U32 mUnknown1c0;                                // 1c0
    U32 mUnknown1c4;                                // 1c4
    S32 mUnknown1c8;                                // 1c8
    S32 mUnknown1cc;                                // 1cc
    S32 mState;                                     // 1d0
    S32 mKind;                                      // 1d4  kSubGroupLand and so on
    S32 mRole;                                      // 1d8  kRoleAttack and so on (our name)
    bool mUnknown1dc;                               // 1dc
    bool mUnknown1dd;                               // 1dd
    bool mUnknown1de;                               // 1de
    bool mUnknown1df;                               // 1df
    bool mUnknown1e0;                               // 1e0
    bool mUnknown1e1;                               // 1e1
};

ASSERT_SIZE(EECPAttackSubGroup, 0x1e4);

// These are the names of their RTTI.

// Those that go over land.
class EECPASGLand : public EECPAttackSubGroup {
public:
    EECPASGLand(EECPAttackGroup *group, S32 kind);
    virtual ~EECPASGLand();
    virtual void Slot1DC();
    virtual void Slot1E0();
    virtual void Slot1E4();
    virtual void Slot1E8();
    virtual void Slot1EC();
    virtual void Slot1F0();
    virtual void Slot1F4(S32 &air, S32 &sea, S32 &onlyAir);    // the room it needs in transports
    virtual void Slot1F8();
    virtual void Slot1FC();
    virtual void Slot200();
    virtual void Slot204();
    virtual void Slot208();
    virtual void Slot20C();
    virtual void Slot210();
    virtual void Slot214();
    virtual void Slot218();
    virtual void Slot21C();
    virtual void Slot220();
    virtual void Slot224();
    virtual void Slot228();
    virtual void Slot22C();
    virtual void Slot230();
    virtual void Slot234();
    virtual void Slot238();
    virtual void Slot23C();
    virtual void Slot240();
    virtual void Slot244();
    virtual void Slot248();


    unsigned char mUnknown1e4[0x14];                // 1e4
    U2DPoint<S32> mUnknown1f8;                      // 1f8  the tile of a location
    unsigned char mUnknown200[0x10];                // 200
    U2DPoint<S32> mWhere;                           // 210  the tile of another (our name)
    unsigned char mUnknown218[0xc];                 // 218
    U2DPoint<S32> mEmbark;                          // 224  where it goes aboard, and ashore (our names)
    U2DPoint<S32> mLand;                            // 22c
    unsigned char mUnknown234[8];                   // 234
    EECPASGTransport *mTransport;                   // 23c  the group that takes it across, or NULL (our name)
    S32 mUnknown240;                                // 240
    unsigned char mUnknown244[4];                   // 244
    bool mUnknown248;                               // 248  it gets no transport by air
};

ASSERT_SIZE(EECPASGLand, 0x24c);

// Helicopters.
class EECPASGHelicopter : public EECPASGLand {
public:
    EECPASGHelicopter(EECPAttackGroup *group, S32 kind);
    virtual ~EECPASGHelicopter();
};

// Aircraft.
class EECPASGAir : public EECPAttackSubGroup {
public:
    EECPASGAir(EECPAttackGroup *group, S32 kind);
    virtual ~EECPASGAir();
    virtual void Slot1DC();
    virtual void Slot1E0();
    virtual void Slot1E4();
    // those it can fly to
    virtual void Slot1E8(const std::vector<EECPILocation> &places, std::vector<EECPILocation> &targets);
    virtual void Slot1EC();
    virtual void Slot1F0();
    virtual void Slot1F4();

};

ASSERT_SIZE(EECPASGAir, 0x1e4);

// Ships.
class EECPASGSea : public EECPAttackSubGroup {
public:
    EECPASGSea(EECPAttackGroup *group, S32 kind);
    virtual ~EECPASGSea();
    virtual void Slot1DC();
    virtual void Slot1E0();
};

ASSERT_SIZE(EECPASGSea, 0x1e4);

// Submarines.
class EECPASGSubmarine : public EECPASGSea {
public:
    EECPASGSubmarine(EECPAttackGroup *group, S32 kind);
    virtual ~EECPASGSubmarine();
    virtual void Slot1E4();

    U32 mUnknown1e4;                                // 1e4
};

ASSERT_SIZE(EECPASGSubmarine, 0x1e8);

// What those that take others across have in common.
class EECPASGTransport {
public:
    EECPASGTransport();
    virtual ~EECPASGTransport();
    virtual void TransportSlot4();
    virtual void TransportSlot8();
    virtual void TransportSlotC();
    virtual void TransportSlot10();
    virtual void TransportSlot14();
    virtual void TransportSlot18();
    virtual void TransportSlot1C();
    virtual void TransportSlot20(EECPASGLand *group);       // whom it takes
    virtual void TransportSlot24();

    unsigned char mUnknown4[0xc];                   // 4
};

ASSERT_SIZE(EECPASGTransport, 0x10);

class EECPASGAirTransport : public EECPASGAir, public EECPASGTransport {
public:
    EECPASGAirTransport(EECPAttackGroup *group, S32 kind);
    virtual ~EECPASGAirTransport();
    virtual void Slot1F8();
};

ASSERT_SIZE(EECPASGAirTransport, 0x1f4);

class EECPASGSeaTransport : public EECPASGSea, public EECPASGTransport {
public:
    EECPASGSeaTransport(EECPAttackGroup *group, S32 kind);
    virtual ~EECPASGSeaTransport();
    virtual void Slot1E4();
};

ASSERT_SIZE(EECPASGSeaTransport, 0x1f4);

#endif
