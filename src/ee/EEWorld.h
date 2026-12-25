// EEWorld: the world: players, map, effects and what goes for all of them. There is
// one, DAT_00918300: the addresses after it that code uses are its members. It
// isn't decompiled yet: this is only what units need of it.
#ifndef EE_EEWORLD_H
#define EE_EEWORLD_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "EEGameOptions.h"
#include "EECameraControl.h"
#include "EEMap.h"
#include "EEPlayer.h"
#include "RTSWorld.h"

class EEEffectManager;
class EEInfluenceTable;

// The vote on a player's proposal
class EEVoting {
public:
    S32 FUN_0052cca1(unsigned short edict, unsigned short);     // 1 while there's another

    unsigned char mUnknown[0xc];
};

class EEScenarioManager {
public:
    void FUN_005a18d0();                                        // skips the rest of the cinematic
};

// A group of players
class Class_004413d0 {
public:
    bool FUN_004413d0(U32 player);                              // whether one is in it

    unsigned char mUnknown0[0x18];
};

class EEWorld : public RTSWorld {
public:
    EEWorld();
    virtual void FUN_005310b3(RTSUnit *unit);
    virtual void Slot24(S32);
    virtual void FUN_005313d6();
    virtual void FUN_00531d18();

    U32 FUN_0052e5f7(EEUnit *resource);                 // how many gather from it
    void FUN_0052d5d7(U32 player, U32 other, U32 stance);       // what one is to another
    void FUN_0052e2b7(bool, U32 player);                        // a player has lost
    EEPlayer *FUN_0052e6ef(unsigned char slot);         // who plays from there
    EEUnit *FUN_0052e728(S32 x, S32 y, U32 unitID);     // the waypoint shown for a unit on a tile
    void FUN_0052e0aa(EEUnit *unit);                    // one less builds a unit
    void FUN_0052e772(EEUnit *unit);                    // one more does
    void FUN_00530896(EEComplexUnit *unit);             // it's to rot away
    void FUN_00530913(EEComplexUnit *unit);             // it isn't in the world any more

    U32 FUN_0044131b() const { return mUnknown9b0.size(); }
    void FUN_0052d3fe();
    unsigned short GetNextHerd() { return ++mLastHerd; }        // these two (our names)
    S32 GetNextTown() { return ++mLastTown; }
    void FUN_00530d4b();

    void SetGameSpeed(float speed)
    {
        mGameSpeed = speed;
        FUN_00531d18();
    }
    EEEffectManager *GetEffects() const { return mEffects; }
    EEMap *GetMap() const { return (EEMap *)mMap; }
    EEUnit *GetUnit(U32 id) { return (EEUnit *)FUN_0053b889(id); }
    EEPlayer *GetPlayer(U32 number) const { return (EEPlayer *)mPlayers[number]; }
    EEPlayer *GetOwnPlayer() const { return GetPlayer(mOwnPlayer); }

    S32 mUnknownd4;                                     // d4  the population a player may have
    unsigned char mUnknownd8[0x38];
    EEGameOptions mOptions;                             // 110 this game's
    unsigned char mUnknown51c[0x494];
    std::vector<Class_004413d0> mUnknown9b0;            // 9b0
    unsigned char mUnknown9c0[0x10];
    EECameraControl mCamera;                            // 9d0
    unsigned char mUnknownaa8[0x74];
    EEEffectManager *mEffects;                          // b1c
    EEInfluenceTable *mInfluence;                       // b20
    EEScenarioManager *mScenarioManager;                // b24
    unsigned char mUnknownb28[0x34];
    EEVoting mVoting;                                   // b5c
    unsigned short mLastHerd;                           // b68 the number of the last one made
    S32 mLastTown;                                      // b6c the same
    unsigned char mUnknownb70[0xc];
    S32 mField_b7c;                                     // b7c 0 to 15
    unsigned char mUnknownb80[4];
    U32 mOwnPlayer;                                     // b84 the number of the one who plays here
    unsigned char mUnknownb88[0xc];
    unsigned short mField_b94;                          // b94
    bool mUnknownb96;                                   // b96
    bool mUnknownb97;                                   // b97
    bool mUnknownb98;                                   // b98
    bool mUnknownb99;                                   // b99
    unsigned char mUnknownb9a[4];
    bool mField_b9e;                                    // b9e while a client executes its own order
    unsigned char mUnknownb9f;
    bool mUnknownba0;                                   // ba0 units can't be hurt

    static EEWorld DAT_00918300;
};

#endif
