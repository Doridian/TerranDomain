// "Scenario Manager\EESMEffect.cpp" by the order of .text; the name is the class's.
#define U2DPOINT_INLINE
#include "EESMEffect.h"

#include "../common/Spend.h"
#include "../lle/ErrorSystem.h"
#include "../lle/FSFile.h"
#include "../lle/SESoundManager.h"
#include "CivilizationBuilder.h"
#include "DeleteAll.h"
#include "EEAIContinent.h"
#include "EEAIContinentManager.h"
#include "EEAIRectangleArea.h"
#include "EECalamityManager.h"
#include "EECPAGTask.h"
#include "EECPAttackCommander.h"
#include "EECPCombatManager.h"
#include "EECPCombatStrategy.h"
#include "EECPIntelligence.h"
#include "EECPUnitRequirement.h"
#include "EEUnitBehavior.h"
#include "EEUGPatrol.h"
#include "EEUGExplore.h"
#include "EETown.h"
#include "EEGoalQueueContainer.h"
#include "EESelectedGroup.h"
#include "EEWUnitsOffMapInfo.h"
#include "EEAirTrafficControl.h"
#include "EEUCTransport.h"
#include "EEUGUnloadTransport.h"
#include "EEUGLoadTransport.h"
#include "EEUGLoadGarrison.h"
#include "EEUGHealUnit.h"
#include "EEUGGather.h"
#include "EEUGCastCalamity.h"
#include "EEUGAttackUnit.h"
#include "EEPPatrolGroup.h"
#include "EEComputerPlayerBuildings.h"
#include "EEActiveGroup.h"
#include "EECalamityClass.h"
#include "EEComputerPlayer.h"
#include "EEEffectManager.h"
#include "EEGraphicEffect.h"
#include "EEGraphics.h"
#include "EEMap.h"
#include "EEMiniMap.h"
#include "EEPhysics.h"
#include "EEPlayer.h"
#include "EEUGLocation.h"
#include "EETechTree.h"
#include "EEScenarioManager.h"
#include "EESMObject.h"
#include "EESMArea.h"
#include "EESMDialogMessage.h"
#include "EESMPlaces.h"
#include "EESoundObject.h"
#include "EEUCGate.h"
#include "EESMTrigger.h"
#include "EEUIManager.h"
#include "EEUISCIFormManager.h"
#include "EEUserInterface.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "UnitAIWords.h"
#include "UnitFunctions.h"
#include "../common/Fixes.h"
#ifdef PORT
#include "../common/Edition.h"
#include "EESMCondition.h"

#include <stdlib.h>
#include <string>
#endif

#include <algorithm>

// a unit class of a player's (the name is ours)
struct EESMPlayersClass {
    EESMPlayersClass() { mUnitClass = 0; mPlayer = 0; }
    bool operator==(const EESMPlayersClass &other) const
    {
        return mUnitClass == other.mUnitClass && mPlayer == other.mPlayer;
    }

    U32 mUnitClass;
    U32 mPlayer;
};

inline void SetNumber(float &field, float number) { field = number; }
#ifdef PORT
inline void SetPercent(float &field, KEPT number) { field = number * (float)(1.0f / 100.0f); }
#else
inline void SetPercent(float &field, S32 number) { field = number / 100.0f; }       // VC6 makes it the same
inline void SetPercent(float &field, float number) { field = number / 100.0f; }
#endif
const U32 kFirstClassProperty = 20;             // of these on, properties are a class's, not a unit's
#define LESS_OF(a, b) ((a) < (b) ? (a) : (b))
#define GREATER_OF(a, b) ((a) > (b) ? (a) : (b))

// The names of these are ours
const U32 kScenarioNews = 0x1b7;                // a sound
const U32 kUnitCameraObject = 359;              // unit classes
const U32 kLastGivenAway = 42;
const float kLeastTurn = 0.017453292f;          // a degree
const float kRadiansPerDegree = 0.017453292f;

// mUnknown160: an order to units (our names). On it, their number is a calamity's.
enum {
    kOrderUsual = 0,
    kOrderPatrol = 1,
    kOrderMove = 2,
    kOrderLoad = 3,
    kOrderUnload = 4,
    kOrderGarrison = 5,
    kOrderCalamities = 6
};

// Sets a number of a player's, or adds to it (what is taken away is negative by then)
#define CHANGE(value, how, change) \
    if ((how) == 0)                \
        (value) = (change);        \
    else                           \
        (value) += (change)

// The same for the tribute paid (0) or received (1), with its statistic
#define CHANGE_TRIBUTE(player, isReceived, resource, how, change)                                        \
    if ((how) == 0) {                                                                                    \
        (player)->mUnknownab8[isReceived][(resource) - 2] = (change);                                    \
        (player)->mStatistics.FUN_0055dc0d(                                                              \
            (isReceived) ? kStatisticTributeReceived : kStatisticTributePaid, change);                   \
    } else                                                                                               \
        (player)->FUN_004c00d8(isReceived, resource, change)

#ifdef PORT
// A property of the object with an ID, as the object's description names it. False without one
static bool GetProperty(U32 id, S32 &number)
{
    EESMObject *object = EEWorld::DAT_00918300.mScenarioManager->FindObject(id);

    if (object == NULL || object->mInRange == 0)
        return false;
    object->FUN_005b5cae(false);
    if (object->mUnits.empty())
        return false;
    number = object->FUN_005b6fa0(object->mProperty, object->mInPercent, EEWorld::DAT_00918300.GetUnit(object->mUnits[0]),
                                  0, 0);
    return true;
}

// How much of something a condition's player has
static bool GetQuantity(U32 id, S32 &number)
{
    EEScenarioManager *manager = EEWorld::DAT_00918300.mScenarioManager;
    EESMCondition *condition = manager->FUN_005a3019(id);
    std::vector<U32> players;

    if (condition == NULL || condition->mKind != kConditionQuantity)
        return false;
    manager->FUN_005a23f6(condition->mPlayers, &players, true);
    if (players.empty())
        return false;
    number = condition->FUN_005aacc4(players[0], condition->mQuantity);
    return true;
}

static bool GetCount(U32 id, S32 &number)
{
    EESMObject *object = EEWorld::DAT_00918300.mScenarioManager->FindObject(id);

    if (object == NULL)
        return false;
    object->FUN_005b5cae(false);
    number = object->mUnits.size();
    return true;
}

UWideString EESMEffect::GetFilledText() const
{
    // what stands for a number, before the four digits of an ID
    static const struct {
        const char *mName;
        bool (*mGet)(U32 id, S32 &number);
    } kNumbers[] = { { "/#OA", GetProperty }, { "/#PA", GetQuantity }, { "/#OC", GetCount } };
    const U32 kNameLength = 4;
    const U32 kIDLength = 4;
    std::string text(mText);

    if (!IsConquest())
        return mText;
    for (U32 i = 0; i < sizeof(kNumbers) / sizeof(kNumbers[0]); i++) {
        for (size_t at = 0; (at = text.find(kNumbers[i].mName, at)) != std::string::npos && at + kNameLength < text.size();) {
            S32 number;
            std::string shown;

            if (kNumbers[i].mGet(atoi(text.substr(at + kNameLength, kIDLength).c_str()), number))
                shown = std::to_string(number);
            text.replace(at, kNameLength + kIDLength, shown);
            at += shown.size();
        }
    }
    return UWideString(text.c_str());
}
#endif

EESMEffect::EESMEffect()
{
    FUN_005ab388();
}

EESMEffect::~EESMEffect()
{
}

void EESMEffect::FUN_005ab388()
{
    mName = "";
    mUnknown28 = "";
    mTextSeconds = 20;
    mText = "";
    mUnknown64 = "";
    mUnknown78 = "";
    mUnknown8c = "";
    mSound = "";
    mObjective = "";
    mUnknownc8 = 0;
    mUnknowncc = 0;
    mUnknownd4 = 7;
    mUnknownd8 = 7;
    mPlayers = 7;
    mUnknowne0 = 8;
    mTextAction = 0;
    mUnknownf4 = 0;
    mPlayerAction = 0;
    mTriggerAction = 0;
    mKind = 1;
    mObjectAction = 0;
    mTech = 0;
    mUnknown128 = 0;
    mArea12c = 0;
    mObject130 = 0;
    mUnknown134 = 15;
    mUnknown138 = 0;
    mWorldAction = 0;
    mObjectiveList = 0;
    mUnknown148 = 0;
    mUnknown11c = -1;
    mUnknown150 = 0;
    mUnknown154 = -1;
    mUnknown108 = 0;
    mUnknown14c = 0;
    mObject = 0;
    mUnknown15c = 0;
    mUnknown160 = 0;
    mArea164 = 0;
    mObject168 = 0;
    mUnknown16c = 1;
    mUnknown170 = 0;
    mUnknown174 = 0;
    mArea178 = 0;
    mObject17c = 0;
    mTrigger = 0;
    mUnknown18d = false;
    mClearsList = true;
    mUnknown18f = true;
    mUnknown190 = false;
    mUnknown191 = true;
    mUnknown192 = true;
    mUnknown110 = 0.0f;
    mUnknown193 = false;
    mComputerAction = 0;
    mArea120 = 0;
    mUnknowne8 = 0;
    mUnknown188 = false;
    mUnknown114 = 0;
    mUnknown118 = 0;
    mObjects.clear();
    mUnknownd0 = 8;
    mObject124 = 0;
    mUnknownec = 0;
    mUnknown189 = false;
    mUnknown18a = false;
    mUnknown18b = false;
    mID = 0;
    mUnknown18c = true;
}

// The enemy (or, for a player's own town, whom to keep in mind) that a computer player's group is made for
#define TASK_PLAYER(task, enemy, isEnemy)                                                    \
    (task).mPlayer = (isEnemy) ? EEWorld::DAT_00918300.GetPlayer((enemy)->GetPlayerNumber()) \
                               : EEWorld::DAT_00918300.GetPlayer(0)

void EESMEffect::FUN_005ab55d()
{
    std::vector<U32> units;                     // none: it takes those it finds
    std::vector<U32> players;
    EECPCombatStrategy strategy;
    EECPUnitRequirement requirement;
    EECPILocation place;
    EECPAGTask task;
    EEAIContinent *continent = NULL;
    EETown *town = NULL;                        // the last player's, if this one has none
    bool isAnyNumber = false;

    if (EEWorld::DAT_00918300.mScenarioManager == NULL)
        return;
    EEWorld::DAT_00918300.mScenarioManager->FUN_005a23f6(mPlayers, &players, true);
    for (S32 i = players.size() - 1; i >= 0; i--) {
        EEComputerPlayer *player = dynamic_cast<EEComputerPlayer *>(EEWorld::DAT_00918300.GetPlayer(players[i]));
        if (player == NULL)
            continue;
#ifdef PORT
        // not what the last one had
        town = NULL;
        continent = NULL;
        isAnyNumber = false;
#endif
        if (player->mTowns.size() > 0)
            town = player->mTowns[0];
        if (town == NULL) {
            continent = DAT_00917bc8.mContinents[DAT_00917bc8.FUN_00425db0(1)];
            if (continent == NULL)
                continent = DAT_00917bc8.mContinents[DAT_00917bc8.FUN_00425db0(0)];
            if (continent == NULL)
                continue;
        }
        EECPCombatManager *manager = player->GetCombatManager();
        if (town != NULL) {
            place.mArea = town->mID;
            place.mKind = kAreaTown;
        } else {
            place.mArea = continent->mID;
            place.mKind = kAreaContinent;
        }
        place.FUN_0047c879();
        task.mLocation = place;
        EEPlayer *enemy = manager->GetIntelligence()->FUN_0047d99a(player);
        TASK_PLAYER(task, enemy, enemy != NULL);
        task.mUnknown28 = 1;
        task.mUnknown30 = true;
        strategy.FUN_00473ca7();
        strategy.mUsesFavorites = false;
        strategy.mKind = kStrategyDefense;
        requirement.Clear();
        EESMObject *object = EEWorld::DAT_00918300.mScenarioManager->FUN_00579460(mObject124);
        if (object == NULL)
            continue;
        if (object->mCountFrom != 0 || object->mCountTo != 0) {
            S32 count = gPhysicsThread->FUN_005531c2(LESS_OF(object->mCountFrom, object->mCountTo),
                                                     GREATER_OF(object->mCountTo, object->mCountFrom));
            requirement.mCount = requirement.mLeft = count;
            if (!isAnyNumber) {
                strategy.mSize += count;
                strategy.mLeft = strategy.mSize + count;
#ifdef PORT
                strategy.mLeft = strategy.mSize;
#endif
            }
        } else {
            isAnyNumber = true;
            strategy.mSize = 0;
            strategy.mLeft = 0;
        }
        if (object->mType == 0) {
            if (EEUnitClass::DAT_009418a0[object->mDbObject] != NULL
                && EEUnitClass::DAT_009418a0[object->mDbObject]->mField_318) {
                requirement.mKind = kUnitsSpecified;
                requirement.mUnitClass = object->mDbObject;
                strategy.mRequirements.push_back(requirement);
            }
        } else if (object->mType <= 14) {
            requirement.mKind = kUnitsSpecified;
            requirement.mUnitClass = player->mFavoriteLand;
            strategy.mRequirements.push_back(requirement);
        } else if (object->mType < 71) {
            requirement.mKind = kUnitsSpecified;
            requirement.mUnknown1c = object->mType - 14;
            strategy.mRequirements.push_back(requirement);
        } else if (object->mType <= 112) {
            requirement.mKind = kUnitsSpecified;
            requirement.mFamily = object->mType - 70;
            strategy.mRequirements.push_back(requirement);
        }
        if (manager->FUN_0047067a(task, strategy, units))
            manager->mAttackCommander->FUN_0045106c(task, strategy, units);
    }
}

void EESMEffect::FUN_005ab8be()
{
    std::vector<U32> units;
    std::vector<U32> players;
    EECPCombatStrategy strategy;
    EECPUnitRequirement requirement;
    EECPILocation place;
    EECPAGTask task;
    EEPlayer *enemy = NULL;
    U32 area = 0;                               // where to; that of the last player's, if this one finds none
    U32 target = 0;                             // or to which unit
    U32 count = 0;                              // how many units the scenario names
    bool isAnyNumber = false;
    bool isContinent = false;

    if (EEWorld::DAT_00918300.mScenarioManager == NULL)
        return;
    EEWorld::DAT_00918300.mScenarioManager->FUN_005a23f6(mPlayers, &players, true);
    for (S32 i = players.size() - 1; i >= 0; i--) {
        EEComputerPlayer *player = dynamic_cast<EEComputerPlayer *>(EEWorld::DAT_00918300.GetPlayer(players[i]));
        if (player == NULL)
            continue;
#ifdef PORT
        area = target = count = 0;
        enemy = NULL;
        isAnyNumber = isContinent = false;
        units.clear();
        place = EECPILocation();
        task = EECPAGTask();
#endif
        EECPCombatManager *manager = player->GetCombatManager();
        task.mUnknown2c = 2;
        if (mUnknown189) {
            EESMArea *where = EEWorld::DAT_00918300.mScenarioManager->FUN_0056dfb7(mArea120);
            if (where != NULL && !where->FUN_005aa1aa() && !where->FUN_005aa1bf()) {
                for (S32 j = DAT_00917bc8.mRectangleAreas.size() - 1; j >= 0; j--) {
                    if (DAT_00917bc8.mRectangleAreas[j] != NULL
                        && DAT_00917bc8.mRectangleAreas[j]->mUnknown78 == where->mID) {
                        area = DAT_00917bc8.mRectangleAreas[j]->mID;
                        break;
                    }
                }
                if (area == 0) {
                    S32 x = where->mPoint.GetX();
                    S32 y = where->mPoint.GetY();
                    if (x >= 0 && y >= 0) {
                        EEAIContinent *continent = DAT_00917bc8.FUN_0041c537(x, y);
                        if (continent != NULL) {
                            area = continent->mID;
                            isContinent = true;
                        }
                    }
                }
            }
        }
        if (!mUnknown189) {
            EESMObject *object = EEWorld::DAT_00918300.mScenarioManager->FUN_00579460(mObject124);
            if (object != NULL && object->mUnits.size() > 0) {
                target = object->mUnits[0];
                for (S32 j = object->mUnits.size() - 1; j >= 0; j--) {
                    EEComplexUnit *unit = dynamic_cast<EEComplexUnit *>(EEWorld::DAT_00918300.GetUnit(object->mUnits[j]));
                    if (unit != NULL && unit->mHitPoints > 0) {
                        target = unit->GetUnitID();
                        task.FUN_00442246(unit);
                    }
                }
            }
        }
        if (area != 0) {
            place.mArea = area;
            place.mKind = isContinent ? kAreaContinent : kLocationRectangle;
            place.FUN_0047c879();
            task.mLocation = place;
            enemy = manager->GetIntelligence()->FUN_0047d99a(player);
        } else if (target != 0) {
            EEComplexUnit *unit = dynamic_cast<EEComplexUnit *>(EEWorld::DAT_00918300.GetUnit(target));
            if (unit != NULL) {
                enemy = unit->GetPlayer();
                if (unit->mUnknown1d8 != NULL)
                    place.mTile = unit->mUnknown1d8->GetTilePoint();
                else
                    place.mTile = unit->GetTilePoint();
                task.mLocation = place;
            } else {
                enemy = manager->GetIntelligence()->FUN_0047d99a(player);
            }
        }
        TASK_PLAYER(task, enemy, enemy != NULL && enemy != player);
        task.mUnknown30 = true;
        if (mUnknown18a) {
            if (target != 0) {
                if (task.mTarget != NULL && task.mTarget->GetPlayer() != player
                    && player->mIsEnemy[task.mTarget->GetPlayer()->GetPlayerNumber()] != 0)
                    task.mUnknown28 = 7;
                else
                    task.mUnknown28 = 1;
            } else {
                task.mUnknown28 = 2;
            }
        } else {
            task.mUnknown28 = 1;
        }
        strategy.FUN_00473ca7();
        strategy.mUsesFavorites = mUnknown18b;
        strategy.mKind = mUnknown18a ? kStrategyDeathmatchAttack : kStrategyDeathmatchDefense;
        for (S32 k = mObjects.size() - 1; k >= 0; k--) {
            requirement.Clear();
            EESMObject *object = EEWorld::DAT_00918300.mScenarioManager->FUN_00579460(mObjects[k]);
            if (object == NULL)
                continue;
            if (object->FUN_005b5cae(false) && !object->mUnits.empty()) {
                count += object->mUnits.size();
                units.insert(units.end(), object->mUnits.begin(), object->mUnits.end());
                continue;
            }
            if (object->mCountFrom != 0 || object->mCountTo != 0) {
                S32 number = gPhysicsThread->FUN_005531c2(LESS_OF(object->mCountFrom, object->mCountTo),
                                                          GREATER_OF(object->mCountTo, object->mCountFrom));
                requirement.mCount = requirement.mLeft = number;
                if (!isAnyNumber) {
                    strategy.mSize += number;
                    strategy.mLeft = strategy.mSize + number;
#ifdef PORT
                    strategy.mLeft = strategy.mSize;
#endif
                }
            } else {
                isAnyNumber = true;
                strategy.mSize = 0;
                strategy.mLeft = 0;
            }
            if (object->mType == 0) {
                if (EEUnitClass::DAT_009418a0[object->mDbObject] != NULL
                    && EEUnitClass::DAT_009418a0[object->mDbObject]->mField_318) {
                    requirement.mKind = kUnitsSpecified;
                    requirement.mUnitClass = object->mDbObject;
                    strategy.mRequirements.push_back(requirement);
                }
            } else if (object->mType <= 14) {
                requirement.mKind = kUnitsSpecified;
                requirement.mUnitClass = player->mFavoriteLand;
                strategy.mRequirements.push_back(requirement);
            } else if (object->mType < 71) {
                requirement.mKind = kUnitsSpecified;
                requirement.mUnknown1c = object->mType - 14;
                strategy.mRequirements.push_back(requirement);
            } else if (object->mType <= 112) {
                requirement.mKind = kUnitsSpecified;
                requirement.mFamily = object->mType - 70;
                strategy.mRequirements.push_back(requirement);
            }
        }
        // the units that it doesn't have, or that can't fight now, are left out
        for (S32 m = units.size() - 1; m >= 0; m--) {
            EEUnit *unit = EEWorld::DAT_00918300.GetUnit(units[m]);
            if (unit != NULL && unit->GetComplexUnit() != NULL && unit->GetPlayer() == player && unit->mHitPoints > 0
                && player->GetCombatManager()->FUN_004707d8(unit->GetComplexUnit())) {
                EEComplexUnit *complexUnit = unit->GetComplexUnit();
                if (complexUnit->mUnknown341 == true)
                    complexUnit->SetUnknown341(false);
            } else {
                units.erase(units.begin() + m);
            }
        }
        if (manager->FUN_0047067a(task, strategy, units))
            manager->mAttackCommander->FUN_0045106c(task, strategy, units);
    }
}

void EESMEffect::FUN_005ac03f()
{
    std::vector<U32> units;                     // not used
    std::vector<U32> players;
    U32 area = 0;                               // the last player's, if this one finds none

    if (EEWorld::DAT_00918300.mScenarioManager == NULL)
        return;
    EEWorld::DAT_00918300.mScenarioManager->FUN_005a23f6(mPlayers, &players, true);
    for (S32 i = players.size() - 1; i >= 0; i--) {
        EEComputerPlayer *player = dynamic_cast<EEComputerPlayer *>(EEWorld::DAT_00918300.GetPlayer(players[i]));
        if (player == NULL)
            continue;
#ifdef PORT
        area = 0;
#endif
        EECPCombatManager *manager = player->GetCombatManager();
        EESMArea *where = EEWorld::DAT_00918300.mScenarioManager->FUN_0056dfb7(mArea120);
        if (where != NULL && !where->FUN_005aa1aa() && !where->FUN_005aa1bf()) {
            for (S32 j = DAT_00917bc8.mRectangleAreas.size() - 1; j >= 0; j--) {
                if (DAT_00917bc8.mRectangleAreas[j] != NULL
                    && DAT_00917bc8.mRectangleAreas[j]->mUnknown78 == where->mID) {
                    area = DAT_00917bc8.mRectangleAreas[j]->mID;
                    break;
                }
            }
            if (area == 0) {
                S32 x = where->mPoint.GetX();
                S32 y = where->mPoint.GetY();
                if (x >= 0 && y >= 0) {
                    EEAIContinent *continent = DAT_00917bc8.FUN_0041c537(x, y);
                    if (continent != NULL)
                        area = continent->mID;
                }
            }
        }
        U32 target = -1;
        EESMObject *object = EEWorld::DAT_00918300.mScenarioManager->FUN_00579460(mObject124);
        if (object != NULL && object->mUnits.size() > 0) {
            target = object->mUnits[0];
            for (S32 k = object->mUnits.size() - 1; k >= 0; k--) {
                EEComplexUnit *unit = dynamic_cast<EEComplexUnit *>(EEWorld::DAT_00918300.GetUnit(object->mUnits[k]));
                if (unit != NULL && unit->mHitPoints > 0)
                    target = unit->GetUnitID();
            }
        }
        if (mUnknown18c && !manager->FUN_004706de(area, target, mUnknown18a))
            continue;
        if (mUnknown18a) {
            if (mUnknown18c)
                manager->FUN_0046f289(target, area);
            else if (target != -1)
                manager->FUN_004716f9(target, true);
            else
                manager->FUN_004718ba(area, false);
        } else {
            if (mUnknown18c)
                manager->FUN_0046f3a6(target, area);
            else if (target != -1)
                manager->FUN_004716f9(target, true);
            else
                manager->FUN_004718ba(area, false);
        }
    }
}

void EESMEffect::FUN_005ac31b(const EESMEffect *other)
{
    mName = other->mName;
    mUnknown28 = other->mUnknown28;
    mText = other->mText;
    mUnknown64 = other->mUnknown64;
    mUnknown78 = other->mUnknown78;
    mUnknown8c = other->mUnknown8c;
    mSound = other->mSound;
    mObjective = other->mObjective;
    mUnknownc8 = other->mUnknownc8;
    mUnknowncc = other->mUnknowncc;
    mTextSeconds = other->mTextSeconds;
    mUnknownd4 = other->mUnknownd4;
    mUnknownd8 = other->mUnknownd8;
    mPlayers = other->mPlayers;
    mUnknowne0 = other->mUnknowne0;
    mTextAction = other->mTextAction;
    mUnknownf4 = other->mUnknownf4;
    mPlayerAction = other->mPlayerAction;
    mTriggerAction = other->mTriggerAction;
    mKind = other->mKind;
    mObjectAction = other->mObjectAction;
    mTech = other->mTech;
    mUnknown128 = other->mUnknown128;
    mArea12c = other->mArea12c;
    mObject130 = other->mObject130;
    mUnknown134 = other->mUnknown134;
    mUnknown138 = other->mUnknown138;
    mWorldAction = other->mWorldAction;
    mObjectiveList = other->mObjectiveList;
    mUnknown148 = other->mUnknown148;
    mUnknown150 = other->mUnknown150;
    mUnknown154 = other->mUnknown154;
    mUnknown11c = other->mUnknown11c;
    mUnknown108 = other->mUnknown108;
    mUnknown14c = other->mUnknown14c;
    mObject = other->mObject;
    mUnknown15c = other->mUnknown15c;
    mUnknown160 = other->mUnknown160;
    mArea164 = other->mArea164;
    mObject168 = other->mObject168;
    mUnknown16c = other->mUnknown16c;
    mUnknown170 = other->mUnknown170;
    mUnknown174 = other->mUnknown174;
    mArea178 = other->mArea178;
    mObject17c = other->mObject17c;
    mTrigger = other->mTrigger;
    mUnknown18d = other->mUnknown18d;
    mClearsList = other->mClearsList;
    mUnknown18f = other->mUnknown18f;
    mUnknown190 = other->mUnknown190;
    mUnknown191 = other->mUnknown191;
    mUnknown192 = other->mUnknown192;
    mUnknown193 = other->mUnknown193;
    mComputerAction = other->mComputerAction;
    mArea120 = other->mArea120;
    mUnknowne8 = other->mUnknowne8;
    mUnknown188 = other->mUnknown188;
    mUnknown110 = other->GetUnknown110();
    mUnknown114 = other->mUnknown114;
    mUnknown118 = other->mUnknown118;
    mObjects = other->mObjects;
    mUnknownd0 = other->mUnknownd0;
    mObject124 = other->mObject124;
    mUnknownec = other->mUnknownec;
    mUnknown189 = other->mUnknown189;
    mUnknown18c = other->mUnknown18c;
    mID = other->mID;
#ifdef PORT
    mUnknown3c = other->mUnknown3c;
    mUnknown18a = other->mUnknown18a;
    mUnknown18b = other->mUnknown18b;
#endif
}

void EESMEffect::FUN_005ac64e()
{
    std::vector<U32> players;
    EESMObject *object = EEWorld::DAT_00918300.mScenarioManager->FUN_00579460(mObject);
    U32 i;

    if (object != NULL) {
        if (object->GetUnknown80() || object->GetInArea() != 0 || object->GetInRange() != 0 || object->GetIsNear() != 0
            || object->GetUnknown7c() != 0 || object->GetUnknown78() != 0 || object->GetUnknown74() != 0 || object->GetAmongObject() != 0)
            object->FUN_005b5cae(false);
        U32 count = object->mUnits.size();
        if (count != 0) {
            for (i = 0; i < count; i++) {
                EEUnit *unit = EEWorld::DAT_00918300.GetUnit(object->mUnits[i]);
                if (unit != NULL && unit->mHitPoints > 0)
                    unit->GetUpgrade()->FUN_005b4775(FUN_005b4fac());
            }
        } else {
            EEWorld::DAT_00918300.mScenarioManager->FUN_005a23f6(object->GetPlayers(), &players, true);
            for (i = 0; i < players.size(); i++) {
                S32 index = object->FUN_005b636a();
                if (index >= 0) {
                    EEUnitClass *unitClass = EEUnitClass::DAT_009418a0[index];
                    EEWorld::DAT_00918300.GetPlayer(players[i])->GetUpgrade(unitClass->GetIndex())->FUN_005b4775(FUN_005b4fac());
                }
            }
        }
        if (gUIManager->mUnknown12c != NULL)
            gUIManager->mUnknown12c->mUnknown5df = true;
    }
    SPEND(12, players.size());
}

void EESMEffect::FUN_005ac7f5(S32 playerNumber, U32 what, U32 how, S32 amount)
{
    EESMEffect effect;
    S32 change = amount;

    if (how == 2)
        change = -amount;
    EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(playerNumber);
    if (player != NULL) {
        switch (what) {
        case 0:
            FUN_005ac7f5(playerNumber, gPhysicsThread->FUN_005531c2(2, 6), how, amount);
            break;
        case 1: {
            for (U32 i = 2; i < 7; i++)
                FUN_005ac7f5(playerNumber, i, how, amount);
            break;
        }
        case 2:
            CHANGE(player->mResources[kStone], how, change);
            break;
        case 3:
            CHANGE(player->mResources[kGold], how, change);
            break;
        case 4:
            CHANGE(player->mResources[kWood], how, change);
            break;
        case 5:
            CHANGE(player->mResources[kFood], how, change);
            break;
        case 6:
            CHANGE(player->mResources[kIron], how, change);
            break;
        case 7:
        case 9:
            break;
        case 8: {
            S32 bonus;
            if (how == 0)
                bonus = change - EEWorld::DAT_00918300.mUnknownd4;
            else
                bonus = player->mUnknownb1c + change;
            player->mUnknownb1c = bonus;
            effect.FUN_005ac31b(this);
            effect.mPlayers = player->GetPlayerNumber() + 6;
            effect.mUnknown170 = 0;
            effect.mUnknown174 = EEWorld::DAT_00918300.mUnknownd4 + bonus;
            EEWorld::DAT_00918300.mScenarioManager->FUN_0059fe04(&effect);
            break;
        }
        case 10: {
            EEComputerPlayer *computer = player->mComputerPlayer;
            if (computer != NULL) {
                if (how == 0)
                    computer->SetDifficulty(change);
                else
                    computer->ChangeDifficulty(change);
            }
            break;
        }
        case 11:
        case 12:
        case 13:
        case 14:
        case 15:
        case 16:
        case 17:
        case 18:
        case 19:
        case 20:
            CHANGE(player->mUnknowna44[what - 11], how, change);
            break;
        case 25:
            CHANGE_TRIBUTE(player, 0, 4, how, change);
            break;
        case 26:
            CHANGE_TRIBUTE(player, 1, 4, how, change);
            break;
        case 27:
            CHANGE_TRIBUTE(player, 0, 5, how, change);
            break;
        case 28:
            CHANGE_TRIBUTE(player, 1, 5, how, change);
            break;
        case 23:
            CHANGE_TRIBUTE(player, 0, 3, how, change);
            break;
        case 24:
            CHANGE_TRIBUTE(player, 1, 3, how, change);
            break;
        case 21:
            CHANGE_TRIBUTE(player, 0, 2, how, change);
            break;
        case 22:
            CHANGE_TRIBUTE(player, 1, 2, how, change);
            break;
        case 29:
            CHANGE_TRIBUTE(player, 0, 6, how, change);
            break;
        case 30:
            CHANGE_TRIBUTE(player, 1, 6, how, change);
            break;
        default:
#ifdef PORT
            if (IsConquest() && what >= kStatisticsEnd) {
                if (what == kMostGatherers)
                    CHANGE(player->mMostGatherers, how, change);
                break;
            }
#endif
            if (how == 0)
                player->mStatistics.FUN_0055dc0d(what - 30, change);
            else
#ifdef PORT
                player->mStatistics.FUN_0055dbcf(what - 30, change);
#else
                player->mStatistics.FUN_0055dbcf(what - 29, change);
#endif
            break;
        }
    }
}

// The order in which units are given away: those of one class last, else the newest first.
// Not compiled with optimization in the original.
struct GivenAwayOrder {
    bool operator()(EEUnit *left, EEUnit *right) const;         // ee:005acb49
};

#pragma optimize("", off)
bool GivenAwayOrder::operator()(EEUnit *left, EEUnit *right) const
{
    bool result;

    if (left->GetClass()->GetIndex() == kLastGivenAway && right->GetClass()->GetIndex() == kLastGivenAway)
        result = left->GetUnitID() > right->GetUnitID();
    else if (left->GetClass()->GetIndex() == kLastGivenAway)
        result = false;
    else if (right->GetClass()->GetIndex() == kLastGivenAway)
        result = true;
    else
        result = left->GetUnitID() > right->GetUnitID();
    return result;
}
#pragma optimize("", on)

void EESMEffect::FUN_005acc11()
{
    std::vector<EEUnit *> units;
    EEUnit *unit = NULL;
    EESMObject *object = EEWorld::DAT_00918300.mScenarioManager->FUN_00579460(mObject);
    U32 i;

    object->FUN_005b5cae(false);
    U32 count = object->mUnits.size();
    for (i = 0; i < count; i++) {
        unit = EEWorld::DAT_00918300.GetUnit(object->mUnits[i]);
        if (unit != NULL && unit->mHitPoints > 0)
            units.push_back(unit);
    }
    std::sort(units.begin(), units.end(), GivenAwayOrder());
    count = units.size();
    for (i = 0; i < count; i++) {
        unit = units[i];
        if (unit != NULL && unit->mHitPoints > 0) {
            S32 player = EEWorld::DAT_00918300.mScenarioManager->FUN_005a23f6(mUnknownd8, NULL, true);
            if (player != -1 && player != 0)
                FUN_00638670(unit, player, false);
        }
    }
}

void EESMEffect::FUN_005acd49()
{
    std::vector<EEUnit *> parts;
    std::vector<U32> players;
    std::vector<U32> made;
    GE2DPoint place;
    GEVector way;
    EESMObject *object = EEWorld::DAT_00918300.mScenarioManager->FUN_00579460(mObject);
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    bool isNew = false;                         // else it makes one for each unit that it has
    U32 count;

    if (object != NULL) {
        if (!object->GetUnknown80() && (!(object->mUnits.size() > 0) || object->GetUnknown81())) {
            made.clear();
            count = gPhysicsThread->FUN_005531c2(object->GetCountFrom(), object->GetCountTo());
            isNew = true;
        } else {
            count = object->mUnits.size();
        }
        for (U32 i = 0; i < count; i++) {
            players.clear();
            if (isNew == true) {
                EEWorld::DAT_00918300.mScenarioManager->FUN_005a23f6(object->GetPlayers(), &players, true);
            } else {
                for (U32 j = 0; j < count; j++) {
                    if (EEWorld::DAT_00918300.GetUnit(object->mUnits[j]) != NULL) {
                        EEPlayer *owner = EEWorld::DAT_00918300.GetUnit(object->mUnits[j])->GetPlayer();
                        players.push_back(owner->GetPlayerNumber());
                        break;
                    }
                }
            }
            for (U32 k = 0; k < players.size(); k++) {
                U32 playerNumber = players[k];
                EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(playerNumber);
                EEUnitClass *unitClass = NULL;
                S32 index;

                if (player == NULL)
                    continue;
                if (isNew == true) {
                    index = object->FUN_005b636a();
                    if (index < 0)
                        continue;
                    unitClass = EEUnitClass::DAT_009418a0[index];
                } else {
                    EEUnit *old = EEWorld::DAT_00918300.GetUnit(object->mUnits[i]);
                    if (old == NULL || old->mHitPoints <= 0)
                        continue;
                    unitClass = old->GetClass();
                    index = unitClass->GetIndex();
                }
                if (unitClass != NULL && object->FUN_005b65a5(index, place, true)) {
                    EEUnit *unit;
                    if (player->GetTechTree()->FUN_004019a1(unitClass->GetTech()) != NULL
                        && player->GetTechTree()->FUN_004019a1(unitClass->GetTech())->mData->mKind == 6) {
                        place.SetX(place.GetX() + 0.5f);
                        place.SetY(place.GetY() + 0.5f);
                        FUN_00629ddb(place, place, unitClass, player, false, true, parts);
                        unit = parts[0];
                        parts.clear();
                    } else {
                        // the two are the same
                        if (unitClass->Slot54())
                            unit = unitClass->FUN_0061ed60((S32)place.GetX(), (S32)place.GetY(), playerNumber, false, NULL);
                        else
                            unit = unitClass->FUN_0061ed60((S32)place.GetX(), (S32)place.GetY(), playerNumber, false, NULL);
                    }
                    if (unit->mLink != NULL)
                        unit->GetComplexUnit()->FUN_005eff65(true, false, true);
                    if (unit->GetClass()->mTerrain & kUnitInAir) {
                        unit->GetComplexUnit()->SetFlightTime(unit->GetUpgrade()->GetFlightTime());
                        unit->GetComplexUnit()->SetAmmunition(unit->GetClass()->GetAmmunition());
                        // to the middle of the map, or so it seems: y should be the middle less y
                        way.SetX(map->GetSize() * 0.5f - place.GetX());
#ifdef PORT
                        if (IsFixed(kFixScenariosAircraftFaceTheMiddle))
                            way.SetY(map->GetSize() * 0.5f - place.GetY());
                        else
#endif
                        way.SetY(place.GetX() - place.GetY());
                        way.SetZ(0.0f);
                        way.Normalize();
                        float yaw = UMArcTan2(-way.GetX(), way.GetY());
                        GETransformation location(false);
                        location = unit->GetComplexUnit()->GetLocation();
                        location.SetOrientationYPR(yaw, 0.0f, 0.0f);
                        unit->GetComplexUnit()->FUN_005f043b(location, true);
                    }
                    if (unit->mLink != NULL && unit->GetComplexUnit()->GetUpgrade()->GetPower() > 0)
                        unit->GetComplexUnit()->SetPower(unit->GetUpgrade()->GetPower());
                    player->FUN_0055f8bb(false, true);
                    EEWorld::DAT_00918300.FUN_0053b8ac();
                    EEWorld::DAT_00918300.GetMap()->FUN_005117e6(unit);
                    if (object->GetInRange() != 0)
                        FUN_005b8823(object->mProperty, object->mInPercent, unit, object->mRangeFrom, object->mRangeTo,
                                     object->GetInRange() == 2, 2);
                    if (isNew == true)
                        made.push_back(unit->GetUnitID());
                    EESoundObject *sound = unit->GetUpgrade()->mField_150;
                    if (sound != NULL && unit->GetPlayer()->GetPlayerNumber() == EEWorld::DAT_00918300.mOwnPlayer)
                        gSoundManager->Play(sound->GetSound(), sound->GetField_7c(), 0.0f, 1.0f, false, NULL);
                }
            }
        }
        if (isNew == true && made.size() > 0)
            object->FUN_005b90a3(made);
    }
}

void EESMEffect::FUN_005aee9a()
{
    EEScenarioManager *manager = EEWorld::DAT_00918300.mScenarioManager;
    EESMObject *object = manager->FUN_00579460(mObject);

    object->FUN_005b5cae(false);
    U32 count = object->mUnits.size();
    for (U32 i = 0; i < count; i++) {
        EEComplexUnit *unit = dynamic_cast<EEComplexUnit *>(EEWorld::DAT_00918300.GetUnit(object->mUnits[i]));
        if (unit != NULL && unit->mHitPoints > 0
            && (unit->GetCurrentGoal() == NULL || unit->GetState() == kStateIdle) && unit->FUN_0054a4e7() > 0.0f) {
            GETransformation location(false);
            location = unit->GetLocation();
            float yaw = mUnknown14c * kRadiansPerDegree;
            if (UMAbs(yaw - location.GetYaw()) >= kLeastTurn) {
                if (mUnknown190) {
                    location.SetOrientationYPR(yaw, 0.0f, 0.0f);
                    unit->FUN_005f043b(location, true);
                    unit->FUN_005ee7d7(location.GetPosition());
                } else {
                    unit->FUN_005eae25(0);
                    unit->FUN_005f05bd(new EEUGLocation(unit->GetLocation(), true, true, true, yaw, false, 0),
                                       false, 0);
                    unit->FUN_005efcf0(kStatePrepareToMove);
                    unit->GetClass()->FUN_0061ad41(unit);
                }
            }
        }
    }
}

void EESMEffect::FUN_005af0bb(bool stops)
{
    EESMObject *object = EEWorld::DAT_00918300.mScenarioManager->FUN_00579460(mObject);

    if (object != NULL) {
        if (!object->GetUnknown80() && (object->GetUnknown81() == true || object->mUnits.size() == 0))
            object->FUN_005b5cae(false);
        U32 count = object->mUnits.size();
        for (U32 i = 0; i < count; i++) {
            EEComplexUnit *unit = dynamic_cast<EEComplexUnit *>(EEWorld::DAT_00918300.GetUnit(object->mUnits[i]));
            if (unit != NULL && unit->mHitPoints > 0) {
                if (stops == true) {
                    unit->FUN_005eae25(0);
                    if (IsPlaneClass(unit->GetClass()->mClassType) && unit->GetState() != kStateIdle) {
                        unit->FUN_005efcf0(kStateCircle);
                        unit->GetClass()->FUN_0061ad41(unit);
                    } else if (unit->GetClass()->mClassType == 25) {
                        dynamic_cast<EEUCGate *>(unit->GetClass());
                        unit->FUN_005efcf0(kStateClosing);
                        unit->GetClass()->FUN_0061ad41(unit);
                    } else if (!unit->GetClass()->mIsInSet9) {
                        unit->FUN_005efcf0(kStateIdle);
                        unit->GetClass()->FUN_0061ad41(unit);
                    }
                    unit->SetUnknown334(false);
                } else {
                    unit->SetUnknown334(unit->GetClass()->mField_248);
                }
                unit->FUN_005f01cf(stops);
                unit->SetUnknown335(!stops);
            }
        }
    }
    SPEND(5, object->mUnits.size());
}

void EESMEffect::FUN_005af26f(bool isSeen)
{
    EEScenarioManager *manager = EEWorld::DAT_00918300.mScenarioManager;
    EESMObject *object = manager->FUN_00579460(mObject);

    if (object != NULL) {
        if (!object->GetUnknown80() && (object->GetUnknown81() == true || object->mUnits.size() == 0))
            object->FUN_005b5cae(false);
        U32 count = object->mUnits.size();
        for (U32 i = 0; i < count; i++) {
            EEUnit *unit = EEWorld::DAT_00918300.GetUnit(object->GetUnit(i));
            if (unit != NULL && unit->mHitPoints > 0) {
                unit->FUN_00616c31(isSeen, false, false);
                if (unit->mLink == NULL)
                    unit->GetPlayer()->FUN_0055fd76(unit, false);
            }
        }
    }
}

void EESMEffect::FUN_005ad29b(bool isCinematic)
{
    std::vector<EEUnit *> hit;
    EESMDialogMessage message;
    GE3DPoint location(0.0f, 0.0f, 0.0f);
    U2DPoint<S32> tile(0, 0);
    GEColor color(1.0f, 1.0f, 1.0f);
    FSFileSpec file;                            // for nothing, as the next two
    UString path;
    UString name;
    UString folder;
    UWideString text;
    UWideString title;
    std::vector<U2DPoint<S32> > tiles;
    EEScenarioManager *manager = EEWorld::DAT_00918300.mScenarioManager;
    EESMObject *object = manager->FUN_00579460(mObject);
    EESMObject *target = manager->FUN_00579460(mObject130);
    EESMArea *area = manager->FUN_0056dfb7(mArea12c);
    S32 targetKind = 0;
    std::vector<U32> players;
    std::vector<U32> others;
    U32 i;

    switch (mKind) {
    case kEffectObject:
        switch (mObjectAction) {
        case 0:
            FUN_005acd49();
            break;
        case 1:
            FUN_005af0bb(true);
            break;
        case 2:
            FUN_005af0bb(false);
            break;
        case 3:
            FUN_005af26f(true);
            break;
        case 4:
            FUN_005af26f(false);
            break;
        case 5:
            FUN_005b1f5b();
            break;
        case 6:
            FUN_005b32cb();
            break;
        case 7:
            FUN_005b1826();
            break;
        case 9:
            FUN_005acc11();
            break;
        case 8:
        case 12:
            FUN_005b1b4c();
            break;
        case 10:
            FUN_005ac64e();
            break;
        case 11:
            FUN_005aee9a();
            break;
        }
        break;
    case kEffectPlayer:
        manager->FUN_005a23f6(mPlayers, &players, true);
        for (i = 0; i < players.size(); i++) {
            switch (mPlayerAction) {
            case 1:
                if (EEWorld::DAT_00918300.mOwnPlayer == players[i])
                    FUN_005b007c();
                break;
            case 0:
            case 2:
                if (players[i] != 0 && EEWorld::DAT_00918300.GetPlayer(players[i]) != NULL) {
                    if (!EEWorld::DAT_00918300.GetPlayer(players[i])->mUnknown467) {
                        EEWorld::DAT_00918300.GetPlayer(players[i])->FUN_0055bcea(mPlayerAction == 0 ? 1 : 2);
                        EEWorld::DAT_00918300.FUN_0052e2b7(mPlayerAction == 0, players[i]);
                    }
                    if (EEWorld::DAT_00918300.GetPlayer(players[i])->mComputerPlayer != NULL)
                        EEWorld::DAT_00918300.GetPlayer(players[i])->mComputerPlayer->FUN_0043f3e7(false);
                }
                break;
            case 3: {
                EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(players[i]);
                if (player != NULL) {
                    manager->FUN_005a23f6(mUnknowne0, &others, true);
                    for (U32 j = 0; j < others.size(); j++) {
                        if (others[j] != players[i]) {
                            EEWorld::DAT_00918300.FUN_0052d5d7(player->mPlayerNumber, others[j], mUnknowncc);
                            if (mUnknowncc != 1)
                                player->FUN_0043033e(EEWorld::DAT_00918300.GetPlayer(others[j]), false);
                        }
                    }
                }
                break;
            }
            case 7:
                if (players[i] == EEWorld::DAT_00918300.mOwnPlayer)
                    gGraphicsThread->FUN_004ffda7(3000);
                break;
            case 8:
                if (EEWorld::DAT_00918300.mUnknownba0 && players[i] == EEWorld::DAT_00918300.mOwnPlayer)
                    gGraphicsThread->FUN_004ffdc0(3000);
                break;
            case 4:
                FUN_005ac7f5(players[i], mUnknownc8, mUnknown170, mUnknown174);
                break;
            case 5: {
                EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(players[i]);
#ifdef PORT
                // the original crashes at a technology that the player's civilization doesn't have
                if (player != NULL && player->mTechTree->FUN_004019a1(mTech) == NULL)
                    break;
#endif
                if (player != NULL) {
                    if (mUnknown191) {
                        if (mTech < kEpochCount) {
                            if (player->mTechTree->GetEndEpoch() < mTech)
                                player->mTechTree->FUN_005bc8f6(player->mTechTree->GetStartEpoch(), mTech);
                            player->mTechTree->FUN_004019a1(mTech)->FUN_005bf31e();
                        } else {
                            EETechTreeNode *technology = player->mTechTree->FUN_004019a1(mTech);
                            technology->FUN_005bf31e();
                            technology->mEpoch = 0;
                            technology->mToEpoch = kEpochCount;
                            technology->FUN_005bf3b3(false, false);
                            technology->FUN_005bf4c8(false, false);
                            if (technology->FUN_005bf041() == true && !technology->mUnknown1f) {
                                player->FUN_00558cb6(technology->mData->mObject, 0x7f);
                                technology->mUnknown1f = true;
                            }
                            if (technology->mData->mKind == kTechWonder)
                                player->mTechTree->SetUnknown4f0(0);
                            player->mTechTree->FUN_005bc4b6(mTech);
                        }
                    } else {
                        if (player->mTechTree->FUN_004019a1(mTech)->mData->mMakesObject) {
                            EEUnitClass *unitClass
                                = EEUnitClass::DAT_009418a0[player->mTechTree->FUN_004019a1(mTech)->mData->mObject];
                            if (unitClass != NULL)
                                FUN_0062f0e8(player, unitClass, kNoTechnology);
                        }
                        player->mTechTree->FUN_005bc3de(mTech);
                    }
                    manager->FUN_0059fe04(this);
                }
                break;
            }
            case 9: {
                EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(players[i]);
                if (player != NULL) {
                    player->mUnknown465 = true;
                    if (player == EEWorld::DAT_00918300.GetOwnPlayer())
                        DAT_009428a8->FUN_005150f2();
                }
                break;
            }
            case 10: {
                EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(players[i]);
                if (player != NULL) {
                    player->mUnknown465 = false;
                    if (player == EEWorld::DAT_00918300.GetOwnPlayer())
                        DAT_009428a8->FUN_005150f2();
                }
                break;
            }
            case 6: {
                EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(players[i]);
                if (player != NULL) {
                    player->mUnknown468.FUN_00521b3f(mUnknown16c);
                    FUN_00667a8a(true);
                    EESoundObject *sound = EESoundObject::FUN_00405a58(kScenarioNews);
                    if (sound != NULL)
                        sound->FUN_004d4a51();
                }
                break;
            }
            case 11: {
                EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(players[i]);
                if (player != NULL) {
                    RTSTile *mapTile;
                    if (mUnknown18f) {
                        EESMArea *where = manager->FUN_0056dfb7(mArea178);
                        if (where->FUN_005aa1bf() || where->FUN_005aa1aa())
                            break;
                        where->FUN_005aa061(tile);
                        mapTile = EEWorld::DAT_00918300.GetMap()->FUN_004039ac(tile);
                    } else {
                        EESMObject *where = manager->FUN_00579460(mObject17c);
                        where->FUN_005b5cae(false);
                        if (where->mUnits.size() == 0)
                            break;
                        EEUnit *unit = EEWorld::DAT_00918300.GetUnit(where->mUnits[0]);
#ifdef PORT
                        for (U32 next = 1; unit == NULL && next < where->mUnits.size(); next++)
                            unit = EEWorld::DAT_00918300.GetUnit(where->mUnits[next]);
                        if (unit == NULL)
                            break;
                        if (unit->mComplexUnit == NULL || unit->mComplexUnit->mUnknown1d8 == NULL) {
#else
                        if (unit->mComplexUnit != NULL && unit->mComplexUnit->mUnknown1d8 == NULL) {
#endif
                            mapTile = unit->mTile;
                            tile.X() = unit->mTileX;
                            tile.Y() = unit->mTileY;
                        } else {
                            mapTile = unit->mComplexUnit->mUnknown1d8->mTile;
                            tile.X() = unit->mComplexUnit->mUnknown1d8->mTileX;
                            tile.Y() = unit->mComplexUnit->mUnknown1d8->mTileY;
                        }
                    }
                    if (mapTile != NULL)
                        player->mEvents.FUN_0055eda6(tile, 3, player, -1, true);
                }
                break;
            }
            }
        }
        break;
    case kEffectTrigger: {
        EESMTrigger *trigger = manager->FUN_0057ed54(mTrigger);
        switch (mTriggerAction) {
        case 0:
            trigger->mTrueSince = 0;
            trigger->mIsEnabled = true;
            break;
        case 1:
            trigger->mIsEnabled = false;
            break;
        case 2:
            trigger->mIsFired = true;
            break;
        case 3:
            trigger->mIsFired = false;
            break;
        }
        break;
    }
    case kEffectText:
        switch (mTextAction) {
        case 0: {
            U32 sample;
            U32 instance;
            folder = EEWorld::DAT_00918300.mOptions.mField_380.GetLength() > 0
                             && EEWorld::DAT_00918300.mOptions.mField_3fc > 0
                         ? (const char *)DAT_00913ab8
                         : "";
            {
                UString sounds("Sounds\\");
                FUN_00534d85(sounds + folder + UString(mSound), 0x31, &sample, &instance, false);
            }
            if (instance != -1)
                gSoundManager->RegisterOneShotSound(sample, instance);
            break;
        }
        case 1: {
            EEUISCIFormManager *form = EEUISCIFormManager::FUN_005d6904();
            text = "\n";
            text += mObjective;
            switch (mObjectiveList) {
            case 0:
                if (mClearsList == true)
                    manager->mMedia.mHints = UWideString("");
                else
                    manager->mMedia.mHints = manager->mMedia.mHints + text;
                break;
            case 1:
                if (mClearsList == true)
                    manager->mMedia.mInstructions = UWideString("");
                else
                    manager->mMedia.mInstructions = manager->mMedia.mInstructions + text;
                break;
            case 2:
                if (mClearsList == true)
                    manager->mMedia.mHistory = UWideString("");
                else
                    manager->mMedia.mHistory = manager->mMedia.mHistory + text;
                break;
            }
            EESoundObject *sound = EESoundObject::FUN_00405a58(kScenarioNews);
            if (sound != NULL)
                sound->FUN_004d4a51();
            form->FUN_005d6cfe(true);
            break;
        }
        case 2: {
            manager->FUN_005a23f6(mUnknownd4, &players, true);
            for (i = 0; i < players.size(); i++) {
#ifdef PORT
                manager->AddLine(players[i], isCinematic);
#endif
                if (players[i] == EEWorld::DAT_00918300.mOwnPlayer) {
                    message.mText = title;
#ifdef PORT
                    message.mText += GetFilledText();
#else
                    message.mText += mText;
#endif
                    message.mUnknown34 = mTextSeconds * 1000;
                    message.mIsCinematic = isCinematic;
                    object->FUN_005b5cae(false);
                    if (object->mUnits.size() > 0
                        && EEWorld::DAT_00918300.GetUnit(object->mUnits[0]) != NULL) {
                        EEUnit *unit = EEWorld::DAT_00918300.GetUnit(object->mUnits[0]);
                        if (unit != NULL) {
                            message.mUnknown30 = unit->mClass->mIndex;
                            message.mCameraTime = mUnknown114;
                            message.mUnit = unit->mUnitID;
                        }
                    } else {
                        message.mUnknown30 = 0;
                    }
                    folder = EEWorld::DAT_00918300.mOptions.mField_380.GetLength() > 0
                                     && EEWorld::DAT_00918300.mOptions.mField_3fc > 0
                                 ? (const char *)DAT_00913ab8
                                 : "";
                    message.mSound = folder + mSound;
                    EEWorld::DAT_00918300.mScenarioManager->FUN_0059fdf2(message);
                } else {
                    gUIManager->FUN_0065c6a9(text, 1, 0, 0, true);
                }
            }
            break;
        }
        case 3: {
            manager->FUN_005a23f6(mUnknownd4, &players, true);
            for (i = 0; i < players.size(); i++) {
                if (players[i] == EEWorld::DAT_00918300.mOwnPlayer) {
                    if (mTextSeconds > 0)
#ifdef PORT
                        gUserInterfaceThread->FUN_00661e91(color, title, GetFilledText(), mTextSeconds * 1000, 1);
#else
                        gUserInterfaceThread->FUN_00661e91(color, title, mText, mTextSeconds * 1000, 1);
#endif
                    else
                        gUIManager->FUN_0065c6a9(text, 1, 0, 0, true);
                }
            }
            break;
        }
        }
        break;
    case kEffectWorld:
        switch (mWorldAction) {
        case 0:
            EEWorld::DAT_00918300.FUN_00531292((mUnknown134 + 18) % 24 * (float)(1.0f / 24.0f));
            break;
        case 1:
            if (mUnknown138 > 0)
                gPhysicsThread->mUnknowne0 = true;
            else
                gPhysicsThread->mUnknowne0 = false;
            break;
        case 2: {
            S32 calamity = mUnknown128;
            if (calamity == 0)
                calamity = gPhysicsThread->FUN_005531c2(1, 22);
            EECalamityClass *calamityClass = EECalamityManager::Instance()->FUN_004a8fb7(calamity);
            if (calamityClass != NULL && EECalamityManager::Instance()->FUN_004a905f(calamity, targetKind)) {
                switch (targetKind) {
                case kCalamityOnNothing:
                    if (calamityClass->FUN_004a8952(NULL, location, 0, 0, true, NULL) == 0)
                        EECalamityManager::Instance()->FUN_004a8df4(calamity, 0, 0);
                    break;
                case kCalamityOnTile:
                    if (mUnknown192 && area != NULL) {
                        if (!area->FUN_005aa1aa() && !area->FUN_005aa1bf()) {
                            area->FUN_005aa1e1(tiles);
                            FUN_0042f21c(tiles.begin(), tiles.end());
                            if (tiles.size() > 0
                                && calamityClass->FUN_004a8952(
                                       NULL, location, tiles[0].GetX(), tiles[0].GetY(), true, NULL)
                                       == 0)
                                EECalamityManager::Instance()->FUN_004a8e46(
                                    calamity, -1, tiles[0].GetX(), tiles[0].GetY(), 0);
                        }
                    } else if (!mUnknown192 && target != NULL && target->FUN_005b5cae(false)) {
                        for (i = 0; i < target->mUnits.size(); i++) {
                            EEUnit *unit = EEWorld::DAT_00918300.GetUnit(target->mUnits[i]);
                            if (unit != NULL
                                && calamityClass->FUN_004a8952(
                                       NULL, location, unit->GetTileX(), unit->GetTileY(), true, unit)
                                       == 0)
                                EECalamityManager::Instance()->FUN_004a8e46(
                                    calamity, -1, unit->GetTileX(), unit->GetTileY(), 0);
                        }
                    }
                    break;
                case kCalamityOnUnit:
                    if (target != NULL && !mUnknown192 && target->FUN_005b5cae(false)) {
                        for (i = 0; i < target->mUnits.size(); i++) {
                            EEUnit *unit = EEWorld::DAT_00918300.GetUnit(target->mUnits[i]);
                            if (unit != NULL
                                && calamityClass->FUN_004a8952(
                                       NULL, location, unit->GetTileX(), unit->GetTileY(), true, unit)
                                       == 0)
                                EECalamityManager::Instance()->FUN_004a8f05(calamity, -1, target->mUnits[i], 0);
                        }
                    }
                    if (mUnknown192 && area != NULL && !area->FUN_005aa1aa() && !area->FUN_005aa1bf()) {
                        hit.clear();
                        area->FUN_005aa1e1(tiles);
                        for (i = 0; i < tiles.size(); i++) {
                            RTSTile *mapTile
                                = EEWorld::DAT_00918300.GetMap()->GetTile(tiles[i].GetX(), tiles[i].GetY());
                            if (mapTile != NULL) {
                                for (RTSTUnitList *place = mapTile->mFirstUnit; place != NULL;
                                     place = place->mNext) {
                                    EEUnit *unit = (EEUnit *)place->mUnit;
                                    if (unit != NULL && std::find(hit.begin(), hit.end(), unit) == hit.end()
                                        && calamityClass->FUN_004a8952(NULL, location, tiles[0].GetX(),
                                                                       tiles[0].GetY(), true, unit)
                                               == 0) {
                                        EECalamityManager::Instance()->FUN_004a8f05(
                                            calamity, -1, unit->mUnitID, 0);
                                        hit.push_back(unit);
                                    }
                                }
                            }
                        }
                    }
                    break;
                }
            }
            break;
        }
        case 3: {
            EEGraphicEffect *effect = EEGraphicEffect::FUN_00404c83(mUnknown128);
            targetKind = mUnknown192 ? kCalamityOnTile : kCalamityOnUnit;
            if (effect != NULL) {
                effect->FUN_004d15a2(false);
                switch (targetKind) {
                case kCalamityOnTile:
                    if (mUnknown192 && area != NULL && !area->FUN_005aa1aa() && !area->FUN_005aa1bf()) {
                        area->FUN_005aa1e1(tiles);
                        if (effect->mField_6c != 0x2a && effect->mField_6c != 0x3d) {
                            FUN_0042f21c(tiles.begin(), tiles.end());
                            if (tiles.size() > 0) {
                                EEMap *map = EEWorld::DAT_00918300.GetMap();
                                if (map->GetTile(tiles[0].GetX(), tiles[0].GetY()) != NULL) {
                                    location.SetX(tiles[0].GetX() + 0.5f);
                                    location.SetY(tiles[0].GetY() + 0.5f);
                                    location.SetZ(map->GetTile(tiles[0].GetX(), tiles[0].GetY())->GetHeight());
                                    if (map->GetTile(tiles[0].GetX(), tiles[0].GetY())->GetIsFlat())
                                        location.SetZ(0.0f);
                                    EEWorld::DAT_00918300.GetEffects()->FUN_004fb842(location, effect, NULL);
                                }
                            }
                        } else {
                            EEWorld::DAT_00918300.GetEffects()->FUN_004fbd2a(tiles, effect, NULL);
                        }
                    }
                    break;
                case kCalamityOnUnit:
                    if (target != NULL && !mUnknown192 && target->FUN_005b5cae(false)) {
                        for (i = 0; i < target->mUnits.size(); i++) {
                            EEUnit *unit = EEWorld::DAT_00918300.GetUnit(target->mUnits[i]);
                            if (unit != NULL) {
                                if ((effect->mField_6c == 0x21 || effect->mField_6c == 0x26
                                     || effect->mField_6c == 0x16 || effect->mField_6c == 0x14)
                                    && unit->mComplexUnit != NULL && i + 1 < target->mUnits.size()
                                    && EEWorld::DAT_00918300.GetUnit(target->mUnits[i + 1]) != NULL)
                                    EEWorld::DAT_00918300.GetEffects()->FUN_004fb4df((EEComplexUnit *)unit,
                                        EEWorld::DAT_00918300.GetUnit(target->mUnits[i + 1]), effect, NULL);
                                else if (effect->mField_6c == 0x2d && i + 1 < target->mUnits.size()
                                         && EEWorld::DAT_00918300.GetUnit(target->mUnits[i + 1]) != NULL)
                                    EEWorld::DAT_00918300.GetEffects()->FUN_004fb4df((EEComplexUnit *)unit,
                                        EEWorld::DAT_00918300.GetUnit(target->mUnits[i + 1]), effect, NULL);
                                else
                                    EEWorld::DAT_00918300.GetEffects()->FUN_004fae07(unit, effect, NULL, 0, 0, 0);
                            }
                        }
                    }
                    break;
                }
                effect->FUN_004d164b();
            }
            break;
        }
        case 4:
            manager->FUN_005a1cda();
#ifdef PORT
            EEWorld::DAT_00918300.SetGameSpeed(mUnknown134 * (float)(1.0f / 10.0f) + 0.1f);
#else                                           // VC6 makes it the same, and of the other (mUnknown134 + 1) * 0.1
            EEWorld::DAT_00918300.SetGameSpeed(mUnknown134 / 10.0f + 0.1f);
#endif
            break;
        case 5:
#ifdef PORT
            if (!manager->HasLines())
#else
            if (!manager->mUnknown237 && manager->FUN_005b47a8() == 0)
#endif
                manager->FUN_005a18d0();
            else
                manager->FUN_005a437b(this, false);
            break;
        case 6:
            if (EEWorld::DAT_00918300.mEnvironment != NULL)
                EEWorld::DAT_00918300.mEnvironment->FUN_005244a9(mUnknown188);
            break;
        }
        break;
    case kEffectComputer:
        switch (mComputerAction) {
        case 0:
            FUN_005ac03f();
            break;
        case 1:
            FUN_005ab8be();
            break;
        case 2:
            FUN_005ab55d();
            break;
        case 3:
            FUN_005248d4();
            break;
        case 4:
            FUN_005b16ef();
            break;
        case 5:
            FUN_005b0581();
            break;
        case 6:
            FUN_005b152a();
            break;
        }
        break;
    }
}

void EESMEffect::FUN_005b007c()
{
    U2DPoint<S32> tile(0, 0);
    std::vector<U32> units;
    EESMObject *target = EEWorld::DAT_00918300.mScenarioManager->FUN_00579460(mObject124);
    EESMObject *from = EEWorld::DAT_00918300.mScenarioManager->FUN_00579460(mObject17c);
    EESMArea *targetArea = EEWorld::DAT_00918300.mScenarioManager->FUN_0056dfb7(mArea120);
    EESMArea *fromArea = EEWorld::DAT_00918300.mScenarioManager->FUN_0056dfb7(mArea178);
    EEUnit *fromUnit = NULL;
    GE3DPoint fromPlace(-10000.0f, 0.0f, 0.0f);
    EEUnit *targetUnit = NULL;
    S32 seconds = mUnknown114;
    GE3DPoint targetPlace(-10000.0f, 0.0f, 0.0f);
    S32 zoom = mUnknown118;
    U32 targetObject = mObject124;
    bool isTargetArea = mUnknown189;
    bool staysAtUnit = mUnknown18a;
    bool followsTarget = mUnknown18b;
    float height;
    U32 i;

    EEWorld::DAT_00918300.mCamera.FUN_0051cc0a();

    // camera objects are the way that it goes
    if (!isTargetArea && target != NULL && targetObject != 0 && !mUnknown18f && from != NULL && mObject17c != 0
        && mObject17c == targetObject) {
        bool isWay = true;
        from->FUN_005b5cae(false);
        from->FUN_005b7b02(units);
        for (i = 0; i < units.size(); i++) {
            EEUnit *unit = EEWorld::DAT_00918300.GetUnit(units[i]);
            if (unit == NULL || unit->GetClass()->mIndex != kUnitCameraObject)
                isWay = false;
        }
        if (isWay) {
            EEWorld::DAT_00918300.mCamera.mUnknownec = 0.0f;
            if (zoom != 0) {
                height = (zoom - 1) * 0.02f - 1.0f;
                EEWorld::DAT_00918300.mCamera.FUN_0051ee01(kCameraClose);
                EEWorld::DAT_00918300.mCamera.FUN_0051f2f3(height > 0.0f ? height : 0.0f);
            }
            for (i = 0; i < units.size(); i++) {
                S32 time;
                if (units.size() == 1 || i != 0)
                    time = seconds;
                else
                    time = 0;
                EEUnit *unit = EEWorld::DAT_00918300.GetUnit(units[i]);
                EECameraWaypoint waypoint;
                waypoint.mOffset = EEWorld::DAT_00918300.mCamera.mOffset;
                EEWorld::DAT_00918300.mCamera.FUN_0051d890(unit, waypoint.mPlace);
                EEWorld::DAT_00918300.mCamera.FUN_0051d95f(unit, waypoint.mOrientation);
                waypoint.mIsAtOnce = time == 0;
                waypoint.mWait = 0.0f;
                waypoint.mSpeed = time == 0 ? 0.0f : 1.0f / time;
                EEWorld::DAT_00918300.mCamera.FUN_0051cc26(waypoint);
            }
            EEWorld::DAT_00918300.mCamera.FUN_0051db3b();
            return;
        }
    }

    if (!mUnknown18f) {
        if (from != NULL && mObject17c != 0) {
            from->FUN_005b5cae(false);
            if (from->mUnits.size() > 0)
                fromUnit = EEWorld::DAT_00918300.GetUnit(from->mUnits[0]);
        }
    } else if (!fromArea->FUN_005aa1aa() && !fromArea->FUN_005aa1bf()) {
        fromArea->FUN_005aa061(tile);
        RTSTile *place = EEWorld::DAT_00918300.GetMap()->GetTile(tile.GetX(), tile.GetY());
        if (place != NULL) {
            fromPlace.SetX(tile.GetX() + 0.5f);
            fromPlace.SetY(tile.GetY() + 0.5f);
            fromPlace.SetZ(place->GetHeight());
        }
    }

    if (!isTargetArea) {
        if (target != NULL && targetObject != 0) {
            target->FUN_005b5cae(false);
            if (target->mUnits.size() > 0)
                targetUnit = EEWorld::DAT_00918300.GetUnit(target->mUnits[0]);
        }
    } else if (!targetArea->FUN_005aa1aa() && !targetArea->FUN_005aa1bf()) {
        targetArea->FUN_005aa061(tile);
        RTSTile *place = EEWorld::DAT_00918300.GetMap()->GetTile(tile.GetX(), tile.GetY());
        if (place != NULL) {
            targetPlace.SetX(tile.GetX() + 0.5f);
            targetPlace.SetY(tile.GetY() + 0.5f);
            targetPlace.SetZ(place->GetHeight());
        }
    }

    if (zoom == 0) {
        height = -1.1f;
    } else {
        height = (zoom - 1) * 0.02f - 1.0f;
        EEWorld::DAT_00918300.mCamera.FUN_0051ee01(kCameraClose);
    }
    EEWorld::DAT_00918300.mCamera.FUN_0051ddd7(fromUnit, fromPlace, staysAtUnit, seconds, targetUnit, targetPlace,
                                               followsTarget, height, 0.0f, 0.0f);
}

void EESMEffect::FUN_005b0581()
{
    std::vector<U32> players;
    EESMEffect kept;
    bool isKept = false;

    EEWorld::DAT_00918300.mScenarioManager->FUN_005a23f6(mPlayers, &players, true);
    for (U32 i = 0; i < players.size(); i++) {
        EEComputerPlayer *player = (EEComputerPlayer *)EEWorld::DAT_00918300.GetPlayer(players[i]);
        if (player != NULL && !player->Slot74()) {
            switch (mUnknowne8) {
            case 1:
                player->mInitialAttackDelayMax = GREATER_OF(mUnknown114, mUnknown118);
                player->mInitialAttackDelayMin = LESS_OF(mUnknown114, mUnknown118);
                break;
            case 2:
                player->mDifficulty = mUnknown114;
                break;
            case 4:
                player->mAllyAidEasy = mUnknown114 * 60000;
                player->mAllyAidMedium = mUnknown114 * 60000;
                player->mAllyAidHard = (S32)(mUnknown110 * 60000.0f);
                break;
            case 6:
                player->mAttackFrequencyMin = LESS_OF(mUnknown114, mUnknown118);
                player->mAttackFrequencyMax = GREATER_OF(mUnknown114, mUnknown118);
                player->FUN_0043dd2f(gPhysicsThread->mTime);
                break;
            case 7:
                player->mAttackFrequencyFactorEasy = mUnknown114;
                player->mAttackFrequencyFactorHard = mUnknown118;
                break;
            case 8:
                player->mLandExplorers = mUnknown114;
                break;
            case 9:
                player->mSeaExplorers = mUnknown114;
                break;
            case 10:
                player->mAirExplorers = mUnknown114;
                break;
            case 11:
                player->mAttackGroupFactorEasy = mUnknown114;
                player->mAttackGroupFactorMedium = mUnknown114;
                player->mAttackGroupFactorHard = (S32)mUnknown110;
                break;
            case 12:
                player->mUnknownc64 = mUnknown114 * 0.01f;
#ifdef PORT
                if (IsFixed(kFixScenariosSetBothNumbers))
                    SetPercent(player->mUnknownc60, mUnknown118);
                else
#endif
                SetPercent(player->mUnknownc64, mUnknown118);
                break;
            case 13:
                player->mUnknownce8 = LESS_OF(mUnknown114, mUnknown118);
                player->mUnknownce4 = GREATER_OF(mUnknown114, mUnknown118);
                break;
            case 14:
                player->mDropOffDistance = mUnknown114;
                break;
            case 15:
                player->mResearchSeconds = mUnknown114;
                break;
            case 46:
                player->mImprovedUnits = mUnknown114;
                break;
            case 47:
                player->mImprovementsPerUnit = mUnknown114;
                break;
            case 16:
                player->mUnknownd44 = LESS_OF(mUnknown114, mUnknown118);
                player->mUnknownd40 = GREATER_OF(mUnknown114, mUnknown118);
                break;
            case 18:
                player->mUnknownd04 = mUnknown114;
                break;
            case 19:
                player->mInitialAttackDelayBoundMin = LESS_OF(mUnknown114, mUnknown118);
                player->mInitialAttackDelayBoundMax = GREATER_OF(mUnknown114, mUnknown118);
                break;
            case 20:
                SetNumber(player->mDefensiveUnitCap, mUnknown110);
                break;
            case 21:
                player->mAttackDelayMin = LESS_OF(mUnknown114, mUnknown118);
                player->mAttackDelayMax = GREATER_OF(mUnknown114, mUnknown118);
                break;
            case 22:
                SetNumber(player->mUnknownbc4, mUnknown110);
                break;
            case 23:
                player->mResearchFactorEasy = mUnknown114;
                player->mResearchFactorHard = mUnknown118;
                break;
            case 25:
                player->mAttackEnemyChance = mUnknown114;
                break;
            case 26:
                player->mAttackClaimResourceChance = mUnknown114;
                break;
            case 27:
                player->mAttackRevengeChance = mUnknown114;
                break;
            case 28:
                player->mEpochMinutesMin = LESS_OF(mUnknown114, mUnknown118);
                player->mEpochMinutesMax = GREATER_OF(mUnknown114, mUnknown118);
                break;
            case 30:
                player->FUN_005b4c79(mUnknown114);
                player->FUN_005b4889(URound(mUnknown110));
                isKept = true;
                break;
            case 31:
                player->FUN_005b4c3a(mUnknown114);
                player->FUN_005b484a(URound(mUnknown110));
                isKept = true;
                break;
            case 32:
                player->FUN_005b4e71(mUnknown114);
                player->FUN_005b4a81(URound(mUnknown110));
                isKept = true;
                break;
            case 33:
                player->FUN_005b4cb8(mUnknown114);
                player->FUN_005b48c8(URound(mUnknown110));
                isKept = true;
                break;
            case 34:
                player->FUN_005b4e32(mUnknown114);
                player->FUN_005b4a42(URound(mUnknown110));
                isKept = true;
                break;
            case 35:
                player->FUN_005b4df3(mUnknown114);
                player->FUN_005b4a03(URound(mUnknown110));
                isKept = true;
                break;
            case 36:
                player->FUN_005b4bfb(mUnknown114);
                player->FUN_005b480b(URound(mUnknown110));
                isKept = true;
                break;
            case 37:
                player->FUN_005b4d75(mUnknown114);
                player->FUN_005b4985(URound(mUnknown110));
                isKept = true;
                break;
            case 38:
                player->FUN_005b4f6d(mUnknown114);
                player->FUN_005b4b7d(URound(mUnknown110));
                isKept = true;
                break;
            case 39:
                player->FUN_005b4eef(mUnknown114);
                player->FUN_005b4aff(URound(mUnknown110));
                isKept = true;
                break;
            case 40:
                player->FUN_005b4d36(mUnknown114);
                player->FUN_005b4946(URound(mUnknown110));
                isKept = true;
                break;
            case 41:
                player->FUN_005b4cf7(mUnknown114);
                player->FUN_005b4907(URound(mUnknown110));
                isKept = true;
                break;
            case 42:
                player->FUN_005b4db4(mUnknown114);
                player->FUN_005b49c4(URound(mUnknown110));
                isKept = true;
                break;
            case 43:
                SetNumber(player->mUnknownc44, mUnknown110);
                break;
            case 45:
                SetNumber(player->mUnknownbc8, mUnknown110);
                break;
            case 48:
                SetNumber(player->mAttackResponseRange, mUnknown110);
                break;
            case 49:
                player->mPriestsMax = mUnknown114;
                SetPercent(player->mPriestChance, mUnknown118);
                SetNumber(player->mPriestCapShare, mUnknown110);
                break;
            case 50:
                player->mProphetsMax = mUnknown114;
                SetPercent(player->mProphetChance, mUnknown118);
                SetNumber(player->mProphetCapShare, mUnknown110);
                break;
            case 51:
                player->mHeroesMax = mUnknown114;
                SetPercent(player->mHeroChance, mUnknown118);
                SetNumber(player->mHeroCapShare, mUnknown110);
                break;
            case 52:
                player->mCarriersMax = mUnknown114;
                SetPercent(player->mCarrierChance, mUnknown118);
                SetNumber(player->mCarrierCapShare, mUnknown110);
                break;
            case 53:
                SetNumber(player->mCounterShare, mUnknown110);
                break;
            case 55:
                player->mUnknowne34 = mUnknown114;
                break;
            case 56:
                player->mUnknowne30 = mUnknown114;
                break;
            case 57:
                player->mUnknowne48 = mUnknown114;
                break;
            case 58:
                player->mUnknowne2c = mUnknown114;
                break;
            case 59:
                player->mUnknowne40 = mUnknown114;
                break;
            case 60:
                player->mUnknowne44 = mUnknown114;
                break;
            case 61:
                player->mUnknowne3c = mUnknown114;
                break;
            case 62:
                player->mUnknowne38 = mUnknown114;
                break;
            case 63:
                player->mUnknowne4c = mUnknown114;
                break;
            case 64:
                player->mUnknowne28 = mUnknown114;
                break;
            case 65:
                player->mUnknowne24 = mUnknown114;
                break;
            case 66:
                player->mPrioritiesMore = mUnknown114;
                break;
            case 67:
#ifdef PORT
                if (IsFixed(kFixScenariosCostsArePercentages)) {
                    player->mUnitCostMedium = mUnknown110;  // where it's used it's taken for a percentage
                    break;
                }
#endif
                SetPercent(player->mUnitCostMedium, mUnknown110);
                break;
            case 68:
                SetNumber(player->mUnknownc5c, mUnknown110);
                break;
            case 69:
                SetNumber(player->mUnknownc48, mUnknown110);
                break;
            case 70:
                SetNumber(player->mGuardChokepointShare, mUnknown110);
                break;
            case 71:
                SetNumber(player->mGuardContinentShare, mUnknown110);
                break;
            case 72:
                SetNumber(player->mGuardHighGroundShare, mUnknown110);
                break;
            case 73:
                SetNumber(player->mUnknownc28, mUnknown110);
                break;
            case 74:
                SetNumber(player->mUnknownc0c, mUnknown110);
                break;
            case 75:
                SetNumber(player->mUnknownc18, mUnknown110);
                break;
            case 76:
                SetNumber(player->mUnknownc20, mUnknown110);
                break;
            case 77:
                SetNumber(player->mGuardChokepointAirShare, mUnknown110);
                break;
            case 78:
                SetNumber(player->mGuardTownShare, mUnknown110);
                break;
            case 79:
                SetNumber(player->mUnknownc00, mUnknown110);
                break;
            case 80:
                SetNumber(player->mUnknownc08, mUnknown110);
                break;
            case 81:
                SetNumber(player->mUnknownc14, mUnknown110);
                break;
            case 82:
                SetNumber(player->mGuardWaterwayShare, mUnknown110);
                break;
            case 83:
                SetNumber(player->mUnknownc04, mUnknown110);
                break;
            case 84:
                SetNumber(player->mUnknownc10, mUnknown110);
                break;
            case 85:
                SetNumber(player->mUnknownc1c, mUnknown110);
                break;
            case 86:
                player->mUnknownd94 = mUnknown114;
                break;
            case 87:
                player->mDefenseGroupSizeMin = LESS_OF(mUnknown114, mUnknown118);
                player->mDefenseGroupSizeMax = GREATER_OF(mUnknown114, mUnknown118);
                break;
            case 88:
                player->mDefenseUpdateEasy = mUnknown114;
                player->mDefenseUpdateMedium = mUnknown118;
                player->mDefenseUpdateHard = (S32)mUnknown110;
#ifdef PORT
                if (IsFixed(kFixScenariosMinutesAreMinutes)) {         // milliseconds are kept
                    player->mDefenseUpdateEasy = mUnknown114 * 60000;
                    player->mDefenseUpdateMedium = mUnknown118 * 60000;
                    player->mDefenseUpdateHard = (S32)(mUnknown110 * 60000.0f);
                }
#endif
                break;
            case 89:
                player->mDefenseReplenishDelayMin = LESS_OF(mUnknown114, mUnknown118);
                player->mDefenseReplenishDelayMax = GREATER_OF(mUnknown114, mUnknown118);
                break;
            case 90:
                SetNumber(player->mTownGuardShare, mUnknown110);
                break;
            case 91:
                SetNumber(player->mComputerVsComputerAggression, mUnknown110);
                break;
            case 95:
                player->FUN_005b4f2e(mUnknown114);
                player->FUN_005b4b3e(URound(mUnknown110));
                break;
            case 29:
            case 96:
                player->mEpochFactorEasy = mUnknown114;
                player->mEpochFactorHard = mUnknown118;
                break;
            case 97:
                player->mExpansionSecondsEasy = mUnknown114;
                player->mExpansionSecondsMedium = mUnknown118;
                player->mExpansionSecondsHard = URound(mUnknown110);
                break;
            case 98:
                player->mPopulationFactorEasy = mUnknown114;
                player->mPopulationFactorMedium = mUnknown118;
                player->mPopulationFactorHard = URound(mUnknown110);
                break;
            case 99:
                player->mTownCenterUpgradeSeconds = mUnknown114;
                break;
            case 100:
                player->mCapitolUpgradeSeconds = mUnknown114;
                break;
            case 102:
                player->mUnknownd68 = mUnknown114;
                player->mUnknownd6c = mUnknown118;
                break;
            case 103:
                player->mMilitaryBuildingsMinEasy = mUnknown114;
                break;
            case 104:
                player->mMilitaryBuildingsMinHard = mUnknown114;
                break;
            case 105:
                SetPercent(player->mUnknownbe0, mUnknown114);
                break;
            case 106:
                player->mMilitaryBuildingsMinMedium = mUnknown114;
                break;
            case 108:
                player->FUN_005b4eb0(mUnknown114);
                player->FUN_005b4ac0(URound(mUnknown110));
                break;
            case 109:
                player->FUN_005b4bbc(mUnknown114);
                player->FUN_005b47cc(URound(mUnknown110));
                break;
            case 54:
            case 110:
                SetNumber(player->mCounterShareIslands, mUnknown110);
                break;
            case 111:
                SetNumber(player->mNavalUnitWeight, mUnknown110);
                break;
            case 112:
                SetNumber(player->mAirUnitWeight, mUnknown110);
                break;
            case 113:
                player->mFlameThrowers = mUnknown114;
                break;
            case 114:
                player->mTownGuardUpdateEasy = mUnknown114;
                player->mTownGuardUpdateMedium = mUnknown118;
                player->mTownGuardUpdateHard = (S32)mUnknown110;
#ifdef PORT
                if (IsFixed(kFixScenariosMinutesAreMinutes)) {         // milliseconds are kept
                    player->mTownGuardUpdateEasy = mUnknown114 * 60000;
                    player->mTownGuardUpdateMedium = mUnknown118 * 60000;
                    player->mTownGuardUpdateHard = (S32)(mUnknown110 * 60000.0f);
                }
#endif
                break;
            case 115:
                player->mTownGuardUpdateDeathmatchEasy = mUnknown114;
                player->mTownGuardUpdateDeathmatchMedium = mUnknown118;
                player->mTownGuardUpdateDeathmatchHard = (S32)mUnknown110;
#ifdef PORT
                if (IsFixed(kFixScenariosMinutesAreMinutes)) {         // milliseconds are kept
                    player->mTownGuardUpdateDeathmatchEasy = mUnknown114 * 60000;
                    player->mTownGuardUpdateDeathmatchMedium = mUnknown118 * 60000;
                    player->mTownGuardUpdateDeathmatchHard = (S32)(mUnknown110 * 60000.0f);
                }
#endif
                break;
            case 116:
                player->mDefenseUpdateDeathmatchEasy = mUnknown114;
                player->mDefenseUpdateDeathmatchMedium = mUnknown118;
                player->mDefenseUpdateDeathmatchHard = (S32)mUnknown110;
#ifdef PORT
                if (IsFixed(kFixScenariosMinutesAreMinutes)) {         // milliseconds are kept
                    player->mDefenseUpdateDeathmatchEasy = mUnknown114 * 60000;
                    player->mDefenseUpdateDeathmatchMedium = mUnknown118 * 60000;
                    player->mDefenseUpdateDeathmatchHard = (S32)(mUnknown110 * 60000.0f);
                }
#endif
                break;
            case 118:
                player->mShipMinutes = mUnknown114;
                break;
            case 5:
                player->mShipsEasy = mUnknown114;
                player->mShipsMedium = mUnknown118;
                player->mShipsHard = (S32)mUnknown110;
                break;
            case 44:
                player->mShipsDeathmatchEasy = mUnknown114;
                player->mShipsDeathmatchMedium = mUnknown118;
                player->mShipsDeathmatchHard = (S32)mUnknown110;
                break;
            case 119:
                SetNumber(player->mSiegePercentage, mUnknown110);
                break;
            case 120:
                player->mLastAttackBuildings = mUnknown114;
                break;
            case 121:
                player->FUN_0043f4b4(mUnknown114);
                break;
            case 122:
                player->FUN_0043f442(mUnknown110);
                break;
            case 123:
                player->FUN_0043f47b(mUnknown110);
                break;
            }
            if (isKept) {
                kept.FUN_005ac31b(this);
                kept.mPlayers = player->GetPlayerNumber() + 6;
                EEWorld::DAT_00918300.mScenarioManager->FUN_0059fe04(&kept);
            }
        }
    }
    SPEND(100, players.size());
}

void EESMEffect::FUN_005b152a()
{
    std::vector<U32> players;

    EEWorld::DAT_00918300.mScenarioManager->FUN_005a23f6(mPlayers, &players, true);
    for (U32 i = 0; i < players.size(); i++) {
        EEComputerPlayer *player = (EEComputerPlayer *)EEWorld::DAT_00918300.GetPlayer(players[i]);
        if (player != NULL && !player->Slot74()) {
            EEUnitClass *unitClass = EEUnitClass::DAT_009418a0[mObject];
            if (unitClass != NULL && (unitClass->mTerrain & kUnitInAir) && !unitClass->mIsProjectile
                && !unitClass->Slot54() && unitClass->GetAttack() > 0 && unitClass->GetSpeed() > 0.0f)
                player->mFavoriteAir = mObject;
            unitClass = EEUnitClass::DAT_009418a0[mUnknown114];
            if (unitClass != NULL && !(unitClass->mTerrain & kUnitOnWater)
                && (!(unitClass->mTerrain & kUnitInAir) || unitClass->FUN_006264ed()) && !unitClass->mIsProjectile
                && !unitClass->Slot54() && unitClass->GetSpeed() > 0.0f) {
                switch ((U32)unitClass->mClassType) {
                case 0:
                case 1:
                case 2:
                case 3:
                case 4:
                case 9:
                case 10:
                case 11:
                case 12:
                case 14:
                case 17:
                case 18:
                case 19:
                case 20:
                case 21:
                case 22:
                case 24:
                case 25:
                    break;
                default:
                    player->mFavoriteLand = mUnknown114;
                    break;
                }
            }
            unitClass = EEUnitClass::DAT_009418a0[mUnknown118];
            if (unitClass != NULL && (unitClass->mTerrain & kUnitOnWater) && !unitClass->mIsProjectile
                && unitClass->GetSpeed() > 0.0f && unitClass->GetAttack() > 0)
                player->mFavoriteNaval = mUnknown118;
        }
    }
    SPEND(20, players.size());
}

void EESMEffect::FUN_005b16ef()
{
    std::vector<U32> players;

    EEWorld::DAT_00918300.mScenarioManager->FUN_005a23f6(mPlayers, &players, true);
    for (U32 i = 0; i < players.size(); i++) {
        EEComputerPlayer *player = (EEComputerPlayer *)EEWorld::DAT_00918300.GetPlayer(players[i]);
        if (player != NULL && !player->Slot74()) {
            switch (mUnknownec) {
            case 0:
                player->FUN_0043f3e7(mUnknown188);
                break;
            case 1:
                player->mPaysOnePercent = mUnknown188;
                break;
            case 2:
                player->mAttacks = mUnknown188;
                break;
            case 3:
                player->mDefends = mUnknown188;
                break;
            case 4:
                player->mBuildsAndRepairs = mUnknown188;
                break;
            case 5:
                player->mExplores = mUnknown188;
                break;
            case 6:
                player->mIgnoresHumansLevel = mUnknown188;
                break;
            case 7:
                player->mGathers = mUnknown188;
                break;
            }
        }
    }
    SPEND(8, players.size());
}

void EESMEffect::FUN_005b1826()
{
    EESMObject *object = EEWorld::DAT_00918300.mScenarioManager->FUN_00579460(mObject);

    if (object != NULL) {
        object->FUN_005b5cae(false);
        U32 count = object->mUnits.size();
        if (count > 0) {
            for (U32 i = 0; i < count; i++) {
                EEUnit *found = EEWorld::DAT_00918300.GetUnit(object->mUnits[i]);
                EEComplexUnit *unit = found != NULL ? found->GetComplexUnit() : NULL;
                if (unit != NULL && unit->mHitPoints > 0) {
                    switch (mUnknown15c) {
                    case 0: {
                        EEPlayer *player = unit->GetPlayer();
                        EEActiveGroup *group = new EEActiveGroup(player);
                        group->FUN_005db455(unit, true);
                        player->AddActiveGroup(group);
                        group->FUN_005dee09();
                        group->FUN_004c00c2();
                        group->FUN_005dd436(new EEUGExplore(true), false);
                        group->mUnknown6c = kStateFindUnexploredArea;
                        group->FUN_005dd463();
                        break;
                    }
                    case 1:
                        unit->FUN_005e9664(0);
                        if (!IsPlaneClass(unit->GetClass()->mClassType))
                            unit->FUN_005efcf0(kStateIdle);
                        else
                            unit->FUN_005efcf0(kStateCircle);
                        unit->GetClass()->FUN_0061ad41(unit);
                        break;
                    case 2: {
                        EEUCGate *gate = dynamic_cast<EEUCGate *>(unit->GetClass());
                        unit->SetUnknown33c(true);
                        gate->FUN_006030fc(unit)->SetUnknown33c(true);
                        gate->FUN_00603123(unit)->SetUnknown33c(true);
                        break;
                    }
                    case 3: {
                        EEUCGate *gate = dynamic_cast<EEUCGate *>(unit->GetClass());
                        unit->SetUnknown33c(false);
                        gate->FUN_006030fc(unit)->SetUnknown33c(false);
                        gate->FUN_00603123(unit)->SetUnknown33c(false);
                        break;
                    }
                    case 4: {
                        EETown *town = unit->FUN_005ecb95();
                        if (town != NULL) {
                            EEPPatrolGroup *route = town->GetPatrolGroup();
                            if (route != NULL) {
                                EEComplexUnit *flag = route->FUN_005526e3(unit->GetTileX(), unit->GetTileY());
                                if (flag != NULL) {
                                    EEActiveGroup *group = new EEActiveGroup(unit->GetPlayer());
                                    group->FUN_005db455(unit, true);
                                    unit->GetPlayer()->AddActiveGroup(group);
                                    group->FUN_005dee09();
                                    EEUGPatrol *goal = new EEUGPatrol(route, flag, true);
                                    group->FUN_004c00c2();
                                    group->FUN_005dd436(goal, false);
                                    group->mUnknown6c = kStateMoveToNextPatrolPoint;
                                    group->FUN_005dd463();
                                }
                            }
                        }
                        break;
                    }
                    case 5:
                    case 6:
                    case 7:
                    case 8:
                    case 9:
                    case 10:
                        unit->SetBehavior(EEUnitBehavior::DAT_008d2040[mUnknown15c - 5]);
                        break;
                    }
                }
            }
        }
    }
}

void EESMEffect::FUN_005b1b4c()
{
    std::vector<U32> players;
    std::vector<EESMPlayersClass> classes;
    EESMPlayersClass unitClass;
    EESMObject *object = EEWorld::DAT_00918300.mScenarioManager->FUN_00579460(mObject);

    U32 i;
    SPEND(27, players.size());
    if (object != NULL && mUnknown154 == -1 && mUnknown150 == 0) {
        if (mUnknown148 < kFirstClassProperty) {
            object->FUN_005b5cae(false);
            U32 count = object->mUnits.size();
            if (count > 0) {
                for (i = 0; i < count; i++) {
                    EEUnit *unit = EEWorld::DAT_00918300.GetUnit(object->mUnits[i]);
                    if (unit != NULL
                        && (!object->mUnknown80 || unit->mHitPoints > 0 || unit->GetClass()->mUnknown619)) {
                        if (mUnknown148 < kFirstClassProperty)
                            FUN_005b8823(mUnknown148, mUnknown190, unit, mUnknown14c, 0, false, mUnknown108);
                    }
                }
            }
        } else {
            // no more is said of the object than what kind it is, and whose
            if (!object->mUnknown80 && object->mInArea == 0 && object->mInRange == 0 && object->mIsNear == 0
                && object->mUnknown7c == 0 && object->mUnknown78 == 0 && object->mUnknown74 == 0
                && object->mAmongObject == 0) {
                EEWorld::DAT_00918300.mScenarioManager->FUN_005a23f6(object->mPlayers, &players, true);
                for (i = 0; i < players.size(); i++) {
                    S32 index = object->FUN_005b636a();
                    if (index >= 0) {
                        unitClass.mUnitClass = index;
                        unitClass.mPlayer = players.begin()[i];
                        if (std::find(classes.begin(), classes.end(), unitClass) == classes.end())
                            classes.push_back(unitClass);
                    }
                }
            } else {
                object->FUN_005b5cae(false);
                U32 count = object->mUnits.size();
                for (i = 0; i < count; i++) {
                    EEUnit *unit = EEWorld::DAT_00918300.GetUnit(object->mUnits[i]);
                    if (unit != NULL && unit->mHitPoints > 0) {
                        unitClass.mUnitClass = unit->GetClass()->GetIndex();
                        unitClass.mPlayer = unit->GetPlayer()->GetPlayerNumber();
                        if (std::find(classes.begin(), classes.end(), unitClass) == classes.end())
                            classes.push_back(unitClass);
                    }
                }
            }
            for (i = 0; i < classes.size(); i++) {
                EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(classes[i].mPlayer);
                FUN_005b80ff(mUnknown148, mUnknown190, player, player->mUpgrades[classes[i].mUnitClass], mUnknown14c,
                             mUnknown108);
            }
        }
    } else if (mUnknown148 >= kFirstClassProperty) {
        FUN_005b80ff(mUnknown148, false,
                     mUnknown11c >= 0 ? EEWorld::DAT_00918300.GetPlayer(mUnknown11c) : NULL,
                     mUnknown11c >= 0 && mUnknown150 != 0
                         ? EEWorld::DAT_00918300.GetPlayer(mUnknown11c)->mUpgrades[mUnknown150] : NULL,
                     mUnknown14c, mUnknown108);
    } else {
        FUN_005b8823(mUnknown148, false, mUnknown154 != -1 ? EEWorld::DAT_00918300.GetUnit(mUnknown154) : NULL,
                     mUnknown14c, 0, false, mUnknown108);
    }
}

// whether a unit is dead already: its state is one of these
static inline bool IsGone(EEComplexUnit *unit)
{
    return unit->GetState() == kStateResourcesRotting || unit->GetState() == kStateUnitRotting
        || unit->GetState() == kStateDead || unit->GetState() == kStateResourcesDepleting;
}

// a unit's only order from now on, and the state that it begins with
static inline void GiveOrder(EEComplexUnit *unit, EEUnitGoal *goal, S32 state)
{
    unit->FUN_005eae25(0);
    unit->FUN_005f05bd(goal, false, 0);
    unit->EnterState(state);
}

void EESMEffect::FUN_005b1f5b()
{
    std::vector<EEUnit *> ofPlayers[kPlayerCount];
    std::vector<std::vector<EEUnit *> *> groups;    // the units for each target
    std::vector<EEUnit *> units;
    std::vector<EEUnit *> targets;
    std::vector<EEComplexUnit *> loaded;
    std::vector<EEComplexUnit *> others;
    std::vector<S32> technologies;
    std::vector<S32> calamities;                    // the technologies of the one that it's about
    EESMObject *object = EEWorld::DAT_00918300.mScenarioManager->FUN_00579460(mObject);
    EESMObject *targetObject = EEWorld::DAT_00918300.mScenarioManager->FUN_00579460(mObject168);
    U32 i;
    U32 j;
    U32 count;

    if (object == NULL || targetObject == NULL)
        return;
    object->FUN_005b5cae(false);
    targetObject->FUN_005b5cae(false);
    count = object->mUnits.size();
    for (i = 0; i < count; i++) {
        EEUnit *found = EEWorld::DAT_00918300.GetUnit(object->mUnits[i]);
        EEComplexUnit *unit = found != NULL ? found->GetComplexUnit() : NULL;
        if (found != NULL && unit != NULL && found->mHitPoints > 0 && !IsGone(unit)
            && (found->GetTile() != NULL
                || (unit->GetUnknown1d8() != NULL && unit->GetUnknown1d8()->GetClass()->mIndex == kAirport))
            && (unit->mUnknown33b || unit->GetUnknown335())) {
            found->GetPlayer()->FUN_005553de(found->GetComplexUnit());
            unit->FUN_005f01cf(false);
            unit->SetUnknown335(true);
            unit->SetUnknown334(unit->GetClass()->mField_248);
            units.push_back(found);
        }
    }
    count = targetObject->mUnits.size();
    for (i = 0; i < count; i++) {
        EEUnit *target = EEWorld::DAT_00918300.GetUnit(targetObject->mUnits[i]);
        if (target != NULL)
            targets.push_back(target);
    }

    // the units are dealt out to the targets, one after the other
    U32 unitCount = units.size();
    U32 groupCount = targets.size();
    if (unitCount == 0 || groupCount == 0)
        return;
    if (unitCount <= groupCount)
        groupCount = unitCount;
    for (i = 0; i < groupCount; i++)
        groups.push_back(new std::vector<EEUnit *>);
    for (i = 0; i < unitCount; i++)
        groups[i % groupCount]->push_back(units[i]);

    for (i = 0; i < groupCount; i++) {
        EEUnit *target = targets[i];
        if (target->GetTileX() == kNoTile || target->GetTileY() == kNoTile)
            continue;
        for (j = 0; j < kPlayerCount; j++)
            ofPlayers[j].clear();
        for (j = 0; j < groups[i]->size(); j++) {
            EEUnit *unit = (*groups[i])[j];
            ofPlayers[EEWorld::DAT_00918300.FUN_0053b85e(unit->GetPlayer())].push_back(unit);
        }
        for (U32 number = 0; number < kPlayerCount; number++) {
            count = ofPlayers[number].size();
            if (count == 0)
                continue;
            EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(number);
            if (mUnknown160 > kOrderCalamities) {
                calamities.clear();
                player->mTechTree->FUN_005bbad8(&technologies);
                for (j = 0; j < technologies.size(); j++) {
                    EETechTreeNode *node = player->mTechTree->FUN_004019a1(technologies[j]);
                    if (node->GetField_cc() == mUnknown160 - kOrderCalamities && node->FUN_005be746())
                        calamities.push_back(technologies[j]);
                }
            }

            EEActiveGroup *group = new EEActiveGroup(player);
            player->AddActiveGroup(group);
            for (j = 0; j < count; j++) {
                EEComplexUnit *unit = ofPlayers[number][j]->GetComplexUnit();
                // an aircraft on the ground is ready at once
                if (unit->GetComplexUnit() != NULL && (unit->GetClass()->mTerrain & kUnitInAir)
                    && unit->GetState() == kStateIdle) {
                    unit->GetComplexUnit()->SetFlightTime(unit->GetUpgrade()->GetFlightTime());
                    unit->GetComplexUnit()->SetAmmunition(unit->GetClass()->mAmmunition);
                }
                group->FUN_005db455(unit, true);
            }

            EEPlayer *targetPlayer = target->GetPlayer();
            EEUnitClass *targetClass = target->GetClass();
            EEComplexUnit *citizen = group->FUN_005f65b7(1);
            EEComplexUnit *gatherer = group->FUN_005f65b7(0x40);
            bool isDone = false;            // or they just go there

            if (mUnknown160 > kOrderCalamities) {
                isDone = true;
                EECalamityClass *calamity
                    = EECalamityManager::Instance()->FUN_004a8fb7(mUnknown160 - kOrderCalamities);
                if (calamity != NULL && calamity->Slot14() == kCalamityOnUnit) {
                    EEUnitCalamityClass *onUnit = dynamic_cast<EEUnitCalamityClass *>(calamity);
                    for (j = 0; j < group->FUN_0055d82a(); j++) {
                        EEComplexUnit *unit = group->FUN_0055d81b(j);
                        if (onUnit != NULL && onUnit->Slot4c(unit, target)) {
                            for (U32 k = 0; k < calamities.size(); k++) {
                                if (player->mTechTree->FUN_004019a1(calamities[k])
                                        ->FUN_005befcb(unit->GetClass()->mIndex)) {
                                    GiveOrder(unit, new EEUGCastCalamity(unit, target, kNoTile, kNoTile,
                                                                         calamities[k], true),
                                              kStatePrepareToMove);
                                    break;
                                }
                            }
                        }
                    }
                }
            } else if (mUnknown160 != kOrderPatrol && mUnknown160 != kOrderMove) {
                if ((citizen != NULL && citizen->FUN_00616255(target, target->GetTileX(), target->GetTileY(), true, false))
                    || (gatherer != NULL
                        && gatherer->FUN_00616255(target, target->GetTileX(), target->GetTileY(), true, false))) {
                    isDone = true;
                    group->FUN_005deb70(target->GetTileX(), target->GetTileY());
                    group->FUN_004c00c2();
                    group->FUN_005dd436(new EEUGGather(target, NULL, true), false);
                    group->mUnknown6c = kStateGatherResource;
                    group->FUN_005dd463();
                } else if (targetPlayer != player && player->GetIsEnemy(targetPlayer->GetPlayerNumber()) != 0
                           && group->FUN_004039d7() != NULL
                           && group->FUN_004039d7()->GetClass()->mClassType != kClassLandMilitaryHero) {
                    if (mUnknown160 == kOrderUsual) {
                        isDone = true;
                        group->FUN_005de545((EEComplexUnit *)target, target->GetTileX(), target->GetTileY());
                        group->FUN_004c00c2();
                        group->FUN_005dd436(new EEUGAttackUnit(group->FUN_004039d7(), target, true), false);
                        group->mUnknown6c = kStateAttackEnemyUnit;
                        group->FUN_005dd463();
                    }
                } else if (target->GetComplexUnit() != NULL && group->FUN_004039d7() != NULL
                           && FUN_00630e07(group->FUN_004039d7(), target->GetComplexUnit())) {
                    isDone = true;
                    for (j = 0; j < group->FUN_0055d82a(); j++) {
                        EEComplexUnit *unit = group->FUN_0055d81b(j);
                        if (FUN_00630e07(unit, target->GetComplexUnit())) {
                            EEUnitGoal *goal = new EEUGHealUnit(target->GetComplexUnit(), true);
                            unit->FUN_005e9664(0);
                            unit->FUN_005f05bd(goal, false, 0);
                            unit->EnterState(kStateHealUnit);
                        }
                    }
                } else if (targetPlayer == player) {
                    if (mUnknown160 == kOrderGarrison && target->GetClass()->mField_338 > 0) {
                        // The original asks here, and for aircraft below, for the address of
                        // EEUnit::FUN_005b47a0 in place of what it returns, which is always there.
                        isDone = true;
                        EEComplexUnit *container = target->GetComplexUnit();
                        group->FUN_005deb70(target->GetTileX(), target->GetTileY());
                        loaded.clear();
                        for (j = 0; j < group->FUN_0055d82a(); j++)
                            loaded.push_back(group->FUN_0055d81b(j));
                        EEUnitGoal *current = container->GetCurrentGoal();
                        if (loaded.size() > 0) {
                            bool isUnused = false;
                            EEUGLoadGarrison *goal;
                            if (current != NULL && current->mKind == kGoalLoadGarrison) {
                                goal = dynamic_cast<EEUGLoadGarrison *>(current);
                                goal->FUN_00613277(loaded);
                            } else {
                                goal = new EEUGLoadGarrison(container, loaded, true);
                                if (goal->mIsValid)
                                    GiveOrder(container, goal, kStatePrepareToMove);
                                else
                                    isUnused = true;
                            }
                            if (goal->mIsValid) {
                                for (j = 0; j < loaded.size(); j++) {
                                    EEComplexUnit *unit = loaded[j];
                                    unit->FUN_005eae25(0);
                                    unit->FUN_005f05bd(goal->FUN_0060a9cf(), false, 0);
                                    unit->EnterState(kStatePrepareToMove);
                                    isUnused = false;
                                }
                            }
                            if (isUnused && goal != NULL)
                                delete goal;
                        }
                    } else if (mUnknown160 == kOrderLoad && target->GetComplexUnit() != NULL) {
                        if (target->GetClass()->FUN_00404b37()) {
                            EEComplexUnit *transport = target->GetComplexUnit();
                            U2DPoint<S32> meeting;
                            loaded.clear();
                            for (j = 0; j < group->FUN_0055d82a(); j++) {
                                EEComplexUnit *unit = group->FUN_0055d81b(j);
                                if (unit != target)
                                    loaded.push_back(unit);
                            }
                            dynamic_cast<EEUCTransport *>(target->GetClass())->FUN_0060a1fe(&loaded, transport, &others);
                            if (loaded.size() > 0) {
                                EEUnitGoal *current = transport->GetCurrentGoal();
                                EEUGLoadTransport *goal;
                                isDone = true;
                                if (current != NULL && current->mKind == kGoalLoadTransport) {
                                    goal = dynamic_cast<EEUGLoadTransport *>(current);
                                    goal->FUN_00613277(loaded);
                                } else {
                                    goal = new EEUGLoadTransport(transport, loaded, true);
                                    GiveOrder(transport, goal, kStatePrepareToMove);
                                }
                                meeting = goal->mLoadableUnitRendezvousTile;
                                for (j = 0; j < loaded.size(); j++) {
                                    EEComplexUnit *unit = loaded[j];
                                    unit->FUN_005eae25(0);
                                    unit->FUN_005f05bd(goal->FUN_0060a9cf(), false, 0);
                                    unit->EnterState(kStatePrepareToMove);
                                }
                            } else {
                                meeting = U2DPoint<S32>(transport->GetTileX(), transport->GetTileY());
                            }
                            // those who don't fit in go there, too
                            if (others.size() > 0) {
                                group->FUN_005dd2aa();
                                for (j = 0; j < others.size(); j++)
                                    group->FUN_005db455(others[j], true);
                                group->FUN_005dee09();
                                group->FUN_005dd436(new EEUGLocation(GE2DPoint((KEPT)meeting.GetX(), (KEPT)meeting.GetY()),
                                                                     true, true, false, 0.0f, false, 0),
                                                    false);
                                group->mUnknown6c = kStatePrepareToMove;
                                group->FUN_005dd463();
                            }
                        }
                    } else {
                        bool hasSound = false;
                        if (targetClass->Slot54() && target->mHitPoints < target->GetUpgrade()->GetHitPoints()) {
                            isDone = true;
                            hasSound = true;
                            group->FUN_005deb70(target->GetTileX(), target->GetTileY());
                            count = group->FUN_0055d82a();
                            for (j = 0; j < count; j++) {
                                EEComplexUnit *unit = group->FUN_0055d81b(j);
                                unit->FUN_005e8a3b((EEComplexUnit *)target);
                                unit->EnterState(kStateIdle);
                            }
                        } else if (targetClass->FUN_00404aee() || targetClass->mIndex == kDock
                                   || targetClass->mIndex == kNavalYard) {
                            isDone = true;
                            group->FUN_005deb70(target->GetTileX(), target->GetTileY());
                            group->FUN_004c00c2();
                            group->FUN_005dd436(new EEUGGather(NULL, target->GetComplexUnit(), true), false);
                            group->mUnknown6c = kStateDropoffResource;
                            group->FUN_005dd463();
                            hasSound = true;
                        } else if (targetClass->mIndex == kPathPoint) {
                            isDone = true;
                            hasSound = true;
                            group->FUN_005dee09();
                            EEPPatrolGroup *route = target->GetComplexUnit()->GetPatrolGroup();
                            EEUGPatrol *goal = new EEUGPatrol(route, target->GetComplexUnit(), true);
                            group->FUN_004c00c2();
                            group->FUN_005dd436(goal, false);
                            group->mUnknown6c = kStateMoveToNextPatrolPoint;
                            group->FUN_005dd463();
                        }
                        if (hasSound && group->FUN_004039d7() != NULL)
                            FUN_0053bb1d(player, group->FUN_004039d7()->GetUpgrade()->FUN_006278b7(-1));
                    }
                }
            }

            if (isDone || target->GetTile() == NULL)
                continue;
            GE2DPoint place((KEPT)target->GetTileX(), (KEPT)target->GetTileY());
            group->FUN_005dee09();
            EEComplexUnit *first = group->FUN_004039d7();
            if (first == NULL)
                continue;
            switch (mUnknown160) {
            case kOrderPatrol: {
                EEUGPatrol *goal = new EEUGPatrol(true);
                GE2DPoint start((KEPT)first->GetTileX(), (KEPT)first->GetTileY());
                goal->GetPatrolGroup()->FUN_00552616(start, number);
                goal->GetPatrolGroup()->FUN_00552616(place, number);
                first->GetPlayer()->FUN_005545c9(goal->GetPatrolGroup());
                group->FUN_004c00c2();
                group->FUN_005dd436(goal, false);
                group->mUnknown6c = kStateMoveToNextPatrolPoint;
                group->FUN_005dd463();
                break;
            }
            case kOrderUsual:
            case kOrderMove:
            case kOrderLoad:
            case kOrderUnload:
            case kOrderGarrison:
                if (IsPlaneClass(first->GetClass()->mClassType)
                    && first->GetComplexUnit()->GetState() == kStateIdle) {
                    for (j = 0; j < group->FUN_0055d82a(); j++) {
                        EEComplexUnit *unit = group->FUN_0055d81b(j);
                        if (unit->GetUnknown1d8() != NULL) {
                            unit->FUN_005e9664(0);
                            unit->FUN_005e9664(1);
                            unit->FUN_004412d4(new EEUGLocation(place, true, mUnknown160 == kOrderUsual, false, 0.0f, false, 0), 0);
                            unit->FUN_004412d4(new EEUGLocation(place, true, mUnknown160 == kOrderUsual, false, 0.0f, false, 0), 1);
                            unit->GetGoalQueue(1).FUN_005f5b43(1);
                        } else if (unit->GetTile() != NULL) {
                            GiveOrder(unit, new EEUGLocation(place, true, mUnknown160 == kOrderUsual, false, 0.0f, false, 0),
                                      kStateTakeoff);
                        }
                    }
                } else {
                    group->FUN_004c00c2();
                    group->FUN_005dd436(new EEUGLocation(place, true, mUnknown160 == kOrderUsual, false, 0.0f, false, 0),
                                        false);
                    group->mUnknown6c = kStatePrepareToMove;
                    group->FUN_005dd463();
                }
                break;
            }
        }
    }
    DeleteAll(groups);
}

// an airport or a carrier, or one less, for what flies
#define IS_AIRCRAFT_BASE(found, unit)                                                                \
    ((found)->GetClass()->mField_344 != 0                                                            \
     && ((unit)->GetClass()->mIndex == kAirport || (unit)->GetClass()->mIndex == kAircraftCarrier1   \
         || (unit)->GetClass()->mIndex == kAircraftCarrier2))
#define AIRCRAFT_BASE_GOES(found, unit)                                                              \
    if (IS_AIRCRAFT_BASE(found, unit))                                                               \
        (unit)->GetPlayer()->GetAirTrafficControl((found)->GetClass()->mField_344)->FUN_00543a92(unit)
#define UPDATE_SELECTION(unit)                                                                       \
    if ((unit)->GetPlayer() == EEWorld::DAT_00918300.GetOwnPlayer()                                  \
        && (unit)->GetPlayer()->mSelection->FUN_005f6507(unit))                                      \
        gUserInterfaceThread->FUN_00662165()

void EESMEffect::FUN_005b32cb()
{
    std::vector<EEUnit *> ofPlayers[kPlayerCount];
    std::vector<S32> technologies;
    std::vector<S32> calamities;
    std::vector<U2DPoint<S32> > tiles;
    GE2DPoint place(0.0f, 0.0f);
    GE2DPoint inside(0.0f, 0.0f);
    GETransformation location;
    EESMObject *object = EEWorld::DAT_00918300.mScenarioManager->FUN_00579460(mObject);
    EESMArea *area = EEWorld::DAT_00918300.mScenarioManager->FUN_0056dfb7(mArea164);
    float pitch = 0.0f;
    float roll = 0.0f;
    U32 i;
    U32 j;

    if (object != NULL && area != NULL) {
        bool isOffTheMap = area->FUN_005aa1aa();
        if (!isOffTheMap && !area->FUN_005aa1bf()) {
            area->FUN_005aa1e1(tiles);
            S32 tile = gPhysicsThread->FUN_005531c2(0, tiles.size() - 1);
            inside.SetX((KEPT)tiles[tile].GetX());
            inside.SetY((KEPT)tiles[tile].GetY());
            place = inside;
        }

        object->FUN_005b5cae(false);
        U32 count = object->mUnits.size();
        for (i = 0; i < count; i++) {
            EEUnit *found = EEWorld::DAT_00918300.GetUnit(object->mUnits[i]);
            EEComplexUnit *unit = found != NULL ? found->GetComplexUnit() : NULL;
            if (found == NULL || unit == NULL || found->mHitPoints <= 0 || IsGone(unit)
                || (!unit->mUnknown33b && !unit->GetUnknown335()))
                continue;
            found->GetPlayer()->FUN_005553de(unit);
            unit->FUN_005f01cf(false);
            unit->SetUnknown335(true);
            unit->SetUnknown334(unit->GetClass()->mField_248);

            if (isOffTheMap) {
                if (!unit->GetClass()->Slot54()) {
                    // it leaves the map, and comes back where it was if nothing else is said
                    if (unit->GetClass()->Slot54()) {
                        for (EEComplexUnit *part = unit; part != NULL; part = part->mUnknown1d0)
                            part->FUN_004ac71b(U2DPoint<float>((KEPT)part->GetTileX(), (KEPT)part->GetTileY()));
                    } else {
                        location = unit->mModel.GetLocation();
                        unit->FUN_004ac71b(U2DPoint<float>(location.GetX(), location.GetY()));
                    }
                    AIRCRAFT_BASE_GOES(found, unit);
                    UPDATE_SELECTION(unit);
                    unit->FUN_005ef8a8();
                    EEWUnitsOffMapInfo *info = unit->GetPlayer()->FUN_005570af(unit);
                    if (info != NULL)
                        info->mUnknown14 = 2;
                } else {
                    location = unit->mModel.GetLocation();
                    unit->mUnknown124 = GE3DPoint(location);
                    unit->FUN_004ac71b(U2DPoint<float>(location.GetX(), location.GetY()));
                }
                AIRCRAFT_BASE_GOES(found, unit);
                UPDATE_SELECTION(unit);
            } else if ((found->GetTileX() != kNoTile && found->GetTileY() != kNoTile)
                       || (IsPlaneClass(found->GetClass()->mClassType) && unit->GetUnknown1d8() != NULL)) {
                ofPlayers[EEWorld::DAT_00918300.FUN_0053b85e(found->GetPlayer())].push_back(found);
            } else {
                // it comes onto the map
                U32 inArea = object->mInArea;
                U32 objectArea = object->mArea;
                U32 isNear = object->mIsNear;
                object->mInArea = 1;
                object->mIsNear = 0;
                object->mArea = mArea164;
                if (area->FUN_005aa1bf() || object->FUN_005b65a5(found->GetClass()->mIndex, inside, true)) {
                    location = unit->mModel.GetLocation();
                    if (area->FUN_005aa1bf()) {
                        location.SetX(unit->mUnknowndc.GetX());
                        location.SetY(unit->mUnknowndc.GetY());
                    } else if (inside.GetX() != -10000.0f) {
                        location.SetX(inside.GetX() + 0.5f);
                        location.SetY(inside.GetY() + 0.5f);
                        RTSTile *tile = EEWorld::DAT_00918300.GetMap()->FUN_004039ac((S32)inside.GetX(),
                                                                                    (S32)inside.GetY());
                        if (tile != NULL) {
                            if (!(found->GetClass()->mTerrain & kUnitInAir))
                                location.SetZ(tile->GetHeight());
                            else if (tile->GetHeight() > unit->mModel.GetLocation().GetZ())
                                location.SetZ(found->GetClass()->mField_1d4);
                        }
                    } else {
                        location.SetX(-10000.0f);
                        location.SetY(-10000.0f);
                    }
                    if (location.GetX() != -10000.0f) {
                        GETransformation upright;
                        GE3DPoint at(location);
                        upright.MakeIdentity();
                        upright.SetX(at.GetX());
                        upright.SetY(at.GetY());
                        upright.SetZ(at.GetZ());
                        if (found->GetClass()->mField_1c8)
                            pitch = EEWorld::DAT_00918300.GetMap()->FUN_0051216a(upright);
                        if (found->GetClass()->mField_1c9)
                            roll = EEWorld::DAT_00918300.GetMap()->FUN_00512257(upright);
                        location.SetOrientationYPR(UMArcTan2(unit->mModel.GetLocation().GetElement(1, 0),
                                                             unit->mModel.GetLocation().GetElement(0, 0)),
                                                   pitch, roll);
                        if (unit->GetUnknown1d8() == NULL)
                            unit->FUN_005f043b(location, true);
                        else
                            unit->GetUnknown1d8()->FUN_005ef068(unit->GetUnitID(), location);
                        S32 size = found->GetClass()->mField_194;
                        if (size > 1) {
                            location.SetX(location.GetX() + size * 0.5f);
                            location.SetY(location.GetY() + size * 0.5f);
                            unit->mModel.SetLocation(location);
                        }
                        if (IS_AIRCRAFT_BASE(found, unit))
                            unit->GetPlayer()->GetAirTrafficControl(found->GetClass()->mField_344)->FUN_005428b2(unit);
                        if (IsPlaneClass(found->GetClass()->mClassType)
                            && (found->GetComplexUnit()->mFlightTime != 0
                                || found->GetComplexUnit()->GetUnknown1d4() != NULL))
                            unit->FUN_005efcf0(kStateCircle);
                        else
                            unit->FUN_005efcf0(kStateIdle);
                        found->GetClass()->FUN_0061ad41(unit);
                    }
                }
                object->mInArea = inArea;
                object->mArea = objectArea;
                object->mIsNear = isNear;
            }
        }

        for (U32 number = 0; number < kPlayerCount; number++) {
            if (isOffTheMap || area->FUN_005aa1bf())
                break;
            if (ofPlayers[number].size() == 0)
                continue;
            EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(number);
            if (mUnknown160 > kOrderCalamities) {
                calamities.clear();
                player->mTechTree->FUN_005bbad8(&technologies);
                for (j = 0; j < technologies.size(); j++) {
                    EETechTreeNode *node = player->mTechTree->FUN_004019a1(technologies[j]);
                    if (node->GetField_cc() == mUnknown160 - kOrderCalamities && node->FUN_005be746())
                        calamities.push_back(technologies[j]);
                }
            }

            EEActiveGroup *group = new EEActiveGroup(player);
            player->AddActiveGroup(group);
            count = ofPlayers[number].size();
            for (j = 0; j < count; j++)
                group->FUN_005db455(ofPlayers[number][j]->GetComplexUnit(), true);
            group->FUN_005dee09();
            if (group->FUN_0055d82a() == 0)
                continue;

            EEComplexUnit *first = group->FUN_004039d7();
            switch (mUnknown160) {
            case kOrderUsual:
            case kOrderMove:
                if (IsPlaneClass(first->GetClass()->mClassType)
                    && first->GetComplexUnit()->GetState() == kStateIdle) {
                    for (j = 0; j < group->FUN_0055d82a(); j++) {
                        EEComplexUnit *unit = group->FUN_0055d81b(j);
                        EEUGLocation *goal = new EEUGLocation(place, true, mUnknown160 == kOrderUsual, false, 0.0f, false, 0);
                        unit->FUN_005eae25(0);
                        unit->FUN_005f05bd(goal, false, 0);
                        if (unit->GetUnknown1d8() == NULL)
                            unit->EnterState(kStateTakeoff);
                    }
                } else {
                    group->FUN_004c00c2();
                    group->FUN_005dd436(new EEUGLocation(place, true, mUnknown160 == kOrderUsual, false, 0.0f, false, 0),
                                        false);
                    group->mUnknown6c = kStatePrepareToMove;
                    group->FUN_005dd463();
                }
                break;
            case kOrderPatrol: {
                EEUGPatrol *goal = new EEUGPatrol(true);
                if (first != NULL && first->GetTileX() != kNoTile && first->GetTileY() != kNoTile) {
                    GE2DPoint start((KEPT)first->GetTileX(), (KEPT)first->GetTileY());
                    goal->GetPatrolGroup()->FUN_00552616(start, number);
                    goal->GetPatrolGroup()->FUN_00552616(place, number);
                    first->GetPlayer()->FUN_005545c9(goal->GetPatrolGroup());
                }
                group->FUN_004c00c2();
                group->FUN_005dd436(goal, false);
                group->mUnknown6c = kStateMoveToNextPatrolPoint;
                group->FUN_005dd463();
                break;
            }
            case kOrderUnload:
                for (j = 0; j < group->FUN_0055d82a(); j++) {
                    EEComplexUnit *unit = group->FUN_0055d81b(j);
                    EEUGUnloadTransport *unload
                        = new EEUGUnloadTransport(unit, (S32)place.GetX(), (S32)place.GetY(), true);
                    if (unit->GetClass()->FUN_00404b37() && unit->FUN_0042e347() > 0 && unload->FUN_00615cbc()) {
                        unit->FUN_005eae25(0);
                        unit->FUN_005f05bd(unload, false, 0);
                    } else {
                        if (unload != NULL)
                            delete unload;
                        unit->FUN_005eae25(0);
                        unit->FUN_005f05bd(new EEUGLocation(place.GetX(), place.GetY(), 0.0f, true, true, false, 0.0f,
                                                            false, 0),
                                           false, 0);
                    }
                    unit->EnterState(kStatePrepareToMove);
                }
                break;
            default:
                if (mUnknown160 > kOrderCalamities) {
                    EECalamityClass *calamity
                        = EECalamityManager::Instance()->FUN_004a8fb7(mUnknown160 - kOrderCalamities);
                    if (calamity != NULL && calamity->Slot14() == kCalamityOnTile) {
                        EELocationCalamityClass *onTile = dynamic_cast<EELocationCalamityClass *>(calamity);
                        if (onTile != NULL) {
                            for (j = 0; j < group->FUN_0055d82a(); j++) {
                                EEComplexUnit *unit = group->FUN_0055d81b(j);
                                if (onTile->Slot4c(unit, (S32)place.GetX(), (S32)place.GetY())) {
                                    for (U32 k = 0; k < calamities.size(); k++) {
                                        if (player->mTechTree->FUN_004019a1(calamities[k])
                                                ->FUN_005befcb(unit->GetClass()->mIndex)) {
                                            GiveOrder(unit,
                                                      new EEUGCastCalamity(unit, NULL, (S32)place.GetX(),
                                                                           (S32)place.GetY(), calamities[k], true),
                                                      kStatePrepareToMove);
                                            break;
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
                break;
            }
        }
    }
    EEWorld::DAT_00918300.FUN_0053066a();
}

void EESMEffect::FUN_005aeb75(U32 area, U32 other)
{
    if (mArea164 == area)
        mArea164 = other == -1 ? 0 : other;
    else if (mArea164 == other)
        mArea164 = area;
    else if (other == -1 && mArea164 > area)
        mArea164--;
    if (mArea120 == area)
        mArea120 = other == -1 ? 0 : other;
    else if (mArea120 == other)
        mArea120 = area;
    else if (other == -1 && mArea120 > area)
        mArea120--;
    if (mArea12c == area)
        mArea12c = other == -1 ? 0 : other;
    else if (mArea12c == other)
        mArea12c = area;
    else if (other == -1 && mArea12c > area)
        mArea12c--;
    if (mArea178 == area)
        mArea178 = other == -1 ? 0 : other;
    else if (mArea178 == other)
        mArea178 = area;
    else if (other == -1 && mArea178 > area)
        mArea178--;
}

void EESMEffect::FUN_005aec46(U32 object, U32 other)
{
    if (mObject == object)
        mObject = other == -1 ? 0 : other;
    else if (mObject == other)
        mObject = object;
    else if (other == -1 && mObject > object)
        mObject--;
    if (mObject17c == object)
        mObject17c = other == -1 ? 0 : other;
    else if (mObject17c == other)
        mObject17c = object;
    else if (other == -1 && mObject17c > object)
        mObject17c--;
    if (mObject168 == object)
        mObject168 = other == -1 ? 0 : other;
    else if (mObject168 == other)
        mObject168 = object;
    else if (other == -1 && mObject168 > object)
        mObject168--;
    if (mObject130 == object)
        mObject130 = other == -1 ? 0 : other;
    else if (mObject130 == other)
        mObject130 = object;
    else if (other == -1 && mObject130 > object)
        mObject130--;
    if (mObject124 == object)
        mObject124 = other == -1 ? 0 : other;
    else if (mObject124 == other)
        mObject124 = object;
    else if (other == -1 && mObject124 > object)
        mObject124--;
    for (U32 i = 0; i < mObjects.size(); i++) {
        if (mObjects[i] == object)
            mObjects[i] = other == -1 ? 0 : other;
        else if (mObjects[i] == other)
            mObjects[i] = object;
        else if (other == -1 && mObjects[i] > object)
            mObjects[i]--;
    }
}

void EESMEffect::FUN_005aed8b(U32 trigger, U32 other)
{
    if (mTrigger == trigger)
        mTrigger = other == -1 ? 0 : other;
    else if (mTrigger == other)
        mTrigger = trigger;
    else if (other == -1 && mTrigger > trigger)
        mTrigger--;
}

void EESMEffect::FUN_005aedca(std::map<U32, U32> &places)
{
    FUN_005a9d1b(mArea164, places);
    FUN_005a9d1b(mArea120, places);
    FUN_005a9d1b(mArea12c, places);
    FUN_005a9d1b(mArea178, places);
}

void EESMEffect::FUN_005aee0e(std::map<U32, U32> &places)
{
    FUN_005a9d1b(mObject, places);
    FUN_005a9d1b(mObject17c, places);
    FUN_005a9d1b(mObject168, places);
    FUN_005a9d1b(mObject130, places);
    FUN_005a9d1b(mObject124, places);
    for (U32 i = 0; i < mObjects.size(); i++)
        FUN_005a9d1b(mObjects[i], places);
}

void EESMEffect::FUN_005aee85(std::map<U32, U32> &places)
{
    FUN_005a9d1b(mTrigger, places);
}

S32 EESMEffect::Load(U32 major, U32 minor, FSFile *file)
{
    S32 result;
    U32 count;
    UWideString unused;

    result = mName.Load(*file);
    if (result == keseOK)
        result = mUnknown28.Load(*file);
    if (result == keseOK)
        result = file->Read(mTextSeconds);
    if (result == keseOK)
        result = mText.Load(*file);
    if (result == keseOK)
        result = mUnknown64.Load(*file);
    if (result == keseOK)
        result = mUnknown78.Load(*file);
    if (result == keseOK)
        result = mUnknown8c.Load(*file);
    if (result == keseOK)
        result = mSound.Load(*file);
    if (result == keseOK)
        result = mObjective.Load(*file);
    if (result == keseOK)
        result = file->Read(mUnknownc8);
    if (result == keseOK)
        result = file->Read(mUnknowncc);
    if (result == keseOK)
        result = file->Read(mUnknownd4);
    if (result == keseOK)
        result = file->Read(mUnknownd8);
    if (result == keseOK)
        result = file->Read(mPlayers);
    if (result == keseOK)
        result = file->Read(mUnknowne0);
    if (result == keseOK)
        result = file->Read(mTextAction);
    if (result == keseOK)
        result = file->Read(mUnknownf4);
    if (result == keseOK)
        result = file->Read(mPlayerAction);
    // two actions were taken out of the middle
    if (mPlayerAction >= 12)
        mPlayerAction -= 2;
    if (mPlayerAction >= 12)
        mPlayerAction = 0;
    if (result == keseOK)
        result = file->Read(mTriggerAction);
    if (result == keseOK)
        result = file->Read(mKind);
    if (result == keseOK)
        result = file->Read(mObjectAction);
    if (result == keseOK)
        result = file->Read(mTech);
    if (result == keseOK)
        result = file->Read(mUnknown128);
    if (result == keseOK)
        result = file->Read(mArea12c);
    if (result == keseOK)
        result = file->Read(mObject130);
    if (result == keseOK)
        result = file->Read(mUnknown134);
    if (result == keseOK)
        result = file->Read(mUnknown138);
    if (result == keseOK)
        result = file->Read(mWorldAction);
    if (result == keseOK)
        result = file->Read(mObjectiveList);
    if (result == keseOK)
        result = file->Read(mUnknown148);
    // three properties came into the middle
    if (result == keseOK && major <= 0 && minor < 205) {
        if (mUnknown148 > 16)
            mUnknown148 += 3;
    }
    if (result == keseOK)
        result = file->Read(mUnknown11c);
    if (result == keseOK)
        result = file->Read(mUnknown150);
    if (result == keseOK)
        result = file->Read(mUnknown154);
    if (result == keseOK)
        result = file->Read(mUnknown108);
    if (result == keseOK)
        result = file->Read(mUnknown14c);
    if (result == keseOK)
        result = file->Read(mObject);
    if (result == keseOK)
        result = file->Read(mUnknown15c);
    if (result == keseOK)
        result = file->Read(mUnknown160);
    if (result == keseOK)
        result = file->Read(mArea164);
    if (result == keseOK)
        result = file->Read(mObject168);
    if (result == keseOK)
        result = file->Read(mUnknown16c);
    if (result == keseOK)
        result = file->Read(mUnknown170);
    if (result == keseOK)
        result = file->Read(mUnknown174);
    if (result == keseOK)
        result = file->Read(mArea178);
    if (result == keseOK)
        result = file->Read(mObject17c);
    if (result == keseOK)
        result = file->Read(mTrigger);
    if (result == keseOK)
        result = file->Read(mUnknown18d);
    if (result == keseOK)
        result = file->Read(mClearsList);
    if (result == keseOK)
        result = file->Read(mUnknown18f);
    if (result == keseOK)
        result = file->Read(mUnknown190);
    if (result == keseOK)
        result = file->Read(mUnknown191);
    if (result == keseOK)
        result = file->Read(mUnknown192);
    if (result == keseOK)
        result = file->Read(mUnknown193);
    if (result == keseOK)
        result = file->Read(mComputerAction);
    if (result == keseOK)
        result = file->Read(mArea120);
    if (result == keseOK)
        result = file->Read(mUnknowne8);
    if (result == keseOK)
        result = file->Read(mUnknown188);
    if (result == keseOK)
        result = file->Read(mUnknown110);
    if (result == keseOK)
        result = file->Read(mUnknown114);
    if (result == keseOK)
        result = file->Read(mUnknown118);
    if (result == keseOK)
        result = file->Read(count);
    if (result == keseOK) {
        mObjects.clear();
        for (U32 i = 0; i < count; i++) {
            U32 object;
            result = file->Read(object);
            if (result != keseOK)
                goto done;
            mObjects.push_back(object);
        }
    }
    if (result == keseOK)
        result = file->Read(mUnknownd0);
    if (result == keseOK)
        result = file->Read(mObject124);
    if (result == keseOK)
        result = file->Read(mUnknownec);
    if (result == keseOK)
        result = file->Read(mUnknown189);
    if (result == keseOK)
        result = file->Read(mUnknown18c);
    if (result == keseOK)
        result = file->Read(mID);
    if (result == keseOK)
        result = file->Read(mUnknown18a);
    if (result == keseOK)
        result = file->Read(mUnknown18b);
done:
    return result;
}

S32 EESMEffect::Save(U32 major, U32 minor, FSFile *file)
{
    S32 result;
    U32 count;

    result = mName.Save(*file);
    if (result == keseOK)
        result = mUnknown28.Save(*file);
    if (result == keseOK)
        result = file->Write(mTextSeconds);
    if (result == keseOK)
        result = mText.Save(*file);
    if (result == keseOK)
        result = mUnknown64.Save(*file);
    if (result == keseOK)
        result = mUnknown78.Save(*file);
    if (result == keseOK)
        result = mUnknown8c.Save(*file);
    if (result == keseOK)
        result = mSound.Save(*file);
    if (result == keseOK)
        result = mObjective.Save(*file);
    if (result == keseOK)
        result = file->Write(mUnknownc8);
    if (result == keseOK)
        result = file->Write(mUnknowncc);
    if (result == keseOK)
        result = file->Write(mUnknownd4);
    if (result == keseOK)
        result = file->Write(mUnknownd8);
    if (result == keseOK)
        result = file->Write(mPlayers);
    if (result == keseOK)
        result = file->Write(mUnknowne0);
    if (result == keseOK)
        result = file->Write(mTextAction);
    if (result == keseOK)
        result = file->Write(mUnknownf4);
    if (result == keseOK)
        result = file->Write(mPlayerAction);
    if (result == keseOK)
        result = file->Write(mTriggerAction);
    if (result == keseOK)
        result = file->Write(mKind);
    if (result == keseOK)
        result = file->Write(mObjectAction);
    if (result == keseOK)
        result = file->Write(mTech);
    if (result == keseOK)
        result = file->Write(mUnknown128);
    if (result == keseOK)
        result = file->Write(mArea12c);
    if (result == keseOK)
        result = file->Write(mObject130);
    if (result == keseOK)
        result = file->Write(mUnknown134);
    if (result == keseOK)
        result = file->Write(mUnknown138);
    if (result == keseOK)
        result = file->Write(mWorldAction);
    if (result == keseOK)
        result = file->Write(mObjectiveList);
    if (result == keseOK)
        result = file->Write(mUnknown148);
    if (result == keseOK)
        result = file->Write(mUnknown11c);
    if (result == keseOK)
        result = file->Write(mUnknown150);
    if (result == keseOK)
        result = file->Write(mUnknown154);
    if (result == keseOK)
        result = file->Write(mUnknown108);
    if (result == keseOK)
        result = file->Write(mUnknown14c);
    if (result == keseOK)
        result = file->Write(mObject);
    if (result == keseOK)
        result = file->Write(mUnknown15c);
    if (result == keseOK)
        result = file->Write(mUnknown160);
    if (result == keseOK)
        result = file->Write(mArea164);
    if (result == keseOK)
        result = file->Write(mObject168);
    if (result != keseOK)
        return result;
    if (major > 0 || minor >= 42) {
        result = file->Write(mUnknown16c);
        if (result != keseOK)
            return result;
    }
    result = file->Write(mUnknown170);
    if (result == keseOK)
        result = file->Write(mUnknown174);
    if (result == keseOK)
        result = file->Write(mArea178);
    if (result == keseOK)
        result = file->Write(mObject17c);
    if (result == keseOK)
        result = file->Write(mTrigger);
    if (result == keseOK)
        result = file->Write(mUnknown18d);
    if (result == keseOK)
        result = file->Write(mClearsList);
    if (result == keseOK)
        result = file->Write(mUnknown18f);
    if (result == keseOK)
        result = file->Write(mUnknown190);
    if (result == keseOK)
        result = file->Write(mUnknown191);
    if (result == keseOK)
        result = file->Write(mUnknown192);
    if (result != keseOK)
        return result;
    if (major > 0 || minor >= 20) {
        result = file->Write(mUnknown193);
        if (result != keseOK)
            return result;
    }
    result = file->Write(mComputerAction);
    if (result == keseOK)
        result = file->Write(mArea120);
    if (result == keseOK)
        result = file->Write(mUnknowne8);
    if (result == keseOK)
        result = file->Write(mUnknown188);
    if (result == keseOK)
        result = file->Write(mUnknown110);
    if (result == keseOK)
        result = file->Write(mUnknown114);
    if (result == keseOK)
        result = file->Write(mUnknown118);
    if (result == keseOK) {
        count = mObjects.size();
        result = file->Write(count);
    }
    if (result == keseOK) {
        for (U32 i = 0; i < count; i++) {
            result = file->Write(mObjects[i]);
            if (result != keseOK)
                return result;
        }
    }
    if (result == keseOK)
        result = file->Write(mUnknownd0);
    if (result == keseOK)
        result = file->Write(mObject124);
    if (result == keseOK)
        result = file->Write(mUnknownec);
    if (result == keseOK)
        result = file->Write(mUnknown189);
    if (result == keseOK)
        result = file->Write(mUnknown18c);
    if (result == keseOK)
        result = file->Write(mID);
    if (result == keseOK)
        result = file->Write(mUnknown18a);
    if (result == keseOK)
        result = file->Write(mUnknown18b);
    return result;
}
