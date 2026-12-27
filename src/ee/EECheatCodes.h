// EECheatCodes: what is typed to cheat. "Empire Earth\EECheatCodes.cpp", RTTI.
#ifndef EE_EECHEATCODES_H
#define EE_EECHEATCODES_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UWideString.h"

#include <map>

class EEPlayer;

// What each does (our names)
enum {
    kCheatNone = 0,
    kCheatKillPlayer = 1,           // with the player's number
    kCheatWin = 2,
    kCheatExplore = 3,              // the whole map, once
    kCheatRevealMap = 4,            // and all of it is seen from now on
    kCheatGold = 5,                 // 1000 of one
    kCheatFood = 6,
    kCheatWood = 7,
    kCheatStone = 8,
    kCheatIron = 9,
    kCheatAllResources = 11,        // 100000 of each
    kCheatEpoch = 12,               // with the epoch's number
    kCheatBuildFast = 13,           // on, or off again
    kCheatNoGold = 14,             // all of one is gone
    kCheatNoWood = 15,
    kCheatNoFood = 16,
    kCheatNoStone = 17,
    kCheatNoIron = 18,
    kCheatNoResources = 20,
    kCheatEverything = 21,          // 11, 3, 4, 13 and 22
    kCheatImproveUnits = 22,        // all classes, as far as it goes
    kCheatList = 23,                // shows the codes
    kCheatPower = 24,               // full power for the units that have it
    kCheatHeal = 25,
    kCheatLose = 26,
    kCheatFuel = 27                 // full tanks for the aircraft
};

class EECheatCodes {
public:
    EECheatCodes();                             // makes the codes
    virtual ~EECheatCodes();

    void FUN_0051fa0c(const UWideString &code, U32 cheat, bool isForOneOnly);
    void FUN_0051faaa(S32 resource, U32 player, S32 amount);        // gives him that much
    void FUN_0051facd();                                            // shows the codes
    void FUN_00520339(U32 cheat, U32 player, S32 argument);         // does it
    void FUN_005205aa();                                            // fills the maps
    void FUN_005208fc(U32 player);
    U32 FUN_005209b6(const UWideString &code);                      // which one it is
    // what a text is, and the number behind it. Two commands more aren't cheats: they move the camera to a tile
    // and to a unit. Not written: their words are in it
    void FUN_00520a17(const UWideString &text, U32 &cheat, S32 &argument);
    void FUN_00520d0d(U32 player);
    void FUN_00520d2e(U32 player);
    void FUN_00520da6(U32 player);
    void FUN_00520de3(U32 player);
    void FUN_00520e33(U32 player);
    void FUN_00520e8a(U32 player);
    void FUN_00520f3e(S32 epoch, U32 player);
    void FUN_00520f75(U32 player);
    void FUN_00520f98(U32 player);
    void FUN_00520fca(U32 player);
    void FUN_00520ffc(S32 resource, U32 player);

    std::map<UWideString, U32> mCodes;          // 4    in small letters
    std::map<U32, bool> mIsForOneOnly;      // 10   by the cheat: not with several players
};

ASSERT_SIZE(EECheatCodes, 0x1c);

extern EECheatCodes *gCheatCodes;               // (the original's name, from a condition)

#endif
