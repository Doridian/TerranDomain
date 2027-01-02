// EEComputerPlayer: a player that the computer plays. What it decides is in its
// managers (EECP*.h); this has its settings, from db\dbcpbehavior.dat, by the
// game's difficulty and by what a scenario says of it, its resource areas, and
// what it does differently from a person: it pays 1 % of a price and nothing for
// an epoch. docs/COMPUTERPLAYER.md. "Player\EEComputerPlayer.cpp" by the order
// of the code (docs/OBJECTS.md).
//
// The names of the settings are tools/scn.py's (COMPUTER), from the names the
// editor shows for the rows of the table.
#ifndef EE_EECOMPUTERPLAYER_H
#define EE_EECOMPUTERPLAYER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "EEPlayer.h"

#include <map>
#include <vector>

class EECPResourceCenter;
class EEAIFOUnitSelectionScreener;
class EEAIFOUnitsToKillScoringBase;
class EECPCivilizationManager;
class EECPCombatManager;
class EECPDiplomacyManager;
class EECPExplorationManager;
class EECPPlayerInteractionManager;
class EEComplexUnit;
class EEUnit;
class EEUnitClass;

const U32 kDifficultyEasy = 0;
const U32 kDifficultyMedium = 1;
const U32 kDifficultyHard = 2;

// What it does until it chooses anew: 0042f912
enum EEComputerPlayerTask {
    kTaskAdvance = 0,                               // to the next epoch
    kTaskGather = 1,
    kTaskResearch = 2,
    kTaskTrain = 3,
    kTaskBuild = 4,
    kTask5 = 5,
    kTaskDefend = 6,
    kTaskExplore = 7,
    kTaskImprove = 8,                               // the classes of its units
    kTaskGranaries = 9
};

// one of three numbers by a computer player's difficulty. The compiler inlines
// no function with a switch, so the original must have it like this, too (our name)
#define BY_DIFFICULTY(player, result, easy, medium, hard)                                                              \
    switch ((player)->mDifficulty) {                                                                                   \
    case kDifficultyEasy:                                                                                              \
        result = (player)->easy;                                                                                       \
        break;                                                                                                         \
    case kDifficultyMedium:                                                                                            \
        result = (player)->medium;                                                                                     \
        break;                                                                                                         \
    default:                                                                                                           \
        result = (player)->hard;                                                                                       \
        break;                                                                                                         \
    }

#ifdef PORT
#define IS_BOUND_TO_SIGHT(player) ((player)->mDifficulty != 2 || (player)->PlaysFair())
extern U32 gFairPlayers;                            // a bit for each: the tests have some of each kind in a game
#else
#define IS_BOUND_TO_SIGHT(player) ((player)->mDifficulty != 2)
#endif

class EEComputerPlayer : public EEPlayer {
public:
    EEComputerPlayer();
    EEComputerPlayer(const UWideString &name, U32 number);
    virtual ~EEComputerPlayer();
#ifdef PORT
    // whether it pays, waits and sees as a person does (docs/COMPUTERPLAYER.md, "Fair")
    bool PlaysFair() const;
    // what it knows of another's unit: a building that it has seen, anything else that it has seen lately
    bool IsExplored(EEUnit *unit) const;            // whether it has been where it stands
    bool Knows(EEUnit *unit) const;
    // how much it knows of a player's (-1: of all its enemies') in the region of the influence table with a tile, and around it
    S32 GetKnownStrength(S32 player, const U2DPoint<S32> &tile, S32 around) const;
    void LookAround(U32 time);
#endif
    virtual S32 FUN_0055fc01(U32 major, U32 minor, FSFile &file);
    virtual void FUN_005592bf();
    virtual S32 FUN_0055fd9b(U32 major, U32 minor);
    virtual S32 FUN_0055fdc0(U32 major, U32 minor, FSFile &file);
    virtual void FUN_0042f783(S32 resource, S32 amount);
    virtual void FUN_005553de(EEComplexUnit *unit);
    virtual S32 FUN_00555e93(bool isWithQueued, bool);
    virtual bool FUN_0055574d(S32 technology, S32, S32, bool, S32, UWideString *text);
    virtual void FUN_0043033e(EEPlayer *other, bool isGone);
    virtual void FUN_004306e8();
    virtual void FUN_00555ce7(EEUnit *unit);
    virtual S32 FUN_004a0229(S32 cost);
    virtual S32 FUN_004a0230(S32 object);
    virtual S32 FUN_00556ebc(S32);
    virtual bool FUN_00557115(EETechTreeNode *technology, S32 unitClass, S32);
    virtual void FUN_00557147(U32 player, S32 damage, EEUnit *unit);
    virtual void FUN_0043d2fd(S32 technology);
    virtual void FUN_0055c7c0();
    virtual void FUN_00558fa5(std::vector<EEReplacedUnit> &units);
    virtual void FUN_0055a569(S32 technology);
    virtual void FUN_004a0236(S32 value);
    virtual void FUN_0043f4ed(EEComplexUnit *unit);
    virtual void FUN_0055bf4a(EEUnitClass *unitClass, S32 improvement);
    virtual void FUN_0055be2c(EETechTreeNode *technology, S32 unitClass, float share);
    virtual void FUN_0055be18(S32 resource, S32 amount);
    virtual void FUN_0055c315(EEUnit *unit);
    virtual void FUN_0055c397(EEUnit *unit, bool);
    virtual void FUN_0055c567(EEComplexUnit *unit);
    virtual void FUN_0043f8e7(S32 technology);
    virtual bool FUN_0043fee3(EEComplexUnit *unit);
    virtual void FUN_0043ff5f(EEComplexUnit *unit);
    virtual void FUN_0043d724(EEPlayer *from, const U2DPoint<S32> &where);  // the combat manager answers the flare
    virtual void FUN_0043d74b();                    // makes its areas anew, and what goes by them

    EECPCombatManager *GetCombatManager() const { return mCombatManager; }      // (our name)
    void FUN_00431697();                            // its settings and its managers
    void FUN_0042f7a5();                            // mUnknownccc, by the population of the people who play
    void FUN_0042f912(U32 time);                    // chooses its tasks
    // adds the classes that a screener takes, by their mField_224
    void FUN_00430205(std::map<U32, std::vector<U32> *> &classes, const EEAIFOUnitSelectionScreener &screener);
    void FUN_00430367();                            // mFavoriteAir
    void FUN_00430492();                            // mFavoriteLand
    void FUN_004305bd();                            // mFavoriteNaval
#ifdef PORT
    void ChooseFavoriteSpace();                     // mFavoriteSpace (our name)
#endif
    void FUN_004307a7();                            // makes its resource areas
    void FUN_00430b98();                            // one more of them is its own
    S32 FUN_00430d40(EEAIFOUnitsToKillScoringBase *scoring, bool isNow);    // kills the units it can do without: how many
    U16 FUN_00430ed6(EEUnit *unit);                 // the path area that most tiles around a unit are in
    KEPT FUN_00430feb();                           // these, by the difficulty: of the delay of the first attack
    KEPT FUN_00431015();                           // of the time between attacks
    KEPT FUN_0043103f();                           // of the size of an attack group
    KEPT FUN_0043106b();                           // of what it pays
    KEPT FUN_00431097();                           // of the time between attacks in a deathmatch
    KEPT FUN_004310c8();                           // of the delay of the first one in it
    KEPT FUN_004310f9();                           // of the time to the next epoch
    bool FUN_00431141();                            // whether it is a deathmatch
    bool FUN_00431156();                            // whether it plays a game where all its tasks are always on
    KEPT FUN_00431163();                           // of the population limit
    KEPT FUN_0043118f();                           // of the time between technologies
    U32 FUN_004311f0();                             // minutes to another island
    bool FUN_0043121e(U32 time);                    // whether it's to attack
    bool FUN_0043123a();                            // whether it's time to go to another island
    U32 FUN_00431269(S32 classType, std::vector<U32> &classes);     // adds those of a type it can make now
    void FUN_004312e3(std::vector<EEUnit *> &resources, U32 &fish);     // the resources on its land
    U32 FUN_0046bf56() const;                       // how many areas
    U32 GetAreaCount() const { return mAreas.size(); }      // (our name) the same, inline
    EECPResourceCenter *FUN_0043142d(U32 index);        // and one of them
    EECPResourceCenter *FUN_0043143d(EEUnit *unit);     // the area that it's in, or NULL
    void FUN_00431533(EEPlayer *player);            // another player has a new epoch: its own may be sooner
    void FUN_0043d330(S32 epoch);                   // it has a new one
    void FUN_0043d3ab();                            // a name for it, and the civilization of that
    void FUN_0043db7d(EEComplexUnit *transport);    // sends a transport to where it was made
    void FUN_0043dcf4(U32 time);                    // when it chooses its tasks next
    void FUN_0043dd2f(U32 time);                    // when it attacks next
    void FUN_0043de7c(U32 time);                    // when it has another resource area next
    void FUN_0043deb4();                            // when it goes to another island
    void FUN_0043f3e7(bool plays);
    KEPT GetCitizenShare() const { return mCitizenShare; }         // (our name)
    KEPT GetNavalUnitWeight() const { return mNavalUnitWeight; }       // (our names)
    KEPT GetAirUnitWeight() const { return mAirUnitWeight; }
    void FUN_0043f42e(float citizenShare);
    void FUN_0043f442(float factor);                // these three at its difficulty
    void FUN_0043f47b(float factor);
    void FUN_0043f4b4(S32 minutes);
    bool FUN_0043f66f(S32 task, S32 resource);      // whether it has enough of a resource for a task
    void FUN_0043f91a(U32 time);                    // plays
    void FUN_0043fb96();                            // finds its resources again, with new areas
    void SetDifficulty(S32 difficulty)              // these two (our names)
    {
        if (difficulty >= 3)
            difficulty = 2;
        mDifficulty = difficulty;
    }
    void ChangeDifficulty(S32 change)
    {
        S32 difficulty = change + mDifficulty;
        if (difficulty >= 3)
            difficulty = 2;
        if (difficulty < 0)
            difficulty = 0;
        mDifficulty = difficulty;
    }

    // these set the numbers below, too: EEComputerPlayerBuildings.h
    void FUN_005b47cc(S32 number);
    void FUN_005b480b(S32 number);
    void FUN_005b484a(S32 number);
    void FUN_005b4889(S32 number);
    void FUN_005b48c8(S32 number);
    void FUN_005b4907(S32 number);
    void FUN_005b4946(S32 number);
    void FUN_005b4985(S32 number);
    void FUN_005b49c4(S32 number);
    void FUN_005b4a03(S32 number);
    void FUN_005b4a42(S32 number);
    void FUN_005b4a81(S32 number);
    void FUN_005b4ac0(S32 number);
    void FUN_005b4aff(S32 number);
    void FUN_005b4b3e(S32 number);
    void FUN_005b4b7d(S32 number);
    void FUN_005b4bbc(S32 number);
    void FUN_005b4bfb(S32 number);
    void FUN_005b4c3a(S32 number);
    void FUN_005b4c79(S32 number);
    void FUN_005b4cb8(S32 number);
    void FUN_005b4cf7(S32 number);
    void FUN_005b4d36(S32 number);
    void FUN_005b4d75(S32 number);
    void FUN_005b4db4(S32 number);
    void FUN_005b4df3(S32 number);
    void FUN_005b4e32(S32 number);
    void FUN_005b4e71(S32 number);
    void FUN_005b4eb0(S32 number);
    void FUN_005b4eef(S32 number);
    void FUN_005b4f2e(S32 number);
    void FUN_005b4f6d(S32 number);

    // how many buildings it wants: one for so many units, and at most (our names)
    S32 GetBarracksPerUnits() const { return mBarracksPerUnits; }
    S32 GetArcheryRangesPerUnits() const { return mArcheryRangesPerUnits; }
    S32 GetStablesPerUnits() const { return mStablesPerUnits; }
    S32 GetDocksPerUnits() const { return mDocksPerUnits; }
    S32 GetSiegeFactoriesPerUnits() const { return mSiegeFactoriesPerUnits; }
    S32 GetNavalYardsPerUnits() const { return mNavalYardsPerUnits; }
    S32 GetAirportsPerUnits() const { return mAirportsPerUnits; }
    S32 GetCyberFactoriesPerUnits() const { return mCyberFactoriesPerUnits; }
    S32 GetUniversitiesPerUnits() const { return mUniversitiesPerUnits; }
    S32 GetTemplesPerUnits() const { return mTemplesPerUnits; }
    S32 GetHospitalsPerUnits() const { return mHospitalsPerUnits; }
    S32 GetGranariesPerUnits() const { return mGranariesPerUnits; }
    S32 GetCyberLaboratoriesPerUnits() const { return mCyberLaboratoriesPerUnits; }
    S32 GetTowersPerUnits() const { return mTowersPerUnits; }
    S32 GetTankFactoriesPerUnits() const { return mTankFactoriesPerUnits; }
    S32 GetAntiAirPerUnits() const { return mAntiAirPerUnits; }
    S32 GetBarracksMax() const { return mBarracksMax; }
    S32 GetArcheryRangesMax() const { return mArcheryRangesMax; }
    S32 GetStablesMax() const { return mStablesMax; }
    S32 GetDocksMax() const { return mDocksMax; }
    S32 GetSiegeFactoriesMax() const { return mSiegeFactoriesMax; }
    S32 GetNavalYardsMax() const { return mNavalYardsMax; }
    S32 GetAirportsMax() const { return mAirportsMax; }
    S32 GetCyberFactoriesMax() const { return mCyberFactoriesMax; }
    S32 GetUniversitiesMax() const { return mUniversitiesMax; }
    S32 GetTemplesMax() const { return mTemplesMax; }
    S32 GetHospitalsMax() const { return mHospitalsMax; }
    S32 GetGranariesMax() const { return mGranariesMax; }
    S32 GetCyberLaboratoriesMax() const { return mCyberLaboratoriesMax; }
    S32 GetTowersMax() const { return mTowersMax; }
    S32 GetTankFactoriesMax() const { return mTankFactoriesMax; }
    S32 GetAntiAirMax() const { return mAntiAirMax; }

    std::vector<EECPResourceCenter *> mAreas;           // b4c nearest first
    std::vector<UWideString> mUnknownb5c;           // b5c nothing uses it
    std::vector<std::pair<U32, S32> > mFavorites;   // b6c unit classes and since which epoch
    std::vector<EEComplexUnit *> mToKill;           // b7c units to kill at the next update, with a reference
    EECPCombatManager *mCombatManager;                     // b8c
    EECPCivilizationManager *mCivilization;         // b90
    EECPDiplomacyManager *mDiplomacy;               // b94
    EECPExplorationManager *mExploration;           // b98
    EECPPlayerInteractionManager *mInteraction;     // b9c
    U32 mUnknownba0;                                // ba0 nothing uses it
    U32 mDifficulty;                                // ba4 0 easy, 1 medium, 2 hard
    U32 mFavoriteLand;                              // ba8 the unit classes it likes best in this epoch: on land,
    U32 mFavoriteNaval;                             // bac at sea
    U32 mFavoriteAir;                               // bb0 and in the air
    float mUnitCostMedium;                          // bb4 row 67 c
    float mComputerVsComputerAggression;            // bb8 row 91 c
    float mCarrierChance;                           // bbc row 52 b, %
    float mCarrierCapShare;                         // bc0 row 52 c
    float mUnknownbc4;                              // bc4 row 22 c: the same for the later ones
    float mUnknownbc8;                              // bc8 row 45 c
    float mCounterShare;                            // bcc row 53 c
    float mCounterShareIslands;                     // bd0 row 110 c
    float mCounterSpecializedChance;                // bd4 row 54 c
    float mTownGuardShare;                          // bd8 row 90 c
    float mCitizenShare;                            // bdc row 3 c
    float mUnknownbe0;                              // be0 row 105 a, %
    float mUnknownbe4;                              // be4 row 107 a, %: its next epoch after another's advance, times, on easy
    float mUnknownbe8;                              // be8 row 107 b, %: on hard
    float mUnknownbec;                              // bec row 107 c, %: in a deathmatch
    float mGuardContinentShare;                     // bf0 row 71 c
    float mGuardChokepointAirShare;                 // bf4 row 77 c
    float mGuardChokepointShare;                    // bf8 row 70 c
    float mGuardHighGroundShare;                    // bfc row 72 c
    float mUnknownc00;                              // c00 row 79 c
    float mUnknownc04;                              // c04 row 83 c
    float mUnknownc08;                              // c08 row 80 c
    float mUnknownc0c;                              // c0c row 74 c
    float mUnknownc10;                              // c10 row 84 c
    float mUnknownc14;                              // c14 row 81 c
    float mUnknownc18;                              // c18 row 75 c
    float mUnknownc1c;                              // c1c row 85 c
    float mUnknownc20;                              // c20 row 76 c
    float mGuardTownShare;                          // c24 row 78 c
    float mUnknownc28;                              // c28 row 73 c
    float mGuardWaterwayShare;                      // c2c row 82 c
    float mHeroChance;                              // c30 row 51 b, %
    float mHeroCapShare;                            // c34 row 51 c
    float mDefensiveUnitCap;                        // c38 row 20 c
    float mSiegePercentage;                         // c3c row 119 c, %
    float mAttackResponseRange;                     // c40 row 48: how near an attacker has to be for its units to hit back
    float mUnknownc44;                              // c44 row 43 c
    float mUnknownc48;                              // c48 row 69 c
    float mPriestCapShare;                          // c4c row 49 c
    float mPriestChance;                            // c50 row 49 b, %
    float mProphetCapShare;                         // c54 row 50 c
    float mProphetChance;                           // c58 row 50 b, %
    float mUnknownc5c;                              // c5c row 68 c: seconds between two choices of its tasks
    float mUnknownc60;                              // c60 row 12 b, %
    float mUnknownc64;                              // c64 row 12 a, %
    float mNavalUnitWeight;                         // c68 row 111 c
    float mAirUnitWeight;                           // c6c row 112 c
    float mUnknownc70;                              // c70 row 95 c
    float mAttackFrequencyFactorDeathmatchEasy;     // c74 row 122 a, %
    float mAttackFrequencyFactorDeathmatchMedium;   // c78 row 122 b, %
    float mAttackFrequencyFactorDeathmatchHard;     // c7c row 122 c, %
    float mInitialAttackFactorDeathmatchEasy;       // c80 row 123 a, %
    float mInitialAttackFactorDeathmatchMedium;     // c84 row 123 b, %
    float mInitialAttackFactorDeathmatchHard;       // c88 row 123 c, %
    U32 mUnknownc8c;                                // c8c never set: only the constructor of a zeroed one would
    U32 mUnknownc90;                                // c90 0; nothing else uses these four
    U32 mUnknownc94;                                // c94
    U32 mUnknownc98;                                // c98
    U32 mUnknownc9c;                                // c9c
    U32 mUnknownca0;                                // ca0 its number, modulo 10
    S32 mShipsDeathmatchEasy;                       // ca4 row 44 a
    S32 mShipsDeathmatchMedium;                     // ca8 row 44 b
    S32 mShipsDeathmatchHard;                       // cac row 44 c
    S32 mShipsEasy;                                 // cb0 row 5 a
    S32 mShipsMedium;                               // cb4 row 5 b
    S32 mShipsHard;                                 // cb8 row 5 c
    S32 mShipMinutes;                               // cbc row 118 a
    S32 mAllyAidEasy;                               // cc0 row 4 a in minutes, kept as ms
    S32 mAllyAidMedium;                             // cc4 row 4 b in minutes, kept as ms
    S32 mAllyAidHard;                               // cc8 row 4 c in minutes, kept as ms
    S32 mUnknownccc;                                // ccc the population it lets itself have: FUN_0042f7a5
    S32 mCarriersMax;                               // cd0 row 52 a
    S32 mAirExplorers;                              // cd4 row 10 a
    S32 mAttackEnemyChance;                         // cd8 row 25 a
    S32 mAttackClaimResourceChance;                 // cdc row 26 a
    S32 mAttackRevengeChance;                       // ce0 row 27 a
    S32 mUnknownce4;                                // ce4 row 13 b: the attack group's size
    S32 mUnknownce8;                                // ce8 row 13 a
    S32 mAttackFrequencyFactorEasy;                 // cec row 7 a
    S32 mAttackFrequencyFactorHard;                 // cf0 row 7 b
    S32 mAttackDelayMax;                            // cf4 row 19 b
    S32 mAttackDelayMin;                            // cf8 row 19 a
    S32 mAttackFrequencyMax;                        // cfc row 6 b
    S32 mAttackFrequencyMin;                        // d00 row 6 a
    S32 mUnknownd04;                                // d04 row 18 a: minutes a map's size more delays the first attack
    S32 mInitialAttackFactorEasy;                   // d08 row 2 a
    S32 mInitialAttackFactorHard;                   // d0c row 2 b
    U32 mUnknownd10;                                // d10 1; nothing else uses these four
    U32 mUnknownd14;                                // d14
    U32 mUnknownd18;                                // d18
    U32 mUnknownd1c;                                // d1c
    S32 mInitialAttackDelayBoundMax;                // d20 row 19 b
    S32 mInitialAttackDelayBoundMin;                // d24 row 19 a
    S32 mInitialAttackDelayMax;                     // d28 row 1 b
    S32 mInitialAttackDelayMin;                     // d2c row 1 a
    S32 mAttackGroupFactorEasy;                     // d30 row 11 a
    S32 mAttackGroupFactorMedium;                   // d34 row 11 b
    S32 mAttackGroupFactorHard;                     // d38 row 11 c
    S32 mLastAttackBuildings;                       // d3c row 120 a
    S32 mUnknownd40;                                // d40 row 17 a
    S32 mUnknownd44;                                // d44 row 16 a
    S32 mUnitCostEasy;                              // d48 row 96 a
    S32 mUnitCostHard;                              // d4c row 96 b
    S32 mDefenseGroupSizeMax;                       // d50 row 87 b
    S32 mDefenseGroupSizeMin;                       // d54 row 87 a
    S32 mEpochMinutesMax;                           // d58 row 28 b
    S32 mEpochMinutesMin;                           // d5c row 28 a
    S32 mEpochFactorEasy;                           // d60 row 29 a
    S32 mEpochFactorHard;                           // d64 row 29 b
    S32 mUnknownd68;                                // d68 row 102 a: minutes after another's advance to its own, at least
    S32 mUnknownd6c;                                // d6c row 102 b: at most
    S32 mExpansionSecondsEasy;                      // d70 row 97 a
    S32 mExpansionSecondsMedium;                    // d74 row 97 b
    S32 mExpansionSecondsHard;                      // d78 row 97 c
    S32 mHeroesMax;                                 // d7c row 51 a
    S32 mImprovementsPerUnit;                       // d80 row 47 a
    S32 mImprovedUnits;                             // d84 row 46 a
    S32 mDefenseReplenishDelayMax;                  // d88 row 89 b
    S32 mDefenseReplenishDelayMin;                  // d8c row 89 a
    S32 mLandExplorers;                             // d90 row 8 a
    S32 mUnknownd94;                                // d94 row 86 a
    S32 mAntiAirMax;                                // d98 row 109 c
    S32 mAirportsMax;                               // d9c row 36 c
    S32 mArcheryRangesMax;                          // da0 row 31 c
    S32 mBarracksMax;                               // da4 row 30 c
    S32 mDocksMax;                                  // da8 row 33 c
    S32 mGranariesMax;                              // dac row 41 c
    S32 mHospitalsMax;                              // db0 row 40 c
    S32 mCyberFactoriesMax;                         // db4 row 37 c
    S32 mCyberLaboratoriesMax;                      // db8 row 42 c
    S32 mNavalYardsMax;                             // dbc row 35 c
    S32 mSiegeFactoriesMax;                         // dc0 row 34 c
    S32 mStablesMax;                                // dc4 row 32 c
    S32 mTankFactoriesMax;                          // dc8 row 108 c
    S32 mTemplesMax;                                // dcc row 39 c
    S32 mTowersMax;                                 // dd0 row 95 b
    S32 mUniversitiesMax;                           // dd4 row 38 c
    S32 mMilitaryBuildingsMinEasy;                  // dd8 row 103 a
    S32 mMilitaryBuildingsMinDeathmatchEasy;        // ddc row 103 b
    S32 mMilitaryBuildingsMinMedium;                // de0 row 106 a
    S32 mMilitaryBuildingsMinDeathmatchMedium;      // de4 row 106 b
    S32 mMilitaryBuildingsMinHard;                  // de8 row 104 a
    S32 mMilitaryBuildingsMinDeathmatchHard;        // dec row 104 b
    S32 mPopulationFactorEasy;                      // df0 row 98 a
    S32 mPopulationFactorMedium;                    // df4 row 98 b
    S32 mPopulationFactorHard;                      // df8 row 98 c
    S32 mPriestsMax;                                // dfc row 49 a
    S32 mProphetsMax;                               // e00 row 50 a
    S32 mResearchSeconds;                           // e04 row 15 a
    S32 mResearchFactorEasy;                        // e08 row 23 a
    S32 mResearchFactorHard;                        // e0c row 23 b
    S32 mDropOffDistance;                           // e10 row 14 a
    S32 mExtraResources;                            // e14 row 101 a
    S32 mSeaExplorers;                              // e18 row 9 a
    S32 mTownCenterUpgradeSeconds;                  // e1c row 99 a
    S32 mPrioritiesMore;                            // e20 row 66 a
    S32 mUnknowne24;                                // e24 row 65 a: seconds: no training and no advance if it attacks within these
    S32 mUnknowne28;                                // e28 row 64 a: seconds: tries to advance if it's time within these
    S32 mUnknowne2c;                                // e2c row 58 a: what it has to have of a resource to train
    S32 mUnknowne30;                                // e30 row 56 a: to gather
    S32 mUnknowne34;                                // e34 row 55 a: to advance
    S32 mUnknowne38;                                // e38 row 62 a: to explore
    S32 mUnknowne3c;                                // e3c row 61 a: to defend
    S32 mUnknowne40;                                // e40 row 59 a: to build
    S32 mUnknowne44;                                // e44 row 60 a: for task 5
    S32 mUnknowne48;                                // e48 row 57 a: to do research
    S32 mUnknowne4c;                                // e4c row 63 a: to improve units
    S32 mAntiAirPerUnits;                           // e50 row 109 a
    S32 mAirportsPerUnits;                          // e54 row 36 a
    S32 mArcheryRangesPerUnits;                     // e58 row 31 a
    S32 mBarracksPerUnits;                          // e5c row 30 a
    S32 mDocksPerUnits;                             // e60 row 33 a
    S32 mGranariesPerUnits;                         // e64 row 41 a
    S32 mHospitalsPerUnits;                         // e68 row 40 a
    S32 mCyberFactoriesPerUnits;                    // e6c row 37 a
    S32 mCyberLaboratoriesPerUnits;                 // e70 row 42 a
    S32 mNavalYardsPerUnits;                        // e74 row 35 a
    S32 mSiegeFactoriesPerUnits;                    // e78 row 34 a
    S32 mStablesPerUnits;                           // e7c row 32 a
    S32 mTankFactoriesPerUnits;                     // e80 row 108 a
    S32 mTemplesPerUnits;                           // e84 row 39 a
    S32 mTowersPerUnits;                            // e88 row 95 a
    S32 mUniversitiesPerUnits;                      // e8c row 38 a
    S32 mCapitolUpgradeSeconds;                     // e90 row 100 a
    S32 mFlameThrowers;                             // e94 row 113 a
    S32 mTownGuardUpdateEasy;                       // e98 row 114 a in minutes, kept as ms
    S32 mTownGuardUpdateMedium;                     // e9c row 114 b in minutes, kept as ms
    S32 mTownGuardUpdateHard;                       // ea0 row 114 c in minutes, kept as ms
    S32 mTownGuardUpdateDeathmatchEasy;             // ea4 row 115 a in minutes, kept as ms
    S32 mTownGuardUpdateDeathmatchMedium;           // ea8 row 115 b in minutes, kept as ms
    S32 mTownGuardUpdateDeathmatchHard;             // eac row 115 c in minutes, kept as ms
    S32 mDefenseUpdateEasy;                         // eb0 row 88 a in minutes, kept as ms
    S32 mDefenseUpdateMedium;                       // eb4 row 88 b in minutes, kept as ms
    S32 mDefenseUpdateHard;                         // eb8 row 88 c in minutes, kept as ms
    S32 mDefenseUpdateDeathmatchEasy;               // ebc row 116 a in minutes, kept as ms
    S32 mDefenseUpdateDeathmatchMedium;             // ec0 row 116 b in minutes, kept as ms
    S32 mDefenseUpdateDeathmatchHard;               // ec4 row 116 c in minutes, kept as ms
    S32 mIslandExpansionMinutesEasy;                // ec8 row 121 a
    S32 mIslandExpansionMinutesMedium;              // ecc row 121 b
    S32 mIslandExpansionMinutesHard;                // ed0 row 121 c
    U32 mUnknowned4;                                // ed4 0; nothing else uses it
    U32 mUnknowned8;                                // ed8 when it attacks next
    U32 mUnknownedc;                                // edc when it chooses its tasks next
    U32 mUnknownee0;                                // ee0 when it was last hurt
    U32 mUnknownee4;                                // ee4 when it looks at its population limit next
    U32 mUnknownee8;                                // ee8 when it takes one more resource area
    U32 mUnknowneec;                                // eec row 105 b in minutes, kept as ms
    U32 mUnknownef0;                                // ef0 when it goes to another island
    bool mAttacks;                                  // ef4
    bool mUnknownef5;                               // ef5 it has had its first update
    bool mUnknownef6;                               // ef6 mUnknownedc is set
    bool mUnknownef7;                               // ef7 a citizen of its was hurt
    bool mUnknownef8;                               // ef8 a building was
    bool mUnknownef9;                               // ef9 it plays at all
    bool mUnknownefa;                               // efa islands with 10 fish or more
    bool mPaysOnePercent;                           // efb the cheat of its prices
    bool mBuildsAndRepairs;                         // efc
    bool mExplores;                                 // efd
    bool mUnknownefe;                               // efe
    bool mGathers;                                  // eff
    bool mDefends;                                  // f00
    bool mUnknownf01;                               // f01
    bool mIgnoresHumansLevel;                       // f02 then it has the limits of its own
    bool mUnknownf03;                               // f03
    bool mUnknownf04;                               // f04 it was loaded: its resource areas are to be completed
    bool mHasAttacked;                              // f05
#ifdef PORT

    std::map<U32, U32> mLastSeen;                   // the others' units, by their numbers, and when that was
    U32 mNextLook;
#endif

    static const UString DAT_008cf598;            // the names of what it saves
    static const UString DAT_008cf580;

#ifdef PORT
    // The Art of Conquest's, by where they are in its class (saved only so far)
    S32 mConquestf14;
    S32 mConquestf1c;
    S32 mConquestf18;
    S32 mConquestf20;
    S32 mSpaceDocksPerUnits;                        // eb8 row 117 a (these two our names)
    S32 mSpaceDocksMax;                             // dfc row 117 c
    U32 mFavoriteSpace;                             // be8 in The Art of Conquest, like mFavoriteLand
#endif
};

ASSERT_SIZE(EEComputerPlayer, 0xf08);

#endif
