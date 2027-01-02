#define U2DPOINT_INLINE
#include "EECPCombatManager.h"

#include "../common/Fixes.h"
#include "../common/Spend.h"
#include "../lle/FSFile.h"
#include "../lle/UFloat.h"
#include "EEAIContinentManager.h"
#include "EEAIRectangleArea.h"
#include "EECPAttackCommander.h"
#include "EECPBuildManager.h"
#include "EECPCivilizationManager.h"
#include "EECPCombatStrategy.h"
#include "EECPDefenseCommander.h"
#include "EECPILocation.h"
#include "EECPIntelligence.h"
#include "EECPPersonnel.h"
#include "EECPPlayerInteractionManager.h"
#include "EECPResourceManager.h"
#include "EECPUnitManager.h"
#include "EECPUnitSelector.h"
#include "EEComputerPlayer.h"
#include "EEInfluenceTable.h"
#include "EEMap.h"
#include "EEEffect.h"
#include "EEPhysics.h"
#include "EESoundObject.h"
#include "EETeam.h"
#include "EETechTree.h"
#include "EETown.h"
#include "EEUnitClass.h"
#include "EEUnitGoal.h"
#include "EEWorld.h"
#include "EEWorldTable.h"
#include "UnitsInArea.h"
#include "EmpireEarth.h"
#include "UnitClassRows.h"
#include "UnitFunctions.h"

const S32 kUnsafeMost = 20;             // when a region was unsafe that often it sends somebody
const U32 kWonderDelay = 150000;        // ms between attacks on wonders

// its messages to a person (our names)
const S32 kMessageAttacksWonder = 12000;
const S32 kMessageDefendsWonder = 12100;
const S32 kMessageAttacksForAlly = 12500;
const U32 kMessagePause = 15000;        // ms before it says the same again
const U32 kSoundAttack = 957;           // its row in dbsounds

// and what it says when one of its allies sent up a flare
const S32 kMessageComesByLand = 12300;
const S32 kMessageComesByAir = 12330;
const S32 kMessageComesBySea = 12360;
const S32 kMessageNobodyComes = 12400;
#ifdef PORT
const S32 kMessageComesBySpace = 12390;         // these two in The Art of Conquest
const S32 kMessageNeedsSpaceDock = 12430;
#endif

const S32 kAtomicAge = 9;               // the tenth epoch
const S32 kWaterTilesForCruisers = 250; // a map with less water needs none
const S32 kWaterTilesForShips = 300;    // and ships have no use here
const S32 kNearShore = 36;              // a flare on land that ships can reach is at most so far from it, squared
const S32 kNearFlare = 300;             // and one that a group with an order still goes to


// (our name) a share of a number, rounded up
inline S32 ShareOf(float share, U32 count) { return URoundUpS32(share * count); }

// (our name)
inline bool IsFriend(EEPlayer *player, RTSPlayer *other)
{
    return other == player || !player->mIsEnemy[other->mPlayerNumber];
}

EECPCombatManager::EECPCombatManager(EEComputerPlayer *player)
{
    mPlayer = player;
    mUnknown60 = false;
    mUnknown61 = false;
    mNextGroup = 1;
    mNextSubGroup = 1;
    mPersonnel = new EECPPersonnel(player);
    mIntelligence = new EECPIntelligence(player);
    mAttackCommander = new EECPAttackCommander(player, mPersonnel, mIntelligence);
    mDefenseCommander = new EECPDefenseCommander(player);
    mDefenseCommander->mAttackCommander = mAttackCommander;
    mUnitSelector = new EECPUnitSelector(player);
    EECPASTargetUnit::FUN_00459a53(0x200, 25);
    mIsActive = false;
    mUnknown63 = false;
    mUnknown64 = true;
}

EECPCombatManager::~EECPCombatManager()
{
    delete mDefenseCommander;
    delete mAttackCommander;
    delete mUnitSelector;
    delete mIntelligence;
    delete mPersonnel;
    mPlayer = NULL;
}

void EECPCombatManager::FUN_0046f289(U32 id, U32 areaId)
{
    EEComplexUnit *unit = dynamic_cast<EEComplexUnit *>(EEWorld::DAT_00918300.GetUnit(id));
    EEAIArea *area = DAT_00917bc8.FUN_004111f6(areaId);
    EECPAGTask task;
    EECPILocation location;

    if (id != 0 && id != -1) {
        if (unit != NULL) {
            task.mPlayer = EEWorld::DAT_00918300.GetPlayer(unit->mPlayer->mPlayerNumber);
            if (unit->mPlayer == mPlayer)
                task.mUnknown28 = 1;
        }
#ifdef PORT
        if (unit == NULL)
            return;
#endif
        task.FUN_00442246(unit->mComplexUnit);
        task.mUnknown2c = 2;
        if (task.mUnknown28 == 0)
            task.mUnknown28 = 7;
    } else {
        if (areaId == 0)
            return;

        EEPlayer *enemy = mIntelligence->FUN_0047d99a(mPlayer);

        if (enemy != NULL)
            task.mPlayer = EEWorld::DAT_00918300.GetPlayer(enemy->mPlayerNumber);
        task.mUnknown28 = 1;
        if (area != NULL) {
            U32 type = area->mType;

            location.mArea = areaId;
            location.mKind = type;
        } else {
            location.mKind = 0;
            location.mArea = areaId;
        }
        task.mLocation = location;
        task.mUnknown2c = 2;
    }
    mAttackTasks.push_back(task);
}

void EECPCombatManager::FUN_0046f3a6(U32 id, U32 areaId)
{
    EEComplexUnit *unit = dynamic_cast<EEComplexUnit *>(EEWorld::DAT_00918300.GetUnit(id));
    EEAIArea *area = DAT_00917bc8.FUN_004111f6(areaId);
    EECPAGTask task;
    EECPILocation location;

    if (id != 0 && id != -1) {
        if (unit != NULL) {
            task.mPlayer = EEWorld::DAT_00918300.GetPlayer(unit->mPlayer->mPlayerNumber);
            if (unit->mPlayer == mPlayer)
                task.mUnknown28 = 1;
        }
        task.FUN_00442246(unit);
        task.mUnknown2c = 2;
        if (task.mUnknown28 == 0)
            task.mUnknown28 = 7;
    } else {
        if (areaId == 0)
            return;

        EEPlayer *enemy = mIntelligence->FUN_0047d99a(GetPlayer());

        if (enemy != NULL)
            task.mPlayer = EEWorld::DAT_00918300.GetPlayer(enemy->mPlayerNumber);
        task.mUnknown28 = 1;
        if (area != NULL) {
            U32 type = area->mType;

            location.mArea = areaId;
            location.mKind = type;
        } else {
            location.mKind = 0;
            location.mArea = areaId;
        }
        task.mLocation = location;
        task.mUnknown2c = 2;
    }
    mDefenseTasks.push_back(task);
}

bool EECPCombatManager::FUN_0046f4c1(EEComplexUnit *from, EEComplexUnit *unit)
{
    bool isTaken = false;

    if (!unit->mClass->GetIsCitizen() && !unit->mClass->Slot54())
        isTaken = mAttackCommander->FUN_00450dc2(from, unit);
    return isTaken;
}

void EECPCombatManager::FUN_0046f4ff(U32 time)
{
    std::vector<EEComplexUnit *> units;
    std::vector<EEPlayer *> humans;
    std::vector<EEPlayer *> computers;
    std::vector<EECPIntelligencePlayerFile *> files;
    U2DRectangle<S32> both;
    U2DRectangle<S32> bounds;
    U2DPoint<S32> here;
    U2DPoint<S32> there;
    U2DPoint<S32> start;
    EECPILocation location;
    EECPIntelligencePlayerFile *winning = NULL;         // the one with the most wonders
    EECPIntelligencePlayerFile *nearest = NULL;
    EECPIntelligencePlayerFile *claim = NULL;
    EEPlayer *enemy = NULL;
    EEComplexUnit *wonder = NULL;
    EECPAGTask task;
    float aggression = mPlayer->mComputerVsComputerAggression * 0.01f;
    S32 most = 0;
    S32 least = 0;
    S32 leastGatherers = 0;
    S32 mostNeeded = 0;
    U32 mostHate = 0;
    bool isHuman = false;
    EECPIntelligencePlayerFile *file;
    EEPlayer *player;
    U32 i;

    mPlayer->mCivilization->mBuild->GetStart(start);
    if (start.GetX() != kOffTheMap && start.GetY() != kOffTheMap && (mPlayer->FUN_0043121e(time) || mUnknown60)) {
        for (i = 1; i < EEWorld::DAT_00918300.mPlayerCount; i++) {
            player = EEWorld::DAT_00918300.GetPlayer(i);

            if (player != NULL && player != mPlayer && mPlayer->mIsEnemy[player->mPlayerNumber] && !player->mUnknown467) {
                if (player->Slot74())
                    humans.push_back(player);
                else
                    computers.push_back(player);
            }
        }
        if (humans.size() > 0 && computers.size() > 0) {
            if (gPhysicsThread->FUN_004446a5() >= aggression)
                isHuman = true;
        } else if (humans.size() > 0) {
            isHuman = true;
        }

        U32 count = isHuman ? humans.size() : computers.size();

        for (i = 0; i < count; i++) {
            player = isHuman ? humans[i] : computers[i];
            file = mIntelligence->FUN_0044471f(player);

            file->FUN_0047cbcc(mPlayer, true, false);
            files.push_back(file);
        }
        if (files.size() > 0) {
            if (mUnknown60) {
                // an enemy has a wonder: it goes for the one that's winning
                mIntelligence->FUN_0047d90b(mPlayer, mPlayer);
                for (i = 0; i < files.size(); i++) {
                    file = files[i];

                    if (winning == NULL || file->mUnknown80 > winning->mUnknown80)
                        winning = file;
                }
                if (winning != NULL && winning->mUnknown80 > 0) {
                    task.mPlayer = winning->mPlayer;

                    U32 team = winning->mPlayer->FUN_0055701a();

                    for (i = 1; i < EEWorld::DAT_00918300.mPlayerCount; i++) {
                        player = EEWorld::DAT_00918300.GetPlayer(i);

                        if (!player->mUnknown467 && player->FUN_0055701a() == team)
                            for (EEUnit *unit = (EEUnit *)player->mFirstUnit; unit != NULL;
                                 unit = (EEUnit *)unit->mNext) {
                                EEComplexUnit *one = unit->mComplexUnit;

#ifdef PORT
                                if (!mPlayer->Knows(unit))
                                    continue;
#endif
                                if (one != NULL) {
                                    EETechTreeNode *node = mPlayer->GetTechTree()->FUN_004019a1(unit->mClass->GetTech());

                                    if (node != NULL && node->mData->mKind == kTechWonder) {
                                        if (wonder == NULL) {
                                            wonder = one;
                                        } else {
                                            S32 x = start.GetX();
                                            S32 y = start.GetY();

                                            if ((float)one->FUN_004446ae(x, y) < wonder->FUN_004446ae(x, y))
                                                wonder = one;
                                        }
                                    }
                                }
                            }
                    }
#ifdef PORT                                     // it has fallen since
                    if (wonder != NULL) {
#endif
                    task.FUN_00442246(wonder);
                    location.mTile.SetXY(wonder->mTileX, wonder->mTileY);
                    task.mLocation = location;
                    task.mUnknown28 = 7;
                    task.mUnknown2c = 3;
                    task.mUnknown30 = true;
                    mAttackCommander->FUN_00450f36(task, kStrategyAttack);
#ifdef PORT
                    }
#endif
                }
#ifdef PORT
                if (IsConquest() && wonder != NULL)
                    LaunchMissile(NULL, wonder);
#endif
                mUnknown60 = false;
            } else {
                EECPIntelligencePlayerFile *own;

                mIntelligence->FUN_0047d90b(mPlayer, mPlayer);
                own = mIntelligence->FUN_0044471f(mPlayer);
                // one whose units are among its own: the one with the largest area
                for (i = 0; i < files.size(); i++) {
                    file = files[i];

                    bounds = file->mBounds;
                    if (own->mBounds.FUN_00473774(bounds, both)) {
                        U32 ours = 0;
                        U32 theirs = 0;

                        units.clear();
                        EEWorld::DAT_00918300.GetMap()->mUnitRegions->FUN_00469440(both, units, UnitIDLess());
                        for (U32 j = 0; j < units.size(); j++) {
                            player = (EEPlayer *)units[j]->mPlayer;

                            if (player == file->mPlayer)
                                theirs++;
                            else if (player == mPlayer)
                                ours++;
                        }
                        if (theirs > 0 && ours > 0) {
                            S32 area = bounds.GetHeight() * bounds.GetWidth();

                            if (nearest == NULL || area > most) {
                                nearest = file;
                                most = area;
                            }
                        }
                    }
                }
                // or else the nearest
                if (nearest == NULL)
                    for (i = 0; i < files.size(); i++) {
                        file = files[i];

                        own->mBounds.FUN_0045f734(here);
                        file->mBounds.FUN_0045f734(there);

                        S32 distance = here.DistanceToSquared(there);

                        if (nearest == NULL || distance < least) {
                            nearest = file;
                            least = distance;
                        }
                    }
                // one who gathers what it needs and doesn't gather itself: the one with the fewest who do
                for (S32 resource = 2; resource < (S32)kResourceCount; resource++) {
                    S32 needed = mPlayer->mCivilization->mResources->mNeeded[resource];

                    if (needed > 0 && own->mGatherers[resource] == 0)
                        for (i = 0; i < files.size(); i++) {
                            file = files[i];
                            S32 gatherers = file->mGatherers[resource];

                            if (gatherers > 0
                                && (claim == NULL || (gatherers < leastGatherers && needed > mostNeeded))) {
                                claim = file;
                                leastGatherers = gatherers;
                                mostNeeded = needed;
                            }
                        }
                }
                // and one who did it the most harm
                EECPIntelligencePlayerFile *revenge = NULL;

                for (i = 0; i < files.size(); i++) {
                    file = files[i];
                    U32 hate = mPlayer->mUnknowna70[file->mPlayer->mPlayerNumber];

                    if (hate > 0 && (revenge == NULL || hate > mostHate)) {
                        revenge = file;
                        mostHate = hate;
                    }
                }

                // ee's mistake: these are numbers up to 100, and what is drawn is one up to 1
                S32 forClaim = mPlayer->mAttackEnemyChance;
                S32 forRevenge = mPlayer->mAttackEnemyChance + mPlayer->mAttackClaimResourceChance;
                KEPT drawn = gPhysicsThread->mRandom.Generate();
#ifdef PORT
                if (IsFixed(kFixComputersChooseWhomToAttack))
                    drawn *= 100.0f;
#endif

                if (claim != NULL && nearest != NULL && revenge != NULL) {
                    if (drawn > forClaim) {
                        if (drawn > forRevenge)
                            enemy = revenge->mPlayer;
                        else
                            enemy = claim->mPlayer;
                    } else {
                        enemy = nearest->mPlayer;
                    }
                } else if (claim != NULL && nearest != NULL) {
                    if (drawn > forClaim)
                        enemy = claim->mPlayer;
                    else
                        enemy = nearest->mPlayer;
                } else if (claim != NULL) {
                    enemy = claim->mPlayer;
                } else if (nearest != NULL && revenge != NULL) {
                    if (drawn > forRevenge)
                        enemy = revenge->mPlayer;
                    else
                        enemy = nearest->mPlayer;
                } else if (nearest != NULL) {
                    enemy = nearest->mPlayer;
                } else if (revenge != NULL) {
                    enemy = revenge->mPlayer;
                }
                task.mPlayer = enemy;
                mAttackCommander->FUN_00450f36(task, kStrategyAttack);
#ifdef PORT
                if (IsConquest())
                    LaunchMissile(enemy, NULL);
#endif
            }
        }
        mPlayer->FUN_0043dd2f(time);
    }
}

void EECPCombatManager::FUN_0046fcf9() { mAttackCommander->FUN_004511ce(); }

void EECPCombatManager::FUN_0046fd01(EEPlayer *player, bool isGone)
{
    mAttackCommander->FUN_004510f2(player, isGone);
    mDefenseCommander->FUN_00474e82(player, isGone);
}

void EECPCombatManager::FUN_0046fd28(EEComplexUnit *unit, bool isWarned)
{
    U2DPoint<S32> region;
    GE3DPoint from;
    S32 count = 1;

    if (unit != NULL && EEWorld::DAT_00918300.mInfluence != NULL && !EEWorld::DAT_00918300.mUnknownb98
        && !EEWorld::DAT_00918300.mUnknownb99
        && mUnknown64 && !mPlayer->mUnknown467 && unit->mTileX != kOffTheMap) {
        if (isWarned && unit->mUnknown1ec != NULL) {
            unit->mUnknown1ec->FUN_0060aaf0(from);
            if (from.GetX() > 0.0f || from.GetY() > 0.0f) {
                S32 y = URoundDownS32(from.GetY());
                S32 x = URoundDownS32(from.GetX());

                S32 tiles = EEWorld::DAT_00918300.mInfluence->mTilesPerRegion;

                region.SetXY(x / tiles, y / tiles);
                count = 5;
            } else {
                S32 tiles = EEWorld::DAT_00918300.mInfluence->mTilesPerRegion;
                U2DPoint<S32> there;

                there.SetXY(unit->mTileX / tiles, unit->mTileY / tiles);
                region = there;
            }
        } else {
            S32 tiles = EEWorld::DAT_00918300.mInfluence->mTilesPerRegion;
            U2DPoint<S32> there(unit->mTileX / tiles, unit->mTileY / tiles);

            region = there;
        }

        std::map<U2DPoint<S32>, S32>::iterator at = mUnsafe.find(region);

        if (at == mUnsafe.end()) {
            mUnsafe.insert(std::pair<const U2DPoint<S32>, S32>(region, count));
        } else {
            (*at).second += count;
            if ((*at).second > kUnsafeMost) {
                U2DPoint<S32> tile;

                tile.SetXY(unit->mTileX, unit->mTileY);
                FUN_0047111d(mPlayer, tile, false, false, true, true, true);
                mUnsafe.erase(at);
            }
        }
    }
}

bool EECPCombatManager::FUN_0046ff24(EECPAttackSubGroup *group)
{
    EECPASGLand *land = dynamic_cast<EECPASGLand *>(group);

    if (land != NULL && EEWorld::DAT_00918300.GetMap()->FUN_0040dd00(land->mMeeting.mTile) != NULL) {
        EECPASGTransport *transport = land->mTransport;

        if (dynamic_cast<EECPASGAirTransport *>(transport) != NULL) {
            FUN_0047111d(mPlayer, land->mMeeting.mTile, false, false, false, true, false);
            FUN_0047111d(mPlayer, land->mMeeting.mTile, false, false, false, false, true);
        } else {
            FUN_0047111d(mPlayer, land->mMeeting.mTile, false, false, false, true, true);
        }
    }
    return false;
}

void EECPCombatManager::FUN_0046ffb7(EEPlayer *player)
{
    std::map<S32, EECPMilitaryAidPackage *>::iterator at;

    if (player != NULL && !player->mUnknown467 && !mPlayer->mUnknown467 && player != mPlayer
        && mPlayer->mIsEnemy[player->mPlayerNumber]) {
        EEComplexUnit *unit = FUN_00470ff5(player);

        if (unit != NULL && !unit->mPlayer->mUnknown467) {
            FUN_00472427(unit);
            mPlayer->mInteraction->FUN_00484eb3(kMessageAttacksForAlly, kMessagePause);

            EESoundObject *sound = EESoundObject::FUN_00405a58(kSoundAttack);

            if (sound != NULL)
                sound->FUN_004d4a69(EEEffect::FUN_004f8c48(0.45f, 1.0f), EEEffect::FUN_004f8c48(0.1f, 1.0f), EEEffect::FUN_004f8c48(0.8f, 1.17f));
            // its defence looks at everything again soon
            for (at = mDefenseCommander->mGroups.begin(); at != mDefenseCommander->mGroups.end(); ++at)
                if ((*at).second != NULL)
                    (*at).second->mNextGroup /= 2;
            mDefenseCommander->mUnknown3c /= 2;
        }
    }
}

void EECPCombatManager::FUN_004700e9(EEPlayer *player)
{
    std::map<S32, EECPMilitaryAidPackage *>::iterator at;

    if (player != NULL && !player->mUnknown467) {
        EEComplexUnit *unit = FUN_00470ff5(player);

        if (unit != NULL) {
            FUN_0047283e(unit);
            // its defence looks at everything again soon
            for (at = mDefenseCommander->mGroups.begin(); at != mDefenseCommander->mGroups.end(); ++at)
                if ((*at).second != NULL)
                    (*at).second->mNextGroup /= 2;
            mDefenseCommander->mUnknown3c /= 2;
        }
    }
}

void EECPCombatManager::FUN_00470151(std::vector<EEComplexUnit *> &units) { mAttackCommander->FUN_00451334(units); }

#ifdef PORT
bool EECPCombatManager::FUN_00470160(EECPAGTask &task, bool isOnLand, bool isOnWater, U16 number, bool isInSpace)
#else
bool EECPCombatManager::FUN_00470160(EECPAGTask &task, bool isOnLand, bool isOnWater, U16 number)
#endif
{
    std::vector<S32> tasks;
    EECPILocation location;
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    bool isFound = false;

    FUN_004717f0();
    if (number != 0) {
        for (S32 i = mDefenseTasks.size() - 1; i >= 0; i--) {
            EEAIArea *area = NULL;
            EEComplexUnit *target;

            if (mDefenseTasks[i].mLocation.mArea != 0)
                area = DAT_00917bc8.FUN_004111f6(mDefenseTasks[i].mLocation.mArea);
            target = mDefenseTasks[i].mTarget;
            if (target != NULL && target->mHitPoints > 0) {
                EEAIContinent *continent = DAT_00917bc8.FUN_0042c49a(target);

                if (continent != NULL && continent->mNumber == number)
                    tasks.push_back(i);
            } else if (area != NULL) {
                EEAIRectangleArea *rectangle = dynamic_cast<EEAIRectangleArea *>(area);

                if (rectangle != NULL) {
                    if (isOnLand && rectangle->mLandCount > 0) {
                        if (number != rectangle->mContinent) {
                            for (S32 x = rectangle->mRectangle.GetLeft(); x <= rectangle->mRectangle.GetRight(); x++)
                                for (S32 y = rectangle->mRectangle.GetTop(); y <= rectangle->mRectangle.GetBottom(); y++)
                                    if (map->FUN_004039ac(x, y) != NULL) {
                                        EEAIContinent *continent = DAT_00917bc8.FUN_0041c537(x, y);

                                        if (continent != NULL && continent->mNumber == number)
                                            tasks.push_back(i);
                                    }
                        } else {
                            tasks.push_back(i);
                        }
                    }
#ifdef PORT
                    if ((isOnWater && rectangle->mWaterCount > 0) || (isInSpace && rectangle->mSpaceCount > 0)) {
#else
                    if (isOnWater && rectangle->mWaterCount > 0) {
#endif
                        if (number != rectangle->mContinent) {
                            for (S32 x = rectangle->mRectangle.GetLeft(); x <= rectangle->mRectangle.GetRight(); x++)
                                for (S32 y = rectangle->mRectangle.GetTop(); y <= rectangle->mRectangle.GetBottom(); y++)
                                    if (map->GetTile(x, y) != NULL) {
                                        EEAIContinent *continent = DAT_00917bc8.GetContinentAt(x, y);

                                        if (continent != NULL && continent->mNumber == number)
                                            tasks.push_back(i);
                                    }
                        } else {
                            tasks.push_back(i);
                        }
                    }
                }
            }
        }
        if (!tasks.empty()) {
            S32 which = tasks[gPhysicsThread->FUN_005531c2(0, tasks.size() - 1)];

            task = mDefenseTasks[which];
            location = task.mLocation;
            if (task.mTarget != NULL) {
                U2DPoint<S32> tile(task.mTarget->mTileX, task.mTarget->mTileY);
                EECPILocation where(tile);

                location = where;
            } else {
                location.FUN_0047c537();
            }
            task.mLocation = location;
            isFound = DAT_00917bc8.FUN_0041c537(task.mLocation.mTile.GetX(), task.mLocation.mTile.GetY()) != NULL;
        }
    }
    return isFound;
}

S32 EECPCombatManager::FUN_0047049e()
{
    EECPUnitManager *units = mPlayer->mCivilization->mUnits;
    S32 room = 0;
    S32 limit = mPlayer->FUN_00556ebc(0);
    S32 count = units->FUN_0048f84e(true, true);

    if (limit > 0) {
        KEPT all = (KEPT)limit;
        KEPT used = count / all;

        room = URoundUpS32(((!mUnknown61 ? 1.0f - mPlayer->GetCitizenShare() : 0.95f) - used) * all);
    }
    return room;
}

S32 EECPCombatManager::FUN_0047051f()
{
    S32 most = 0;
    S32 limit = mPlayer->FUN_00556ebc(0);

    if (limit > 0)
        most = (S32)(limit * (!mUnknown61 ? 1.0f - mPlayer->GetCitizenShare() : 0.95f));
    return most;
}

void EECPCombatManager::FUN_0047056a(U32 area)
{
        SPEND(10, mWonderTimes.size());
    if (area != 0)
        for (S32 i = mAttackCommander->mGroups.size() - 1; i >= 0; i--) {
            EECPAttackGroup *group = mAttackCommander->GetGroup(i);

            if (group != NULL)
                for (S32 j = group->FUN_0040dd91() - 1; j >= 0; j--) {
                    EECPAttackSubGroup *subGroup = group->mSubGroups.begin()[j];

                    if (subGroup != NULL && subGroup->mTask.mLocation.mArea == area)
                        subGroup->mTask.mUnknown30 = false;
                }
        }
}

void EECPCombatManager::FUN_004705cb(U32 unit)
{
        SPEND(19, mWonderTimes.size());
    if (unit != -1)
        for (S32 i = mAttackCommander->mGroups.size() - 1; i >= 0; i--) {
            EECPAttackGroup *group = mAttackCommander->GetGroup(i);

            if (group != NULL)
                for (S32 j = group->FUN_0040dd91() - 1; j >= 0; j--) {
                    EECPAttackSubGroup *subGroup = group->mSubGroups[j];

                    if (subGroup != NULL && subGroup->mTask.mTarget != NULL && subGroup->mTask.mTarget->GetUnitID() == unit)
                        subGroup->mTask.mUnknown30 = false;
                }
        }
}

bool EECPCombatManager::FUN_00470652(EEComplexUnit *unit)
{
    bool isDone = false;

    if (!EEWorld::DAT_00918300.mUnknownb99 && unit->mClass->mTerrain & kUnitOnLand)
        isDone = mAttackCommander->FUN_00451391(unit);
    return isDone;
}

bool EECPCombatManager::FUN_0047067a(const EECPAGTask &task, const EECPCombatStrategy &strategy,
                                     const std::vector<U32> &units)
{
    U32 unit = -1;
    bool isDefense = task.mUnknown28 == 1;
    bool isFit = false;

    if (strategy.FUN_00473b9e() > 0 || units.size() > 0) {
        if (task.mTarget != NULL)
            unit = task.mTarget->GetUnitID();

        U32 area = task.mLocation.mArea;

        isFit = FUN_004706de(area, unit, !isDefense);
    }
    return isFit;
}

bool EECPCombatManager::FUN_004706de(U32 areaId, U32 id, bool isAttack)
{
    EEAIArea *area = DAT_00917bc8.FUN_004111f6(areaId);
    EETown *town = dynamic_cast<EETown *>(area);
    EEComplexUnit *unit = id != -1 ? dynamic_cast<EEComplexUnit *>(EEWorld::DAT_00918300.GetUnit(id)) : NULL;
    bool isFit = false;

    if (area != NULL) {
        isFit = true;
        if (town != NULL) {
            if (!isAttack) {
                if (town->mPlayer != mPlayer && mPlayer->mIsEnemy[town->mPlayer->mPlayerNumber])
                    isFit = false;
            } else {
                isFit = !IsFriend(mPlayer, town->mPlayer);
            }
        }
    } else if (unit != NULL) {
        if (isAttack)
            isFit = !IsFriend(mPlayer, unit->mPlayer);
        else
            isFit = IsFriend(mPlayer, unit->mPlayer) || unit->mPlayer->mPlayerNumber == 0;
    }
    return isFit;
}

bool EECPCombatManager::FUN_004707d8(EEComplexUnit *unit)
{
    if (!unit->mUnknown341 && FUN_00470823(unit->mClass) && unit->mUpgrade != NULL && unit->mHitPoints > 0
        && unit->mUnknown1cc == NULL && unit->FUN_0046123f() > 0.0f)
        return true;
    return false;
}

bool EECPCombatManager::FUN_00470823(EEUnitClass *unitClass)
{
    bool canFight = false;

    if (unitClass != NULL && unitClass->mSpeed > 0.0f && !unitClass->GetIsCitizen() && !unitClass->mIsProjectile)
        switch (unitClass->mClassType) {
        case kClassAirplane:
        case kClassNaval:
        case kClassLand:
        case kClassHelicopter:
        case kClassLand8:
        case kClassSubmergedNaval:
        case kClassLandPriest:
        case kClassNavalPriest:
        case kClassLand15:
        case kClassLandTransport:
        case kClassHelicopterTransport:
        case kClassNavalTransport:
        case kClassNavalBuilding:
        case kClassLandMilitaryHero:
        case kClassHelicopterPriest:
        case kClassSeaAnimal:
        case kClassAirAnimal:
#ifdef PORT
        case kClassCapitalShip:
        case kClassSpaceCarrier:
        case kClassSpaceTransport:
        case kClassSpaceFighter:
#endif
            canFight = unitClass->mIndex != kNavalMine;
            break;
        case kClassAmbient:
        case kClassResource:
        case kClassBuilding:
        case kClassLandCitizen:
        case kClassProjectile:
        case kClassBomb:
        case kClassMissile:
        case kClassBuilding19:
        case kClassTorpedo:
        case kClassNavalCitizen:
        case kClassMiningBuilding:
        case kClassGate:
        case kClassFortress:
            canFight = false;
            break;
        }
    return canFight;
}

S32 EECPCombatManager::FUN_004708a1(U32 major, U32 minor, FSFile &file)
{
    U2DPoint<S32> region;
    S32 times = 0;
    S32 count;
    S32 i;
    S32 result;

    if (major == 0 && minor < 0xde) {
        result = mPersonnel->FUN_00482d0a(major, minor, file);
        if (result == keseOK)
            result = mAttackCommander->FUN_004513d3(major, minor, file);
        if (result == keseOK)
            result = mDefenseCommander->FUN_0047648f(major, minor, file);
        if (result == keseOK)
            result = file.Read(mNextGroup);
        if (result == keseOK)
            result = file.Read(mNextSubGroup);
        if (result == keseOK)
            result = file.Read(mUnknown60);
        if (result == keseOK)
            result = file.Read(mIsActive);
        if (result == keseOK) {
            result = file.Read(count);
            mDefenseTasks.resize(count);
            for (i = count - 1; i >= 0; i--)
                if (result == keseOK)
                    result = mDefenseTasks[i].FUN_0044203e(major, minor, file);
        }
        if (result == keseOK) {
            result = file.Read(count);
            mAttackTasks.resize(count);
            for (i = count - 1; i >= 0; i--)
                if (result == keseOK)
                    result = mAttackTasks[i].FUN_0044203e(major, minor, file);
        }
    } else if (major == 0 && minor < 0xe4) {
        result = mPersonnel->FUN_00482d0a(major, minor, file);
        if (result == keseOK)
            result = mAttackCommander->FUN_004513d3(major, minor, file);
        if (result == keseOK)
            result = mDefenseCommander->FUN_0047648f(major, minor, file);
        if (result == keseOK)
            result = file.Read(mNextGroup);
        if (result == keseOK)
            result = file.Read(mNextSubGroup);
        if (result == keseOK)
            result = file.Read(mUnknown60);
        if (result == keseOK)
            result = file.Read(mIsActive);
        if (result == keseOK) {
            result = file.Read(count);
            mDefenseTasks.resize(count);
            for (i = count - 1; i >= 0; i--)
                if (result == keseOK)
                    result = mDefenseTasks[i].FUN_0044203e(major, minor, file);
        }
        if (result == keseOK) {
            result = file.Read(count);
            mAttackTasks.resize(count);
            for (i = count - 1; i >= 0; i--)
                if (result == keseOK)
                    result = mAttackTasks[i].FUN_0044203e(major, minor, file);
        }
        if (result == keseOK)
            result = file.Read(mUnknown61);
        if (result == keseOK) {
            count = 0;
            result = file.Read(count);
            mWonderTimes.resize(count);
            for (i = 0; i < count && result == keseOK; i++)
                result = file.Read(mWonderTimes[i]);
        }
    } else {
        result = mPersonnel->FUN_00482d0a(major, minor, file);
        if (result == keseOK)
            result = mAttackCommander->FUN_004513d3(major, minor, file);
        if (result == keseOK)
            result = mDefenseCommander->FUN_0047648f(major, minor, file);
        if (result == keseOK)
            result = file.Read(mNextGroup);
        if (result == keseOK)
            result = file.Read(mNextSubGroup);
        if (result == keseOK)
            result = file.Read(mUnknown60);
        if (result == keseOK)
            result = file.Read(mIsActive);
        if (result == keseOK) {
            result = file.Read(count);
            mDefenseTasks.resize(count);
            for (i = count - 1; i >= 0; i--)
                if (result == keseOK)
                    result = mDefenseTasks[i].FUN_0044203e(major, minor, file);
        }
        if (result == keseOK) {
            result = file.Read(count);
            mAttackTasks.resize(count);
            for (i = count - 1; i >= 0; i--)
                if (result == keseOK)
                    result = mAttackTasks[i].FUN_0044203e(major, minor, file);
        }
        if (result == keseOK)
            result = file.Read(mUnknown61);
        if (result == keseOK) {
            count = 0;
            result = file.Read(count);
            mWonderTimes.resize(count);
            for (i = 0; i < count && result == keseOK; i++)
                result = file.Read(mWonderTimes[i]);
        }
        if (result == keseOK) {
            count = 0;
            result = file.Read(count);
            mUnsafe.clear();
            for (i = 0; i < count && result == keseOK; i++) {
                region.SetXY(0, 0);
                result = region.Load(file);
                if (result == keseOK) {
                    times = 0;
                    result = file.Read(times);
                    if (result == keseOK)
                        mUnsafe[region] = times;
                }
            }
        }
    }
    return result;
}

void EECPCombatManager::FUN_00470e16(S32 epoch)
{
    EECPCombatStrategy strategy;
    EECPUnitRequirement requirement;
    EECPAGTask task;
    std::vector<U32> units;

    // a game that began before the Atomic Age: with that it defends itself anew, with cruisers where there's water
    if (epoch == kAtomicAge && !EEWorld::DAT_00918300.mUnknownb98 && EEWorld::DAT_00918300.mUnknownb97
        && mPlayer->GetTechTree() != NULL && mPlayer->GetTechTree()->GetStartEpoch() < kAtomicAge) {
        EEPlayer *enemy = mIntelligence->FUN_0047d99a(mPlayer);

        if (enemy != NULL) {
            task.mPlayer = EEWorld::DAT_00918300.GetPlayer(enemy->mPlayerNumber);
            strategy.FUN_00473ca7();
            strategy.mUsesFavorites = true;
            strategy.mKind = kStrategyDefense;
            requirement.Clear();
            requirement.mKind = kUnitsSpecial;
            strategy.FUN_0049740f().push_back(requirement);
            requirement.Clear();
            requirement.mKind = kUnitsCounter;
            strategy.FUN_0049740f().push_back(requirement);
            mAttackCommander->FUN_0045106c(task, strategy, units);
            if ((S32)DAT_00917bc8.mWaterTileCount >= kWaterTilesForCruisers) {
                EEUnitClass *cruiser = EEUnitClass::DAT_009418a0[kCruiser];

                if (cruiser != NULL && mPlayer->GetTechTree()->FUN_004019a1(cruiser->GetTech()) != NULL
                    && mPlayer->GetTechTree()->FUN_004019a1(cruiser->GetTech())->FUN_005be746()) {
                    strategy.FUN_00473ca7();
                    strategy.mUsesFavorites = false;

                    S32 size = gPhysicsThread->FUN_005531c2(1, 4);

                    strategy.mSize = size;
                    strategy.mLeft = size;
                    strategy.mKind = kStrategyDefense;
                    requirement.Clear();
                    requirement.mKind = kUnitsSpecified;
                    requirement.mUnitClass = kCruiser;
                    requirement.mUnknown4 = 1;
                    requirement.mUnknown8 = 4;
                    strategy.FUN_0049740f().push_back(requirement);
                    mAttackCommander->FUN_0045106c(task, strategy, units);
                }
            }
        }
    }
}

EEComplexUnit *EECPCombatManager::FUN_00470ff5(EEPlayer *player)
{
    std::multimap<S32, EEComplexUnit *, std::greater<S32> > units;
    EEInfluenceTable *influence = EEWorld::DAT_00918300.mInfluence;
    EEComplexUnit *nearest = NULL;

    for (EEUnit *unit = (EEUnit *)player->mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext) {
#ifdef PORT
        if (!mPlayer->Knows(unit))
            continue;
#endif
        if (unit->mComplexUnit != NULL && player->GetTechTree()->FUN_004019a1(unit->mClass->GetTech()) != NULL
            && player->GetTechTree()->FUN_004019a1(unit->mClass->GetTech())->mData->mKind != kTechWonder) {
            S32 value;

            if (unit->mClass->Slot54() && !unit->mClass->mIsInSet9 && unit->mClass->mSpeed == 0.0f)
                value = unit->mClass->mField_370 + 5000;
            else
                value = unit->mClass->mField_370 + 10;

            U2DPoint<S32> tile;

            tile.SetXY(unit->mTileX, unit->mTileY);

            value += influence->FUN_004446ef(player->GetPlayerNumber(), tile);

            EEComplexUnit *one = unit->mComplexUnit;

            units.insert(std::pair<S32, EEComplexUnit *>(value, one));
        }
    }
    if (units.size() > 0)
        nearest = (*units.begin()).second;
    return nearest;
}

void EECPCombatManager::FUN_0047111d(EEPlayer *from, const U2DPoint<S32> &where, bool canBeNew, bool isAnswering,
                                     bool withLand, bool withAir, bool withSea)
{
    EECPGroupScreen screen(withLand, withAir, withSea);
    EECPCountScreen onTheirWay;
    EECPAGTask task;
    std::vector<EECPAttackSubGroup *> groups;
    std::vector<EECPAttackSubGroup *> busy;
    std::vector<EECPAttackSubGroup *> chosen;
    std::multimap<S32, EECPAttackSubGroup *> nearest;
    std::multimap<S32, EECPAttackSubGroup *>::iterator at;
    EEAIContinent *continent;
    RTSTile *tile;
    S32 most;
    S32 count = 0;
    bool isMore = true;
    S32 i;

    continent = DAT_00917bc8.FUN_0041c537(where.GetX(), where.GetY());
    tile = EEWorld::DAT_00918300.GetMap()->FUN_004039ac(where.GetX(), where.GetY());
    most = FUN_0047051f();
    task.mPlayer = mIntelligence->FUN_0047d99a(mPlayer);
    task.mUnknown2c = 2;
    task.mUnknown28 = 10;
    task.mLocation = EECPILocation(where);
    task.mUnknown30 = true;
    switch (mPlayer->mDifficulty) {
    case 0:
        most = URoundUpS32(most * 1.0f);
        break;
    case 1:
        most = URoundUpS32(most * 0.75f);
        break;
    default:
        most = URoundUpS32(most * 0.5f);
        break;
    }
    // counts who is on the way to flares already; what comes of it is overwritten below (ee's mistake)
    mAttackCommander->FUN_004737e7(busy, onTheirWay);
    for (i = busy.size() - 1; i >= 0 && isMore == true; i--) {
        count += busy[i]->mUnits.size();
        isMore = count < most;
    }
#ifdef PORT

    // in space and on other planets, only who has a space dock or can build one
    const bool isInSpace = tile != NULL && tile->mTerrainType == kTerrainSpace;
    bool isOutOfReach = false;

    if (EEWorld::DAT_00918300.GetMap()->GetTerrainMesh().GetIsSpaceMap() && continent != NULL
        && (isInSpace || (!mPlayer->mTowns.empty() && mPlayer->mTowns.back()->mArea != continent->mNumber)))
        isOutOfReach = !mPlayer->mTechTree->GetIsAvailable(EEUnitClass::DAT_009418a0[kSpaceDock]->GetTech());
    if (continent != NULL && continent->mKind != kContinentOutside && !isOutOfReach) {
#else
    if (continent != NULL && continent->mKind != kContinentOutside) {
#endif
#ifdef PORT
        if (!IsFixed(kFixFlaresAreAnsweredByEnough))
#endif
        isMore = true;
        if (tile != NULL && tile->GetIsFlat()) {
            screen.mIsNearWater = true;
        } else if ((S32)DAT_00917bc8.mWaterTileCount > kWaterTilesForShips) {
            for (i = continent->mShore.size() - 1; i >= 0 && !screen.mIsNearWater; i--)
                screen.mIsNearWater = where.DistanceToSquared(continent->mShore[i]) <= kNearShore;
        } else {
            screen.mIsNearWater = false;
        }
#ifdef PORT
        if (isInSpace) {
            screen.mIsNearSpace = true;
            screen.mIsNearWater = screen.mWithLand = screen.mWithAir = screen.mWithSea = false;
        }
#endif
        mAttackCommander->FUN_0047384b(groups, screen);
        for (i = groups.size() - 1; i >= 0; i--) {
            S32 distance = groups[i]->FUN_0045c904().DistanceToSquared(where);

            nearest.insert(std::make_pair(distance, groups[i]));
        }
        // the nearest, and with it those before it that are fighting
        if (nearest.size() > 0)
            for (at = nearest.begin(); at != nearest.end(); ++at) {
                chosen.push_back((*at).second);
                if ((*at).second->mState != 3000 && (*at).second->mState != 3004)
                    break;
            }
    } else {
        // nobody gets there on foot or by ship: one of those that go to flares already
        isMore = false;
        for (i = busy.size() - 1; i >= 0; i--) {
            S32 distance = busy[i]->FUN_0045c904().DistanceToSquared(where);

            nearest.insert(std::pair<const S32, EECPAttackSubGroup *>(distance, busy[i]));
        }
        for (at = nearest.begin(); at != nearest.end(); ++at) {
            EECPAttackSubGroup *group = (*at).second;

            group->mNextGuard = 0;
            group->FUN_0045f1a3(gPhysicsThread->mTime);
            if (!group->mTask.mUnknown30
                || (group->FUN_00409870() > 0 && group->FUN_0045c904().DistanceToSquared(where) <= kNearFlare)) {
                chosen.push_back(group);
                break;
            }
        }
    }
    if (!chosen.empty()) {
        if (EEWorld::DAT_00918300.GetOwnPlayer() == from && isAnswering)
            switch (chosen[0]->mKind) {
            case kSubGroupSea:
            case kSubGroupSubmarine:
                mPlayer->mInteraction->FUN_00484eb3(kMessageComesBySea, kMessagePause);
                break;
            case kSubGroupAir:
            case kSubGroupHelicopter:
                mPlayer->mInteraction->FUN_00484eb3(kMessageComesByAir, kMessagePause);
                break;
#ifdef PORT
            case kSubGroupSpace:
            case kSubGroupSpaceFighter:
                mPlayer->mInteraction->FUN_00484eb3(kMessageComesBySpace, kMessagePause);
                break;
#endif
            default:
                mPlayer->mInteraction->FUN_00484eb3(kMessageComesByLand, kMessagePause);
                break;
            }
        for (i = chosen.size() - 1; i >= 0; i--)
            chosen[i]->FUN_00459b93(task);
    } else {
        isMore = isMore && canBeNew;
        if (EEWorld::DAT_00918300.GetOwnPlayer() == from && isAnswering)
#ifdef PORT
            mPlayer->mInteraction->FUN_00484eb3(isOutOfReach ? kMessageNeedsSpaceDock : kMessageNobodyComes, kMessagePause);
#else
            mPlayer->mInteraction->FUN_00484eb3(kMessageNobodyComes, kMessagePause);
#endif
    }
    // where one gets to, a new group as well, even if there should be none (canBeNew) and others are on their way
#ifdef PORT
    if (IsFixed(kFixFlaresAreAnsweredByEnough))
        isMore = isMore && canBeNew;
#endif
    if (isMore)
        mAttackCommander->FUN_00450f36(task, kStrategyAttack);
}

void EECPCombatManager::FUN_004716bc()
{
    mAttackCommander->FUN_004514a5();
    mDefenseCommander->FUN_005248d4();
}

void EECPCombatManager::FUN_004716d1(std::vector<EEReplacedUnit> &units)
{
    mAttackCommander->FUN_004514de(units);
    mDefenseCommander->FUN_006048ab(units);
    mPersonnel->FUN_00483114(units);
}

bool EECPCombatManager::FUN_004716f9(U32 unit, bool withGroups)
{
    EECPAGTask task;
    bool isFound = false;
    SPEND(4, mDefenseTasks.size());

    if (unit != -1) {
        for (S32 i = mDefenseTasks.size() - 1; i >= 0 && !isFound; i--)
            if (mDefenseTasks[i].mTarget != NULL && mDefenseTasks.begin()[i].mTarget->GetUnitID() == unit) {
                task = mDefenseTasks.begin()[i];
                mDefenseTasks.erase(mDefenseTasks.begin() + i);
                isFound = true;
            }
        if (isFound && withGroups)
            FUN_004705cb(unit);
    }
    return isFound;
}

void EECPCombatManager::FUN_004717e1(EEUnit *unit) { mAttackCommander->FUN_00451557(unit); }

void EECPCombatManager::FUN_004717f0()
{
    SPEND(4, mDefenseTasks.size());
    for (S32 i = mDefenseTasks.size() - 1; i >= 0; i--) {
        EEAIArea *area = mDefenseTasks[i].mLocation.mArea != 0
                             ? DAT_00917bc8.FUN_004111f6(mDefenseTasks[i].mLocation.mArea) : NULL;
        EEComplexUnit *target = mDefenseTasks.begin()[i].mTarget;

        if (area == NULL && (target == NULL || target->mHitPoints <= 0))
            mDefenseTasks.erase(mDefenseTasks.begin() + i);
    }
}

bool EECPCombatManager::FUN_004718ba(U32 area, bool withGroups)
{
    EECPAGTask task;
    bool isFound = false;

    if (area != 0) {
        for (S32 i = mDefenseTasks.size() - 1; i >= 0 && !isFound; i--)
            if (mDefenseTasks[i].mLocation.mArea == area) {
                task = mDefenseTasks[i];
                mDefenseTasks.erase(mDefenseTasks.begin() + i);
                isFound = true;
            }
        if (isFound && withGroups)
            FUN_0047056a(area);
    }
    return isFound;
}

S32 EECPCombatManager::FUN_00471980(U32 major, U32 minor)
{
    SPEND(28, mDefenseTasks.size());
    S32 result = mPersonnel->FUN_0048379f(major, minor);
    S32 i;

    for (i = mDefenseTasks.size() - 1; i >= 0; i--)
        if (result == 0)
            result = mDefenseTasks[i].FUN_004420da(major, minor);
    for (i = mAttackTasks.size() - 1; i >= 0; i--)
        if (result == 0)
            result = mAttackTasks[i].FUN_004420da(major, minor);
    if (result == 0) {
        result = mAttackCommander->FUN_004515c0(major, minor);
        if (result == 0)
            result = mDefenseCommander->FUN_004766d8(major, minor);
    }
    if (major == 0 && minor < 0xcb) {
        // then a unit could be in several groups: it stays in one
        std::vector<EECPAttackSubGroup *> groups;

        for (EEUnit *unit = (EEUnit *)mPlayer->mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext)
            if (unit->mComplexUnit != NULL && !unit->mClass->GetIsCitizen() && !unit->mClass->mIsProjectile
                && unit->mClass->mSpeed > 0.0f) {
                groups.clear();
                mAttackCommander->FUN_0045129e(unit->mComplexUnit, groups);
                if (groups.size() > 1) {
                    for (i = groups.size() - 1; i >= 0 && groups.size() > 1; i--)
                        if (groups.begin()[i]->mGroup->mContinent == 0 || dynamic_cast<EECPASGTransport *>(groups.begin()[i]) != NULL) {
                            groups.begin()[i]->mGroup->FUN_004570e5(unit);
                            groups.erase(groups.begin() + i);
                        }
                    while (groups.size() > 1) {
                        EECPAttackSubGroup *last = groups.back();

                        last->mGroup->FUN_004570e5(unit);
                        groups.pop_back();
                    }
                    if (groups.size() > 0
                        && ((*groups.begin())->mGroup->mContinent == 0 || dynamic_cast<EECPASGTransport *>(*groups.begin()) != NULL))
                        mPersonnel->FUN_00483ccb(unit->mComplexUnit);
                }
                if (unit->mComplexUnit->mUnknown341)
                    while (!groups.empty()) {
                        groups.end()[-1]->mGroup->FUN_004570e5(unit);
                        groups.pop_back();
                    }
            }
    }
    return result;
}

S32 EECPCombatManager::FUN_00471cb4(U32 major, U32 minor, FSFile &file)
{
    std::map<U2DPoint<S32>, S32>::iterator at;
    U32 size = 0;
    S32 i;
    S32 result = mPersonnel->FUN_00483ae4(major, minor, file);

    if (result == keseOK)
        result = mAttackCommander->FUN_0045160b(major, minor, file);
    if (result == keseOK)
        result = mDefenseCommander->FUN_00477656(major, minor, file);
    if (result == keseOK)
        result = file.Write(mNextGroup);
    if (result == keseOK)
        result = file.Write(mNextSubGroup);
    if (result == keseOK)
        result = file.Write(mUnknown60);
    if (result == keseOK)
        result = file.Write(mIsActive);
    if (result == keseOK) {
        i = mDefenseTasks.size();
        result = file.Write(i);
        for (i = mDefenseTasks.size() - 1; i >= 0; i--)
            if (result == keseOK)
                result = mDefenseTasks.begin()[i].FUN_0044213e(major, minor, file);
    }
    if (result == keseOK) {
        i = mAttackTasks.size();
        result = file.Write(i);
        for (i = mAttackTasks.size() - 1; i >= 0; i--)
            if (result == keseOK)
                result = mAttackTasks.begin()[i].FUN_0044213e(major, minor, file);
    }
    if (result == keseOK)
        result = file.Write(mUnknown61);
    if (result == keseOK) {
        size = mWonderTimes.size();
        result = file.Write(size);
        for (i = 0; i < (S32)size && result == keseOK; i++)
            result = file.Write(mWonderTimes.begin()[i]);
    }
    if (result == keseOK) {
        size = mUnsafe.size();
        result = file.Write(size);
        for (at = mUnsafe.begin(); at != mUnsafe.end() && result == keseOK; ++at) {
            result = (*at).first.Save(file);
            if (result == keseOK)
                result = file.Write((*at).second);
        }
    }
    return result;
}

void EECPCombatManager::FUN_00471f29(EEUnit *unit)
{
    // not one that's about to become another
    if (unit->mComplexUnit != NULL && !EEWorld::DAT_00918300.mUnknownb98 && mPlayer->mUnknownef9
        && FUN_004707d8(unit->mComplexUnit)
        && (gPhysicsThread == NULL || gPhysicsThread->FUN_00473b85() == 0
#ifdef PORT
            || gPhysicsThread->GetReplacing(unit->mComplexUnit) == 0 || gPhysicsThread->GetReplacing(unit->mComplexUnit) == 5
            || gPhysicsThread->GetReplacing(unit->mComplexUnit) == 7))
#else
            || gPhysicsThread->FUN_00546478(unit->GetComplexUnit()) == 0))
#endif
        mPersonnel->FUN_00483c59(unit->mComplexUnit);
}

void EECPCombatManager::FUN_00471f8e(EEUnit *unit)
{
    EEComplexUnit *complexUnit = unit->mComplexUnit;

    if (complexUnit != NULL && (!EEWorld::DAT_00918300.mUnknownb98 || EEWorld::DAT_00918300.mUnknownba3)) {
        if (FUN_00470823(unit->mClass)) {
            if (gPhysicsThread != NULL && gPhysicsThread->FUN_00473b85() != 0
#ifdef PORT
                && gPhysicsThread->GetReplacing(complexUnit) == 1)
#else
                && gPhysicsThread->FUN_00546478(complexUnit) == 1)
#endif
                return;
            mPersonnel->FUN_00483ccb(complexUnit);
            mAttackCommander->FUN_00451684(unit);
        } else if (complexUnit->mUnknown347) {
            if (gPhysicsThread != NULL && gPhysicsThread->FUN_00473b85() != 0
#ifdef PORT
                && gPhysicsThread->GetReplacing(complexUnit) == 1)
#else
                && gPhysicsThread->FUN_00546478(complexUnit) == 1)
#endif
                return;
            FUN_0046fd28(complexUnit, false);
        }
    }
}

bool EECPCombatManager::FUN_00472037(EEUnit *unit, bool isFree)
{
    bool hasLeft = mAttackCommander->FUN_00451684(unit);

    if (hasLeft && isFree)
        mPersonnel->FUN_00483a4d(unit);
    return hasLeft;
}

bool EECPCombatManager::FUN_00472067(U32 unitClass)
{
    EEUnitClass *one = EEUnitClass::DAT_009418a0[unitClass];
    bool canBe = false;

    if (one != NULL)
        switch (one->mClassType) {
        case kClassAirplane:
        case kClassNaval:
        case kClassLand:
        case kClassHelicopter:
        case kClassLand8:
        case kClassSubmergedNaval:
        case kClassLandPriest:
        case kClassNavalPriest:
        case kClassLand15:
        case kClassLandTransport:
        case kClassHelicopterTransport:
        case kClassNavalTransport:
        case kClassNavalBuilding:
        case kClassLandMilitaryHero:
        case kClassHelicopterPriest:
        case kClassSeaAnimal:
        case kClassAirAnimal:
#ifdef PORT
        case kClassCapitalShip:
        case kClassSpaceCarrier:
        case kClassSpaceTransport:
        case kClassSpaceFighter:
#endif
            canBe = true;
            break;
        case kClassAmbient:
        case kClassResource:
        case kClassBuilding:
        case kClassLandCitizen:
        case kClassProjectile:
        case kClassBomb:
        case kClassMissile:
        case kClassBuilding19:
        case kClassTorpedo:
        case kClassNavalCitizen:
        case kClassMiningBuilding:
        case kClassGate:
        case kClassFortress:
            canBe = false;
            break;
        default:
            canBe = false;
            break;
        }
    return canBe;
}

bool EECPCombatManager::FUN_004720bd(EEUnit *unit)
{
    return unit != NULL ? FUN_00472067(unit->mClass->mIndex) : false;
}

void EECPCombatManager::FUN_004720d8(U32 time)
{
    mAttackCommander->FUN_004516c6(time);
    if (time >= mDefenseCommander->mNextUpdate)
        mDefenseCommander->FUN_00476428(time);
    if (mPersonnel->mNextUpdate <= time)
        mPersonnel->FUN_0048294d(time);
    FUN_0046f4ff(time);
    if (mUnknown61)
        FUN_00472120(time);
}

void EECPCombatManager::FUN_00472120(U32 time)
{
    std::vector<U32> teams;
    std::vector<EEComplexUnit *> wonders;
    EETeam *team = NULL;
    S32 i;
    SPEND(6, mWonderTimes.size());

    SPEND(8, mWonderTimes.size());
    if (mUnknown61) {
        for (U32 number = 1; number < EEWorld::DAT_00918300.mPlayerCount; number++) {
            EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(number);

            if (player != NULL && !player->mUnknown467 && player != mPlayer
                && mPlayer->mIsEnemy[player->mPlayerNumber]) {
                if (std::find(teams.begin(), teams.end(), player->FUN_0055701a()) == teams.end())
                    teams.push_back(EEWorld::DAT_00918300.GetPlayer(number)->FUN_0055701a());
            }
        }
        mUnknown61 = false;
        for (i = teams.size() - 1; i >= 0 && !mUnknown61; i--)
            if (EEWorld::DAT_00918300.GetTeam(teams[i]).mVictoryCondition != NULL
                && EEWorld::DAT_00918300.GetTeam(teams[i]).mVictoryCondition->FUN_0052c3a0()) {
                team = &EEWorld::DAT_00918300.GetTeam(teams.begin()[i]);
                mUnknown61 = true;
            }
        if (mUnknown61) {
            if (!mWonderTimes.empty() && mWonderTimes.back() <= time && team != NULL) {
                for (i = team->GetPlayerCount() - 1; i >= 0; i--) {
                    EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(team->GetPlayer(i));

                    if (player != NULL)
                        for (EEUnit *unit = (EEUnit *)player->mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext)
                            if (unit->GetComplexUnit() != NULL && unit->GetComplexUnit()->mClass->Slot54()) {
                                EETechTreeNode *node =
                                    mPlayer->GetTechTree()->FUN_004019a1(unit->GetComplexUnit()->mClass->GetTech());

#ifdef PORT
                                if (!mPlayer->Knows(unit))
                                    continue;
#endif
                                if (node != NULL && node->mData->mKind == kTechWonder)
                                    wonders.push_back(unit->GetComplexUnit());
                            }
                }
                if (wonders.size() != 0) {
                    FUN_004738af(wonders.begin(), wonders.end());
                    FUN_00472427(*wonders.begin());
                    mWonderTimes.pop_back();
                    mWonderTimes.push_back(time + kWonderDelay);
                } else {
                    mWonderTimes.clear();
                }
            }
        } else {
            mWonderTimes.clear();
        }
    }
}

void EECPCombatManager::FUN_00472427(EEComplexUnit *wonder)
{
    EECPWonderScreen screen;
    EECPAGTask task;
    UWideString unused;
    std::vector<EECPAttackSubGroup *> groups;
    std::vector<EECPAttackSubGroup *> chosen;
    SPEND(24, mWonderTimes.size());
    EETeam &team = EEWorld::DAT_00918300.GetTeam(wonder->GetPlayer()->FUN_0055701a());
    S32 count = 0;
    S32 wonders = 0;
    bool isWonder = true;
    bool isAll = false;
    S32 i;

    task.mPlayer = EEWorld::DAT_00918300.GetPlayer(wonder->mPlayer->mPlayerNumber);
    task.mUnknown2c = 3;
    task.mUnknown28 = 12;
    task.FUN_00442246(wonder);
    task.mLocation = EECPILocation(wonder->GetTilePoint());
    task.mUnknown30 = true;

    EETown *town = wonder->FUN_005ecb95();

    if (town != NULL)
        screen.mIsNearWater = town->mIsNearWater;
#ifdef PORT
    if (town != NULL)
        screen.mIsNearSpace = town->mIsNearSpace;
#endif
    mAttackCommander->FUN_004738d6(groups, screen);

    for (i = team.GetPlayerCount(); --i >= 0;)
        wonders += EEWorld::DAT_00918300.GetPlayer(team.GetPlayer(i))->mUnknown8f8.FUN_0040dd91();
    if (wonder->GetPlayer()->GetTechTree()->FUN_004019a1(wonder->mClass->GetTech()) != NULL
        && wonder->GetPlayer()->GetTechTree()->FUN_004019a1(wonder->mClass->GetTech())->mData->mKind != kTechWonder)
        isWonder = false;
    if (wonders < (S32)EEWorld::DAT_00918300.mUnknownb88 && isWonder) {
        // the harder it is, the more of its groups go
        if (town != NULL && groups.size() > 3) {
            switch (mPlayer->mDifficulty) {
            case 0:
                count = ShareOf(gPhysicsThread->FUN_005531a8(0.05f, 0.1f), groups.size());
                break;
            case 1:
                count = ShareOf(gPhysicsThread->FUN_005531a8(0.1f, 0.25f), groups.size());
                break;
            case 2:
                count = ShareOf(gPhysicsThread->FUN_005531a8(0.25f, 0.4f), groups.size());
                break;
            }
            if (count >= (S32)groups.size())
                count = groups.size();
            chosen.reserve(count);
            for (i = 0; i < count; i++)
                chosen.push_back(groups[i]);
        }
    } else {
        mUnknown61 = true;
        chosen = groups;
        isAll = true;
    }
    for (i = chosen.size() - 1; i >= 0; i--)
        chosen[i]->FUN_00459b93(task);

    S32 more = isWonder && isAll ? 5 : 1;

    for (i = 0; i < more; i++)
        mAttackCommander->FUN_00450f36(task, 0);
    if (isWonder && mWonderTimes.empty() && !EEWorld::DAT_00918300.mOptions.mField_409) {
        // it says so to the person who plays here
        RTSPlayer *owner = wonder->mPlayer;

        if (IsFriend(EEWorld::DAT_00918300.GetOwnPlayer(), owner)
            && (mUnknown61 || EEWorld::DAT_00918300.GetOwnPlayer() == owner))
            mPlayer->mInteraction->FUN_00484eb3(kMessageAttacksWonder, kMessagePause);
    }
}

void EECPCombatManager::FUN_0047283e(EEComplexUnit *wonder)
{
    EECPWonderScreen screen;
    EECPAGTask task;
    std::vector<EECPAttackSubGroup *> groups;
    std::vector<EECPAttackSubGroup *> chosen;
    EETeam &team = EEWorld::DAT_00918300.GetTeam(wonder->GetPlayer()->FUN_0055701a());
    S32 count = 0;
    S32 wonders = 0;
    bool isWonder = true;
    S32 i;

    task.mPlayer = mIntelligence->FUN_0047d99a(mPlayer);
    task.mUnknown2c = 2;
    task.mUnknown28 = 11;
    task.FUN_00442246(wonder);
    task.mLocation = EECPILocation(wonder->GetTilePoint());
    task.mUnknown30 = true;

    EETown *town = wonder->FUN_005ecb95();

    if (town != NULL)
        screen.mIsNearWater = town->mIsNearWater;
#ifdef PORT
    if (town != NULL)
        screen.mIsNearSpace = town->mIsNearSpace;
#endif
    mAttackCommander->FUN_004738d6(groups, screen);

    for (i = team.GetPlayerCount(); --i >= 0;)
        wonders += EEWorld::DAT_00918300.GetPlayer(team.GetPlayer(i))->mUnknown8f8.FUN_0040dd91();
    if (wonder->GetPlayer()->GetTechTree()->FUN_004019a1(wonder->mClass->GetTech()) != NULL
        && wonder->GetPlayer()->GetTechTree()->FUN_004019a1(wonder->mClass->GetTech())->mData->mKind != kTechWonder)
        isWonder = false;
    if (isWonder && wonders < (S32)EEWorld::DAT_00918300.mUnknownb88) {
        // the harder it is, the fewer of its groups come
        if (town != NULL && groups.size() > 3) {
            switch (mPlayer->mDifficulty) {
            case 0:
                count = ShareOf(gPhysicsThread->FUN_005531a8(0.3f, 0.4f), groups.size());
                break;
            case 1:
                count = ShareOf(gPhysicsThread->FUN_005531a8(0.2f, 0.3f), groups.size());
                break;
            case 2:
                count = ShareOf(gPhysicsThread->FUN_005531a8(0.1f, 0.15f), groups.size());
                break;
            }
            if (count >= (S32)groups.size())
                count = groups.size();
            chosen.reserve(count);
            for (i = 0; i < count; i++)
                chosen.push_back(groups[i]);
        }
    } else {
        chosen = groups;
    }
    for (i = chosen.size() - 1; i >= 0; i--)
        chosen[i]->FUN_00459b93(task);
    mAttackCommander->FUN_00450f36(task, 1);
    if (isWonder && EEWorld::DAT_00918300.GetOwnPlayer() == wonder->mPlayer
        && !EEWorld::DAT_00918300.mOptions.mField_409)
        mPlayer->mInteraction->FUN_00484eb3(kMessageDefendsWonder, kMessagePause);
}

void EECPCombatManager::FUN_00472bc1(EEComplexUnit *wonder)
{
    if (!mPlayer->mUnknown467 && !wonder->mPlayer->mUnknown467) {
        if (wonder->mPlayer != mPlayer && mPlayer->mIsEnemy[wonder->mPlayer->mPlayerNumber]) {
            mUnknown60 = true;
            FUN_00472427(wonder);
            if (mUnknown61 && mWonderTimes.empty())
                mWonderTimes.push_back(gPhysicsThread->mTime + kWonderDelay);
        } else {
            mDefenseCommander->FUN_006048ab(wonder);
            FUN_0047283e(wonder);
        }
    }
}
