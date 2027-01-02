// What changes the costs of a search over the graph for those that keep away from
// others, and for the computer player's groups that attack: how strong the others are
// where the way goes, walls, gates and water. docs/PATHFINDING.md.
#ifndef EE_EEAIGRAPHPATHGOALMODIFIERS_H
#define EE_EEAIGRAPHPATHGOALMODIFIERS_H

#include "EEAIGraphPathGoalModifierBase.h"

class EECPAttackSubGroup;

// How much of each cost counts: 1 all of it, 0 nothing (our names)
struct EERouteFactors {
    EERouteFactors(float factor) { FUN_0044e4aa(factor); }

    // all the same
    void FUN_0044e4aa(float factor)
    {
        for (S32 i = 0; i < 15; i++)
            (&mForest)[i] = factor;
    }
#ifdef PORT
    float Space() const { return mUnknown18[4]; }       // (our name) The Art of Conquest's
#endif

    float mForest;                              // 0
    float mWater;                               // 4   0: a way over the corner of two waters needs water between
    float mGate;                                // 8
    float mWall;                                // c
    float mInfluence;                           // 10
    float mCliff;                               // 14
    float mUnknown18[9];                        // 18  nothing reads them
};

class EEAIGPGModiferUseInfluenceCostsBase : public EEAIGraphPathGoalModifierBase {
public:
    EEAIGPGModiferUseInfluenceCostsBase(S32 player, S32 enemy, const EERouteFactors &factors);
    EEAIGPGModiferUseInfluenceCostsBase(S32 player, S32 enemy);         // with factors that are all 0

    // how strong the others are where a step goes, and 1: all that aren't friends, or
    // only mEnemy
    virtual U32 FUN_0041404d(EEAIAStarGraphNode *from, EEAIPathSubSector *to, bool isAll);

    EERouteFactors mFactors;                    // c
    S32 mPlayer;                                // 48  the number of the player it's for
    S32 mEnemy;                                 // 4c  and of the one it's against, or -1
};

ASSERT_SIZE(EEAIGPGModiferUseInfluenceCostsBase, 0x50);

// Has a search for a way keep clear of a player's enemies.
class EEAIGPModifierEnemyAvoidance : public EEAIGPGModiferUseInfluenceCostsBase {
public:
    EEAIGPModifierEnemyAvoidance(U32 player);
    virtual S32 FUN_00414b89(EEAIAStarGraphNode *from, EEAIPathSubSector *to);
    virtual bool FUN_00414b8f(EEAIPathSubSector *subSector, EEAIPathSubSector *from);
};

ASSERT_SIZE(EEAIGPModifierEnemyAvoidance, 0x50);

// For a group that goes over land. Walls and gates can be gone through, at a cost.
class EEAIGPGModifierLandAttackSubGroupRoutePlanner : public EEAIGPGModiferUseInfluenceCostsBase {
public:
    EEAIGPGModifierLandAttackSubGroupRoutePlanner(EECPAttackSubGroup *subGroup, U16 from, U16 to, bool isAnyContinent,
                                                  const EERouteFactors &factors);
    virtual S32 FUN_00414b89(EEAIAStarGraphNode *from, EEAIPathSubSector *to);
    virtual bool FUN_00414b8f(EEAIPathSubSector *subSector, EEAIPathSubSector *from);

    EECPAttackSubGroup *mSubGroup;              // 50
    U16 mFrom;                                  // 54  the continents that it goes from and to
    U16 mTo;                                    // 56
    bool mIsAnyContinent;                       // 58  whether others cost nothing more
    bool mKeepsWalls;                           // 59  walls of its own and of friends aren't gone through; always
};

ASSERT_SIZE(EEAIGPGModifierLandAttackSubGroupRoutePlanner, 0x5c);

// Keeps away from walls, whosever they are.
class EEAIGPGModifierLandWallAvoider : public EEAIGPGModifierLandAttackSubGroupRoutePlanner {
public:
    EEAIGPGModifierLandWallAvoider(EECPAttackSubGroup *subGroup, U16 from, U16 to, bool isAnyContinent,
                                   const EERouteFactors &factors)
        : EEAIGPGModifierLandAttackSubGroupRoutePlanner(subGroup, from, to, isAnyContinent, factors) {}
    virtual S32 FUN_00414b89(EEAIAStarGraphNode *from, EEAIPathSubSector *to);
};

ASSERT_SIZE(EEAIGPGModifierLandWallAvoider, 0x5c);

// For where a computer player's walls go.
class EEAIGPGModifierComputerPlayerWallPlanner : public EEAIGPGModiferUseInfluenceCostsBase {
public:
    EEAIGPGModifierComputerPlayerWallPlanner(S32 player, S32 enemy);
    virtual S32 FUN_00414b89(EEAIAStarGraphNode *from, EEAIPathSubSector *to);
    virtual bool FUN_00414b8f(EEAIPathSubSector *subSector, EEAIPathSubSector *from);
    // whether a gate there lets a player through that isn't an enemy, open or not
    virtual bool FUN_00414780(EEAIPathSubSector *subSector, U32 player);
};

ASSERT_SIZE(EEAIGPGModifierComputerPlayerWallPlanner, 0x50);

class EEAIGPGModifierSeaRoutePlanner : public EEAIGPGModiferUseInfluenceCostsBase {
public:
    EEAIGPGModifierSeaRoutePlanner(S32 player, EECPAttackSubGroup *subGroup, const EERouteFactors &factors);
    virtual S32 FUN_00414b89(EEAIAStarGraphNode *from, EEAIPathSubSector *to);
    virtual bool FUN_00414b8f(EEAIPathSubSector *subSector, EEAIPathSubSector *from);

    EECPAttackSubGroup *mSubGroup;              // 50
};

ASSERT_SIZE(EEAIGPGModifierSeaRoutePlanner, 0x54);

class EEAIGPGModifierHelicopterAttackSubGroupRoutePlanner : public EEAIGPGModiferUseInfluenceCostsBase {
public:
    EEAIGPGModifierHelicopterAttackSubGroupRoutePlanner(EECPAttackSubGroup *subGroup, const EERouteFactors &factors);
    virtual S32 FUN_00414b89(EEAIAStarGraphNode *from, EEAIPathSubSector *to);

    EECPAttackSubGroup *mSubGroup;              // 50
};

ASSERT_SIZE(EEAIGPGModifierHelicopterAttackSubGroupRoutePlanner, 0x54);

class EEAIGPGModifierAirplaneAttackSubGroupRoutePlanner : public EEAIGPGModiferUseInfluenceCostsBase {
public:
    EEAIGPGModifierAirplaneAttackSubGroupRoutePlanner(EECPAttackSubGroup *subGroup, const EERouteFactors &factors);
    virtual S32 FUN_00414b89(EEAIAStarGraphNode *from, EEAIPathSubSector *to);

    EECPAttackSubGroup *mSubGroup;              // 50
};

ASSERT_SIZE(EEAIGPGModifierAirplaneAttackSubGroupRoutePlanner, 0x54);

// What has a storm of the weather go where it suits it. The base's name is RTTI's.
class EEAIGPGModifierStormRoutePlannerBase : public EEAIGraphPathGoalModifierBase {
public:
    virtual bool FUN_00414b8f(EEAIPathSubSector *subSector, EEAIPathSubSector *from) { return true; }
};

ASSERT_SIZE(EEAIGPGModifierStormRoutePlannerBase, 0xc);

// Along coasts.
class EEAIGPGModifierStormRoutePlannerRain : public EEAIGPGModifierStormRoutePlannerBase {
public:
    virtual S32 FUN_00414b89(EEAIAStarGraphNode *from, EEAIPathSubSector *to);
};

ASSERT_SIZE(EEAIGPGModifierStormRoutePlannerRain, 0xc);

// Over hills and cliffs.
class EEAIGPGModifierStormRoutePlannerSnow : public EEAIGPGModifierStormRoutePlannerBase {
public:
    virtual S32 FUN_00414b89(EEAIAStarGraphNode *from, EEAIPathSubSector *to);
};

ASSERT_SIZE(EEAIGPGModifierStormRoutePlannerSnow, 0xc);

#endif
