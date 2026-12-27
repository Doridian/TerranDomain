// EEWorld: the world: players, map, effects and what goes for all of them. There is
// one, DAT_00918300: the addresses after it that code uses are its members.
// "Empire Earth\EEWorld.cpp".
#ifndef EE_EEWORLD_H
#define EE_EEWORLD_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/FSPersistent.h"
#include "../lle/GEColor.h"
#include "../lle/TSLocks.h"
#include "../lle/UFloat.h"
#include "EECameraControl.h"
#include "EEEffectManager.h"
#include "EEGameOptions.h"
#include "EEInfluenceTable.h"
#include "EEMap.h"
#include "EEPCalamityHelper.h"
#include "EEPlayer.h"
#include "EEScenarioManager.h"
#include "EETeam.h"
#include "RTSTile.h"
#include "RTSWorld.h"

#include <deque>
#include <map>
#include <stdio.h>
#include <vector>


class EECalamity;
class EEEMStorm;
class EEGameVariant;
class EEGhostUnit;
class EEContagionManager;
class EEGameState;
class EEGameVariant;

// The vote on a player's proposal
class EEVoting {
public:
    EEVoting();
    virtual ~EEVoting();

    S32 FUN_0052cca1(unsigned short edict, unsigned short unknown6);    // 1 while there's another

    unsigned short mEdict;                                      // 4 0 for none
    unsigned short mUnknown6;                                   // 6
    bool mUnknown8;                                             // 8
    unsigned char mUnknown9;
    bool mUnknowna;                                             // a
};

ASSERT_SIZE(EEVoting, 0xc);

// The weather
class EEEnvironmentManager : public FSPersistent {
public:
    EEEnvironmentManager();
    virtual S32 Load(U32 major, U32 minor, FSFile *file);
    virtual S32 RepairPointers(U32 major, U32 minor);
    virtual S32 Save(U32 major, U32 minor, FSFile *file);
    virtual ~EEEnvironmentManager();
    virtual FSPersistent *CreateDefault() const;

    bool FUN_005240c9(const U2DPoint<S32> &tile, bool, bool);   // whether it rains or snows there
    void FUN_005241c8(U32 time);
    void FUN_005244a9(bool isOn);
    void FUN_005248d4();                                        // does nothing
    void FUN_00547f25(U32 time)                                 // a tick
    {
        if (mNextTime <= time && mIsOn == true)
            FUN_005241c8(time);
    }

    void FUN_00524509();                                        // ends all storms
    void FUN_00524554(float timeOfDay, U32 time);               // a tick of the storms
    void FUN_00524684(float timeOfDay, U32 time);               // and of the clouds

    std::vector<EEEMStorm *> mStorms;                           // 8  (these are our names)
    GEColor mColor;                                             // 18 set at the end of rain; nothing uses it
    GEColor mUnknown24;                                         // 24
    S32 mUnknown30;                                             // 30 2 becomes 0
    float mCloudSpeed;                                          // 34 how fast the clouds go
    float mWantedCloudSpeed;                                    // 38 it goes back to that, which never changes
    float mCloudStep;                                           // 3c in so large steps
    float mUnknown40;                                           // 40 0.25: 6 in the morning,
    float mUnknown44;                                           // 44 0.75: and in the evening?
    U32 mNextTime;                                              // 48 when it's to change
    U32 mMostStorms;                                            // 4c
    U32 mUnknown50;                                             // 50 saved and loaded, but never set
    S32 mInterval;                                              // 54 milliseconds
    bool mIsOn;                                                 // 58

    static UString DAT_00913368;                    // the name of its data, used by none
};

ASSERT_SIZE(EEEnvironmentManager, 0x5c);

// How a player did in the game that is over (its class's name isn't known)
class Class_00532ba5 {
public:
    Class_00532ba5() : mUnknown318(1.0f, 1.0f, 1.0f) { FUN_0055e1a4(); }

    void FUN_0055e1a4();                                        // clears it

    EEPlayerStatistics mStatistics;                             // 0 the player's (our name)
    UWideString mUnknown304;                                    // 304
    GEColor mUnknown318;                                        // 318
    U32 mUnknown324;                                            // 324
    U32 mUnknown328;                                            // 328
    U32 mUnknown32c;                                            // 32c
    U32 mUnknown330[7];                                         // 330
    U32 mUnknown34c;                                            // 34c the score, of the four that follow
    U32 mUnknown350;                                            // 350 for resources
    U32 mUnknown354;                                            // 354 for epochs
    U32 mUnknown358;                                            // 358 for fighting
    U32 mUnknown35c;                                            // 35c for citizens, heroes, wonders and technologies
    signed char mUnknown360;                                    // 360
    bool mUnknown361;                                           // 361
    bool mUnknown362;                                           // 362
    UWideString mUnknown364;                                    // 364
};

ASSERT_SIZE(Class_00532ba5, 0x378);

// And all of them (nor is this one's)
class Class_00532be4 {
public:
    Class_00532be4() { FUN_0055e261(); }
    ~Class_00532be4();

    void FUN_0055e261();                                        // clears it
    // (the getters' names are ours)
    const Class_00532ba5 &GetPlayer(U32 number) const { return mUnknown0[number]; }
    const Class_00532ba5 &GetOwnPlayer() const { return mUnknown0[mUnknown28]; }

    std::vector<Class_00532ba5> mUnknown0;                      // 0
    UWideString mUnknown10;                                     // 10
    U32 mUnknown24;                                             // 24
    U32 mUnknown28;                                             // 28 which of them the player here is
    U32 mUnknown2c;                                             // 2c
    U32 mUnknown30;                                             // 30
    bool mUnknown34;                                            // 34
    bool mUnknown35;                                            // 35
    bool mUnknown36;                                            // 36
    bool mUnknown37;                                            // 37
};

ASSERT_SIZE(Class_00532be4, 0x38);

class EEWorld : public RTSWorld {
public:
    EEWorld();
    virtual ~EEWorld();
    virtual void FUN_0053b7ab();
    virtual void FUN_0053b7e9(ESChecksum &checksum);
    virtual void FUN_0053b90b();
    virtual void FUN_005310b3(RTSUnit *unit);
    virtual void FUN_0053b945(const GETransformation &camera);
    virtual void FUN_0053ba28(U32 count);
    virtual void FUN_0053ba3c(U32 limit);
    virtual void Slot24(const GETransformation &camera) {}
    virtual void FUN_005313d6();
    virtual void FUN_00531d18();

    U32 FUN_0052e5f7(EEUnit *resource);                 // how many gather from it
    EEPlayer *FUN_0052e6ef(unsigned char slot);         // who plays from there
    EEUnit *FUN_0052e728(S32 x, S32 y, U32 unitID);     // the waypoint shown for a unit on a tile
    void FUN_0052e0aa(EEUnit *unit);                    // one less builds a unit
    void FUN_0052e772(EEUnit *unit);                    // one more does
    void FUN_00530896(EEComplexUnit *unit);             // it's to rot away
    void FUN_00530913(EEComplexUnit *unit);             // it isn't in the world any more

    U32 FUN_0044131b() const { return mTeams.size(); }
    unsigned short GetNextHerd() { return ++mLastHerd; }        // these two (our names)
    S32 GetNextTown() { return ++mLastTown; }
    EEGhostUnit *GetGhost(U32 index) { return mUnknown9c0[index]; }
    U32 FUN_004dd727() const { return mUnknown9c0.size(); }

    void SetGameSpeed(float speed)
    {
        mGameSpeed = speed;
        FUN_00531d18();
    }
    float GetTimeOfDay() const { return mTimeOfDay; }
    EEInfluenceTable *GetInfluence() const { return mInfluence; }
    float GetWindDirection() const { return mWindDirection; }
    S32 GetHour() const { return URound(mTimeOfDay * 24.0f); }     // (our name)
    EEEffectManager *GetEffects() const { return mEffects; }
    EEMap *GetMap() const { return (EEMap *)mMap; }
    EECameraControl &GetCamera() { return mCamera; }        // (our name)
    void FUN_0052d64b();                                        // lets go of a game
    EEUnit *GetUnit(U32 id) { return (EEUnit *)FUN_0053b889(id); }
    bool GetLockTeams() const { return mUnknownb9f; }                                     // (our name)
    U32 GetPlayerCount() const { return mPlayerCount; }                      // (our name)
    EEPlayer *GetPlayer(U32 number) const { return (EEPlayer *)mPlayers[number]; }
    EETeam &GetTeam(U32 team) { return mTeams[team]; }         // (our name)
    EEPlayer *GetOwnPlayer() const { return GetPlayer(mOwnPlayer); }

    bool FUN_004ac74e(U32 x, U32 y) { return GetMap()->GetTile(x, y)->mHeight < 0.0f; }     // whether a tile is under water
    EEContagionManager *FUN_0052e5ed();
    EEScenarioManager *GetScenarioManager() const { return mScenarioManager; }  // (our name)
    // how the scenario has ended, 0 while it goes on (our name)
    U32 GetResult() const { return mUnknownba0 ? 0 : mScenarioManager->mUnknown200; }
    void FUN_0052e2b7(unsigned char result, U32 player);        // a player is out of the game, or has won: 1
    void FUN_005248d4();
    void FUN_0052d062(EEGhostUnit *ghost);                      // one more picture of a building to place
    EEGameVariant *FUN_005be772() const;                        // the one that's played: EETechTreeUpgrades.h
    void FUN_0052d075(const std::vector<U32> &players);         // a team more, with those it's allied with
    void FUN_0052d27f(U32 player, U32 other);                   // these two are a team now
    void FUN_0052d3fe();                                        // allies' wonders let players have more units
    void FUN_0052d5d7(U32 player, U32 other, U32 isEnemy);      // what a player is to another
    void FUN_005311f1(U32 playerCount);                         // so many players, without points or wonders
    void FUN_0052d9e8();                                        // all units see what is around them
    void FUN_0052df23();                                        // makes teams of all allies
    void FUN_0052e0d2();                                        // clears the players and lets go of the units
    void FUN_0052e1ad();                                        // deletes them all
    void FUN_0052e203(FSFileSpec &file, bool leaksToo);         // writes which media are loaded
    void FUN_0052e577(const GETransformation &camera, bool always);
    void FUN_0052e64e(const GE2DPoint &screen, GE3DPoint &direction);
    void FUN_0052e6b0(std::vector<EEPlayer *> &players);
    void FUN_0052f26a(RTSMap *map);
    void FUN_0052f727();                                        // loads what all players use
    S32 FUN_0052f7f6();                                         // pauses the game: 2 if it is paused
    void FUN_0052f853();                                        // how all have done, for the end
    void FUN_0052da13(U32 player, U32 major, U32 minor, RTSMap *map);   // a person plays on for the computer
    void FUN_0052e7c8(EEGameState *state, bool isLocked);       // starts a game, new or loaded
    void FUN_0052f327(EEGameState *state);                      // takes the players over
    void FUN_0052e329(EEGameState *state);                      // the computer plays where nobody does
    void FUN_0052f29a(EEGameState *state);                      // makes the small map
    void FUN_00530659();
    void FUN_00530989();                                        // finds all units that have ticks
    void FUN_00530bcd();                                        // no unit sees anything any more
    void FUN_00530bf8(U32 player);                              // somebody left
    void FUN_00530c2f(U32 player);                              // he's in no team
    void FUN_00530d4b();                                        // the reverse of 0052d3fe
    void FUN_00530f24(U32 player, U32 other);                   // these two aren't a team any more
    void FUN_00531079(U32 major, U32 minor);                    // after loading everything
    void FUN_0053115b(EEPCalamityHelper *calamities);
    void FUN_00531191(EEEnvironmentManager *environment);
    void FUN_00531233(U32 player);                              // his place is free
    void FUN_0053153e(unsigned char oldSlot, unsigned char slot, unsigned char player, const UWideString &name, S32);
    void FUN_005316d1();                                        // lets go of what all players use
    S32 FUN_005318c3();                                         // goes on after a pause
    void FUN_0053229a(RTSMap *map)
    {
        delete mMap;
        mMap = map;
    }
    void FUN_005334a1(EEEffectManager *effects)
    {
        delete mEffects;
        mEffects = effects;
    }
    void FUN_005334bf(EEInfluenceTable *influence)
    {
        delete mInfluence;
        mInfluence = influence;
    }
    void FUN_005334dc(EEScenarioManager *scenarioManager)
    {
        delete mScenarioManager;
        mScenarioManager = scenarioManager;
    }
    void FUN_0053066a();                                        // a tick, before anything else
    void FUN_00531292(float timeOfDay);
    U32 FUN_00531913();                                         // whether the game is over: 1 won, 2 lost

    Class_00532be4 mUnknownd8;                                  // d8 how the last game ended
    EEGameOptions mOptions;                                     // 110
    EEGameOptions mUnknown51c;                                  // 51c
    GE3DPoint mUnknown928;                                      // 928
    GE3DPoint mUnknown934;                                      // 934
    GETransformation mUnknown940;                               // 940
    GEVector mUnknown980;                                       // 980
    GEVector mUnknown98c;                                       // 98c
    GEVector mWind;                                             // 998
    std::map<EEUnit *, U32> mUnknown9a4;                        // 9a4 how many gather from or build a unit
    std::vector<EETeam> mTeams;                                 // 9b0
    std::vector<EEGhostUnit *> mUnknown9c0;                     // 9c0 the building that the player is placing
    EECameraControl mCamera;                            // 9d0
    std::map<U32, EEComplexUnit *> mUnknownad0;                 // ad0
    std::deque<EEComplexUnit *> mUnits;                         // adc those that have ticks
    std::deque<EEComplexUnit *> mUnknownaf0;                    // af0 those to have them
    std::deque<EEComplexUnit *> mUnknownb04;                    // b04 those to have none any more
    TSCriticalSection *mUnknownb18;                             // b18 for mUnknown9c0
    EEEffectManager *mEffects;                          // b1c
    EEInfluenceTable *mInfluence;                       // b20
    EEScenarioManager *mScenarioManager;                // b24
    EEEnvironmentManager *mEnvironment;                         // b28
    EEPCalamityHelper *mUnknownb2c;                             // b2c
    U32 mUnknownb30[10];                                        // b30
    U32 mUnknownb58;                                            // b58 2
    EEVoting mVoting;                                   // b5c
    unsigned short mLastHerd;                           // b68 the number of the last one made
    S32 mLastTown;                                      // b6c the same
    float mUnknownb70;                                  // b70
    float mTimeOfDay;                                   // b74 of a day, 0 to 1
    float mWindDirection;                               // b78 in radians
    S32 mField_b7c;                                     // b7c 0 to 15
    U32 mUnknownb80;                                    // b80
    U32 mOwnPlayer;                                     // b84 the number of the one who plays here
    U32 mUnknownb88;                                    // b88 1
    U32 mUnknownb8c;                                    // b8c 3
    U32 mUnknownb90;                                    // b90
    unsigned short mField_b94;                          // b94
    bool mUnknownb96;                                   // b96 whether players can win
    bool mUnknownb97;                                   // b97
    bool mUnknownb98;                                   // b98
    bool mUnknownb99;                                   // b99
    bool mUnknownb9a;                                   // b9a true
    bool mUnknownb9b;                                   // b9b true
    bool mUnknownb9c;                                   // b9c
    bool mUnknownb9d;                                   // b9d true
    bool mField_b9e;                                    // b9e while a client executes its own order
    bool mUnknownb9f;                                   // b9f
    bool mUnknownba0;                                   // ba0 units can't be hurt, and nobody wins
    bool mUnknownba1;                                   // ba1 the media that all use are loaded
    bool mUnknownba2;                                   // ba2 the player has stopped the game: EEAUserPauseGame
    bool mUnknownba3;                                   // ba3

    EEGameOptions &GetGameOptions() { return mUnknown51c; }     // (our name)

    static EEWorld DAT_00918300;
};

ASSERT_SIZE(EEWorld, 0xba4);

#endif
