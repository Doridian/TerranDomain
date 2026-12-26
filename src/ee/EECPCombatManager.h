// EECPCombatManager: a computer player's soldiers. It isn't decompiled yet:
// this is only what others need of it.
#ifndef EE_EECPCOMBATMANAGER_H
#define EE_EECPCOMBATMANAGER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/U2DPoint.h"

#include <vector>

class EECPAttackCommander;
class EECPIntelligence;
class EEComplexUnit;
class EEComputerPlayer;
class EEPlayer;
class EEUnit;
class FSFile;
struct EEReplacedUnit;

class EECPDefenseCommander {
public:
    virtual ~EECPDefenseCommander();

    void FUN_00474a6f();                            // more of them, before a deathmatch starts

    unsigned char mUnknown4[0x44];
    bool mIsActive;                     // 48   it has chosen the task
};

// Which of its units belongs to which of the managers
class EECPPersonnel {
public:
    virtual ~EECPPersonnel();

    void FUN_00482520();
    void FUN_00482b10();
};

class EECPCombatManager {
public:
    EECPCombatManager(EEComputerPlayer *player);
    virtual ~EECPCombatManager();
    // sends groups to a place that a player (one of its allies) asked for; it
    // answers its own computer's player in the chat if isAnswering
    virtual void FUN_0047111d(EEPlayer *from, const U2DPoint<S32> &where, bool, bool isAnswering, bool, bool, bool);

    void FUN_0046fcf9();
    void FUN_0046fd01(S32, S32);
    void FUN_0046fd28(EEComplexUnit *unit, bool);
    S32 FUN_004708a1(U32 major, U32 minor, FSFile &file);   // loads it
    void FUN_00470e16(S32 epoch);                           // the player has a new epoch
    void FUN_004716bc();
    void FUN_004716d1(std::vector<EEReplacedUnit> &units);  // units become others
    S32 FUN_00471980(U32 major, U32 minor);                 // after loading everything
    S32 FUN_00471cb4(U32 major, U32 minor, FSFile &file);   // saves it
    void FUN_00471f29(EEUnit *unit);                        // it has a unit more
    void FUN_00471f8e(EEUnit *unit);                        // and one less
    void FUN_004720d8(U32 time);                            // its update
    void FUN_00472bc1(EEComplexUnit *unit);

    unsigned char mUnknown4[0x44];
    EECPAttackCommander *mAttackCommander;          // 48
    EECPDefenseCommander *mDefenseCommander;        // 4c
    EECPIntelligence *mIntelligence;                // 50
    EECPPersonnel *mPersonnel;                      // 54
    unsigned char mUnknown58[0xa];
    bool mIsActive;                                 // 62   it has chosen to improve its units
    unsigned char mUnknown63;
    bool mUnknown64;                                // 64   off while it kills units of its own
};

ASSERT_SIZE(EECPCombatManager, 0x68);

#endif
