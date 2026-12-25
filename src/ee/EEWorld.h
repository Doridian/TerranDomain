// EEWorld: the world: players, map, effects and what goes for all of them. There is
// one, DAT_00918300: the addresses after it that code uses are its members. It
// isn't decompiled yet: this is only what units need of it.
#ifndef EE_EEWORLD_H
#define EE_EEWORLD_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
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

    unsigned char mUnknown[0x20];
};

class EEScenarioManager {
public:
    void FUN_005a18d0();                                        // skips the rest of the cinematic
};

class EEWorld : public RTSWorld {
public:
    EEWorld();
    virtual void FUN_005310b3(RTSUnit *unit);
    virtual void Slot24(S32);
    virtual void FUN_005313d6();
    virtual void FUN_00531d18();

    U32 FUN_0052e5f7(EEUnit *resource);                 // how many gather from it
    EEPlayer *FUN_0052e6ef(unsigned char slot);         // who plays from there
    EEUnit *FUN_0052e728(S32 x, S32 y, U32 unitID);     // the waypoint shown for a unit on a tile
    void FUN_0052e0aa(EEUnit *unit);                    // one less builds a unit
    void FUN_0052e772(EEUnit *unit);                    // one more does
    void FUN_00530896(EEComplexUnit *unit);             // it's to rot away
    void FUN_00530913(EEComplexUnit *unit);             // it isn't in the world any more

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

    unsigned char mUnknownd4[0x424];
    U32 mGameVariant;                                   // 4f8 EEGameVariant::Get's
    unsigned char mUnknown4fc[0x1d];
    bool mUnknown519;                                   // 519
    unsigned char mUnknown51a[0x4b6];
    EECameraControl mCamera;                            // 9d0
    unsigned char mUnknownaa8[0x74];
    EEEffectManager *mEffects;                          // b1c
    EEInfluenceTable *mInfluence;                       // b20
    EEScenarioManager *mScenarioManager;                // b24
    unsigned char mUnknownb28[0x34];
    EEVoting mVoting;                                   // b5c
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
