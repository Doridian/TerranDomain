#include "EECPCombatManager.h"

#include "../lle/UFloat.h"
#include "EEAIContinentManager.h"
#include "EECPAttackCommander.h"
#include "EECPCivilizationManager.h"
#include "EECPCombatStrategy.h"
#include "EECPILocation.h"
#include "EECPIntelligence.h"
#include "EECPPersonnel.h"
#include "EECPPlayerInteractionManager.h"
#include "EECPUnitManager.h"
#include "EECPUnitSelector.h"
#include "EEComputerPlayer.h"
#include "EEInfluenceTable.h"
#include "EEMap.h"
#include "EEPhysics.h"
#include "EESoundObject.h"
#include "EETeam.h"
#include "EETechTree.h"
#include "EETown.h"
#include "EEUnitClass.h"
#include "EEUnitGoal.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "UnitFunctions.h"

const S32 kUnsafeMost = 20;             // when a region was unsafe that often it sends somebody
const S32 kVolcano = 386;               // its row in dbobjects, whose units don't fight
const U32 kWonderDelay = 150000;        // ms between attacks on wonders

// its messages to a person (our names)
const S32 kMessageAttacksWonder = 12000;
const S32 kMessageDefendsWonder = 12100;
const S32 kMessageAttacksForAlly = 12500;
const U32 kMessagePause = 15000;        // ms before it says the same again
const U32 kSoundAttack = 957;           // its row in dbsounds

// calls that take from what the compiler inlines in the rest of a function
#define SPEND4(items) (items).size(), (items).size(), (items).size(), (items).size()

void FUN_00459a53(U32 count, U32 size);
float FUN_004f8c48(float least, float most);    // a random number that isn't the game's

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
    mUnknown58 = 1;
    mUnknown5c = 1;
    mPersonnel = new EECPPersonnel(player);
    mIntelligence = new EECPIntelligence(player);
    mAttackCommander = new EECPAttackCommander(player, mPersonnel, mIntelligence);
    mDefenseCommander = new EECPDefenseCommander(player);
    mDefenseCommander->mAttackCommander = mAttackCommander;
    mUnitSelector = new EECPUnitSelector(player);
    FUN_00459a53(0x200, 25);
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

bool EECPCombatManager::FUN_0046f4c1(EECPPersonnelRequest *request, EEComplexUnit *unit)
{
    bool isTaken = false;

    if (!unit->mClass->GetIsCitizen() && !unit->mClass->Slot54())
        isTaken = mAttackCommander->FUN_00450dc2(request, unit);
    return isTaken;
}

void EECPCombatManager::FUN_0046fcf9() { mAttackCommander->FUN_004511ce(); }

void EECPCombatManager::FUN_0046fd01(EEPlayer *a, S32 b)
{
    mAttackCommander->FUN_004510f2(a, b);
    mDefenseCommander->FUN_00474e82(a, b);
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
            SPEND4(mDefenseTasks);
            SPEND4(mDefenseTasks);
            SPEND4(mDefenseTasks);
            SPEND4(mDefenseTasks);
            SPEND4(mDefenseTasks);
            SPEND4(mDefenseTasks);
            SPEND4(mDefenseTasks);
            SPEND4(mDefenseTasks);
            SPEND4(mDefenseTasks);
            SPEND4(mDefenseTasks);
            SPEND4(mDefenseTasks);
            SPEND4(mDefenseTasks);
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

    if (land != NULL && EEWorld::DAT_00918300.GetMap()->FUN_0040dd00(land->mWhere) != NULL) {
        EECPASGTransport *transport = land->mTransport;

        if (dynamic_cast<EECPASGAirTransport *>(transport) != NULL) {
            FUN_0047111d(mPlayer, land->mWhere, false, false, false, true, false);
            FUN_0047111d(mPlayer, land->mWhere, false, false, false, false, true);
        } else {
            FUN_0047111d(mPlayer, land->mWhere, false, false, false, true, true);
        }
    }
    return false;
}

void EECPCombatManager::FUN_0046ffb7(EEPlayer *player)
{
    std::map<U32, EECPDefenseGroup *>::iterator at;

    if (player != NULL && !player->mUnknown467 && !mPlayer->mUnknown467 && player != mPlayer
        && mPlayer->mIsEnemy[player->mPlayerNumber]) {
        EEComplexUnit *unit = FUN_00470ff5(player);

        if (unit != NULL && !unit->mPlayer->mUnknown467) {
            FUN_00472427(unit);
            mPlayer->mInteraction->FUN_00484eb3(kMessageAttacksForAlly, kMessagePause);

            EESoundObject *sound = EESoundObject::FUN_00405a58(kSoundAttack);

            if (sound != NULL)
                sound->FUN_004d4a69(FUN_004f8c48(0.45f, 1.0f), FUN_004f8c48(0.1f, 1.0f), FUN_004f8c48(0.8f, 1.17f));
            // its defence looks at everything again soon
            for (at = mDefenseCommander->mGroups.begin(); at != mDefenseCommander->mGroups.end(); ++at)
                if ((*at).second != NULL)
                    (*at).second->mUnknown34 /= 2;
            mDefenseCommander->mUnknown3c /= 2;
        }
    }
}

void EECPCombatManager::FUN_004700e9(EEPlayer *player)
{
    std::map<U32, EECPDefenseGroup *>::iterator at;

    if (player != NULL && !player->mUnknown467) {
        EEComplexUnit *unit = FUN_00470ff5(player);

        if (unit != NULL) {
            FUN_0047283e(unit);
            // its defence looks at everything again soon
            for (at = mDefenseCommander->mGroups.begin(); at != mDefenseCommander->mGroups.end(); ++at)
                if ((*at).second != NULL)
                    (*at).second->mUnknown34 /= 2;
            mDefenseCommander->mUnknown3c /= 2;
        }
    }
}

void EECPCombatManager::FUN_00470151(std::vector<EEComplexUnit *> &units) { mAttackCommander->FUN_00451334(units); }

S32 EECPCombatManager::FUN_0047049e()
{
    EECPUnitManager *units = mPlayer->mCivilization->mUnits;
    S32 room = 0;
    S32 limit = mPlayer->FUN_00556ebc(0);
    S32 count = units->FUN_0048f84e(true, true);

    if (limit > 0) {
        float all = (float)limit;
        float used = count / all;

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
        SPEND4(mWonderTimes), SPEND4(mWonderTimes), mWonderTimes.size(), mWonderTimes.size();
    if (area != 0)
        for (S32 i = mAttackCommander->mGroups.size() - 1; i >= 0; i--) {
            EECPAttackGroup *group = mAttackCommander->GetGroup(i);

            if (group != NULL)
                for (S32 j = group->FUN_0040dd91() - 1; j >= 0; j--) {
                    EECPAttackSubGroup *subGroup = group->mSubGroups.begin()[j];

                    if (subGroup != NULL && subGroup->mArea == area)
                        subGroup->mIsOrdered = false;
                }
        }
}

void EECPCombatManager::FUN_004705cb(U32 unit)
{
        SPEND4(mWonderTimes), SPEND4(mWonderTimes), SPEND4(mWonderTimes), SPEND4(mWonderTimes),
        mWonderTimes.size(), mWonderTimes.size(), mWonderTimes.size();
    if (unit != -1)
        for (S32 i = mAttackCommander->mGroups.size() - 1; i >= 0; i--) {
            EECPAttackGroup *group = mAttackCommander->GetGroup(i);

            if (group != NULL)
                for (S32 j = group->FUN_0040dd91() - 1; j >= 0; j--) {
                    EECPAttackSubGroup *subGroup = group->mSubGroups[j];

                    if (subGroup != NULL && subGroup->mTarget != NULL && subGroup->mTarget->GetUnitID() == unit)
                        subGroup->mIsOrdered = false;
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
            canFight = unitClass->mIndex != kVolcano;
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

EEComplexUnit *EECPCombatManager::FUN_00470ff5(EEPlayer *player)
{
    std::multimap<S32, EEComplexUnit *> units;
    EEInfluenceTable *influence = EEWorld::DAT_00918300.mInfluence;
    EEComplexUnit *nearest = NULL;

    SPEND4(units);
    for (EEUnit *unit = (EEUnit *)player->mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext) {
        if (unit->mComplexUnit != NULL && player->GetTechTree()->FUN_004019a1(unit->mClass->GetTech()) != NULL
            && player->GetTechTree()->FUN_004019a1(unit->mClass->GetTech())->mData->mKind != kTechWonder) {
            S32 value;

            if (unit->mClass->Slot54() && !unit->mClass->mIsInSet9 && unit->mClass->mSpeed == 0.0f)
                value = unit->mClass->mField_370 + 5000;
            else
                value = unit->mClass->mField_370 + 10;

            U2DPoint<S32> tile;

            tile.SetXY(unit->mTileX, unit->mTileY);

            value += influence->GetPower(player->mPlayerNumber, tile);

            EEComplexUnit *one = unit->mComplexUnit;

            units.insert(std::pair<S32, EEComplexUnit *>(value, one));
        }
    }
    if (units.size() > 0)
        nearest = (*units.begin()).second;
    return nearest;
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
    SPEND4(mDefenseTasks);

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

void EECPCombatManager::FUN_004717e1(U32 request) { mAttackCommander->FUN_00451557(request); }

void EECPCombatManager::FUN_004717f0()
{
    SPEND4(mDefenseTasks);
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
            if (mDefenseTasks.begin()[i].mLocation.mArea == area) {
                task = mDefenseTasks.begin()[i];
                mDefenseTasks.erase(mDefenseTasks.begin() + i);
                isFound = true;
            }
        if (isFound && withGroups)
            FUN_0047056a(area);
    }
    return isFound;
}

void EECPCombatManager::FUN_00471f29(EEUnit *unit)
{
    // not one that's about to become another
    if (unit->mComplexUnit != NULL && !EEWorld::DAT_00918300.mUnknownb98 && mPlayer->mUnknownef9
        && FUN_004707d8(unit->mComplexUnit)
        && (gPhysicsThread == NULL || gPhysicsThread->FUN_00473b85() == 0
            || gPhysicsThread->FUN_00546478(unit->GetComplexUnit()) == 0))
        mPersonnel->FUN_00483c59(unit->mComplexUnit);
}

void EECPCombatManager::FUN_00471f8e(EEUnit *unit)
{
    EEComplexUnit *complexUnit = unit->mComplexUnit;

    if (complexUnit != NULL && (!EEWorld::DAT_00918300.mUnknownb98 || EEWorld::DAT_00918300.mUnknownba3)) {
        if (FUN_00470823(unit->mClass)) {
            if (gPhysicsThread != NULL && gPhysicsThread->FUN_00473b85() != 0
                && gPhysicsThread->FUN_00546478(complexUnit) == 1)
                return;
            mPersonnel->FUN_00483ccb(complexUnit);
            mAttackCommander->FUN_00451684(unit);
        } else if (complexUnit->mUnknown347) {
            if (gPhysicsThread != NULL && gPhysicsThread->FUN_00473b85() != 0
                && gPhysicsThread->FUN_00546478(complexUnit) == 1)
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

    SPEND4(mWonderTimes);
    SPEND4(mWonderTimes);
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
                team = &EEWorld::DAT_00918300.GetTeam(teams[i]);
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

                                if (node != NULL && node->mData->mKind == kTechWonder)
                                    wonders.push_back(unit->GetComplexUnit());
                            }
                }
                if (!wonders.empty()) {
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
    SPEND4(mWonderTimes);
    SPEND4(mWonderTimes);
    SPEND4(mWonderTimes);
    SPEND4(mWonderTimes);
    SPEND4(mWonderTimes);
    SPEND4(mWonderTimes);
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
        chosen[i]->Slot14(task);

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
    SPEND4(mWonderTimes);
    SPEND4(mWonderTimes);
    SPEND4(mWonderTimes);
    SPEND4(mWonderTimes);
    SPEND4(mWonderTimes);
    SPEND4(mWonderTimes);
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
    SPEND4(mWonderTimes);
    SPEND4(mWonderTimes);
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
        chosen[i]->Slot14(task);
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
