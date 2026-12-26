// EEComputerPlayer and three of the managers that play for it. They aren't
// decompiled yet: this is only what units and EEPlayer need of them. docs/COMPUTERPLAYER.md.
#ifndef EE_EECOMPUTERPLAYER_H
#define EE_EECOMPUTERPLAYER_H

#include "EEPlayer.h"

class EECPAttackCommander;
class EEComplexUnit;

class EECPResourceManager {
public:
    bool FUN_0048b367(EEComplexUnit *unit);         // finds something else to do for a citizen
};

class Class_00468218 {
public:
    void FUN_00468218(EEComplexUnit *building);     // it isn't built after all
};

class Class_00498017 {
public:
    void FUN_00498017(EEComplexUnit *building);     // it's finished
};

class EECPCivilizationManager {
public:
    virtual ~EECPCivilizationManager();

    unsigned char mUnknown4[0x34];
    EECPResourceManager *mResources;                // 38
    Class_00468218 *mUnknown3c;                     // 3c
    unsigned char mUnknown40[8];
    Class_00498017 *mUnknown48;                     // 48
};

class EECPCombatManager {
public:
    unsigned char mUnknown0[0x48];
    EECPAttackCommander *mAttackCommander;          // 48  the constructor, 0046f0e7, makes it
};

class EEComputerPlayer : public EEPlayer {
public:
    EEComputerPlayer(const UWideString &name, U32 number);
    virtual S32 FUN_0043d74b();
    void FUN_00431533(EEPlayer *player);

    unsigned char mUnknownb48[0xb8c - sizeof(EEPlayer)];
    EECPCombatManager *mCombatManager;          // b8c
    EECPCivilizationManager *mCivilization;     // b90
    unsigned char mUnknownb94[0xac];
    float mUnknownc40;                          // c40 how near an attacker has to be for its units to hit back
    unsigned char mUnknownc44[0x2bf];
    bool mUnknownf03;                           // f03 a person is to play it: EEWorld::FUN_0052da13
    unsigned char mUnknownf04[4];
};

#endif
