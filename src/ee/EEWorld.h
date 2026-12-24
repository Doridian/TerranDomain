// EEWorld: the state of the game: the players, the map's views, votes, the
// scenario. There's one. It isn't decompiled yet: this is only what others need
// of it.
#ifndef EE_EEWORLD_H
#define EE_EEWORLD_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"

class EEPlayer;
class EEScenarioManager;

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

class EEWorld {
public:
    virtual ~EEWorld();
    virtual void FUN_0053b728() = 0;
    virtual void FUN_0052d64b() = 0;
    virtual void FUN_0052e5ac() = 0;
    virtual void FUN_00530b4e() = 0;
    virtual void FUN_005310b3() = 0;
    virtual void FUN_00531183() = 0;
    virtual void FUN_005311f1() = 0;
    virtual void FUN_005311af() = 0;
    virtual void FUN_006048ab() = 0;
    virtual void FUN_005313d6() = 0;
    virtual void FUN_00531d18() = 0;                            // after the speed changed

    EEPlayer *FUN_0052e6ef(unsigned char slot);                 // who plays from there

    void SetGameSpeed(float speed)
    {
        mGameSpeed = speed;
        FUN_00531d18();
    }

    unsigned char mUnknown4[0x70];
    EEPlayer *mPlayers[19];
    float mGameSpeed;
    unsigned char mUnknownc4[0xa60];
    EEScenarioManager *mScenarioManager;
    unsigned char mUnknownb28[0x34];
    EEVoting mVoting;
    S32 mField_b7c;                                             // 0 to 15
    unsigned char mUnknownb80[4];
    U32 mOwnPlayer;
    unsigned char mUnknownb88[0xc];
    unsigned short mField_b94;
    unsigned char mUnknownb96[8];
    bool mField_b9e;                                            // while a client executes its own order

    static EEWorld DAT_00918300;
};

#endif
