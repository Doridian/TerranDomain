// EEComplexUnit: "Units\EEComplexUnit.cpp". Loading and saving is in
// EEComplexUnitSave.cpp.
#include "EEComplexUnit.h"
#include "../common/Fixes.h"
#include "../common/Spend.h"
#include "../lle/FSFile.h"
#include "../lle/FSFileSpec.h"
#include "../lle/GE2DPoint.h"
#include "../lle/NESynchronousCommunications.h"
#include "../lle/SESoundManager.h"
#include "../lle/UFloat.h"
#include "../lle/UMath.h"
#include "../lle/UShutdown.h"
#include "../lle/UString.h"
#include "../lle/UWideString.h"
#include "EEActiveGroup.h"
#include "EEUnitSet.h"
#include "EECPCombatManager.h"
#include "EEComputerPlayer.h"
#include "EECPAttackSubGroupUnit.h"
#include "EECPAttackCommander.h"
#include "EEAIPathSector.h"
#include "EEAEManager.h"
#include "EEAIContinent.h"
#include "EEAIContinentManager.h"
#include "EEAirTrafficControl.h"
#include "EEAreaEffect.h"
#include "EEAutoPathRequest.h"
#include "EEDataPreLoading.h"
#include "EEEffectManager.h"
#ifdef PORT
#include "EEGraphicEffect.h"
#endif
#include "EEGraphicObject.h"
#include "EEGroupPathRequest.h"
#include "EEMap.h"
#include "EEMessages.h"
#include "EEMiniMap.h"
#include "EEOrbital.h"
#include "EEPPatrolGroup.h"
#include "EEPathManager.h"
#include "EEPlayer.h"
#include "EESelectedGroup.h"
#include "EESoundObject.h"
#include "EETechTree.h"
#include "EETown.h"
#include "EEUCGate.h"
#include "EEUCTransport.h"
#include "EEUGAttackGround.h"
#include "EEUGAttackUnit.h"
#include "EEUGBuildRepair.h"
#include "EEUGCastCalamity.h"
#include "EEUGGather.h"
#include "EEUGLoadGarrison.h"
#include "EEUGLocation.h"
#include "EEUGUnloadTransport.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEUserInterface.h"
#include "EEWUnitsOffMapInfo.h"
#include "EEWheel.h"
#include "EEWorld.h"
#include "EEWorldTable.h"
#include "EmpireEarth.h"
#include "ModelPoints.h"
#include "EEPhysics.h"
#include "RTSTile.h"
#include "UnitAIWords.h"
#include "UnitFunctions.h"
#ifdef PORT
#include "../aoc/Calamities.h"
#include "../aoc/Powers.h"
#endif

#include <algorithm>
#include <math.h>
#include <string.h>
#ifdef PORT
#include "../aoc/EEE3DCitizenBeam.h"
#endif

const UString EEComplexUnit::sDataStringID("EEComplexUnit-Data");
const UString EEComplexUnit::sCloakableOpacityStringID("EEComplexUnit-CloakableOpacity");
const UString EEComplexUnit::sIsCloakedStringID("EEComplexUnit-IsCloaked");
const UString EEComplexUnit::sDrawAreaEffectsStringID("EEComplexUnit-DrawAreaEffects");
const UString EEComplexUnit::sAreaEffectsTickStringID("EEComplexUnit-AreaEffectsTick");
UMemoryPool<EEComplexUnit> EEComplexUnit::DAT_009413b0;
bool EEComplexUnit::DAT_00941440 = false;
bool EEComplexUnit::DAT_008b0fa8 = true;
const float EEComplexUnit::DAT_00831478 = -10000.0f;
const float EEComplexUnit::DAT_0083147c = -10000.0f;
const float EEComplexUnit::DAT_00831480 = 1.0f;
const float EEComplexUnit::DAT_00831484 = 5.0f;

enum {
    kUnit32 = 32,
    kUnit52 = 52,
    kUnitEnterpriseCarrier = 126,
    kUnitNexusCarrier = 127,
    kUnit209 = 209,
    kUnit223 = 223,
    kUnitWaypoint = 260,
    kUnit480 = 480,
    kUnitFortress = 672,
    kUnit698 = 698
};

const U32 kWorldSightRow = 74;              // of dbworld: how far a building of mField_34c 3 shows allies
const U32 kUnitSet99 = 99;                  // of EEUnitSetManager
const S32 kTechnology1074 = 1074;
const S32 kTechnology1916 = 1916;           // a calamity
const S32 kFamily17 = 17;                   // EEUnitClass::mFamily
const S32 kFamily46 = 46;
const S32 kHeroField224 = 27;               // EEUnitClass::mField_224 of the heroes
const S32 kNoWaypoint = 7;                  // an error that has no name

// whether what a technology makes is a hero: a player can have only a few
#define IS_HERO(object)                                                                                      \
    (EEUnitClass::FUN_005e7c16(object) != NULL && EEUnitClass::FUN_005e7c16(object)->mField_224 == kHeroField224)

static inline bool HasPlanes(EEUnitClass *unitClass)
{
#ifdef PORT
    return unitClass->HoldsPlanes();
#else
    return unitClass->mIndex == kUnitAirport || unitClass->mIndex == kUnitEnterpriseCarrier
        || unitClass->mIndex == kUnitNexusCarrier;
#endif
}

static inline void LetGo(EEComplexUnit *&unit)
{
    if (unit != NULL) {
        unit->FUN_004fcad3();
        unit = NULL;
    }
}

static inline void LetGo(EEUnit *&unit)
{
    if (unit != NULL) {
        unit->FUN_004fcad3();
        unit = NULL;
    }
}

// whether the one who plays here can't see a complex unit
#define IS_HIDDEN_HERE(unit)                                                                                 \
    ((unit)->IsHidden() && EEWorld::DAT_00918300.GetOwnPlayer() != (unit)->GetPlayer()                        \
     && (unit)->GetPlayer()->mIsEnemy[EEWorld::DAT_00918300.GetOwnPlayer()->mPlayerNumber] != 0)

void EEComplexUnit::FUN_005331a9()
{
    mCollisionState = 0;
#ifdef PORT
    mTryLeft = 0.0f;
    mTryTime = mTries = mHeldUpSince = mPassesUntil = 0;
    mIsTryForced = false;
#endif
    mCollisionTile.SetX(-10000);
    mCollisionTile.SetY(-10000);
    mCollisionResolutionCount = 0.0f;
}

EEComplexUnit::EEComplexUnit()
{
    FUN_00628cdd();
    FUN_00616bdd();
    FUN_005ecd26(1, false);
    SetReferenceCountToZeroWithoutDeleting();
}

bool EEComplexUnit::FUN_0044e4e0(EEComplexUnit *unit)
{
    std::vector<EEComplexUnit *>::const_iterator end = mUnknown6c.end();

    return std::find<std::vector<EEComplexUnit *>::const_iterator>(mUnknown6c.begin(), mUnknown6c.end(), unit) != end;
}

EEComplexUnit::~EEComplexUnit()
{
    EEComplexUnit::FUN_00628bc6();
}

struct LessGrown {
    bool operator()(EEComplexUnit *left, EEComplexUnit *right) const
    {
        return left->GetGrowthRate() < right->GetGrowthRate();
    }
};

void EEComplexUnit::FUN_005e85f1(EEComplexUnit *unit)
{
    unit->Reference();
    unit->FUN_005f34f8(this);
    mUnknownb4.push_back(unit);
    std::sort(mUnknownb4.begin(), mUnknownb4.end(), LessGrown());
}

void EEComplexUnit::FUN_005e8651(EEUnit *unit)
{
    std::deque<EEUnreachedUnit>::iterator found;
    EEUnreachedUnit unreached;
    found = std::find(mUnknowna0.begin(), mUnknowna0.end(), unit->GetUnitID());
    if (found == mUnknowna0.end()) {
        unreached.mTile.SetX(mTileX);
        unreached.mTile.SetY(mTileY);
        unreached.mOtherTile.SetX(unit->mTileX);
        unreached.mOtherTile.SetY(unit->mTileY);
        unreached.mUnitID = unit->mUnitID;
        unreached.mUntil = gPhysicsThread->GetTime() + 30000;
        mUnknowna0.push_front(unreached);
    } else {
        (*found).mUntil = gPhysicsThread->GetTime() + 30000;
    }
}

U32 EEComplexUnit::FUN_0042e347() const
{
    return mUnknown6c.size();
}

S32 EEComplexUnit::FUN_005e8715(EEComplexUnit *unit, bool evenIfFull)
{
    S32 result;
    S32 size = unit->mClass->mField_1ac;
    if ((mUnknown2a4 >= size || evenIfFull) && unit->mHitPoints > 0) {
        mUnknown2a4 -= size;
        mUnknown6c.push_back(unit);
        unit->Reference();
        if (unit->mUnknown1d8 != this) {
            unit->mUnknown1d8 = this;
            unit->mUnknown1d8->Reference();
        }
        unit->FUN_005ef8a8();
        EEWUnitsOffMapInfo *info = unit->GetPlayer()->FUN_005570af(unit);
        if (info != NULL) {
            if (mClass->FUN_00404b37()) {
                if (mClass->mIndex != kUnitFortress)
                    info->mUnknown14 = 1;
                else
                    info->mUnknown14 = 6;
            } else if (mClass->mIndex == kUnitAirport) {
                info->mUnknown14 = 5;
            }
        }
        mClass->FUN_00601e22(this, unit);
        result = keseOK;
        if (mPlayer == EEWorld::DAT_00918300.GetOwnPlayer()
            && (GetPlayer()->mSelection->FUN_005f6507(this) || GetPlayer()->mSelection->FUN_005f6507(unit)))
            gUserInterfaceThread->FUN_00662165();
    } else {
        result = 7;
    }
    return result;
}

bool EEComplexUnit::FUN_005e8830(EEComplexUnit *unit)
{
    S32 size = unit->mClass->mField_1ac;
    S32 unknown = unit->mClass->FUN_00605692();
    bool isIn = false;
    if (mClass->mField_338 - mUnknown284 >= size) {
        mUnknown284 += size;
        mUnknown288 += unknown;
        unit->FUN_005ef8a8();
        EEWUnitsOffMapInfo *info = unit->GetPlayer()->FUN_005570af(unit);
        if (info != NULL)
            info->mUnknown14 = 7;
        unit->FUN_00616c31(false, false, false);
        U32 statistic = EEPlayerStatistics::FUN_0055dd66(unit);
        if (statistic != 0)
            GetPlayer()->mStatistics.FUN_0055db8e(statistic, 1);
        isIn = true;
    }
    return isIn;
}

bool EEComplexUnit::FUN_005e88c6(S32 size, S32 unknown288)
{
    bool isIn = false;
    if (mClass->mField_338 - mUnknown284 >= size) {
        mUnknown284 += size;
        if (mUnknown284 < 0)
            mUnknown284 = 0;
        mUnknown288 = unknown288;
        isIn = true;
    }
    return isIn;
}

#ifdef PORT
#define QUEUED(technology) EEQueuedTechnology(technology, GetPlayer()->mIsInHurry ? kQueuedInHurry : 0)
#else
#define QUEUED(technology) technology
#endif
void EEComplexUnit::FUN_005e8908(S32 technology, bool isFirst)
{
    EETechTreeNode *node = GetPlayer()->GetTechTree()->FUN_004019a1(technology);
    if (GetPlayer()->FUN_00557115(node, mClass->GetIndex(), 1)) {
        bool can = node->mUnknown1d;
        if (can) {
            S32 object = node->mData->mObject;
            if (object > 0 && IS_HERO(object) && !EEWorld::DAT_00918300.mOptions.mField_409)
                can = GetPlayer()->FUN_00555e93(true, true) < (S32)GetPlayer()->GetUnknownae8();
            if (can) {
                if (isFirst)
                    mBuildingQueue.insert(mBuildingQueue.begin(), QUEUED(technology));
                else
                    mBuildingQueue.push_back(QUEUED(technology));
                object = node->mData->mObject;
                if (object > 0 && IS_HERO(object))
                    GetPlayer()->mUnknownb28++;
                GetPlayer()->FUN_0055be2c(node, mClass->GetIndex(), 1.0f);
                object = node->mData->mObject;
#ifdef PORT
                if ((object < 0 || EEUnitClass::DAT_009418a0[object] == NULL) && !node->IsRepeated()) {
#else
                if (object < 0 || EEUnitClass::DAT_009418a0[object] == NULL) {
#endif
                    node->mUnknown1d = false;
                    gUserInterfaceThread->FUN_00661fd4();
                }
            }
        }
    }
}

void EEComplexUnit::FUN_005e8a3b(EEComplexUnit *building)
{
    EEComplexUnit *current;
    if (mCurrentGoal != NULL && mCurrentGoal->mKind == kGoalBuildRepair) {
        current = (EEComplexUnit *)dynamic_cast<EEUGBuildRepair *>(mCurrentGoal)->mTargetUnit;
        current->Reference();
        mCitizenBuildQueue.push_front(current);
    }
    FUN_005ee965(false);
    FUN_005eae25(0);
    FUN_005efcf0(kStateIdle);
    mClass->FUN_0061ad41(this);
    std::deque<EEComplexUnit *>::iterator found =
        std::find(mCitizenBuildQueue.begin(), mCitizenBuildQueue.end(), building);
    if (found == mCitizenBuildQueue.end())
        building->Reference();
    else
        mCitizenBuildQueue.erase(found);
    mCitizenBuildQueue.push_front(building);
}

void EEComplexUnit::FUN_005e8b19(EEComplexUnit *building)
{
    std::deque<EEComplexUnit *>::iterator found =
        std::find(mCitizenBuildQueue.begin(), mCitizenBuildQueue.end(), building);
    if (found == mCitizenBuildQueue.end()) {
        building->Reference();
        mCitizenBuildQueue.push_back(building);
    }
}

void EEComplexUnit::FUN_005e8b77(EEComplexUnit *unit)
{
    if (mUnknownc4.Find(unit) == NULL) {
        unit->Reference();
        mUnknownc4.InsertFirst(unit);
    }
}

void EEComplexUnit::FUN_005e8bac(const GE3DPoint &location, bool evenOffTheMap)
{
    EEWaypoint waypoint;
    U32 count = mWaypoints.size();
    S32 last = count - 1;
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    S32 x = UMFloor(location.GetX());
    S32 y = UMFloor(location.GetY());
    RTSTile *tile = map != NULL ? map->FUN_004039ac(x, y) : NULL;
    bool isGood;
    if (!evenOffTheMap) {
        isGood = !map->IsOnEdge(x, y);
    } else {
        if (tile == NULL)
            map->GetClosestTile(location, x, y);
        isGood = true;
    }
    if (isGood) {
        if (DAT_00941440 && EEUnitClass::DAT_009418a0[kUnitWaypoint] != NULL) {
            EEUnit *shown = EEUnitClass::DAT_009418a0[kUnitWaypoint]->FUN_0061ed60(x, y, mPlayer->GetPlayerNumber(),
                                                                                   false, NULL);
            shown->FUN_00616f30(mUnitID);
        }
        if (count > 0) {
            float distance = (KEPT)sqrt((location.GetX() - mWaypoints[last].mLocation.GetX())
                                      * (location.GetX() - mWaypoints[last].mLocation.GetX())
                                  + (location.GetY() - mWaypoints[last].mLocation.GetY())
                                      * (location.GetY() - mWaypoints[last].mLocation.GetY())
                                  + (location.GetZ() - mWaypoints[last].mLocation.GetZ())
                                      * (location.GetZ() - mWaypoints[last].mLocation.GetZ()));
            waypoint.mUnknown10 = mWaypoints[last].mUnknownc;
            waypoint.mUnknownc = waypoint.mUnknown10 + distance;
        } else {
            waypoint.mUnknown10 = 0.0f;
            waypoint.mUnknownc = (KEPT)sqrt((location.GetX() - mModel.GetLocation().GetX())
                                          * (location.GetX() - mModel.GetLocation().GetX())
                                      + (location.GetY() - mModel.GetLocation().GetY())
                                          * (location.GetY() - mModel.GetLocation().GetY())
                                      + (location.GetZ() - mModel.GetLocation().GetZ())
                                          * (location.GetZ() - mModel.GetLocation().GetZ()));
        }
        waypoint.mLocation = location;
        mWaypoints.push_back(waypoint);
    }
}

void EEComplexUnit::FUN_005e8f0e()
{
    EEUnitClass *unitClass = mClass;
    float size, radius;
    radius = size = unitClass->GetInnerCollisionSphere();
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    bool unknown5c = unitClass->FUN_006264ed();
    bool isBelow = unitClass->GetIsBelow();
    GE3DPoint at = mModel.GetLocation().GetPosition();
    if (size >= 1.0f)
        radius = size + size;
    radius = radius * 0.5;
    if (radius < 0.5)
        radius = 0.5f;
    S32 left = UMFloor(at.GetX() - radius);
    S32 right = UMFloor(at.GetX() + radius);
    S32 bottom = UMFloor(at.GetY() - radius);
    S32 top = UMFloor(at.GetY() + radius);
    for (S32 i = left; i <= right; i++) {
        for (S32 j = bottom; j <= top; j++) {
            RTSTile *tile = map->GetTile(i, j);
            if (tile != NULL) {
                for (RTSTileUnit *node = tile->mFirstUnit; node != NULL; node = node->mNext) {
                    EEComplexUnit *unit = ((EEUnit *)node->mUnit)->mComplexUnit;
                    if (unit != NULL && unit != this && unit->mUnknown2d8 != 0 && unit->mHitPoints > 0
                        && !unit->FUN_005f3487()) {
                        EEUnitClass *otherClass = unit->mClass;
                        if (unknown5c == otherClass->FUN_006264ed()
                            && isBelow == otherClass->GetIsBelow()
#ifdef PORT
                            && !((otherClass->mTerrain ^ unitClass->mTerrain) & (kUnitOnWater | kUnitInSpace))
                            && otherClass->mClassType != kClassSpaceFighter && unitClass->mClassType != kClassSpaceFighter) {
#else
                            && !((otherClass->mTerrain ^ unitClass->mTerrain) & kUnitOnWater)) {
#endif
                            FUN_005e8b77(unit);
                            unit->FUN_005e8b77(this);
                        }
                    }
                }
            }
        }
    }
}

bool EEComplexUnit::FUN_005e911a(EEUnit *, U32 resource)
{
    if (mResource == 1 || mResource == resource)
        return true;
    return false;
}

bool EEComplexUnit::FUN_005e9131(EEComplexUnit *unit, U32 *flags)
{
    std::vector<U32> bits;
    *flags = 0;
    bool is = false;
    U32 theirs = unit->mUnknown250;
    if (theirs != 0) {
        FUN_0062f971(theirs, bits);
        for (S32 i = bits.size() - 1; i >= 0; i--) {
            if (!(mUnknown250 & bits[i])) {
                is = mClass->FUN_0061e45d(bits[i]);
                if (is)
                    *flags |= bits[i];
            }
        }
    }
    return is;
}

void EEComplexUnit::FUN_00628b8e()
{
    if (mUnknown25c != kNoTechnology)
        FUN_005f077c(kNoTechnology);
    FUN_005e9770();
    gSoundManager->Stop(mUnknown258, false);
    FUN_005f34c1();
    for (U32 i = 0; i < mGoalQueues.size(); i++)
        FUN_005e9664(i);
    for (U32 j = 0; j < mCitizenBuildQueue.size(); j++)
        mCitizenBuildQueue[j]->FUN_004fcad3();
    mCitizenBuildQueue.clear();
    FUN_005e7c5b();
    FUN_005e7c44();
    if (mUnknown1c4 != NULL) {
        mUnknown1c4->FUN_00552a61(this);
        if (mUnknown1c4 != NULL) {
            mUnknown1c4->Dereference();
            mUnknown1c4 = NULL;
        }
    }
    LetGo(mUnknown1cc);
    LetGo(mUnknown1d0);
    LetGo(mUnknown1d4);
    LetGo(mUnknown1d8);
    LetGo(mUnknown1fc);
    FUN_005e7c5b();
    FUN_005e7c44();
    FUN_005e960d();
    mUnknown1ec = NULL;
    mCurrentGoal = NULL;
    if (mUnknown1e4 != NULL) {
        mUnknown1e4->FUN_005ee8ec(this);
        LetGoOfUnknown1e4();
    } else {
        FUN_005e9412();
    }
    mUnknowna0.clear();
    if (mUnknown258 != NULL) {
        gSoundManager->Stop(mUnknown258, false);
        FUN_005f34c1();
    }
    EEUnit::FUN_0061637d(mUnknown345);
    if (!mClass->Slot54() || mUnknown340 == true
        || ((EEWorld::DAT_00918300.mUnknownb99 == true || UShutdownInProgress() == true) && mUnknown345))
        GetPlayer()->FUN_0055c07f(mClass->mIndex);
    mUnknown345 = false;
#ifdef PORT
    mConquest328 = 0;
    mConquest32c = 0;
    mConquest355 = false;
    mConquest358 = 0;
    mConquest35c = 0;
    mRoll = 0.0f;
    mConquest250 = 0.0f;
#endif
}

void EEComplexUnit::FUN_005e9412()
{
    for (S32 i = mUnknownb4.size() - 1; i >= 0; i--) {
        if (mUnknownb4[i]->mUnknown1e4 == this)
            mUnknownb4[i]->LetGoOfUnknown1e4();
        mUnknownb4[i]->FUN_004fcad3();
    }
    mUnknownb4.clear();
}

void EEComplexUnit::FUN_005e948a()
{
    std::vector<EEAreaEffect *>::const_iterator effect;
    for (effect = mUnknownf8.mItems.begin(); effect != mUnknownf8.mItems.end(); ++effect)
        (*effect)->FUN_00663565(this);
    mUnknownf8.Clear();
}

void EEComplexUnit::FUN_005e94c1()
{
    bool hasChanged = false;
    EETechTreeNode *node = GetPlayer()->GetTechTree()->FUN_004019a1(mUnknown25c);
    if (node != NULL) {
        if (node->mData->mObject <= 0) {
            node->mUnknown1d = true;
            hasChanged = true;
        } else if (IS_HERO(node->mData->mObject) && GetPlayer()->mUnknownb28 > 0) {
            GetPlayer()->mUnknownb28--;
        }
    }
    while (!mBuildingQueue.empty()) {
        EETechTreeNode *node = GetPlayer()->GetTechTree()->FUN_004019a1(mBuildingQueue.back());
        if (node != NULL) {
            if (node->mData->mObject <= 0) {
                node->mUnknown1d = true;
                hasChanged = true;
            } else if (IS_HERO(node->mData->mObject) && GetPlayer()->mUnknownb28 > 0) {
                GetPlayer()->mUnknownb28--;
            }
        }
        GetPlayer()->FUN_005546f5(node, mClass->GetIndex(), 1.0f);
        mBuildingQueue.pop_back();
    }
    if (hasChanged && !UShutdownInProgress())
        gUserInterfaceThread->FUN_00661fd4();
}

void EEComplexUnit::FUN_005e95d2()
{
    while (!mCitizenBuildQueue.empty()) {
        mCitizenBuildQueue.front()->FUN_004fcad3();
        mCitizenBuildQueue.pop_front();
    }
}

void EEComplexUnit::FUN_005e960d()
{
    for (UListNode<EEComplexUnit *> *node = mUnknownc4.GetFirst(); node != NULL; node = node->mNext) {
        node->mData->FUN_005ef0ad(this);
        node->mData->FUN_004fcad3();
    }
    mUnknownc4.Clear();
}

void EEComplexUnit::FUN_005e9641()
{
    if (mUnknown2bc != -1) {
        EEWorld::DAT_00918300.mEffects->FUN_004fbeb2(mUnknown2bc);
        mUnknown2bc = -1;
    }
}

void EEComplexUnit::FUN_005e9664(U32 queue)
{
    SPEND(4, mGoalQueues.size());
    if (queue == 0) {
#ifdef PORT
        ForgetToTryAgain();
#endif
        for (U32 i = 0; i < GetGoalQueue(0).mGoals.size(); i++)
            GetGoalQueue(0).FUN_004fdff9(i)->FUN_0060cace(this);
    }
    GetGoalQueue(queue).FUN_005f5ac9();
    FUN_005f007a(NULL);
    SPEND(2, mGoalQueues.size());
    if (mClass != NULL) {
        if (HasPlanes(mClass) && mClass->mField_344 != 0)
            GetPlayer()->mAirTrafficControls[mClass->mField_344 - 1]->FUN_00542bc2(this, queue);
        FUN_005efc7c();
        FUN_005efc8e();
    }
}

void EEComplexUnit::FUN_005e974d()
{
    if (mUnknown2c0 != -1) {
        EEWorld::DAT_00918300.mEffects->FUN_004fbeb2(mUnknown2c0);
        mUnknown2c0 = -1;
    }
}

void EEComplexUnit::FUN_005e9770()
{
    if (!DAT_00941440) {
        mWaypoints.clear();
        mCollisionResolutionCount = 0.0f;
        return;
    }
    while (FUN_005edcf4() == keseOK)
        ;
}

static inline S32 Round(float value)
{
    S32 result;
#ifdef PORT
    result = URoundAsFPU(value);
#else
    __asm {
        fld value
        fistp result
    }
#endif
    return result;
}

void EEComplexUnit::FUN_006163f3(RTSUnit *other)
{
    EEComplexUnit *from = dynamic_cast<EEComplexUnit *>(other);
    SPEND(56, mGoalQueues.size());
    mProjectileStart = from->mProjectileStart;
    FUN_005e7c72(from->mModel.GetFrame());
    FUN_005efd6d(from->mAnimation, -1, false);
    mModel.SetLocation(from->mModel.GetLocation());
    mAngularVelocity = from->mAngularVelocity;
    mUnknown188 = from->mUnknown188;
    mUnknown118 = from->mUnknown118;
    mUnknown214 = from->mUnknown214;
    mUnknowncc = from->mUnknowncc;
    mBehavior = from->mBehavior;
    if (GetPlayer()->Slot74() && (mBehavior == FUN_005e7c01(3) || mBehavior == FUN_005e7c01(4)))
        mBehavior = NULL;
    if (mBehavior == NULL) {
        if (mClass != NULL)
            mBehavior = mClass->mBehavior;
        if (mBehavior == NULL)
            mBehavior = FUN_005e7c01(5);
    }
    mCruiseAltitude = from->mCruiseAltitude;
    if (from->mUnknown1e0 != NULL)
        FUN_005f351d(from->mUnknown1e0);
    if (mClass->GetIndex() == from->mClass->GetIndex()) {
        for (U32 i = 0; i < from->FUN_006178fb()->FUN_0040dd91() && i < FUN_006178fb()->FUN_0040dd91(); i++)
            mUnknown204[i] = from->mUnknown204[i];
        for (U32 j = 0; j < from->mOrbitalCount && j < mOrbitalCount; j++)
            mOrbitals[j]->SetAngle(from->mOrbitals[j]->GetAngle());
        for (U32 k = 0; k < from->mWheelCount && k < mWheelCount; k++)
            mWheels[k]->SetAngle(from->mWheels[k]->GetAngle());
    }
    mVelocity = from->mVelocity;
    mUnknown220 = from->mUnknown220;
    mUnknown21c = from->mUnknown21c;
    mUnknown218 = from->mUnknown218;
    mUnknown26c = from->mUnknown26c;
    mCrewHitPoints = from->mCrewHitPoints;
    mRottingAwayTime = from->mRottingAwayTime;
    mUnknown2ac = from->mUnknown2ac;
    mUnknown2b8 = from->mUnknown2b8;
    mUnknown290 = from->mUnknown290;
    mUnknown22c = from->mUnknown22c;
    mUnknown2b4 = from->mUnknown2b4;
    mUnknown280 = from->mUnknown280;
    mUnknown270 = from->mUnknown270;
    mUnknown228 = from->mUnknown228;
    mUnknown332 = from->mUnknown332;
    mUnknown318 = from->mUnknown318;
    if (mUnknown258 != NULL)
        gSoundManager->Stop(mUnknown258, false);
    FUN_005f3542(from->mUnknown258);
    float share = from->mUnknown29c / (KEPT)from->GetPlayer()->GetUpgrade(from->mClass->GetIndex())->mHitPoints;
    mUnknown29c = Round(GetPlayer()->GetUpgrade(mClass->GetIndex())->mHitPoints * share);
    share = from->mPower / (KEPT)from->GetPlayer()->GetUpgrade(from->mClass->GetIndex())->mPower;
    mPower = Round(GetPlayer()->GetUpgrade(mClass->GetIndex())->mPower * share);
    mUnknown2cc = from->mUnknown2cc;
    share = from->mFlightTime / (KEPT)from->GetPlayer()->GetUpgrade(from->mClass->GetIndex())->mFlightTime;
    mFlightTime = Round(GetPlayer()->GetUpgrade(mClass->GetIndex())->mFlightTime * share);
    share = from->mReloadTime / (KEPT)from->GetPlayer()->GetUpgrade(from->mClass->GetIndex())->mReloadTime;
    mReloadTime = Round(GetPlayer()->GetUpgrade(mClass->GetIndex())->mReloadTime * share);
    mAmmunition = from->mAmmunition;
    mUnknown2e8 = 0;
    mUnknown335 = from->mUnknown335;
    mClearanceGranted = from->mClearanceGranted;
    mUnknown340 = from->mUnknown340;
    mUnknown33a = from->mUnknown33a;
#ifdef PORT
    mConquest355 = from->mConquest355;
    TakeCamouflage(this, from);
#endif
    mUnknown300 = from->mUnknown300;
    mUnknown31c = from->mUnknown31c;
    mUnknown224 = from->mUnknown224;
    mUnknown1ac = from->mUnknown1ac;
    mUnknown33d = from->mUnknown33d;
    mUnknown33c = from->mUnknown33c;
    mUnknown342 = false;
    mUnknown2d4 = from->mUnknown2d4;
    mUnknown124 = from->mUnknown124;
    mUnknowndc = from->mUnknowndc;
    mUnknown33b = from->mUnknown33b;
    mUnknown334 = from->mUnknown334;
    mUnknown338 = from->mUnknown338;
    mAction = from->mAction;
    mCurrentPhysicsAction = from->mCurrentPhysicsAction;
    mCurrentPhysicsOrder = from->mCurrentPhysicsOrder;
    mGrowthRate = from->GetGrowthRate();
    mUnknown343 = &EEComplexUnit::FUN_005f348e != NULL;    // no call, so always true: docs/BUGS.md
    mUnknown344 = from->mUnknown344;
    mUnknown250 = from->mUnknown250;
    mUnknown2b0 = 0;
    mUnknown2f8 = 0;
    FUN_00638b72(this, from, from->mPlayer != mPlayer);
    FUN_00638bee(this, from);
    for (U32 i = 0; i < from->mGoalQueues.size() && i < mGoalQueues.size(); i++) {
        mGoalQueues[i].FUN_005f5ac9();
        for (U32 j = 0; j < from->mGoalQueues[i].mGoals.size(); j++) {
            EEUnitGoal *goal = from->mGoalQueues[i].mGoals[j];
            if (goal->mKind == kGoalUnloadTransport && from->mPlayer == mPlayer)
                dynamic_cast<EEUGUnloadTransport *>(goal)->FUN_00615f99(this);
            EEGoalQueueContainer &queue = mGoalQueues[i];
            goal = goal->FUN_0060a9cf();
            queue.mGoals.push_back(goal);
            goal->FUN_0060b380(queue.mUnit);
        }
    }
    mWaypoints = from->mWaypoints;
    mBuildingQueue = from->mBuildingQueue;
    FUN_005f077c(from->mUnknown25c);
    mUnknown27c = from->mUnknown27c;
    from->mUnknowne4.FUN_005f1820(from->mUnknowne4);
    from->mUnknownf8.FUN_005f1820(from->mUnknownf8);
    mUnknown324 = from->mUnknown324;
    mUnknown328 = from->mUnknown328;
    mUnknown32c = from->mUnknown32c;
    mUnknown274 = from->mUnknown274;
    mUnknown341 = from->mUnknown341;
    mUnknown1d4 = from->mUnknown1d4;
    if (mUnknown1d4 != NULL)
        mUnknown1d4->Reference();
    mUnknown1d8 = from->mUnknown1d8;
    if (mUnknown1d8 != NULL) {
        mUnknown1d8->Reference();
        mUnknown1d8->FUN_005f09bb(from, this);
    }
    FUN_005efc7c();
    FUN_005efc8e();
    EEUnit::FUN_006163f3(other);
}

EEComplexUnit *EEComplexUnit::FUN_005ea0af()
{
    EEComplexUnit *unit = DAT_009413b0.New();
    unit->FUN_00628cdd();
    unit->FUN_00616bdd();
    unit->FUN_005ecd26(1, false);
    return unit;
}

void EEComplexUnit::FUN_005ea0d9(U32 itemsPerChunk, U32 maximumChunks)
{
    UList<EEComplexUnit *>::sPool.SetSize(itemsPerChunk * 2, maximumChunks, 3);
    DAT_009413b0.SetSize(itemsPerChunk, maximumChunks, 1);
}

EEComplexUnit *EEComplexUnit::FUN_005ea105(EEUnitClass *unitClass, const GETransformation &location, EEPlayer *player,
                                            U32 queues)
{
    EEComplexUnit *unit = DAT_009413b0.New();
    unit->FUN_005ed24b(unitClass, location, player, queues);
    return unit;
}

void EEComplexUnit::FUN_005ea12d(U32 count)
{
    delete[] mUnknown204;
    if (count == 0) {
        mUnknown204 = NULL;
    } else {
        mUnknown204 = new float[count];
        for (U32 i = 0; i < count; i++)
            mUnknown204[i] = 0.0f;
    }
}

void EEComplexUnit::FUN_005ea17a(bool isOnTile)
{
    if (isOnTile) {
#ifdef PORT
        if ((mClass->mTerrain & (kUnitOnWater | kUnitInSpace)) && mTile != NULL
            && (mTile->mTerrainType == 1 || mTile->mTerrainType == 10 || mTile->mTerrainType == kTerrainSpace)) {
#else
        if ((mClass->mTerrain & kUnitOnWater) && mTile != NULL
            && (mTile->mTerrainType == 1 || mTile->mTerrainType == 10)) {
#endif
            if (mTile->mUnknown14 < 0 || mClass->mField_7c == 0)
                mUnknown2e0 = 0;
            else if ((mTile->mUnknown14 > 0 && mClass->mField_7c == 2) || mClass->mField_7c == 1)
                mUnknown2e0 = 2;
            else if (mClass->mField_7c == 2)
                mUnknown2e0 = 3;
            else
                mUnknown2e0 = 0;
        }
#ifdef PORT
    } else {
        if (mClass->mTerrain & (kUnitOnWater | kUnitInSpace)) {
            if (mClass->mField_7c == 1)
#else
    } else {
        if (mClass->mTerrain & kUnitOnWater) {
            if (mClass->mField_7c == 1)
#endif
                mUnknown2e0 = 2;
            else if (mClass->mField_7c == 2)
                mUnknown2e0 = 3;
            else
                mUnknown2e0 = 0;
        } else {
            mUnknown2e0 = 0;
        }
    }
}

#ifdef PORT
#define kSight (mUpgrade->mLineOfSight + mConquest250)     // that is 0 but for Exploration
#else
#define kSight mUpgrade->mLineOfSight
#endif

void EEComplexUnit::FUN_005ea210(S32 x, S32 y)
{
    bool isOwn;
    U32 i;
    S32 k;
    S32 j;
    EEPlayer *player = GetPlayer();
    GETerrainMesh *mesh = &EEWorld::DAT_00918300.GetMap()->mTerrainMesh;
    if (kSight > 0.0f && player != NULL && player->mUnknown466 && x != kOffTheMap && DAT_008b0fa8) {
        float middleX = (KEPT)x;
        float middleY = (KEPT)y;
        FUN_005ec443(middleX, middleY);
        if (!mClass->Slot54() || !FUN_005f3487()) {
            if (mHitPoints > 0 && mUnknown340) {
                FUN_005f8554(middleX, middleY, kSight, player);
                if (mClass->Slot54() == true) {
                    for (i = 0; i < player->mUnknown824.size(); i++) {
                        isOwn = EEWorld::DAT_00918300.GetOwnPlayer() == player->mUnknown824[i]
                            && EEWorld::DAT_00918300.GetOwnPlayer()->mUnknownb3f
                            && player->mUnknown824[i]->mUnknownb3f;
                        if (mClass->mField_194 <= 1) {
                            RTSTile *tile = EEWorld::DAT_00918300.GetMap()->FUN_004039ac(x, y);
                            if (tile != NULL) {
                                tile->FUN_00519f4f(player->mUnknown824[i]);
                                if (isOwn) {
                                    DAT_009428a8->FUN_0051426e(x, y);
                                    mesh->ReferenceTile(x, y);
                                }
                            }
                        } else {
                            for (j = x; j < mClass->mField_194 + x; j++) {
                                for (k = y; k < mClass->mField_194 + y; k++) {
                                    RTSTile *tile = EEWorld::DAT_00918300.GetMap()->FUN_004039ac(j, k);
                                    if (tile != NULL) {
                                        tile->FUN_00519f4f(player->mUnknown824[i]);
                                        if (isOwn) {
                                            DAT_009428a8->FUN_0051426e(j, k);
                                            mesh->ReferenceTile(j, k);
                                        }
                                    }
                                }
                            }
                        }
                    }
                    if (mClass->mField_34c == 3)
                        EEWorld::DAT_00918300.GetMap()->FUN_005129ce(player, middleX, middleY,
                                                                     DAT_00917bb0.GetField_0(kWorldSightRow), false);
                }
            } else {
                isOwn = EEWorld::DAT_00918300.GetOwnPlayer() == player
                    || (EEWorld::DAT_00918300.GetOwnPlayer()->FUN_00513b62(player)
                        && EEWorld::DAT_00918300.GetOwnPlayer()->mUnknownb3f && player->mUnknownb3f);
                if (mClass->mField_194 <= 1) {
                    RTSTile *tile = EEWorld::DAT_00918300.GetMap()->GetTile(x, y);
                    if (tile != NULL) {
                        player->FUN_00559153(tile, x, y);
                        if (isOwn) {
                            DAT_009428a8->FUN_0051426e(x, y);
                            mesh->ReferenceTile(x, y);
                        }
                    }
                } else {
                    for (j = x; j < mClass->mField_194 + x; j++) {
                        for (k = y; k < mClass->mField_194 + y; k++) {
                            RTSTile *tile = EEWorld::DAT_00918300.GetMap()->GetTile(j, k);
                            if (tile != NULL) {
                                player->FUN_00559153(tile, j, k);
                                if (isOwn) {
                                    DAT_009428a8->FUN_0051426e(j, k);
                                    mesh->ReferenceTile(j, k);
                                }
                            }
                        }
                    }
                }
            }
            if (FUN_0040dce7() != NULL && FUN_0040dce7()->mData->mKind == 4) {
                for (i = 1; i < EEWorld::DAT_00918300.mPlayerCount; i++) {
                    EEPlayer *other = EEWorld::DAT_00918300.GetPlayer(i);
                    if (other != NULL) {
                        isOwn = other == EEWorld::DAT_00918300.GetOwnPlayer();
                        for (j = x; j < mClass->mField_194 + x; j++) {
                            for (k = y; k < mClass->mField_194 + y; k++) {
                                RTSTile *tile = EEWorld::DAT_00918300.GetMap()->GetTile(j, k);
                                if (tile != NULL) {
                                    other->FUN_00559153(tile, j, k);
                                    if (isOwn) {
                                        DAT_009428a8->FUN_0051426e(j, k);
                                        mesh->ReferenceTile(j, k);
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}

// the units on a tile, with all that they're a part of, have something next to them
#define SET_BESIDE(tile)                                                                                     \
    for (RTSTileUnit *node = (tile)->mFirstUnit; node != NULL; node = node->mNext) {                         \
        EEUnit *unit = (EEUnit *)node->mUnit;                                                                \
        if (unit != this && unit->mClass->mField_3ae) {                                                      \
            unit->mUnknown44_5 = true;                                                                       \
            unit->mUnknown44Turn = turn;                                                                     \
            EEComplexUnit *part = unit->mComplexUnit;                                                        \
            if (part != NULL) {                                                                              \
                for (part = part->mUnknown1d0; part != NULL; part = part->mUnknown1d0) {                     \
                    part->mUnknown44_5 = true;                                                               \
                    part->mUnknown44Turn = turn;                                                             \
                }                                                                                            \
            }                                                                                                \
        }                                                                                                    \
    }

bool EEComplexUnit::FUN_0061648e()
{
    if (mUnknown346 && !IS_HIDDEN_HERE(this) && mTileX != kOffTheMap) {
        if (!EEWorld::DAT_00918300.mUnknownba0) {
            if (mUnknown44_4 == true) {
                EEMap *map = EEWorld::DAT_00918300.GetMap();
                RTSTile *tile = map->FUN_004039ac(GetTileX(), GetTileY());
                signed char turn = ((S32)gPhysicsThread->mTime + 2) / 1000 % 3;
                SET_BESIDE(tile);
                tile = map->FUN_004039ac(GetTileX(), GetTileY() - 1);
                if (tile != NULL)
                    SET_BESIDE(tile);
                tile = map->FUN_004039ac(GetTileX() + 1, GetTileY() - 1);
                if (tile != NULL)
                    SET_BESIDE(tile);
                tile = map->FUN_004039ac(GetTileX() + 1, GetTileY());
                if (tile != NULL)
                    SET_BESIDE(tile);
                mUnknown44_4 = false;
            } else {
                mUnknown44_5 = false;
            }
        }
    } else if (mUnknown44_5 == true) {
        signed char turn = (S32)gPhysicsThread->mTime / 1000 % 3;
        if ((signed char)mUnknown44Turn <= turn) {
            if (!EEWorld::DAT_00918300.mUnknownba0) {
                mUnknown44Turn = 0;
                mUnknown44_5 = false;
                EEMap *map = EEWorld::DAT_00918300.GetMap();
                unsigned char next = ((S32)gPhysicsThread->mTime + 2) / 1000 % 3;
                std::vector<U2DPoint<S32> > tiles;
                S32 size = mClass->mField_194;
                if (size > 1) {
                    tiles.reserve(size * size + 2);
                    U2DPoint<S32> tile;
                    tile.SetXY(mTileX, mTileY);
                    tiles.push_back(tile);
                    S32 i;
                    for (i = mTileY + size; i >= mTileY; i--) {
                        tile.SetXY(mTileX - 1, i);
                        tiles.push_back(tile);
                    }
                    for (i = mTileX + size - 1; i >= mTileX; i--) {
                        tile.SetXY(i, mTileY + size);
                        tiles.push_back(tile);
                    }
                } else {
                    tiles.resize(4);
                    tiles[0].SetXY(mTileX, mTileY);
                    tiles[1].SetXY(mTileX, mTileY + 1);
                    tiles[2].SetXY(mTileX - 1, mTileY + 1);
                    tiles[3].SetXY(mTileX - 1, mTileY);
                }
                for (S32 i = tiles.size() - 1; i >= 0; i--) {
                    RTSTile *tile = map->FUN_0040dd00(tiles[i]);
                    if (tile == NULL)
                        continue;
                    for (RTSTileUnit *node = tile->mFirstUnit; node != NULL; node = node->mNext) {
                        EEUnit *unit = (EEUnit *)node->mUnit;
                        EEComplexUnit *complex = unit->mComplexUnit;
                        if (complex != NULL) {
                            bool hasFood = complex->mResource == 2 && complex->mResourceAmount > 0
                                && complex->mComplexUnit != NULL && complex->mClass->mClassType != 6
                                && complex->mClass->mClassType != 22 && complex->mPlayer->mPlayerNumber == 0;
                            if (complex->mUnknown346 && (complex->mHitPoints > 0 || hasFood)) {
                                mUnknown44_5 = true;
                                mUnknown44Turn = next;
                                for (complex = mUnknown1d0; complex != NULL; complex = complex->mUnknown1d0) {
                                    mUnknown44_5 = true;
                                    mUnknown44Turn = next;
                                }
                                i = -1;
                                break;
                            }
                        } else if (!unit->mClass->mField_3ae && !unit->mClass->mIsProjectile
                                   && unit->mClass->mSpeed > 0.0f
                                   && !IS_HIDDEN_HERE(complex)) {
                            mUnknown44_5 = true;
                            mUnknown44Turn = next;
                            for (complex = mUnknown1d0; complex != NULL; complex = complex->mUnknown1d0) {
                                mUnknown44_5 = true;
                                mUnknown44Turn = next;
                            }
                            i = -1;
                            break;
                        }
                    }
                }
            } else {
                mUnknown44_5 = false;
            }
        }
    }
    return mUnknown44_5 == true && !FUN_005f3487();
}

void EEComplexUnit::FUN_005eae25(U32 queue)
{
    FUN_005f007a(NULL);
    if (mGoalQueues.size() > queue) {
        GetGoalQueue(queue);
        while (GetGoalQueue(queue).mGoals.size() > 0) {
            GetGoalQueue(queue).FUN_005f3434()->FUN_0060cace(this);
            GetGoalQueue(queue).FUN_005f5cbb();
            if (queue < 1)
                mUnknown1ec = NULL;
            FUN_005efc7c();
            FUN_005efc8e();
            if (mGoalQueues[queue].mGoals.size() > 0) {
                EEUnitGoal *goal = mGoalQueues[queue].FUN_005f3434();
                if (goal->FUN_004c209f(this)) {
                    goal->FUN_00628690(this);
                    break;
                }
            }
        }
        FUN_005efc7c();
        FUN_005efc8e();
    }
}

void EEComplexUnit::FUN_00628bc6()
{
    U32 i;
    delete[] mUnknown204;
    mUnknown204 = NULL;
    for (i = 0; i < mOrbitalCount; i++)
        delete mOrbitals[i];
    delete[] mOrbitals;
    mOrbitals = NULL;
    mOrbitalCount = 0;
    for (i = 0; i < mWheelCount; i++)
        delete mWheels[i];
    delete[] mWheels;
    mWheels = NULL;
    mWheelCount = 0;
    mModel.SetModel(NULL);
    EEUnit::FUN_00628bc6();
}

void EEComplexUnit::FUN_005eb000()
{
    std::vector<EEComplexUnit *> &units = mUnknown6c;
    SPEND(13, units.size());
    while (units.size() > 0) {
        EEComplexUnit *unit = units.back();
        unit->FUN_00616c31(false, false, false);
#ifdef PORT
        // (The Art of Conquest asks for what they're in)
        S32 replacing = gPhysicsThread->GetReplacing(IsConquest() ? this : unit);
        if (unit->mUnknown1cc == NULL && !UShutdownInProgress() && replacing != 1) {
            if (unit->mClass->mIndex != kUnit223 && replacing < 5) {
#else
        if (unit->mUnknown1cc == NULL && !UShutdownInProgress() && gPhysicsThread->FUN_00546478(unit) != 1) {
            if (unit->mClass->mIndex != kUnit223) {
#endif
                if (unit->mClass->mClassType == kClassBuilding || unit->mClass->mClassType == kClassBuilding19
                    || unit->mClass->mClassType == kClassGate || unit->mClass->mClassType == kClassMiningBuilding
                    || unit->mClass->mClassType == kClassFortress)
                    unit->GetPlayer()->mStatistics.FUN_0055dbcf(1, 1);
                else
                    unit->GetPlayer()->mStatistics.FUN_0055dbcf(4, 1);
            }
            U32 statistic = EEPlayerStatistics::FUN_0055dd66(unit);
            if (statistic != 0)
                unit->GetPlayer()->mStatistics.FUN_0055db8e(statistic, 1);
        }
    }
}

void EEComplexUnit::FUN_005eb0c4()
{
    mUnknown288 = 0;
    mUnknown284 = 0;
}

void EEComplexUnit::FUN_005eb0d3()
{
    UWideString text(1000);
    UWideString other;
    DAT_009413b0.DumpStats(false);
    DAT_009413b0.Clear();
}

void EEComplexUnit::FUN_005eb119()
{
    if (mActiveGroup != NULL) {
        EEGroupPathRequest *request = mActiveGroup->FUN_005f6627(this);
        if (request != NULL && request->mRequest != NULL && !request->mRequest->mIsDone)
            DAT_00917d00.FUN_004a0f98(request->mRequest);
    }
    if (mWaypoints.size() <= 2)
        DAT_00917d00.FUN_004a1015(this);
}

void EEComplexUnit::FUN_005eb15f()
{
    std::vector<EEComplexUnit *> units;
    ObjectMap::iterator object;
    ReferenceMap::iterator reference;
    UWideString line(1000);
    UWideString text;
    DAT_009413b0.FUN_005f21cb(units);
    for (S32 i = units.size() - 1; i >= 0; i--) {
        line.Clear();
        text = "!Leaking Unit: ";
        sprintf(line, "%s at (%d,%d). UnitID: %d with action:%s\n", (const char *)units[i]->mClass->mName,
                units[i]->GetTileX(), units[i]->GetTileY(), units[i]->GetUnitID(),
                (const char *)EEUnitAction::FUN_00619a3a(units[i]->mAction->mState));
        text += (const char *)line;
        units[i]->SetReferenceCountToZeroWithoutDeleting();
    }
    ObjectMap *objects = GetBucketMap(0);
    if (objects != NULL) {
        for (object = objects->begin(); object != objects->end(); ++object) {
            ReferenceMap *references = (*object).second;
            EEUnit *unit = dynamic_cast<EEUnit *>((*object).first);
            if (references != NULL && unit != NULL) {
                for (reference = references->begin(); reference != references->end(); ++reference)
                    ;
            }
        }
    }
}

void EEComplexUnit::FUN_005eb368(FSFileSpec &file)
{
    std::vector<EEComplexUnit *> units;
    DAT_009413b0.FUN_005f21cb(units);
    fprintf(file, "\n\n**********LEAKED UNITS*********\n\n");
    for (S32 i = units.size() - 1; i >= 0; i--) {
        fprintf(file, "Leaking Unit: %s at (%d,%d). UnitID: %d with action:%s, with %6.6f growth rate\n",
                (const char *)units[i]->mClass->mName, units[i]->GetTileX(), units[i]->GetTileY(),
                units[i]->GetUnitID(), (const char *)EEUnitAction::FUN_00619a3a(units[i]->mAction->mState),
                units[i]->GetGrowthRate());
        SPEND(5, units.size());
        SPEND(1, units[i]->mClass);
        EEUnitAction::FUN_00619a3a(units[i]->mAction->mState);
        SPEND(1, units[i]->GetUnitID());
        SPEND(1, units[i]->GetTileY());
        SPEND(1, units[i]->GetTileX());
        SPEND(1, units[i]->mClass);
    }
}

#define OOS "OUT OF SYNCH DUMP:  "

void EEComplexUnit::FUN_005eb579(FILE *file, S32)
{
    GE3DPoint location;
    std::deque<EEUnitGoal *> goals;
    fprintf(file, "\n");
    fprintf(file, OOS "**************  Unit ID: %08x  *************\n", mComplexUnit->GetUnitID());
    fprintf(file, OOS "Times Updated:      %d\n", mComplexUnit->mTimesUpdated);
    fprintf(file, OOS "Owner:              %2d\n", GetPlayer()->mPlayerNumber);
    fprintf(file, OOS "Object Type:        %4d\n", mClass->mIndex);
    fprintf(file, OOS "Tile (x):           %4d\n", GetTileX());
    fprintf(file, OOS "Tile (y):           %4d\n", GetTileY());
    fprintf(file, OOS "Hit Points:         %6d\n", mHitPoints);
    fprintf(file, OOS "Action:             %6d\n", mComplexUnit->GetState());
    if (mComplexUnit->mActiveGroup == NULL)
        fprintf(file, OOS "This unit has no active group\n");
    else
        fprintf(file, OOS "This unit has an active group with an action of %d\n",
                mComplexUnit->mActiveGroup->mUnknown6c);
    fprintf(file, OOS "**************    GOALS        *************\n");
    for (U32 i = 0; i < mComplexUnit->mGoalQueues.size(); i++) {
        goals = mComplexUnit->mGoalQueues[i].mGoals;
        fprintf(file, OOS "************** GOAL Queue(%6d) Number Of Goals(%6d) *************\n", i, (U32)goals.size());
        for (U32 j = 0; j < goals.size(); j++) {
            fprintf(file, OOS "Goal Number(%6d) Has a type of:\t%6d\n", j, goals[j]->mKind);
            goals[j]->DumpOOSInformation(file);
            goals[j]->FUN_0060aaf0(location);
            fprintf(file, OOS "Goal Location (x): %6.6f\n", location.GetX());
            fprintf(file, OOS "Goal Location (y): %6.6f\n", location.GetY());
            fprintf(file, OOS "Goal Location (z): %6.6f\n", location.GetZ());
            if (goals[j]->mKind == kGoalLocation) {
                if (((EEUGLocation *)goals[j])->mIsAutoWaypoint == true)
                    fprintf(file, OOS "Location Goal Is An AutoWaypoint\n");
                else
                    fprintf(file, OOS "Location Goal Is Not An AutoWaypoint\n");
            }
            goals[j]->DumpOOSInformation(file);
        }
    }
    if (mComplexUnit->mCurrentGoal != NULL) {
        fprintf(file, OOS "Current Goal:\t%6d\n", mComplexUnit->mCurrentGoal->mKind);
        mComplexUnit->mCurrentGoal->FUN_0060aaf0(location);
        fprintf(file, OOS "Goal Location (x): %6.6f\n", location.GetX());
        fprintf(file, OOS "Goal Location (y): %6.6f\n", location.GetY());
        fprintf(file, OOS "Goal Location (z): %6.6f\n", location.GetZ());
    }
    fprintf(file, OOS "CurrentPhysicsAction: %2d\n", mComplexUnit->mCurrentPhysicsAction);
    fprintf(file, OOS "CurrentPhysicsOrder:  %2d\n", mComplexUnit->mCurrentPhysicsOrder);
    fprintf(file, OOS "Queued for delete:  %2d\n", mIsQueuedForDeletion == true);
    fprintf(file, OOS "Ammunition:         %6d\n", mComplexUnit->mAmmunition);
    fprintf(file, OOS "Animation:          %6d\n", mComplexUnit->mAnimation);
    fprintf(file, OOS "Yaw Velocity:       %6.6f\n", mComplexUnit->mAngularVelocity.GetYaw());
    fprintf(file, OOS "Pitch Velocity:     %6.6f\n", mComplexUnit->mAngularVelocity.GetPitch());
    fprintf(file, OOS "Roll Velocity:      %6.6f\n", mComplexUnit->mAngularVelocity.GetRoll());
    fprintf(file, OOS "Blg Queue Count:    %6d\n", (U32)mComplexUnit->mBuildingQueue.size());
    fprintf(file, OOS "Cit Build Que Size: %6d\n", (U32)mComplexUnit->mCitizenBuildQueue.size());
    fprintf(file, OOS "Clearance granted:  %2d\n", mComplexUnit->mClearanceGranted == true);
    fprintf(file, OOS "Coll Resolut Cnt:   %6.6f\n", mComplexUnit->mCollisionResolutionCount);
    fprintf(file, OOS "Collision State:    %6d\n", mComplexUnit->mCollisionState);
    fprintf(file, OOS "Collision Tile (x): %6d\n", mComplexUnit->mCollisionTile.GetX());
    fprintf(file, OOS "Collision Tile (y): %6d\n", mComplexUnit->mCollisionTile.GetY());
    fprintf(file, OOS "Crew Hit Points:    %6d\n", mComplexUnit->mCrewHitPoints);
    fprintf(file, OOS "Current Frame:      %6d\n", mComplexUnit->mModel.GetFrame());
    fprintf(file, OOS "Flight Time:        %6d\n", mComplexUnit->mFlightTime);
    fprintf(file, OOS "ProjectileStart X:  %6.6f\n", mComplexUnit->mProjectileStart.GetX());
    fprintf(file, OOS "ProjectileStart Y:  %6.6f\n", mComplexUnit->mProjectileStart.GetY());
    fprintf(file, OOS "ProjectileStart Z:  %6.6f\n", mComplexUnit->mProjectileStart.GetZ());
    fprintf(file, OOS "Rotting Away Time:  %6d\n", mComplexUnit->mRottingAwayTime);
    fprintf(file, OOS "Velocity:           %6.6f\n", mComplexUnit->mVelocity);
    fprintf(file, OOS "Affected by Grav:   %2d\n", mClass->mAffectedByGravity != false);
    fprintf(file, OOS "Ammunition:         %6d\n", mClass->mAmmunition);
    fprintf(file, OOS "Ammo Type:          %6d\n", mClass->mAmmoType);
    fprintf(file, OOS "Base Accel:         %6.6f\n", mClass->mAcceleration);
    fprintf(file, OOS "Ang Accel:\t\t\t%6.6f\n", mUpgrade->mAngularAcceleration);
    fprintf(file, OOS "Base Area Effect:   %6.6f\n", mClass->mAreaEffect);
    fprintf(file, OOS "Base Attack         %6d\n", mClass->mAttack);
    fprintf(file, OOS "Base Build On Elev: %2d\n", mClass->mBuildOnElevation != false);
    fprintf(file, OOS "Base Convert Blg:   %2d\n", mClass->mConvertBuilding != false);
    fprintf(file, OOS "Base Conver Priest: %2d\n", mClass->mConvertPriest != false);
    fprintf(file, OOS "Base Carry Ammt:    %6d\n", mClass->mCarryAmount);
    fprintf(file, OOS "Base Flight Time:   %6d\n", mClass->mFlightTime);
    fprintf(file, OOS "Base Healing Pts:   %6d\n", mClass->mHealingPoints);
    fprintf(file, OOS "Base Hit Points:    %6d\n", mClass->mHitPoints);
    fprintf(file, OOS "LOS:\t\t\t\t%6.6f\n", mUpgrade->mLineOfSight);
    fprintf(file, OOS "Max Ang Vel:\t\t%6.6f\n", mUpgrade->mMaxAngularVelocity);
    fprintf(file, OOS "Base Max Obj Carry: %6d\n", mClass->mMaxObjectsCarried);
    fprintf(file, OOS "Max Vel:\t\t\t%6.6f\n", mUpgrade->mSpeed);
    fprintf(file, OOS "Base Range:         %6.6f\n", mClass->mRange);
    fprintf(file, OOS "Base Reload Time:   %6d\n", mClass->mReloadTime);
    fprintf(file, OOS "Base Repair Rate:   %6d\n", mClass->mRepairRate);
    fprintf(file, OOS "Base Turret MaxAV:  %6.6f\n", mClass->mTurretMaxAngularVelocity);
    fprintf(file, OOS "Base Work Rate:     %6d\n", mClass->mWorkRate);
    fprintf(file, OOS "Fire While Moving:  %2d\n", mClass->mFireWhileMoving != false);
    fprintf(file, OOS "Combat Reaction:    %6d\n", mClass->mCombatReaction);
    fprintf(file, OOS "Cnvert %% per sec:   %6d\n", mUpgrade->mConversionPercent);
    fprintf(file, OOS "Cruise Altitude:    %6.6f\n", mComplexUnit->mCruiseAltitude);
    fprintf(file, OOS "Inner Coll Sphere:  %6.6f\n", mClass->mInnerCollisionSphere);
    fprintf(file, OOS "Min Range:          %6.6f\n", mClass->mMinRange);
    fprintf(file, OOS "Missle Delay Time:  %6d\n", mClass->mMissileDelayTime);
    fprintf(file, OOS "Outer Coll Sphere:  %6.6f\n", mClass->mOuterCollisionSphere);
    fprintf(file, OOS "Shoots High:        %2d\n", mClass->mShootsHigh != false);
    fprintf(file, OOS "Model Location (x): %6.6f\n", mComplexUnit->mModel.GetLocation().GetX());
    fprintf(file, OOS "Model Location (y): %6.6f\n", mComplexUnit->mModel.GetLocation().GetY());
    fprintf(file, OOS "Model Location (z): %6.6f\n", mComplexUnit->mModel.GetLocation().GetZ());
    fprintf(file, OOS "Trans (0,0):        %6.6f\n", mComplexUnit->mModel.GetLocation().GetElement(0, 0));
    fprintf(file, OOS "Trans (0,1):        %6.6f\n", mComplexUnit->mModel.GetLocation().GetElement(0, 1));
    fprintf(file, OOS "Trans (0,2):        %6.6f\n", mComplexUnit->mModel.GetLocation().GetElement(0, 2));
    fprintf(file, OOS "Trans (0,3):        %6.6f\n", mComplexUnit->mModel.GetLocation().GetElement(0, 3));
    fprintf(file, OOS "Trans (1,0):        %6.6f\n", mComplexUnit->mModel.GetLocation().GetElement(1, 0));
    fprintf(file, OOS "Trans (1,1):        %6.6f\n", mComplexUnit->mModel.GetLocation().GetElement(1, 1));
    fprintf(file, OOS "Trans (1,2):        %6.6f\n", mComplexUnit->mModel.GetLocation().GetElement(1, 2));
    fprintf(file, OOS "Trans (1,3):        %6.6f\n", mComplexUnit->mModel.GetLocation().GetElement(1, 3));
    fprintf(file, OOS "Trans (2,0):        %6.6f\n", mComplexUnit->mModel.GetLocation().GetElement(2, 0));
    fprintf(file, OOS "Trans (2,1):        %6.6f\n", mComplexUnit->mModel.GetLocation().GetElement(2, 1));
    fprintf(file, OOS "Trans (2,2):        %6.6f\n", mComplexUnit->mModel.GetLocation().GetElement(2, 2));
    fprintf(file, OOS "Trans (2,3):        %6.6f\n", mComplexUnit->mModel.GetLocation().GetElement(2, 3));
    fprintf(file, OOS "Trans (3,0):        %6.6f\n", mComplexUnit->mModel.GetLocation().GetElement(3, 0));
    fprintf(file, OOS "Trans (3,1):        %6.6f\n", mComplexUnit->mModel.GetLocation().GetElement(3, 1));
    fprintf(file, OOS "Trans (3,2):        %6.6f\n", mComplexUnit->mModel.GetLocation().GetElement(3, 2));
    fprintf(file, OOS "Trans (3,3):        %6.6f\n", mComplexUnit->mModel.GetLocation().GetElement(3, 3));
    fprintf(file, OOS "Waypoint Size:%d\n", (U32)mComplexUnit->mWaypoints.size());
    for (U32 k = 0; k < mComplexUnit->mWaypoints.size(); k++) {
        fprintf(file, OOS "Waypoint[%d]: X:%f, Y:%f, Z:%f\n", k, mComplexUnit->mWaypoints[k].mLocation.GetX(),
                mComplexUnit->mWaypoints[k].mLocation.GetY(), mComplexUnit->mWaypoints[k].mLocation.GetZ());
    }
    fprintf(file, OOS "**************************** Unit Area Effects ********************\n\n");
    std::vector<EEAreaEffect *>::iterator effect;
    if (mUnknownf8.FUN_0040dd91() > 0) {
        fprintf(file, OOS "**************************** Unit Area Effects Affected By ********************\n");
        for (effect = mUnknownf8.mItems.begin(); effect != mUnknownf8.mItems.end(); effect++)
            (*effect)->FUN_006648ef(file);
    }
    if (mUnknowne4.FUN_0040dd91() > 0) {
        fprintf(file, "\n" OOS "**************************** Unit Area Effects Generated ********************\n");
        for (effect = mUnknowne4.mItems.begin(); effect != mUnknowne4.mItems.end(); effect++)
            (*effect)->FUN_006648ef(file);
    }
}

void EEComplexUnit::FUN_005ec018()
{
    float most = 0.0f;
    GE2DPoint at;
    EEUnitAreaEffectList &effects = mUnknowne4;
    U32 player = GetPlayer()->mPlayerNumber;
    if (effects.FUN_0040dd91() > 0 && mUnknown340) {
        for (std::vector<EEAreaEffect *>::iterator effect = mUnknowne4.mItems.begin();
             effect != mUnknowne4.mItems.end(); ++effect) {
            KEPT reach = (*effect)->FUN_0066497b();
            if (reach > most)
                most = reach;
        }
        at = GE2DPoint(mModel.GetLocation().GetX(), mModel.GetLocation().GetY());
        DAT_00917548.FUN_006637b3(most, at, player, effects, this);
    }
}

EEUnit *EEComplexUnit::FUN_005ec0b8(S32 x, S32 y)
{
    EEUnit *waypoint = NULL;
    RTSTile *tile = EEWorld::DAT_00918300.GetMap()->GetTile(x, y);
    if (tile != NULL) {
        for (RTSTileUnit *node = tile->mFirstUnit; node != NULL && waypoint == NULL; node = node->mNext) {
            EEUnit *unit = (EEUnit *)node->mUnit;
            if (unit != NULL && unit->mClass->mIndex == kUnitWaypoint && unit->mHitPoints == mUnitID
                && !unit->mIsQueuedForDeletion)
                waypoint = unit;
        }
    }
    if (waypoint == NULL)
        waypoint = EEWorld::DAT_00918300.FUN_0052e728(x, y, mUnitID);
    return waypoint;
}

bool EEComplexUnit::FUN_005ec141(const GE3DPoint &from, GE3DPoint &location, S32 tries, float leastAngle,
                                 float mostAngle, float leastDistance, float mostDistance,
                                 EEFleeFromLocationScreenBase &test)
{
    bool is = false;
    GE3DPoint at;
    GE3DPoint place;
    FUN_00616b0c(at);
    float yaw = FUN_0062d528(from, at);
    yaw = FUN_00637b76(yaw, leastAngle, mostAngle);
    for (S32 i = tries - 1; i >= 0 && !is; i--) {
        float distance = gPhysicsThread->FUN_005531a8(leastDistance, mostDistance);
        KEPT x = UMCos(yaw) * distance;
        float y = at.GetY();
        place.SetX(x + at.GetX());
        place.SetY(UMSin(yaw) * distance + y);
        if (test.FUN_00463114(place)) {
            location = place;
            is = true;
        }
    }
    return is;
}

void EEComplexUnit::FUN_005ec237()
{
    FUN_005ea210(mTileX, mTileY);
    if (EEWorld::DAT_00918300.GetOwnPlayer() != GetPlayer())
        DAT_009428a8->FUN_00515d68(this, -10000, -10000, mTileX, mTileY);
}

bool EEComplexUnit::FUN_005ec271(S32 kind)
{
    EEGraphicEffect *effect = NULL;
    return FUN_005ec289(kind, effect);
}

bool EEComplexUnit::FUN_005ec289(S32 kind, EEGraphicEffect *&graphic)
{
    bool is = false;
    for (std::vector<EEAreaEffect *>::iterator effect = mUnknownf8.mItems.begin();
         effect != mUnknownf8.mItems.end(); ++effect) {
        if ((*effect)->mTemplate->mKind == kind) {
            graphic = (*effect)->mTemplate->mEffect;
            is = true;
            break;
        }
    }
    return is;
}

bool EEComplexUnit::FUN_005ec2c3()
{
    bool is = mUnknown334;
    if (is && GetPlayer()->GetTechTree()->FUN_004019a1(kTechnology1074)->FUN_005befcb(mClass->GetIndex())) {
        is = true;
        if (mUnknown340 && GetPlayer()->mUnknownb18 == 1)
            is = false;
    }
    return is;
}

bool EEComplexUnit::FUN_006167c7(EEUnit *other)
{
    if (mClass->mClassType == kClassGate && mHitPoints > 0) {
        EEComplexUnit *first = GetFirstPart();
        if (first != NULL && IS_UNTOUCHABLE(first))
            return false;
        if (dynamic_cast<EEUCGate *>(mClass)->FUN_00414bea(this))
            return false;
        if (GetState() != kStateClosed)
            return true;
        if (other == NULL)
            return false;
        if ((other->GetPlayer() == GetPlayer() || GetPlayer()->mIsEnemy[other->GetPlayer()->mPlayerNumber] == 0)
            && !mUnknown33c)
            return true;
        if (other->GetPlayer() != GetPlayer() && GetPlayer()->mIsEnemy[other->GetPlayer()->mPlayerNumber] != 0
            && other->mClass->mIndex == kUnit209)
            return true;
        return false;
    }
    if (mClass->mField_37c && !FUN_005f3487() && mHitPoints > 0)
        return false;
    return true;
}

EEComplexUnit *EEComplexUnit::FUN_005ec40d(U32 unitID) const
{
    EEComplexUnit *unit = NULL;
    U32 count = FUN_0042e347();
    const std::vector<EEComplexUnit *> &units = mUnknown6c;
    for (U32 i = 0; i < count; i++) {
        if (unitID == units[i]->GetUnitID()) {
            unit = units[i];
            break;
        }
    }
    return unit;
}

void EEComplexUnit::FUN_005ec443(float &x, float &y)
{
    EEUnitClass *unitClass = mClass;
    if (unitClass->mField_194 <= 1) {
        x += 0.5f;
        y += 0.5f;
    } else {
        x += unitClass->mField_194 * 0.5f;
        y += unitClass->mField_194 * 0.5f;
    }
}

S32 EEComplexUnit::FUN_005ec49b(GE3DPoint &location, float &distance)
{
    if (mWaypoints.size() > 0) {
        distance = mWaypoints.back().mUnknownc - mWaypoints.front().mUnknown10;
        location = mWaypoints.front().mLocation;
        return 0;
    }
    return kNoWaypoint;
}

S32 EEComplexUnit::FUN_00616808(U32 parts)
{
    std::deque<EEUnitGoal *> goals;
    S32 sum = 0;
    if (parts & 1)
        sum = mTileX + mTileY + mHitPoints;
    if (parts & 2) {
        S32 state = mComplexUnit->GetState();
        sum += mComplexUnit->mTimesUpdated;
        float part = mComplexUnit->mModel.GetLocation().GetX();
        S32 group = mComplexUnit->mActiveGroup != NULL;
        sum += group + state + *(S32 *)&part;
        part = mComplexUnit->mModel.GetLocation().GetY();
        sum += *(S32 *)&part;
        part = mComplexUnit->mModel.GetLocation().GetZ();
        sum += *(S32 *)&part;
        part = mComplexUnit->mCruiseAltitude;
        sum += *(S32 *)&part;
    }
    if (parts & 0x20) {
        for (U32 i = 0; i < mComplexUnit->FUN_004446d3(); i++) {
            goals = mComplexUnit->FUN_005f3473(i);
            for (U32 j = 0; j < goals.size(); j++)
                sum += goals[j]->FUN_0060aa2a();
        }
    }
    if (parts & 8) {
        std::vector<EEAreaEffect *>::const_iterator effect;
        const EEUnitAreaEffectList &effects = mUnknownf8;
        for (effect = effects.mItems.begin(); effect != effects.mItems.end(); ++effect)
            sum += (*effect)->FUN_0066494e();
        for (effect = mUnknowne4.mItems.begin(); effect != mUnknowne4.mItems.end(); ++effect)
            sum += (*effect)->FUN_0066494e();
    }
    return sum + EEUnit::FUN_00616808(parts);
}

S32 EEComplexUnit::FUN_005ec655(float &distance)
{
    if (mWaypoints.size() > 0) {
        distance = mWaypoints.back().mUnknownc - mWaypoints.front().mUnknown10;
        return 0;
    }
    return kNoWaypoint;
}

S32 EEComplexUnit::FUN_005ec69d(GE3DPoint &location)
{
    if (mWaypoints.size() > 0) {
        location = mWaypoints.front().mLocation;
        return 0;
    }
    return kNoWaypoint;
}

void EEComplexUnit::FUN_00628bf7(UWideString &text)
{
    UWideString line;
    EEUnitGoal *goal = mCurrentGoal;
    EEUnit::FUN_00628bf7(line);
    text += line;
    if (mAction != NULL) {
        sprintf(line, "act %s:", (const char *)EEUnitAction::FUN_00619a3a(mAction->mState));
        text += line;
    }
    sprintf(line, "coll %d", mCollisionState);
    text += line;
    if (mCollisionState != 0) {
        sprintf(line, " / tile(%d,%d)", mCollisionTile.GetX(), mCollisionTile.GetY());
        text += line;
    }
    text += ":";
    sprintf(line, "vel %.4f:", mVelocity);
    text += line;
    if (goal != NULL) {
        line.Clear();
        goal->FUN_0060aa52(line);
        text += line;
    }
}

U2DPoint<S32> EEComplexUnit::FUN_00616a49(bool isLand, S32 distance)
{
    EEComplexUnit *unit = mUnknown1d8 != NULL ? mUnknown1d8 : this;
    EEAIContinent *continent = DAT_00917bc8.FUN_0042c49a(unit);
    U2DPoint<S32> found;
    found.SetXY(unit->GetTileX(), unit->GetTileY());
    S32 size = unit->mClass->mField_194;
    if (size > 1 && (continent == NULL || continent->mKind != isLand)) {
        S32 endX = mTileX + size + distance;
        S32 endY = mTileY + size + distance;
        for (S32 x = mTileX - distance; x < endX; x++) {
            for (S32 y = mTileY - distance; y < endY; y++) {
                if (DAT_00917bc8.IsOnMap(x, y)) {
                    continent = DAT_00917bc8.FUN_0041c537(x, y);
                    if (continent != NULL && continent->mKind == isLand) {
                        found.SetXY(x, y);
                        x = endX;
                        break;
                    }
                }
            }
        }
    }
    return found;
}

EEGraphicObject *EEComplexUnit::FUN_006178fb()
{
    if (!mUnknown345)
        return mUpgrade->mGraphic;
    return FUN_0062c5c3(GetPlayer(), GetClass());
}

void EEComplexUnit::FUN_00616b0c(GE3DPoint &location)
{
    mModel.GetLocation().GetPosition(location);
}

KEPT EEComplexUnit::FUN_005ec90c(bool isByFrame)
{
    GE3DPoint top;
    if (isByFrame) {
        U32 frame = mModel.GetFrame();
        U32 animation = mAnimation;
        mModel.GetLocation().Apply(FUN_006178fb()->mModels[animation]->GetBoundingBox(frame).GetTopRightBack(), top);
    } else {
        U32 animation = mAnimation;
        mModel.GetLocation().Apply(FUN_006178fb()->mModels[animation]->GetBoundingBox(0).GetTopRightBack(), top);
    }
    KEPT height = mUpgrade->GetField_e8() * top.GetZ();
    if (!mUnknown340)
        height *= (KEPT)mHitPoints / mUpgrade->mHitPoints;
    return height;
}

bool EEComplexUnit::FUN_005ec9bb(EEUnit *unit, bool evenIfMoved)
{
    std::deque<EEUnreachedUnit>::iterator found = std::find(mUnknowna0.begin(), mUnknowna0.end(), unit->GetUnitID());
    bool is = false;
    std::deque<EEUnreachedUnit>::iterator end = mUnknowna0.end();
    if (found != end) {
        U2DPoint<S32> tile;
        U2DPoint<S32> other;
        tile.SetXY(mTileX, mTileY);
        other.SetXY(unit->mTileX, unit->mTileY);
        if ((*found).mUntil <= gPhysicsThread->GetTime()) {
#ifdef PORT
            mUnknowna0.erase(found);
#else
            mUnknowna0.erase(found, mUnknowna0.end());
#endif
        } else if (evenIfMoved && (!((*found).mTile == tile) || !((*found).mOtherTile == other))) {
            mUnknowna0.erase(found);
        } else {
            is = true;
        }
    }
    return is;
}

bool EEComplexUnit::FUN_005ecab9()
{
    return mCurrentGoal != NULL && mCurrentGoal->mKind == kGoalGather;
}

bool EEComplexUnit::FUN_005ecad0(EEUnit *other)
{
    bool is = DAT_00917bc8.FUN_004256be(this, other->GetTileX(), other->GetTileY());
    if (!is) {
        EEAIContinent *from = DAT_00917bc8.FUN_0042c49a(this);
        EEAIContinent *to = DAT_00917bc8.FUN_0042c49a(other);
        if (from != NULL && to != NULL)
            is = DAT_00917bc8.IsConnected(from, to);
    }
    return is;
}

U16 EEComplexUnit::FUN_005ecb38()
{
    std::vector<U2DPoint<S32> > tiles;
    U16 first = 0;
    FUN_00635629(this, tiles);
    for (std::vector<U2DPoint<S32> >::iterator tile = tiles.begin(); tile != tiles.end(); ++tile) {
        U16 number = DAT_00917bc8.FUN_00425f9f(*tile, 1);
        if (number != 0 && first == 0)
            first = number;
    }
    return first;
}

EETown *EEComplexUnit::FUN_005ecb95()
{
    U2DPoint<S32> tile;
    tile.SetXY(mTileX, mTileY);
    U2DPoint<S32> nearest;
    EETown *best = NULL;
    S32 least = 0x7fffffff;
    SPEND(11, mUnknown6c.size());
    S32 count = GetPlayer()->FUN_0040dcce();
    for (S32 i = 0; i < count; i++) {
        EETown *town = GetPlayer()->mTowns[i];
        if (town->FUN_0040dd2e(tile)) {
            best = town;
            break;
        }
        nearest = town->mHull.GetClosestPoint(tile);
        S32 distance = tile.DistanceToSquared(nearest);
        if (distance < least) {
            best = town;
            least = distance;
        }
    }
    return best;
}

bool EEComplexUnit::FUN_005ecc45(S32 x, S32 y)
{
    std::vector<U2DPoint<S32> > tiles;
    std::vector<U2DPoint<S32> >::iterator tile;
    S32 tileX = mTileX;
    bool is = false;
    S32 tileY = mTileY;
    if (tileX == x && tileY == y) {
        is = true;
    } else {
        FUN_00630c3b(tileX, tileY, mClass->mField_194, tiles);
        for (tile = tiles.begin(); tile != tiles.end() && !is; ++tile)
            is = x == (*tile).GetX() && y == (*tile).GetY();
        if (!is) {
            FUN_00631425(false, tileX, tileY, mClass->mField_194, tiles);
            for (tile = tiles.begin(); tile != tiles.end() && !is; ++tile)
                is = x == (*tile).GetX() && y == (*tile).GetY();
        }
    }
    return is;
}

void EEComplexUnit::FUN_005ecd26(U32 queues, bool isRandom)
{
    mBuildingQueue.clear();
    mCitizenBuildQueue.clear();
    mUnknown194.clear();
    mUnknown6c.clear();
    mWaypoints.clear();
    mGoalQueues.clear();
    mUnknowne4.Clear();
    mUnknownf8.Clear();
    mUnknowncc.clear();
    mUnknowncc.resize(3, 0);
    mUnknown124.Clear();
    mUnknowndc.SetXY(0.0f, 0.0f);
    mUnknown244 = 0.0f;
    mUnknown214 = DAT_0083147c;
    mBehavior = mClass != NULL ? mClass->mBehavior : FUN_005e7c01(5);
    mUnknown1c0 = NULL;
    mUnknown1e0 = NULL;
    mActiveGroup = NULL;
    mUnknown1cc = NULL;
    mUnknown1d0 = NULL;
    mUnknown1d4 = NULL;
    mUnknown1d8 = NULL;
    mVelocity = 0.0f;
    mUnknown21c = 0.0f;
    mUnknown218 = 0.0f;
    mUnknown2d8 = 1;
    if (isRandom)
        mUnknown220 = gPhysicsThread->mRandom.Generate() * kUMTwoPi;
    else
        mUnknown220 = kUMTwoPi;
    mUnknown254 = -1;
    mUnknown258 = NULL;
    mUnknown294 = -1;
    mUnknown29c = 0;
    mUnknown2e8 = 0;
    mFlightTime = 0;
    mUnknown2e0 = 0;
    mReloadTime = mClass != NULL && GetPlayer() != NULL ? mUpgrade->mReloadTime : 0;
    mUnknown2cc = mClass != NULL && GetPlayer() != NULL ? mUpgrade->mField_38c : 0;
    mPower = 0;
    mUnknown27c = 0;
    mUnknown2fc = 0;
    mUnknown2ac = 0;
    mUnknown290 = 0;
    mUnknown22c = 0.0f;
    mUnknown2b8 = 0;
    mAmmunition = 0;
    mUnknown346 = false;
    mUnknown308 = 0;
    mCollisionState = 0;
#ifdef PORT
    mTryLeft = 0.0f;
    mTryTime = mTries = mHeldUpSince = mPassesUntil = 0;
    mIsTryForced = false;
#endif
    mCollisionTile.SetX(-10000);
    mCollisionTile.SetY(-10000);
    mCollisionResolutionCount = 0.0f;
    mUnknown24c = 0.0f;
    mUnknown33b = false;
    mUnknown335 = true;
    mUnknown337 = false;
    mUnknown33f = false;
    mUnknown33e = true;
    mClearanceGranted = false;
    mUnknown340 = true;
    mAnimation = 0;
    mCruiseAltitude = 0.0f;
    mUnknown341 = false;
    mUnknown347 = false;
    mUnknown33d = false;
    mUnknown33c = false;
    mUnknown345 = false;
#ifdef PORT
    mConquest328 = 0;
    mConquest32c = 0;
    mConquest355 = false;
    mConquest358 = 0;
    mConquest35c = 0;
    mRoll = 0.0f;
    mConquest250 = 0.0f;
#endif
    mProjectileStart.SetX(0.0f);
    mProjectileStart.SetY(0.0f);
    mProjectileStart.SetZ(0.0f);
    mUnknown1ec = NULL;
    mCurrentGoal = NULL;
    mUnknown320 = 0;
    mUnknown339 = mClass != NULL && mClass->mField_37d;
    mUnknown2d4 = 0;
    mUnknown2a4 = 0;
    mUnknowndc.SetXY(-10000.0f, -10000.0f);
    mUnknown20c = NULL;
    mUnknown2bc = -1;
    mUnknown2c0 = -1;
    mUnknown270 = 0;
    mUnknown298 = 1;
    mUnknown342 = false;
    if (mClass != NULL)
        mUnknown284 = mClass->mField_33c;
    else
        mUnknown284 = 0;
    mUnknown288 = 0;
    mUnknown33a = false;
    mUnknown334 = true;
    if (mClass != NULL)
        mUnknown338 = !mClass->Slot54();
    else
        mUnknown338 = false;
    mUnknown25c = kNoTechnology;
    mCurrentPhysicsAction = 6;
    mCurrentPhysicsOrder = 5;
    mUnknown26c = 0;
    mCrewHitPoints = 0;
    mRottingAwayTime = 0;
    mUnknown280 = 0;
    mUnknown2b4 = 0;
    mTimesUpdated = 0;
    mUnknown1c4 = NULL;
    mUnknown204 = NULL;
    mOrbitalCount = 0;
    mOrbitals = NULL;
    mWheelCount = 0;
    mWheels = NULL;
    mUnknown1f8 = NULL;
    mUnknown1f4 = NULL;
    mUnknown300 = 0;
    mUnknown31c = 0;
    mUnknown2b0 = 0;
    mUnknown2f8 = 0;
    mAction = NULL;
    mUnknown1dc = NULL;
    mUnknown224 = 0.0f;
    mUnknown23c = 0.0f;
    mUnknown228 = 0.0f;
    mUnknown2f4 = 0;
    mUnknown332 = 0;
    mUnknown2dc = 0;
    mUnknown2c4 = 0;
    mUnknown2c8 = 0;
    mModel.SetModel(NULL);
    mModel.SetScale(1.0f);
    mModel.SetLocation(GETransformation());
    mModel.SetFrame(0);
    mAngularVelocity.SetPitch(0.0f);
    mAngularVelocity.SetYaw(0.0f);
    mAngularVelocity.SetRoll(0.0f);
    mUnknown188 = mAngularVelocity;
    mUnknown230 = 0.0f;
    mUnknown234 = 0.0f;
    mUnknown1ac.SetBlue(1.0f);
    mUnknown1ac.SetGreen(1.0f);
    mUnknown1ac.SetRed(1.0f);
    mUnknown324 = 300000;
    mUnknown328 = 0;
    mUnknown32c = 0;
    mUnknown274 = 0;
    mUnknown1fc = NULL;
    mGoalQueues.resize(queues, EEGoalQueueContainer(this));
    FUN_005e9412();
    mUnknown343 = false;
    mUnknown344 = false;
    mUnknown250 = 0;
    mUnknown200 = NULL;
    mUnknown1e4 = NULL;
    mGrowthRate = 1.0f;
    mUnknown310 = 0;
    mUnknown30c = 0;
    mUnknown318 = 0;
    mUnknown314 = 0;
}

void EEComplexUnit::FUN_005ed24b(EEUnitClass *unitClass, const GETransformation &location, EEPlayer *player,
                                 U32 queues)
{
    GETransformation at(location);
    FUN_00616b8a(unitClass, player);
    FUN_005ecd26(queues, true);
    if (unitClass->mField_208 && (!(unitClass->mTerrain & kUnitInAir) || unitClass->FUN_006264ed())
        && !unitClass->mIsProjectile && unitClass->mIndex != kUnitWaypoint)
        mUnknown2d8 = 1;
    else
        mUnknown2d8 = 0;
    if ((!(unitClass->mTerrain & kUnitInAir) && !unitClass->mField_3ae && !unitClass->mIsProjectile
         && unitClass->mSpeed > 0.0f) || unitClass->mFamily == kFamily46)
        mUnknown346 = true;
    else
        mUnknown346 = false;
    S32 x = UMFloor(at.GetX());
    S32 y = UMFloor(at.GetY());
    FUN_00616f9d(x, y, false);
    FUN_005ea17a(false);
    if (mClass->mField_194 > 1) {
        KEPT offset = unitClass->mField_194 * 0.5f - 0.5f;
        at.SetX(at.GetX() + offset);
        at.SetY(at.GetY() + offset);
    }
    mModel.SetLocationAndScale(at, unitClass->mField_e8);
    mUnknown2a4 = unitClass->mField_1b0;
    mUnknown244 = unitClass->GetInnerCollisionSphere();
    mUnknown347 = unitClass->mClassType == kClassLandCitizen || unitClass->mClassType == kClassNavalCitizen;
    mUnknown334 = unitClass->mField_248;
    for (S32 i = 0; i < 4; i++) {
        S32 index = i < 4 ? player->GetUpgrade(mClass->mIndex)->mField_2f0[i] : 0;
        if (index > 0) {
            EEAreaEffect *effect = DAT_00917548.FUN_00663a5f(index, this);
            mUnknowne4.FUN_00664def(effect);
            effect->Dereference();
        }
    }
}

void EEComplexUnit::FUN_00616c31(bool isSeen, bool isLeaving, bool isQuiet)
{
    std::vector<U2DPoint<S32> > tiles;
    bool isSilent = isLeaving || isQuiet;
    if (mHitPoints != 0) {
        GetPlayer()->FUN_0055c397(this, isSilent);
#ifdef PORT
        if (isSeen)
            CountForSlavery(this);
#endif
        if (mClass->mField_36c)
            EEWorld::DAT_00918300.FUN_00530896(this);
#ifdef PORT
        S32 replacing = gPhysicsThread->GetReplacing(this);
        if ((isSeen || replacing > 4) && mUnknown1cc == NULL && !UShutdownInProgress() && replacing != 1) {
            if (mClass->mIndex != kUnit223 && replacing < 5) {
#else
        if (isSeen && mUnknown1cc == NULL && !UShutdownInProgress() && gPhysicsThread->FUN_00546478(this) != 1) {
            if (mClass->mIndex != kUnit223) {
#endif
                if (mClass->mClassType == kClassBuilding || mClass->mClassType == kClassBuilding19
                    || mClass->mClassType == kClassGate || mClass->mClassType == kClassMiningBuilding
                    || mClass->mClassType == kClassFortress)
                    GetPlayer()->mStatistics.FUN_0055dbcf(1, 1);
                else
                    GetPlayer()->mStatistics.FUN_0055dbcf(4, 1);
            }
            U32 statistic = EEPlayerStatistics::FUN_0055dd66(this);
            if (statistic != 0)
                GetPlayer()->mStatistics.FUN_0055db8e(statistic, 1);
        }
#ifdef PORT
        if (isSeen && !isSilent)
            PayInsurance(this);
#endif
        FUN_005e7c44();
        FUN_005e7c5b();
        FUN_005e94c1();
        FUN_005e960d();
        FUN_005eb000();
        FUN_005eb0c4();
        if (mUnknown1e4 != NULL) {
            mUnknown1e4->FUN_005ee8ec(this);
            LetGoOfUnknown1e4();
        } else {
            FUN_005e9412();
        }
        DAT_00917d00.FUN_004a35aa(this, true);
        FUN_005e9770();
        if (mClass->mField_344 != 0) {
            if (IsPlaneClass(mClass->mClassType))
                GetPlayer()->mAirTrafficControls[mClass->mField_344 - 1]->mUnknown1c -= mClass->mField_1ac;
#ifdef PORT
            if (mClass->mIndex == kUnitAirport || (IsConquest() && mClass->HoldsPlanes()))
#else
            if (mClass->mIndex == kUnitAirport)
#endif
                GetPlayer()->mAirTrafficControls[mClass->mField_344 - 1]->FUN_00543a92(this);
        }
        FUN_005331a9();
        if (isSeen)
            FUN_005efcf0(kStateDying);
        else
            FUN_005efcf0(kStateDead);
        mClass->FUN_0061ad41(this);
        if (mUnknown1d0 != NULL)
            mUnknown1d0->FUN_00616c31(isSeen, false, false);
        if (!isSilent && mClass->mField_384 != NULL && !EEWorld::DAT_00918300.mUnknownb99 && !DAT_0091986c)
            mClass->FUN_006238f3(this);
        if (mUnknown1d8 != NULL)
            mUnknown1d8->FUN_005ee9e3(this);
        FUN_005f007a(NULL);
        FUN_005eff37(NULL);
        FUN_005f0224(NULL);
        if (!isLeaving)
            FUN_005eec61();
        for (U32 i = 0; i < mGoalQueues.size(); i++)
            FUN_005e9664(i);
        mUnknownf8.FUN_00664edb();
        mUnknownf8.Clear();
        mUnknowne4.Clear();
        FUN_005e9641();
        FUN_005e974d();
#ifdef PORT
        EndBeam(this);
#endif
        mCurrentGoal = NULL;
        mUnknown1ec = NULL;
        EEUnit::FUN_00616c31(isSeen, isLeaving, isQuiet);
    }
}

void EEComplexUnit::FUN_00628d98()
{
    FUN_00628bc6();
    SetReferenceCountToZeroWithoutDeleting();
    DAT_009413b0.Delete(this);
}

void EEComplexUnit::FUN_00616bf5(bool isPreloading)
{
    EEUnit::FUN_00616bf5(isPreloading);
    if (!mClass->Slot54())
        GetPlayer()->FUN_00558c93(mClass->mIndex);
    mUnknown345 = isPreloading;
    if (isPreloading == true) {
        mModel.SetModel(FUN_0062c5c3(GetPlayer(), GetClass())->mModel);
    } else {
        EEGraphicObject *graphic = FUN_006178fb();
        mModel.SetModel(graphic->mModels[mAnimation]);
        mUnknown204 = NULL;
        FUN_005ea12d(graphic->FUN_0040dd91());
        mOrbitalCount = graphic->FUN_00575324();
        if (mOrbitalCount == 0) {
            mOrbitals = NULL;
        } else {
            mOrbitals = new EEOrbital *[mOrbitalCount];
            for (U32 i = 0; i < mOrbitalCount; i++)
                mOrbitals[i] = new EEOrbital(*graphic->GetOrbital(i));
        }
        mWheelCount = graphic->FUN_005f3421();
        if (mWheelCount == 0) {
            mWheels = NULL;
        } else {
            mWheels = new EEWheel *[mWheelCount];
            for (U32 j = 0; j < mWheelCount; j++) {
                mWheels[j] = new EEWheel(*graphic->GetWheel(j));
                SetWheelAngle(j, 0.0f);
            }
        }
    }
}

bool EEComplexUnit::FUN_005ed8c3(EEPlayer *player, EEUnitClass *unitClass, S32 x, S32 y, bool isForced)
{
    std::vector<U2DPoint<S32> > tiles;
    GE2DPoint location;
    U2DPoint<S32> tile;
    S32 state = GetState();
    bool is = false;
    bool isUnarmed = mClass->mFamily == kFamily17 && mUpgrade->mAttack == 0.0f;
    if ((state == kStateIdle || state == kStateWaitForOpenPosition || state == kStateGatherResource)
        && mUpgrade->mSpeed > 0.0f && player != NULL
        && (player == GetPlayer() || GetPlayer()->mIsEnemy[player->mPlayerNumber] == 0 || isUnarmed || isForced)) {
        if (state == kStateWaitForOpenPosition) {
            if (dynamic_cast<EEUGGather *>(mCurrentGoal)->FUN_0060fe7e(this)) {
                FUN_005efcf0(kStateMoveToWaitingArea);
                mClass->FUN_0061ad41(this);
            }
        } else {
            S32 size = unitClass->mField_194;
            S32 bottom = y - size - 1;
            S32 left = x - size - 1;
            S32 top = size + y + 1;
            S32 right = size + x + 1;
            for (S32 i = left; i <= right; i++) {
                if (i == left || i == right) {
                    for (S32 j = bottom; j <= top; j++) {
                        U2DPoint<S32> side;
                        side.SetXY(i, j);
                        tiles.push_back(side);
                    }
                } else {
                    U2DPoint<S32> low;
                    low.SetXY(i, bottom);
                    tiles.push_back(low);
                    U2DPoint<S32> high;
                    high.SetXY(i, top);
                    tiles.push_back(high);
                }
            }
            std::vector<U2DPoint<S32> >::iterator end = tiles.end();
            std::vector<U2DPoint<S32> >::iterator begin = tiles.begin();
            FUN_0042f21c(begin, end);
            bool isFree = false;
            while (!isFree && tiles.size() != 0) {
                tile = tiles.back();
                tiles.pop_back();
                isFree = FUN_0062c7c8(tile, this);
            }
            if (isFree == true) {
                location.SetXY(tile.GetX() + 0.5f, tile.GetY() + 0.5f);
                FUN_005f05bd(new EEUGLocation(location, false, true, false, 0.0f, false, 0),
                            state == kStateGatherResource ? true : false, 0);
                FUN_005efcf0(kStatePrepareToMove);
                mClass->FUN_0061ad41(this);
                is = true;
            } else {
                is = false;
            }
        }
    }
    return is;
}

bool EEComplexUnit::FUN_005edb5e(U32 x, U32 y, EEWaypoint *&waypoint)
{
    bool is = false;
    for (U32 i = 0; i < mWaypoints.size(); i++) {
        S32 tileX = UMFloor(mWaypoints[i].mLocation.GetX());
        S32 tileY = UMFloor(mWaypoints[i].mLocation.GetY());
        if (EEWorld::DAT_00918300.GetMap()->GetTile(tileX, tileY) == NULL)
            EEWorld::DAT_00918300.GetMap()->GetClosestTile(mWaypoints[i].mLocation, tileX, tileY);
        if (tileX == x && tileY == y) {
            is = true;
            waypoint = &mWaypoints[i];
            break;
        }
    }
    return is;
}

bool EEComplexUnit::FUN_005edc82() const
{
    return mHitPoints > 0 && mHitPoints < mUpgrade->mHitPoints && mUnknown340;
}

void EEComplexUnit::FUN_005edca4(S32 damage, S32 &result)
{
    result = damage;
    if (mUnknown2c4 > 0)
        result -= URound(damage * 0.8f);
    if (mUnknown2c8 > 0)
        result += URound(damage * 0.6f);
}

S32 EEComplexUnit::FUN_005edcf4()
{
    S32 result;
    if (mWaypoints.size() > 0) {
        S32 x = UMFloor(mWaypoints.front().mLocation.GetX());
        S32 y = UMFloor(mWaypoints.front().mLocation.GetY());
        if (EEWorld::DAT_00918300.GetMap()->GetTile(x, y) == NULL)
            EEWorld::DAT_00918300.GetMap()->GetClosestTile(mWaypoints.front().mLocation, x, y);
        if (DAT_00941440)
            FUN_005ef9e0(x, y);
        mWaypoints.pop_front();
        result = keseOK;
    } else {
        result = kNoWaypoint;
    }
    mCollisionResolutionCount = 0.0f;
    return result;
}

S32 EEComplexUnit::FUN_005eddf2(GE3DPoint &location)
{
    if (mWaypoints.size() > 1) {
        location = mWaypoints[1].mLocation;
        return keseOK;
    }
    return kNoWaypoint;
}

EEComplexUnit *EEComplexUnit::FUN_005ede39()
{
    EEComplexUnit *building = NULL;
    while (building == NULL && mCitizenBuildQueue.size() > 0) {
        EEComplexUnit *next = mCitizenBuildQueue.front();
        mCitizenBuildQueue.pop_front();
        if (next->mIsValid)
            building = next;
        next->FUN_004fcad3();
    }
    return building;
}

void EEComplexUnit::FUN_005ede89(U32 queue)
{
    bool is = false;
    if (mGoalQueues.size() > queue) {
        while (true) {
            if (mGoalQueues[queue].mGoals.size() <= 0)
                break;
            if (mGoalQueues[queue].FUN_005f3434()->FUN_004c209f(this))
                break;
            mGoalQueues[queue].FUN_005f5cbb();
            is = true;
        }
        FUN_005efc7c();
        if (is)
            FUN_005efc8e();
    }
}

void EEComplexUnit::FUN_005edf00(U32)
{
    EEComputerPlayer *computer = GetPlayer()->mComputerPlayer;
    if (computer != NULL) {
        EECPAttackSubGroup *group = computer->mCombatManager->mAttackCommander->FUN_0045125d(this);
        if (group != NULL) {
            EECPASGUProphet *prophet = dynamic_cast<EECPASGUProphet *>(group->FUN_0045c44b(this));
            if (prophet != NULL) {
                prophet->Slot80();
                return;
            }
        }
        FUN_005efcf0(kStateIdle);
        mClass->FUN_0061ad41(this);
    }
}

void EEComplexUnit::FUN_005edf6b(const std::vector<GE3DPoint> &path)
{
    std::vector<GE3DPoint> points;
    std::deque<EEUnitGoal *> &goals = FUN_005f3473(0);

    EEUGAttackUnit *attack = dynamic_cast<EEUGAttackUnit *>(GetCurrentGoal());
    EEUGLocation *location = dynamic_cast<EEUGLocation *>(GetCurrentGoal());
    EEAIPathSector *sector = DAT_00917bc8.FUN_004612ce(this);
    S32 nearby = 0;
    bool isAttack = false;
    bool isOrdered = false;
    if (mHitPoints > 0 && !mUnknown33b && mTile != NULL) {
        if (location == NULL) {
            if (attack == NULL) {
                if (GetState() != kStateIdle)
                    goto done;
            } else if (!attack->mUnknown1c) {
                isAttack = true;
                if (goals.size() <= 1)
                    goto done;
                goto path;
            }
        } else {
            location->mGroupPathState = 3;
        }
        if (!(goals.size() > 0)
            || (goals.back()->mKind == kGoalLocation && ((EEUGLocation *)goals.back())->mIsAutoWaypoint))
            goto done;
    path:
        if (path.size() >= 2) {
            points.reserve(path.size());
            bool isNear = true;
            S32 i;
            for (i = 0; i < (S32)path.size(); i++) {
                if (isNear) {
                    S32 y = UMFloor(path[i].GetY());
                    S32 x = UMFloor(path[i].GetX());
                    U2DPoint<S32> tile;
                    tile.SetXY(x, y);
                    EEAIPathSector *other = DAT_00917bc8.FUN_00425fd4(tile);
                    if (nearby < 3 && sector->mPlace.DistanceToSquared(other->mPlace) < 2) {
                        nearby++;
                        continue;
                    }
                    isNear = false;
                }
                points.push_back(path[i]);
            }
            for (i = points.size() - 1; i >= 0; i--) {
                SPEND(1, points[i].GetX());
                SPEND(1, points[i].GetY());
                SPEND(1, points[i].GetZ());
                EEUGLocation *next = new EEUGLocation(points[i], mCurrentGoal != NULL && mCurrentGoal->mUnknown1c,
                                                      location != NULL && location->mIsForcedMove, false, 0.0f, true, 0);
                if (!isAttack) {
                    FUN_005f05bd(next, true, 0);
                    isOrdered = true;
                } else {
                    mGoalQueues[0].FUN_005f5b65(1, next);
                }
            }
        }
        FUN_005efc7c();
        FUN_005efc8e();
        if (!isOrdered) {
            EEUGLocation *current = dynamic_cast<EEUGLocation *>(GetCurrentGoal());
            if (current == NULL)
                goto done;
            S32 y = UMFloor(current->mLocation.GetY());
            S32 x = UMFloor(current->mLocation.GetX());
            if (GetTileX() == x && GetTileY() == y)
                goto done;
            if (mWaypoints.size() != 0) {
                S32 lastY = UMFloor(mWaypoints.back().mLocation.GetY());
                S32 lastX = UMFloor(mWaypoints.back().mLocation.GetX());
                if (lastX == x && lastY == y)
                    goto done;
            }
            current->mGroupPathState = 4;
        }
        FUN_005efcf0(kStatePrepareToMove);
        mClass->FUN_0061ad41(this);
    }
done:
    FUN_005efc7c();
    FUN_005efc8e();
}

void EEComplexUnit::FUN_005ee3d2()
{
    GE3DPoint location;
    EEWaypoint last;
    EEUnitGoal *goal = mCurrentGoal;
    if (mWaypoints.size() > 0 && goal != NULL) {
        switch (goal->mKind) {
        case kGoalLocation:
        case kGoalAttackUnit:
        case kGoalBuildRepair:
        case kGoalGather:
        case kGoalLoadTransport:
        case kGoalLoadGarrison:
            goal->FUN_0060aaf0(location);
            last = mWaypoints.back();
            if (UMFloor(last.mLocation.GetX()) == UMFloor(location.GetX())
                && UMFloor(last.mLocation.GetY()) == UMFloor(location.GetY())) {
                mWaypoints.pop_back();
                FUN_005e8bac(location, false);
            }
        }
    }
}

void EEComplexUnit::FUN_005ee4e6(std::vector<GE3DPoint> &path, bool isExact)
{
    S32 skipped = 1;
    SPEND(2, mGoalQueues.size());
    if (path.size() > skipped) {
        if (GetTileX() == UMFloor(path.back().GetX()) && GetTileY() == UMFloor(path.back().GetY()))
            skipped = 2;
    }
    mClass->FUN_006070b8(this, &path, isExact);
    for (S32 i = path.size() - skipped; i >= 0; i--)
        FUN_005e8bac(path[i], false);
}

void EEComplexUnit::FUN_005ee5b3(std::vector<EEReplacedUnit> &units)
{
    std::vector<EEComplexUnit *> buildings;
    if (units.size() > 0) {
        U32 j;
        for (U32 i = 0; i < mGoalQueues.size(); i++) {
            for (j = 0; j < mGoalQueues[i].mGoals.size(); j++) {
                EEUnitGoal *goal = mGoalQueues[i].FUN_004fdff9(j);
                for (std::vector<EEReplacedUnit>::iterator unit = units.begin(); unit != units.end(); unit++) {
                    goal->FUN_0060b931((*unit).mFrom, (*unit).mTo, this);
                    if (mGoalQueues[i].mGoals.size() <= j || goal != mGoalQueues[i].FUN_004fdff9(j))
                        break;
                }
            }
        }
        if (mUnknown6c.size() > 0 || mUnknown1d8 != NULL) {
            for (std::vector<EEReplacedUnit>::iterator unit = units.begin(); unit != units.end(); unit++)
                FUN_005f1182((*unit).mFrom, (*unit).mTo);
        }
        EEComplexUnit *building;
        while ((building = FUN_005ede39()) != NULL)
            buildings.push_back(building);
        for (j = 0; j < buildings.size(); j++) {
            building = buildings[j];
#ifdef PORT
            for (std::vector<EEReplacedUnit>::iterator unit = units.begin(); unit != units.end(); unit++)
                if ((*unit).mFrom == building) {
                    building = (*unit).mTo;
                    break;
                }
            FUN_005e8b19(building);
#else
            for (std::vector<EEReplacedUnit>::iterator unit = units.begin(); unit != units.end(); unit++)
                FUN_005e8b19((*unit).mFrom == building ? (*unit).mTo : building);
#endif
        }
    }
}

void EEComplexUnit::FUN_005ee7d7(const GE3DPoint &location)
{
    GETransformation place(mModel.GetLocation());
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    GE3DPoint ground;
    GEVector ahead(0.0f, 1.0f, 0.0f);
    GEVector direction;
    float roll = 0.0f;
    float pitch = 0.0f;
    map->FUN_004c0201(location, ground);
    mClass->FUN_00608392(ground);
    place.SetPosition(ground);
    place.Apply(ahead, direction);
    float yaw = UMArcTan2(-direction.GetX(), direction.GetY());
    if (mClass->mField_1c8)
        pitch = map->FUN_0051216a(place);
    if (mClass->mField_1c9)
        roll = map->FUN_00512257(place);
    place.SetOrientationYPR(yaw, pitch, roll);
    mModel.SetLocation(place);
}

bool EEComplexUnit::FUN_005ee8ec(EEComplexUnit *unit)
{
    std::vector<EEComplexUnit *>::iterator found = std::find(mUnknownb4.begin(), mUnknownb4.end(), unit);
    bool is = found != mUnknownb4.end();
    if (is) {
        mUnknownb4.erase(found);
        unit->FUN_004fcad3();
    }
    return is;
}

void EEComplexUnit::FUN_005ee965(bool all)
{
    EEUnitGoal *current = mCurrentGoal;
    if (current != NULL && current->mKind == kGoalLocation && ((EEUGLocation *)current)->mIsAutoWaypoint == true) {
        EEUGLocation *location = (EEUGLocation *)current;
        do {
            if (location->mIsAutoWaypoint == true) {
            mGoalQueues[0].FUN_005f5cbb();
            location = NULL;
            EEUnitGoal *goal = FUN_005efc7c();
            if (goal->mKind == kGoalLocation)
                location = (EEUGLocation *)goal;
            if (location == NULL || all || !location->mIsAutoWaypoint) {
                if (goal->FUN_004c209f(this))
                    goal->FUN_00628690(this);
            }
            } else
                break;
        } while (location != NULL);
    }
    FUN_005efc7c();
    FUN_005efc8e();
}

#ifdef PORT
void EEComplexUnit::DropAutoWaypoints()
{
    while (mGoalQueues[0].mGoals.size() > 1) {
        EEUnitGoal *first = mGoalQueues[0].mGoals.front();
        if (first->mKind != kGoalLocation || !((EEUGLocation *)first)->mIsAutoWaypoint)
            break;
        mGoalQueues[0].FUN_005f5cbb();
    }
    FUN_005efc7c();
    FUN_005efc8e();
}
#endif

void EEComplexUnit::FUN_005ee9e3(EEComplexUnit *unit)
{
    S32 i;
    for (i = mUnknown6c.size() - 1; i >= 0; i--) {
        if (mUnknown6c[i] == unit)
            break;
    }
    if (i >= 0) {
        EEComplexUnit *gone = mUnknown6c[i];
        mClass->Slot14(this, gone);
        mUnknown6c.erase(mUnknown6c.begin() + i);
        mUnknown2a4 += gone->mClass->mField_1ac;
        if (GetPlayer() == EEWorld::DAT_00918300.GetOwnPlayer() && GetPlayer()->mSelection->FUN_005f6507(this))
            gUserInterfaceThread->FUN_00662165();
        gone->FUN_004fcad3();
        gone->mUnknown1d8->FUN_004fcad3();
        gone->mUnknown1d8 = NULL;
    }
}

void EEComplexUnit::FUN_005eeae8(S32 x, S32 y, bool isExact)
{
    GETransformation location;
    GE3DPoint from;
    S32 event = -1;
    EEUCTransport *transport = NULL;
    if (mClass->FUN_00404b37())
        transport = dynamic_cast<EEUCTransport *>(GetClass());
    for (S32 i = mUnknown6c.size() - 1; i >= 0; i--) {
        EEComplexUnit *unit = mUnknown6c[i];
        if (mClass->FUN_00404b37() && (transport == NULL || !transport->FUN_00601e40(this, unit->GetComplexUnit())))
            continue;
        if (unit->mHitPoints > 0) {
            S32 distance = transport != NULL ? URound(transport->mField_3a8) : URound(mUpgrade->mRange);
            if (FUN_0062e201(from, unit, NULL, x, y, 1, distance, isExact, true, false, false, location, NULL)) {
                FUN_005eed30(i, location);
#ifdef PORT
                if (mClass->mIndex == 787)      // the teleporter
                    EEWorld::DAT_00918300.mEffects->FUN_004fae07(unit, EEGraphicEffect::FUN_00404c83(180), NULL, false, 0, 0);
#endif
            }
        } else {
            FUN_005ee9e3(unit);
        }
    }
    if (FUN_0042e347() != 0) {
        if (transport != NULL)
            event = transport->FUN_006264e7();
        U2DPoint<S32> where;
        where.SetXY(mTileX, mTileY);
        GetPlayer()->mEvents.FUN_0055eda6(where, 2, GetPlayer(), event, false);
    }
}

void EEComplexUnit::FUN_005eec61()
{
    if (mBuildingQueue.size() > 0) {
        while (mBuildingQueue.size() > 0) {
            std::vector<EEQueuedTechnology>::iterator first = mBuildingQueue.begin();
            S32 technology = *first;
            mBuildingQueue.erase(first);
            EETechTreeNode *node = GetPlayer()->GetTechTree()->FUN_004019a1(technology);
            node->mUnknown1d = true;
            if (node->mData->mObject > 0 && IS_HERO(node->mData->mObject) && GetPlayer()->mUnknownb28 > 0)
                GetPlayer()->mUnknownb28--;
            EEPlayer *player = GetPlayer();
            player->FUN_005546f5(player->GetTechTree()->FUN_004019a1(technology),
                                      mClass->GetIndex(), 1.0f);
        }
    }
}

EEComplexUnit *EEComplexUnit::FUN_005eed30(U32 index, const GETransformation &location)
{
    SPEND(24, mUnknown6c.size());
    EEComplexUnit *unit = mUnknown6c[index];
    if (unit->mHitPoints > 0) {
        mClass->Slot1c(this, unit);
        unit->FUN_005f043b(location, true);
        if (unit->mUnknown1cc == NULL) {
            if (unit->mTileX != -10000)
                EEWorld::DAT_00918300.FUN_00530896(unit);
            else
                EEWorld::DAT_00918300.FUN_00530913(unit);
        }
    }
    if (!unit->GetPlayer()->Slot74()
        && (unit->mClass->mClassType == kClassLandCitizen || unit->mClass->mClassType == kClassNavalCitizen)) {
        unit->mUnknown1d8->FUN_004fcad3();
        unit->mUnknown1d8 = NULL;
    }
    if (unit->mHitPoints > 0 && (unit->GetPlayer()->Slot74() || (unit->mClass->mTerrain & kUnitInAir) == 0)) {
        unit->FUN_005efcf0(kStateIdle);
        unit->mClass->FUN_0061ad41(unit);
    }
    if (unit->GetPlayer()->Slot74()
        || (unit->mClass->mClassType != kClassLandCitizen && unit->mClass->mClassType != kClassNavalCitizen)) {
        unit->mUnknown1d8->FUN_004fcad3();
        unit->mUnknown1d8 = NULL;
    }
    mUnknown6c.erase(mUnknown6c.begin() + index);
    mUnknown2a4 += unit->mClass->mField_1ac;
    EEComplexUnit *left = unit->GetReferenceCount() > 1 ? unit : NULL;
    if (GetPlayer() == EEWorld::DAT_00918300.GetOwnPlayer() && GetPlayer()->mSelection->FUN_005f6507(this))
        gUserInterfaceThread->FUN_00662165();
    unit->FUN_004fcad3();
    return left;
}

#ifdef PORT
void EEComplexUnit::StartReload(S32 time)
{
    const U32 kReloadRow = 87;                      // dbworld: the least and the most of it

    if (IsConquest())
        time = Round(gPhysicsThread->FUN_005531a8(DAT_00917bb0.GetField_0(kReloadRow), DAT_00917bb0.GetField_4(kReloadRow)) * time);
    SetReloadTime(time);
}
#endif

bool EEComplexUnit::FUN_005eeeb8(EEComplexUnit *unit)
{
    GETransformation location;
    GE3DPoint from;
    EEUnitSet *set = DAT_00917570.GetSet(kUnitSet99);
    bool is = false;
    EEUCTransport *transport = NULL;
    if (mClass->FUN_00404b37())
        transport = dynamic_cast<EEUCTransport *>(GetClass());
    S32 i;
    for (i = mUnknown6c.size() - 1; i >= 0; i--) {
        if (mUnknown6c[i] == unit)
            break;
    }
    if (i >= 0) {
        if (mClass->FUN_00404b37() && (transport == NULL || !transport->FUN_00601e40(this, unit)))
            return is;
        if (unit->mHitPoints > 0) {
            S32 distance = transport != NULL ? URound(transport->mField_3a8) : URound(mUpgrade->mRange);
            bool overWater = transport != NULL ? (transport->mTerrain & kUnitOnWater) != 0 : false;
            S32 size = mClass->mField_194;
            S32 x = mTileX;
            S32 y = mTileY;
            if (!FUN_0062e201(from, unit, NULL, x, y, size, distance, set->FUN_0052bfa4(mClass->mIndex), true, false,
                              overWater, location, NULL))
                return is;
            FUN_005eed30(i, location);
        } else {
            FUN_005ee9e3(unit);
        }
        is = true;
    }
    return is;
}

EEComplexUnit *EEComplexUnit::FUN_005ef068(U32 unitID, const GETransformation &location)
{
    EEComplexUnit *unit = NULL;
    const std::vector<EEComplexUnit *> &units = mUnknown6c;
    U32 count = FUN_0042e347();
    for (U32 i = 0; i < count; i++) {
        if (unitID == units[i]->GetUnitID()) {
            unit = FUN_005eed30(i, location);
            break;
        }
    }
    return unit;
}

void EEComplexUnit::FUN_005ef0ad(EEComplexUnit *unit)
{
    UListNode<EEComplexUnit *> *node = mUnknownc4.Find(unit);
    if (node != NULL) {
        mUnknownc4.Remove(node);
        unit->FUN_004fcad3();
    }
}

void EEComplexUnit::FUN_005ef0e4(S32 x, S32 y)
{
    bool isOwn;
    S32 k;
    S32 j;
    EEPlayer *player = GetPlayer();
    GETerrainMesh *mesh = &EEWorld::DAT_00918300.GetMap()->mTerrainMesh;
    if (kSight > 0.0f && player != NULL && x != kOffTheMap && player->mUnknown466 && DAT_008b0fa8) {
        float middleX = (KEPT)x;
        float middleY = (KEPT)y;
        FUN_005ec443(middleX, middleY);
        if (!mClass->Slot54() || !FUN_005f3487()) {
            if (mHitPoints > 0 && mUnknown340) {
                FUN_005f896f(middleX, middleY, kSight, player);
                if (mClass->Slot54() == true) {
                    for (U32 i = 0; i < player->mUnknown824.size(); i++) {
                        isOwn = EEWorld::DAT_00918300.GetOwnPlayer() == player->mUnknown824[i]
                            && EEWorld::DAT_00918300.GetOwnPlayer()->mUnknownb3f
                            && player->mUnknown824[i]->mUnknownb3f;
                        if (mClass->mField_194 <= 1) {
                            EEPlayer *&seer = player->mUnknown824[i];
                            RTSTile *tile = EEWorld::DAT_00918300.GetMap()->FUN_004039ac(x, y);
#ifdef PORT
                            if (tile == NULL)
                                continue;
#endif
                            tile->FUN_00519e26(seer);
                            if (isOwn) {
                                DAT_009428a8->FUN_005141e9(x, y);
                                mesh->DereferenceTile(x, y);
                            }
                        } else {
                            for (j = x; j < x + mClass->mField_194; j++) {
                                for (k = y; k < y + mClass->mField_194; k++) {
                                    EEPlayer *&seer = player->mUnknown824[i];
                                    RTSTile *tile = EEWorld::DAT_00918300.GetMap()->FUN_004039ac(j, k);
#ifdef PORT
                                    if (tile == NULL)
                                        continue;
#endif
                                    tile->FUN_00519e26(seer);
                                    if (isOwn) {
                                        DAT_009428a8->FUN_005141e9(j, k);
                                        mesh->DereferenceTile(j, k);
                                    }
                                }
                            }
                        }
                    }
                    if (mClass->mField_34c == 3)
                        EEWorld::DAT_00918300.GetMap()->FUN_00511b5b(player, middleX, middleY,
                                                                     DAT_00917bb0.GetField_0(kWorldSightRow), false);
                }
            } else {
                isOwn = EEWorld::DAT_00918300.GetOwnPlayer() == player
                    || (EEWorld::DAT_00918300.GetOwnPlayer()->FUN_00513b62(player)
                        && EEWorld::DAT_00918300.GetOwnPlayer()->mUnknownb3f && player->mUnknownb3f);
                if (mClass->mField_194 <= 1) {
#ifdef PORT
                    if (EEWorld::DAT_00918300.GetMap()->GetTile(x, y) != NULL)
#endif
                    player->FUN_00555ef7(EEWorld::DAT_00918300.GetMap()->GetTile(x, y));
                    if (isOwn) {
                        DAT_009428a8->FUN_005141e9(x, y);
                        mesh->DereferenceTile(x, y);
                    }
                } else {
                    for (j = x; j < x + mClass->mField_194; j++) {
                        for (k = y; k < y + mClass->mField_194; k++) {
#ifdef PORT
                            if (EEWorld::DAT_00918300.GetMap()->GetTile(j, k) == NULL)
                                continue;
#endif
                            player->FUN_00555ef7(EEWorld::DAT_00918300.GetMap()->GetTile(j, k));
                            if (isOwn) {
                                DAT_009428a8->FUN_005141e9(j, k);
                                mesh->DereferenceTile(j, k);
                            }
                        }
                    }
                }
            }
            if (FUN_0040dce7() != NULL && FUN_0040dce7()->mData->mKind == 4) {
                for (U32 i = 1; i < EEWorld::DAT_00918300.mPlayerCount; i++) {
                    EEPlayer *other = EEWorld::DAT_00918300.GetPlayer(i);
                    if (other != NULL) {
                        isOwn = other == EEWorld::DAT_00918300.GetOwnPlayer();
                        for (j = x; j < x + mClass->mField_194; j++) {
                            for (k = y; k < y + mClass->mField_194; k++) {
#ifdef PORT
                                if (EEWorld::DAT_00918300.GetMap()->GetTile(j, k) == NULL)
                                    continue;
#endif
                                other->FUN_00555ef7(EEWorld::DAT_00918300.GetMap()->GetTile(j, k));
                                if (isOwn) {
                                    DAT_009428a8->FUN_005141e9(j, k);
                                    mesh->DereferenceTile(j, k);
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}

void EEComplexUnit::FUN_005ef6a7()
{
    if (mUnknown25c != kNoTechnology) {
        EETechTreeNode *node = GetPlayer()->GetTechTree()->FUN_004019a1(mUnknown25c);
        node->mUnknown1d = true;
        if (node->mData->mObject > 0 && IS_HERO(node->mData->mObject) && GetPlayer()->mUnknownb28 > 0)
            GetPlayer()->mUnknownb28--;
        GetPlayer()->FUN_005546f5(node, mClass->mIndex, 1.0f);
        FUN_005f077c(kNoTechnology);
        if (mUnknown27c != 0)
            mUnknown27c = 0;
    }
}

void EEComplexUnit::FUN_005ef738(S32 technology, bool all)
{
    std::vector<EEQueuedTechnology> others;
    bool goesOn = true;
    bool isFound = false;
    if (mBuildingQueue.size() > 0) {
        while (mBuildingQueue.size() > 0) {
            std::vector<EEQueuedTechnology>::iterator first = mBuildingQueue.begin();
            S32 queued = *first;
            mBuildingQueue.erase(first);
            if (FUN_0062c665(queued, technology) && goesOn) {
                EETechTreeNode *node = GetPlayer()->GetTechTree()->FUN_004019a1(queued);
                node->mUnknown1d = true;
                goesOn = all;
                isFound = true;
                if (node->mData->mObject > 0 && IS_HERO(node->mData->mObject) && GetPlayer()->mUnknownb28 > 0)
                    GetPlayer()->mUnknownb28--;
                U32 index = mClass->mIndex;
                EEPlayer *player = GetPlayer();
                player->FUN_005546f5(player->GetTechTree()->FUN_004019a1(queued), index, 1.0f);
            } else {
                others.push_back(queued);
            }
        }
        mBuildingQueue = others;
        if (isFound && !all)
            return;
    }
    if (mClass->Slot54() && FUN_0062c665(mUnknown25c, technology))
        FUN_005ef6a7();
}

void EEComplexUnit::FUN_005ef8a8()
{
    FUN_00616b0c(mUnknown124);
    FUN_005e9770();
    FUN_005331a9();
    for (EEComplexUnit *part = this; part != NULL; part = part->mUnknown1d0) {
        GetPlayer()->FUN_00559e80(part);
        for (U32 i = 1; i < EEWorld::DAT_00918300.mPlayerCount; i++) {
            EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(i);
            if (player->mUnknown9d8 == part)
                player->FUN_0055bb9f(NULL, true);
            if (player->mUnknown9dc == part)
                player->FUN_0055bb7c(NULL);
        }
        part->FUN_00616b0c(part->mUnknown124);
        const KEPT x = DAT_0082c730;
        part->FUN_005f033a(GE3DPoint(x, x, part->mModel.GetLocation().GetZ()), true);
        EEWorld::DAT_00918300.FUN_00530913(part);
    }
    if (mCurrentGoal != NULL
        && (mCurrentGoal->mKind != kGoalCastCalamity
            || dynamic_cast<EEUGCastCalamity *>(GetCurrentGoal())->mCalamityType != kTechnology1916)) {
        FUN_005efcf0(kStateIdle);
        mClass->FUN_0061ad41(this);
    }
    FUN_0054a55b(0.0f);
    FUN_005e9641();
    FUN_005e974d();
#ifdef PORT
    EndBeam(this);
#endif
}

void EEComplexUnit::FUN_005ef9e0(S32 x, S32 y)
{
    EEUnit *waypoint = FUN_005ec0b8(x, y);
    if (waypoint != NULL)
        waypoint->GetPlayer()->FUN_0055fd76(waypoint, false);
}

static inline S32 FirstOf(std::vector<EEQueuedTechnology> &technologies)
{
    return *technologies.begin();
}

void EEComplexUnit::FUN_005ef9ff()
{
    float factor = 1.0f;
    do {
        EEPlayer *player = GetPlayer();
        if (mUnknown340 != true)
            return;
        S32 technology = FirstOf(mBuildingQueue);
        EETechTreeNode *node = GetPlayer()->GetTechTree()->FUN_004019a1(technology);
        if (node->FUN_005be746() == true) {
            bool can = player->FUN_0055574d(technology, mClass->GetIndex(), 1, 0, 2, 0);
            if (!can)
                return;
            if (node->mData->mMakesObject) {
                S32 object = node->mData->mObject;
                EEUnitClass *unitClass = EEUnitClass::FUN_005e7c16(object);
                factor = player->GetUpgrade(object)->mUnknown94;
#ifdef PORT
                if (!unitClass->HoldsPlanes() && unitClass->mField_344 != 0) {
#else
                if (!IsShipClass(unitClass->mClassType) && unitClass->mField_344 != 0) {
#endif
                    EEAirTrafficControl *control = GetPlayer()->mAirTrafficControls[unitClass->mField_344 - 1];
                    can = control->mUnknown18 - control->mUnknown1c >= unitClass->mField_1ac;
                }
            }
            if (!can)
                return;
            if (node->mData->mMakesObject == true && EEUnitClass::FUN_005e7c16(node->mData->mObject)->mIndex == kUnit32
                && gPhysicsThread->mRandom.Generate() >= 0.5f) {
                EEUnitClass *other = EEUnitClass::FUN_005e7c16(kUnit480);
                if (other != NULL && GetPlayer()->GetTechTree()->FUN_004019a1(other->GetTech()) != NULL
                    && GetPlayer()->GetTechTree()->FUN_004019a1(other->GetTech())->FUN_005be746())
                    technology = other->mTech;
            }
            FUN_005f077c(technology);
            if (!GetPlayer()->mUnknownb41)
                mUnknown27c = URound(node->FUN_005be76b() * factor);
            else
                mUnknown27c = 1;
#ifdef PORT
            if ((mBuildingQueue.front().mMark & kQueuedInHurry) && node->mData->mMakesObject)
                mUnknown27c = GetPlayer()->mUnknownb41 ? 1 : 2;
#endif
            if (node->mData->mObject <= 0)
                gUserInterfaceThread->FUN_00661fd4();
            mBuildingQueue.erase(mBuildingQueue.begin());
            return;
        }
        while (!node->FUN_005be746()) {
            mBuildingQueue.erase(mBuildingQueue.begin());
            if (mBuildingQueue.empty())
                break;
            if (node->mData->mObject <= 0)
                gUserInterfaceThread->FUN_00661fd4();
            GetPlayer()->FUN_005546f5(node, mClass->mIndex, 1.0f);
            node = GetPlayer()->GetTechTree()->FUN_004019a1(mBuildingQueue.front());
        }
    } while (mBuildingQueue.size() > 0);
}

#ifdef PORT
// The Art of Conquest's: others than priests have power, too. aoc:00639ac7
void EEComplexUnit::RechargePower()
{
    const S32 kPowerTime = 5000;

    if (mUpgrade->GetField_38c() <= 0 || EEWorld::DAT_00918300.mUnknownba0 || (mClass->Slot54() && !mUnknown340))
        return;
    S32 left = mUnknown2cc - gPhysicsThread->mTickMilliseconds;
    if (left <= 0) {
        S32 power = mPower + mUpgrade->GetField_38c();
        S32 most = mUpgrade->GetPower();
        SetPower(power < most ? power : most);
        left = kPowerTime;
    }
    SetUnknown2cc(left);
}
#endif

EEUnitGoal *EEComplexUnit::FUN_005efc7c()
{
    return mCurrentGoal = FUN_005e154f(0);
}

void EEComplexUnit::FUN_005efc8e()
{
    EEUnitGoal *first = NULL;
    std::deque<EEUnitGoal *> &goals = mGoalQueues[0].mGoals;
    U32 count = goals.size();
    for (U32 i = 0; i < count; i++) {
        EEUnitGoal *goal = goals[i];
        if (goal->mKind != kGoalLocation || !((EEUGLocation *)goal)->mIsAutoWaypoint) {
            first = goal;
            break;
        }
    }
    mUnknown1ec = first;
}

void EEComplexUnit::FUN_005efcf0(S32 state)
{
    if (mAction != NULL && !mClass->Slot54()) {
        U32 current = GetState();
        if (current >= kStateDying && current <= kStateKill
            && ((U32)state < kStateDying || (U32)state > kStateKill)) {
            EEUnitAction::FUN_00619a3a(state);
            EEUnitAction::FUN_00619a3a(GetState());
            return;
        }
    }
#ifdef PORT
    CamouflageChanges(this, state);
#endif
    mAction = mClass->FUN_00622017(state);
}

void EEComplexUnit::FUN_005efd6d(U32 animation, S32 frame, bool isQuiet)
{
    GE3DPoint location;
    float volume;
    float pan;
    float pitch;
    EEGraphicObject *graphic = FUN_006178fb();
    FUN_00616b0c(location);
    S32 shown = frame == -1 ? graphic->mFirstFrames[animation] : frame;
    if ((mAnimation == 13 && animation == 13) || (mAnimation == 2 && animation == 2))
        return;
    mAnimation = animation;
    if (!mUnknown345) {
        mModel.SetModel(graphic->mModels[animation]);
        mModel.SetFrame(shown);
    }
    mUnknown2fc = 0;
    mUnknown337 = isQuiet;
    U32 next;
    if (shown == graphic->mLastFrames[animation])
        next = graphic->mFirstFrames[animation];
    else
        next = shown + 1;
    if (mUnknown308 != next)
        mUnknown308 = next;
    SESMInstanceNode *node = mUnknown258;
    if (node != NULL) {
        gSoundManager->Stop(node, !gSoundManager->GetIsLooping(node));
        FUN_005f34c1();
    }
    if (!isQuiet) {
        EESoundObject *sound;
        if (mModel.GetFrame() == graphic->mField_90[animation])
            sound = graphic->mSounds[animation];
        else if (mModel.GetFrame() == graphic->mField_94[animation])
            sound = graphic->mOtherSounds[animation];
        else
            return;
        if (sound != NULL) {
            mClass->FUN_0061e737(this, sound, &volume, &pan, &pitch);
            FUN_005f3542(gSoundManager->PlayAndReturnReferencedNode(sound->GetSound(), volume, pan, pitch,
                                                                    sound->IsLooping(), (char *)(const char *)mClass->mName));
            if (mUnknown258 != NULL)
                mUnknown258->Dereference();
        }
    }
}

void EEComplexUnit::FUN_005eff14(EEUnit *unit)
{
    if (mUnknown1fc != NULL)
        mUnknown1fc->FUN_004fcad3();
    mUnknown1fc = unit;
    if (mUnknown1fc != NULL)
        mUnknown1fc->Reference();
}

void EEComplexUnit::FUN_005eff37(EEUnit *unit)
{
    LetGo(mUnknown20c);
    if (unit != NULL) {
        mUnknown20c = unit;
        mUnknown20c->Reference();
    }
}

void EEComplexUnit::FUN_005eff65(bool isBuilt, bool isInWorld, bool isPreloading)
{
    EEComplexUnit *part = this;
    do {
        EEPlayer *player = dynamic_cast<EEPlayer *>(part->mPlayer);
        if (isBuilt && !part->mUnknown340) {
            if (part->mClass->Slot54() && isInWorld)
                part->FUN_005ef0e4(part->mTileX, part->mTileY);
            part->mUnknown340 = isBuilt;
            if (isInWorld)
                part->FUN_005ea210(part->mTileX, part->mTileY);
            if (player != NULL) {
                if (part->mClass->mField_344 != 0)
                    player->mAirTrafficControls[part->mClass->mField_344 - 1]->FUN_005428b2(part);
                player->FUN_00555ce7(part);
                if (part->mClass->mIndex == kUnit698 || part->mClass->mIndex == kUnit52)
                    DAT_0091984c->ProcessLocalUserInput(new EEMReplantFarms(part->mUnitID), 0xff);
            }
            if (isPreloading == true)
                part->GetPlayer()->FUN_00558c93(part->mClass->mIndex);
        } else {
            part->mUnknown340 = isBuilt;
        }
        if (isBuilt)
            part->mUnknown338 = true;
        part = part->mUnknown1d0;
    } while (part != NULL);
}

void EEComplexUnit::FUN_005f007a(EEUnit *unit)
{
    if (mUnknown1f8 != NULL) {
        EEWorld::DAT_00918300.FUN_0052e0aa(mUnknown1f8);
        if (mUnknown1f8->mIsValid && mAction != NULL && mAction->mState != kStateWaitForOpenPosition) {
            EEComplexUnit *waiting = FUN_00630e9c(mUnknown1f8);
            if (waiting != NULL) {
                waiting->FUN_005efcf0(kStateMoveToResource);
                waiting->mClass->FUN_0061ad41(waiting);
            }
        }
        mUnknown1f8->FUN_004fcad3();
        mUnknown1f8 = NULL;
    }
    if (unit != NULL) {
        mUnknown1f8 = unit;
        mUnknown1f8->Reference();
        EEWorld::DAT_00918300.FUN_0052e772(mUnknown1f8);
    }
}

void EEComplexUnit::FUN_005f010d(GEModel *model)
{
    mModel.SetModel(model);
    mModel.SetScale((KEPT)mClass->mField_194);
}

void EEComplexUnit::FUN_005f0133(float growth)
{
    if (growth != 1.0f || mGrowthRate != 1.0f) {
        mGrowthRate = growth;
        if (growth >= 1.0f) {
            mModel.SetScale(mUpgrade->mField_e8);
            mUnknown244 = mClass->GetInnerCollisionSphere();
        } else {
            mModel.SetScale(mUpgrade->GetField_e8() * growth);
            if (mClass->mInnerCollisionSphere > 0.0f) {
                mUnknown244 = mClass->mInnerCollisionSphere * mGrowthRate;
                if (mUnknown244 < 0.05f)
                    mUnknown244 = 0.05f;
            }
        }
    }
}

#ifdef PORT
void EEComplexUnit::FUN_005f01cf(bool value, U32 reason)
#else
void EEComplexUnit::FUN_005f01cf(bool value)
#endif
{
    if (mUnknown33b != value) {
        S32 traffic = mClass->mField_344;
        mUnknown33b = value;
#ifdef PORT
        mConquest358 = reason;
        if (IsHacked(this)) {
            SetUnknown33d(true);                // it's tinted
            FUN_004ad296(GEColor(0.2f, 0.2f, 1.0f));
        } else if (!value && !IsFanatic(this))
            SetUnknown33d(false);
#endif
        if (traffic != 0 && HasPlanes(mClass)) {
            if (value)
                GetPlayer()->mAirTrafficControls[traffic - 1]->FUN_00543a92(this);
            else
                GetPlayer()->mAirTrafficControls[traffic - 1]->FUN_005428b2(this);
        }
    }
}

void EEComplexUnit::FUN_005f0224(EEUnit *unit)
{
    LetGo(mUnknown1f4);
    if (unit != NULL) {
        mUnknown1f4 = unit;
        mUnknown1f4->Reference();
    }
}

void EEComplexUnit::FUN_005f0252(float x, float y, bool isInWorld)
{
    RTSTile *tile = mTile;
    S32 tileX = UMFloor(x);
    S32 tileY = UMFloor(y);
    bool isElsewhere = mUnknown2d8 != 0 && (tileX != mTileX || tileY != mTileY);
    FUN_00616f9d(tileX, tileY, isInWorld);
    mModel.SetLocationXY(x, y);
    if (isElsewhere) {
        FUN_005e960d();
        FUN_005e8f0e();
    }
    if (tile != mTile && mWaypoints.size() != 0 && (mClass->mTerrain & kUnitInAir)) {
        GE3DPoint location;
        FUN_005ec69d(location);
        KEPT altitude = mClass->FUN_00605655(this, location);
        if (altitude != mCruiseAltitude)
            mCruiseAltitude = altitude;
    }
}

void EEComplexUnit::FUN_005f033a(const GE3DPoint &location, bool isInWorld)
{
    RTSTile *tile = mTile;
    S32 tileX = UMFloor(location.GetX());
    S32 tileY = UMFloor(location.GetY());
    bool isElsewhere = mUnknown2d8 != 0 && (tileX != mTileX || tileY != mTileY);
    FUN_00616f9d(tileX, tileY, isInWorld);
    mModel.SetLocationXYZ(location);
    if (isElsewhere) {
        FUN_005e960d();
        FUN_005e8f0e();
    }
    if (tile != mTile && mWaypoints.size() != 0 && (mClass->mTerrain & kUnitInAir)) {
        GE3DPoint next;
        FUN_005ec69d(next);
        KEPT altitude = mClass->FUN_00605655(this, next);
        if (altitude != mCruiseAltitude)
            mCruiseAltitude = altitude;
    }
}

void EEComplexUnit::FUN_005f043b(const GETransformation &transformation, bool isInWorld)
{
    RTSTile *tile = mTile;
    S32 tileX = UMFloor(transformation.GetX());
    S32 tileY = UMFloor(transformation.GetY());
    bool isElsewhere = mUnknown2d8 != 0 && (tileX != mTileX || tileY != mTileY);
    FUN_00616f9d(tileX, tileY, isInWorld);
    mModel.SetLocation(transformation);
    if (isElsewhere) {
        FUN_005e960d();
        FUN_005e8f0e();
    }
    if (tile != mTile && mWaypoints.size() != 0 && (mClass->mTerrain & kUnitInAir)) {
        GE3DPoint location;
        FUN_005ec69d(location);
        KEPT altitude = mClass->FUN_00605655(this, location);
        if (altitude != mCruiseAltitude)
            mCruiseAltitude = altitude;
    }
}

void EEComplexUnit::FUN_005f0533(EEComplexUnit *unit)
{
    if (mUnknown1cc != NULL) {
        if (mUnknown1cc->mUnknown1d0 != NULL)
            mUnknown1cc->mUnknown1d0->FUN_004fcad3();
        mUnknown1cc->mUnknown1d0 = NULL;
        mUnknown1cc->FUN_004fcad3();
    }
    mUnknown1cc = unit;
    if (unit != NULL) {
        unit->Reference();
        mUnknown1cc->mUnknown1d0 = this;
        mUnknown1cc->mUnknown1d0->Reference();
    }
}

void EEComplexUnit::FUN_005f0599(EEPPatrolGroup *group)
{
    if (mUnknown1c4 != NULL)
        mUnknown1c4->Dereference();
    mUnknown1c4 = group;
    if (mUnknown1c4 != NULL)
        mUnknown1c4->Reference();
}

void EEComplexUnit::FUN_005f05bd(EEUnitGoal *goal, bool isBefore, U32 queue)
{
    SPEND(5, mGoalQueues.size());
    if (mGoalQueues.size() > queue) {
        if (mGoalQueues[queue].mGoals.size() > 0) {
            if (isBefore) {
                EEUnitGoal *first = mGoalQueues[queue].FUN_005f3434();
#ifdef PORT                                     // one that was made in this tick has none yet
                if (mAction != NULL)
#endif
                first->mUnknown8 = mAction->mState;
                first->FUN_004c2085(0);
            } else {
                if (queue < 1)
                    mUnknown1ec = NULL;
                for (;;) {
                    EEUGLocation *location = dynamic_cast<EEUGLocation *>(FUN_005e154f(queue));
                    if (location == NULL || !location->mIsAutoWaypoint)
                        break;
                    mGoalQueues[queue].FUN_005f5cbb();
                }
                if (mGoalQueues[queue].mGoals.size() > 0)
                    mGoalQueues[queue].FUN_005f5cbb();
            }
        }
        mGoalQueues[queue].AddFirst(goal);
        if (mUnknown342)
            mUnknown342 = false;
        if (queue == 0) {
            if (goal->mKind != kGoalLocation || !((EEUGLocation *)goal)->mIsAutoWaypoint)
                mUnknown1ec = goal;
            mCurrentGoal = goal;
        }
    }
}

void EEComplexUnit::FUN_005f0755(EEComplexUnit *unit)
{
    if (mUnknown1d4 != NULL)
        mUnknown1d4->FUN_004fcad3();
    if (unit != NULL)
        unit->Reference();
    mUnknown1d4 = unit;
}

void EEComplexUnit::FUN_005f077c(S32 technology)
{
    if (mUnknown25c != kNoTechnology) {
        EETechTreeNode *node = GetPlayer()->GetTechTree()->FUN_004019a1(mUnknown25c);
        if (node != NULL && node->mData->mObject > 0 && IS_HERO(node->mData->mObject)
            && GetPlayer()->mUnknownb28 > 0)
            GetPlayer()->mUnknownb28--;
        if (!EEWorld::DAT_00918300.mUnknownb99) {
            gDataPreLoadingThread->FUN_004ceed9(GetPlayer()->mPlayerNumber, mUnknown25c);
        } else {
            EEPlayer *player = GetPlayer();
            player->GetTechTree()->FUN_004019a1(mUnknown25c)->FUN_005bf592(player);
        }
    }
    mUnknown25c = technology;
    if (technology != kNoTechnology)
        gDataPreLoadingThread->FUN_004ceea3(GetPlayer()->mPlayerNumber, technology);
}

bool EEComplexUnit::FUN_005f0844()
{
    bool is;
    EEUGLocation *goal = dynamic_cast<EEUGLocation *>(GetCurrentGoal());
    if (goal == NULL || !goal->mIsAutoWaypoint || GetGoalQueue(0).mGoals.size() <= 1
        || !DAT_00917d00.FUN_004a151c(this) || DAT_00917d00.FUN_004a14ce(this)) {
        is = false;
    } else {
        S32 count = mWaypoints.size();
        is = count <= DAT_00917d00.mUnknownc8;
        if (!is && count > 0) {
            EEAIPathSector *sector = DAT_00917bc8.FUN_004612ce(this);
            if (sector != NULL) {
                S32 y = UMFloor(mWaypoints.back().mLocation.GetY());
                S32 x = UMFloor(mWaypoints.back().mLocation.GetX());
                U2DPoint<S32> tile;
                tile.SetXY(x, y);
                EEAIPathSector *last = DAT_00917bc8.FUN_00425fd4(tile);
                if (last != NULL) {
                    S32 most;
                    if (!(GetClass()->mTerrain & kUnitOnWater)) {
                        most = DAT_00917d00.mUnknownc8 * 2;
                    } else {
                        most = DAT_00917d00.mUnknownc8;
                        if (mUnknown2dc != 0)
                            most = UMCeil(mUnknown2dc / DAT_00831484 * most);
                    }
                    if ((S32)mWaypoints.size() <= most
                        && sector->mPlace.DistanceToSquared(last->mPlace) < 2)
                        is = true;
                }
            }
        }
    }
    return is;
}

void EEComplexUnit::FUN_005f09bb(EEComplexUnit *unit, EEComplexUnit *other)
{
    std::vector<EEComplexUnit *>::iterator found = std::find(mUnknown6c.begin(), mUnknown6c.end(), unit);
    S32 places = other->mClass->mField_1ac;
    if (found != mUnknown6c.end()) {
        EEComplexUnit *old = *found;
        mUnknown2a4 += old->mClass->mField_1ac;
        old->FUN_004fcad3();
        old->mUnknown1d8->FUN_004fcad3();
        old->mUnknown1d8 = NULL;
        *found = other;
        mUnknown2a4 -= places;
        mUnknown2a4 = mUnknown2a4 > 0 ? mUnknown2a4 : 0;
        other->Reference();
        if (other->mUnknown1d8 != this) {
            other->mUnknown1d8 = this;
            Reference();
        }
    }
}

void EEComplexUnit::FUN_005f0a7b(GE3DPoint location)
{
    GETransformation transformation(mModel.GetLocation());
    KEPT dy = location.GetY() - transformation.GetY();
    KEPT dx = location.GetX() - transformation.GetX();
    KEPT yaw = UMArcTan2(-dx, dy);
    transformation.SetOrientationYPR(GEOrientation(yaw, 0.0f, 0.0f));
    FUN_005f043b(transformation, true);
}

void EEComplexUnit::FUN_005f0ade(S32 x, S32 y, S32 size)
{
    GETransformation transformation(mModel.GetLocation());
    float half = size * 0.5f;
    S32 middleX = UMFloor(x + half);
    S32 middleY = UMFloor(y + half);
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    KEPT atX = map->GetMiddle(middleX);
    KEPT atY = map->GetMiddle(middleY);
    KEPT dy = atY - transformation.GetY();
    KEPT dx = atX - transformation.GetX();
    KEPT yaw = UMArcTan2(-dx, dy);
    transformation.SetOrientationYPR(GEOrientation(yaw, 0.0f, 0.0f));
    FUN_005f043b(transformation, true);
}

void EEComplexUnit::FUN_005f0b9c(EEUnit *unit)
{
    GE3DPoint location;
    GE3DPoint offset;
    if (unit->GetClass()->mField_194 > 1) {
        FUN_005f0ade(unit->mTileX, unit->mTileY, unit->GetClass()->mField_194);
    } else {
        if (unit->mComplexUnit != NULL && unit->FUN_006178fb()->mModel != NULL) {
            offset = unit->FUN_006178fb()->mLastAttackPoint;
            KEPT scale = unit->mComplexUnit->mModel.GetScale();
            offset.SetX(offset.GetX() * scale);
            offset.SetY(offset.GetY() * scale);
            unit->mComplexUnit->mModel.GetLocation().Apply(offset, location);
        } else {
            unit->FUN_00616b0c(location);
        }
        FUN_005f0a7b(location);
    }
}

static inline bool IsCarrier(EEUnitClass *unitClass)
{
    return unitClass->mIndex == kUnitEnterpriseCarrier || unitClass->mIndex == kUnitNexusCarrier;
}

void EEComplexUnit::FUN_005f0c73()
{
    FUN_005e95d2();
    FUN_005e9664(0);
    FUN_005eae25(0);
#ifdef PORT
    if (mClass->HoldsPlanes())
#else
    if (mClass->mIndex == kUnitAirport || IsCarrier(mClass))
#endif
        GetPlayer()->mAirTrafficControls[mClass->mField_344 - 1]->FUN_00542bc2(this, 0);
    if (!IsPlaneClass(mClass->mClassType))
        FUN_005efcf0(kStateIdle);
    else
        FUN_005efcf0(kStateCircle);
    mClass->FUN_0061ad41(this);
}

bool EEComplexUnit::FUN_005f0ce8(EEUnit *target)
{
#ifdef PORT
    float range = IsPilum(this) ? mClass->mField_39c : mUpgrade->mRange;
#else
    float range = mUpgrade->mRange;
#endif
    bool is = false;
    if (range != 0.0f && target->mHitPoints > 0) {
#ifdef PORT
        EEUGAttackUnit *goal = IsCrusader(mClass) ? dynamic_cast<EEUGAttackUnit *>(mCurrentGoal) : NULL;
        if (goal != NULL && goal->mConquest40)
            return FUN_00631444(this, target);
#endif
        if (mClass->mField_3b0 && !IS_PILUM(this)) {
            is = FUN_00631935(this, target, FUN_00633541(this, target));
        } else if (mClass->mField_dc != NULL
                   && (mClass->mField_dc->mClassType == kClassProjectile
                       || mClass->mField_dc->mClassType == kClassBomb)) {
            float reach = mUnknown244;
            float other = mUnknown244;
            if (FUN_00633541(this, target) > (reach + range) * (other + range)) {
                is = false;
            } else {
                U32 animation = mAnimation;
                ModelPoints_00570597 *mounts = FUN_006178fb()->mWeaponMounts[animation];
                U32 count = mounts != NULL ? mounts->mPoints.size() : 0;
                U32 first = mUnknown2e8;
                U32 mount = first;
                do {
                    if (mUnknown2e8 != mount)
                        mUnknown2e8 = mount;
                    is = FUN_0063189c(this, target);
                    if (count <= 1)
                        break;
                    mount = (mount + 1) % count;
                    if (is)
                        break;
                } while (mount != first);
            }
        } else {
            is = FUN_00631444(this, target);
        }
    }
    return is;
}

bool EEComplexUnit::FUN_005f0e42(S32 x, S32 y)
{
    GE3DPoint start;
    GE3DPoint from;
    float angle;
    S32 atY;
    S32 atX;
    EEUnit *between;
    bool is;
#ifdef PORT
    if (IsConquest() && !mClass->mField_3b0 && DAT_00917bc8.IsOnOtherPlanet(this, x, y))
        return false;
#endif
    if (mClass->mField_3b0) {
        is = FUN_005ecc45(x, y);
    } else if (mClass->mField_dc != NULL
               && (mClass->mField_dc->mClassType == kClassProjectile
                   || mClass->mField_dc->mClassType == kClassBomb)) {
        RTSTile *tile = EEWorld::DAT_00918300.GetMap()->GetTile(x, y);
        GE3DPoint to((KEPT)x, (KEPT)y, tile->GetHeight());
        FUN_00630a9e(this, start);
        FUN_00616b0c(from);
        is = FUN_0062cbb3(this, GetUpgrade(), from, to, angle);
        if (is && !mUpgrade->mField_219) {
            is = !FUN_00637d65(GetTileX(), GetTileY(), x, y, &between, &atX, &atY);
        }
    } else {
        float range = mUpgrade->mRange;
        is = FUN_004446ae(x, y) <= range * range;
    }
    return is;
}

#ifdef PORT
static const float kThere = 3.5f;                           // tiles: nearer to its place it stands among those that are there
static const U32 kMostTries = 5;
static const U32 kHeldUp = 3000;                            // ms without getting on, and how long it then passes
static const U32 kPassing = 4000;

bool EEComplexUnit::GetMoveOrder(EEUGLocation *&order)
{
    order = NULL;
    if (GetPlayer() == NULL || GetPlayer()->GetPlayerNumber() == 0 || mUpgrade == NULL || mUpgrade->GetSpeed() <= 0.0f
        || (mClass->mTerrain & (kUnitOnLand | kUnitOnWater)) == 0 || IsPlaneClass(mClass->GetClassType())
        || GetGoalQueue(0).mGoals.empty() || GetGoalQueue(0).mGoals.back()->mKind != kGoalLocation)
        return false;
    EEUGLocation *last = dynamic_cast<EEUGLocation *>(GetGoalQueue(0).mGoals.back());
    if (last == NULL || last->mIsAutoWaypoint)
        return false;
    order = last;
    return true;
}

void EEComplexUnit::TryAgainLater(const GE3DPoint &to, bool isForced)
{
    mTryTime = 0;
    float x = to.GetX() - GetX();
    float y = to.GetY() - GetY();
    float left = sqrtf(x * x + y * y);
    if (!IsFixed(kFixOrdersAreTakenUpAgain) || left <= kThere || mHitPoints <= 0)
        return;
    bool isSame = to.GetX() == mTryTo.GetX() && to.GetY() == mTryTo.GetY();
    mTries = isSame && left > mTryLeft - 1.0f ? mTries + 1 : 0;
    mTryTo.SetX(to.GetX());
    mTryTo.SetY(to.GetY());
    mTryLeft = left;
    mIsTryForced = isForced;
    // not all at once
    if (mTries < kMostTries)
        mTryTime = gPhysicsThread->GetTime() + 1000 * (1 + mTries) + mUnitID % 8 * 125;
}

void EEComplexUnit::TryAgain()
{
    if (mTryTime == 0)
        return;
    if (GetState() != kStateIdle || !GetGoalQueue(0).mGoals.empty() || mUnknown1d8 != NULL || mTile == NULL) {
        mTryTime = 0;
    } else if (gPhysicsThread->GetTime() >= mTryTime) {
        mTryTime = 0;
        mPassesUntil = gPhysicsThread->GetTime() + kPassing;
        FUN_005f05bd(new EEUGLocation(mTryTo, true, mIsTryForced, false, 0.0f, false, 0), false, 0);
        EnterState(kStatePrepareToMove);
    }
}

void EEComplexUnit::WatchProgress()
{
    U32 now = gPhysicsThread->GetTime();
    float x = GetX() - mHeldUpAt.GetX();
    float y = GetY() - mHeldUpAt.GetY();
    if (mWaypoints.empty() || mCurrentPhysicsAction != kPhysicsActionMove || x * x + y * y > 0.5f) {
        mHeldUpAt.SetX(GetX());
        mHeldUpAt.SetY(GetY());
        mHeldUpSince = now;
    } else if (now - mHeldUpSince >= kHeldUp) {
        mHeldUpSince = now;
        mPassesUntil = now + kPassing;
    }
}

bool EEComplexUnit::IsPassing(const EEComplexUnit *other) const
{
    U32 now = gPhysicsThread->GetTime();
    if (now >= mPassesUntil && now >= other->mPassesUntil)
        return false;
    const EEPlayer *player = (const EEPlayer *)mPlayer;
    const EEPlayer *others = (const EEPlayer *)other->mPlayer;
    return player == others || (player->mIsEnemy[others->mPlayerNumber] == 0 && others->mIsEnemy[player->mPlayerNumber] == 0);
}
#endif

void EEComplexUnit::FUN_005f0f7e()
{
#ifdef PORT
    if (IsFixed(kFixOrdersAreTakenUpAgain))
        TryAgain();
    if (IsFixed(kFixLargeUnitsPassTheirOwn))
        WatchProgress();
    EEUGLocation *order;
    bool isOnItsWay = GetState() != kStateIdle && GetMoveOrder(order);
    GE3DPoint to;
    bool isForced = false;
    if (isOnItsWay) {
        to = order->mLocation;
        isForced = order->mIsForcedMove;
    }
    Decide();
    if (isOnItsWay && GetState() == kStateIdle && GetGoalQueue(0).mGoals.empty())
        TryAgainLater(to, isForced);
}

void EEComplexUnit::Decide()
{
#endif
    S32 state;
    EEUnitAction *action;
    if (mUnknown347 && mCurrentGoal != NULL && mCurrentGoal->mKind == kGoalGather
        && !mCurrentGoal->FUN_004c207b(&state)) {
        FUN_005efcf0(state);
        mClass->FUN_0061ad41(this);
        return;
    }
    if (mAction != NULL && (mAction->mState != kStateIdle || (U32)mUnknown254 >= gPhysicsThread->mTime)) {
        S32 result = mAction->FUN_00619ff5(this, &action);
        if (result != 0) {
            if (result == 2) {
                FUN_005ee965(false);
                if (mCurrentGoal != NULL) {
                    action = NULL;
                    result = mAction->FUN_00619ff5(this, &action);
                } else {
                    FUN_005efcf0(kStateIdle);
                    mClass->FUN_0061ad41(this);
                    result = 0;
                }
            }
            if (result == 1) {
#ifdef PORT
                CamouflageChanges(this, action->mState);
#endif
                mAction = action;
                mClass->FUN_0061ad41(this);
            }
        }
        if (GetState() == kStateIdle)
            mUnknown254 = gPhysicsThread->mTime + 350;
    }
}

bool EEComplexUnit::FUN_005f1089(EEUnit *target)
{
    std::vector<U2DPoint<S32> > tiles;
    S32 y = mTileY;
    S32 x = mTileX;
    S32 targetX = target->mTileX;
    S32 targetY = target->mTileY;
    S32 size = target->mClass->mField_194;
    bool is = false;
    if (mUpgrade->mRange == 1.0f) {
        if (x == targetX && y == targetY) {
            is = true;
        } else {
            FUN_00630c3b(targetX, targetY, size, tiles);
            std::vector<U2DPoint<S32> >::iterator tile;
            for (tile = tiles.begin(); tile != tiles.end() && !is; ++tile)
                is = x == tile->GetX() && y == tile->GetY() ? true : false;
            if (!is) {
                FUN_00631425(false, targetX, targetY, size, tiles);
                for (tile = tiles.begin(); tile != tiles.end() && !is; ++tile)
                    is = x == tile->GetX() && y == tile->GetY() ? true : false;
            }
        }
    }
    return is;
}

void EEComplexUnit::FUN_005f1182(EEComplexUnit *from, EEComplexUnit *to)
{
    for (S32 i = mUnknown6c.size() - 1; i >= 0; i--) {
        if (mUnknown6c[i] == from) {
            mUnknown6c[i]->FUN_004fcad3();
            mUnknown6c[i] = to;
            to->Reference();
            if (to->mUnknown1d8 != this) {
                if (to->mUnknown1d8 != NULL)
                    to->mUnknown1d8->FUN_004fcad3();
                to->mUnknown1d8 = this;
                Reference();
            }
            break;
        }
    }
    if (mUnknown1cc == from) {
        FUN_005f0533(to);
        EEWorld::DAT_00918300.FUN_00530913(this);
    }
}

EEComplexUnit *EEComplexUnit::FUN_005f1214()
{
    EEComplexUnit *attacker = NULL;
    if (mUnknown1dc != NULL) {
        for (;;) {
            EEUGAttackUnit *attack = dynamic_cast<EEUGAttackUnit *>(mUnknown1dc->GetCurrentGoal());
            if (attack != NULL) {
                S32 y;
                S32 x;
                EEUnit *between;
                if (attack->mTargetUnit == this && mUnknown1dc->FUN_005f0ce8(this)
                    && (mClass->mShootsHigh || mUpgrade->mField_219
                        || !FUN_00637f5a(mUnknown1dc, this, &between, &x, &y)))
                    break;
            } else {
                EEUGAttackGround *ground = dynamic_cast<EEUGAttackGround *>(mUnknown1dc->GetCurrentGoal());
                if (ground != NULL) {
                    float x = ground->mLocation.GetX();
                    float y = ground->mLocation.GetY();
                    KEPT dx = mModel.GetLocation().GetX() - x;
                    KEPT hereY = mModel.GetLocation().GetY();
                    KEPT dy = hereY - y;
                    KEPT area = mUnknown1dc->mUpgrade->mAreaEffect;
                    if (dx * dx + dy * dy <= area * area)
                        break;
                }
            }
            FUN_005e7c44();
            break;
        }
        attacker = mUnknown1dc;
    }
    return attacker;
}

void EEComplexUnit::FUN_005f133d(U32 height)
{
    GE2DPoint location(mModel.GetLocation().GetX(), mModel.GetLocation().GetY());
    mUnknowne4.FUN_00664f3d(location, (KEPT)height);
}

void EEComplexUnit::FUN_006178f0(S32 x, S32 y, S32 newX, S32 newY)
{
    EEUnitClass *unitClass = mClass;
    EEUnitClassUpgrade *upgrade = mUpgrade;
    if (mPlayer != NULL && mPlayer->mUnknown466 == true && GetUpgrade()->GetLineOfSight() > 0.0f && DAT_008b0fa8) {
        if (x != kOffTheMap) {
            if (newX != kOffTheMap) {
                if (mHitPoints > 0) {
                    KEPT half = unitClass->mField_194 <= 1 ? 0.5f : unitClass->mField_194 * 0.5f;
                    FUN_005f8cc4(x + half, y + half, newX + half, newY + half,
                                 GetUpgrade()->GetLineOfSight(), GetPlayer());
                    return;
                }
                FUN_005ea210(newX, newY);
            }
            FUN_005ef0e4(x, y);
        } else {
            FUN_005ea210(newX, newY);
        }
    }
}

void EEComplexUnit::FUN_005f1463(EEGraphicObject *from, EEGraphicObject *to)
{
    U32 animation = mAnimation;
    U32 count = to->mFrameCounts[animation];
    KEPT part = (KEPT)(mModel.GetFrame() - from->mFirstFrames[animation]) / (U32)from->mFrameCounts[animation];
    if (part < 0.0f)
        part = 0.0f;
    else if (part > 1.0f)
        part = 1.0f;
    U32 frame = to->mFirstFrames[animation] + URound(count * part);
    if (frame > (U32)to->mLastFrames[animation])
        frame = to->mLastFrames[animation];
    FUN_005e7c72(frame);
    frame++;
    if (frame > (U32)to->mLastFrames[animation])
        frame = to->mFirstFrames[animation];
    if (mUnknown308 != frame)
        mUnknown308 = frame;

    U32 turretCount = to->FUN_0040dd91();
    float *turrets = new float[turretCount];
    U32 i;
    U32 j;
    U32 k;
    U32 l;
    U32 m;
    for (i = 0; i < turretCount; i++)
        turrets[i] = i < from->FUN_0040dd91() ? mUnknown204[i] : 0.0f;
    delete[] mUnknown204;
    mUnknown204 = turrets;

    U32 orbitalCount = to->FUN_00575324();
    EEOrbital **orbitals;
    if (orbitalCount == 0) {
        orbitals = NULL;
    } else {
        orbitals = new EEOrbital *[orbitalCount];
        for (j = 0; j < orbitalCount; j++) {
            orbitals[j] = new EEOrbital(*to->GetOrbital(j));
            if (j < mOrbitalCount)
                orbitals[j]->SetAngle(mOrbitals[j]->GetAngle());
        }
    }
    for (k = 0; k < mOrbitalCount; k++)
        delete mOrbitals[k];
    delete[] mOrbitals;
    mOrbitals = orbitals;
    mOrbitalCount = orbitalCount;

    U32 wheelCount = to->FUN_005f3421();
    EEWheel **wheels;
    if (wheelCount == 0) {
        wheels = NULL;
    } else {
        wheels = new EEWheel *[wheelCount];
        for (l = 0; l < wheelCount; l++) {
            wheels[l] = new EEWheel(*to->GetWheel(l));
            if (l < mWheelCount)
                wheels[l]->SetAngle(mWheels[l]->GetAngle());
        }
    }
    for (m = 0; m < mWheelCount; m++)
        delete mWheels[m];
    delete[] mWheels;
    mWheels = wheels;
    mWheelCount = wheelCount;
}

void EEComplexUnit::FUN_005f16fd(S32 technology, S32 other)
{
    if (mUnknown25c == technology) {
        FUN_005f077c(other);
        if (other == kNoTechnology && mUnknown27c != 0)
            mUnknown27c = 0;
    }
    if (mBuildingQueue.size() > 0) {
        for (S32 i = mBuildingQueue.size() - 1; i >= 0; i--) {
            if (mBuildingQueue[i] == technology) {
                if (other != kNoTechnology)
                    mBuildingQueue[i] = other;
                else
                    mBuildingQueue.erase(mBuildingQueue.begin() + i);
            }
        }
    }
}

void EEComplexUnit::FUN_005f17af()
{
    mUnknowne4.Clear();
    mUnknown2b0 = 0;
    for (S32 i = 0; i < 4; i++) {
        S32 index = i < 4 ? mUpgrade->mField_2f0[i] : 0;
        if (index > 0) {
            EEAreaEffect *effect = DAT_00917548.FUN_00663a5f(index, this);
            mUnknowne4.FUN_00664def(effect);
            effect->Dereference();
            mUnknown2b0++;
        }
    }
}

// inline in the original, where FUN_005efd6d calls it all the same: ours would be expanded there
std::deque<EEUnitGoal *> &EEComplexUnit::FUN_005f3473(U32 queue)
{
    return mGoalQueues[queue].mGoals;
}

void EEComplexUnit::FUN_005f3542(SESMInstanceNode *node)
{
    FUN_005f34c1();
    mUnknown258 = node;
    if (node != NULL)
        node->Reference();
}

// the same code as others, which the linker folds
void EEComplexUnit::FUN_005248d4()
{
}

void EEComplexUnit::FUN_00628c45(UWideString &)
{
}
