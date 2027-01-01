#define U2DPOINT_INLINE
// EECPASGUProphet: a prophet of a computer player's group.
#include "EECPASGUProphetCalamityAnalyzer.h"
#include "DbFamily.h"
#include "EEAIContinentManager.h"
#include "EECalamityClass.h"
#include "EECalamityManager.h"
#include "EECPAttackSubGroup.h"
#include "EECPAttackSubGroupUnit.h"
#include "EEPhysics.h"
#include "EEPlayer.h"
#include "EETechTree.h"
#include "EEUGAttackUnit.h"
#include "EEUGCastCalamity.h"
#include "EEUGLocation.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEUnitSet.h"
#include "EEWorld.h"
#include "UnitAIWords.h"
#include "UnitFunctions.h"
#include "../common/Spend.h"
#include "../common/Fixes.h"

#include <map>

// deletes a prophet's analyzers: how many there were
static S32 FUN_0040d26d(std::vector<EECPASGUProphetCalamityAnalyzerBase *> &analyzers)
{
    S32 count = 0;

    for (std::vector<EECPASGUProphetCalamityAnalyzerBase *>::iterator it = analyzers.begin(); it != analyzers.end(); ++it) {
        delete *it;
        count++;
    }
    analyzers.clear();
    return count;
}


EECPASGUProphet::EECPASGUProphet(EEComplexUnit *unit, EECPAttackSubGroup *group)
    : EECPAttackSubGroupUnit(unit, group)
{
    mKind = kSubGroupUnitProphet;
}

EECPASGUProphet::EECPASGUProphet(EECPAttackSubGroup *group)
    : EECPAttackSubGroupUnit(group)
{
    mKind = kSubGroupUnitProphet;
}

EECPASGUProphet::~EECPASGUProphet()
{
    FUN_0040bc0b();
}

void EECPASGUProphet::FUN_0040bc0b()
{
    FUN_0040d26d(mAnalyzers);
}

EECPASGUProphetCalamityAnalyzerBase *EECPASGUProphet::Slot84(S32 technology, U32 calamity)
{
    switch (calamity) {
    case 9:
        return new EECPASGUProphetCalamityAnalyzerVolcano(this, technology);
    case 3:
        return new EECPASGUProphetCalamityAnalyzerEarthquake(this, technology);
    case 4:
        return new EECPASGUProphetCalamityAnalyzerHurricane(this, technology);
    case 7:
        return new EECPASGUProphetCalamityAnalyzerPlague(this, technology);
    case 8:
        return new EECPASGUProphetCalamityAnalyzerFamine(this, technology);
    case 10:
        return new EECPASGUProphetCalamityAnalyzerFire(this, technology);
    case 14:
    case 20:
    case 21:
    case 22:
        return new EECPASGUProphetCalamityAnalyzerNegativeMorale(this, technology);
    }
    return NULL;
}

void EECPASGUProphet::Slot88()
{
    EECPASGUProphetCalamityAnalyzerBase *analyzer = NULL;
    EEUnitClass *unitClass = mUnit->mClass;
    EETechTree *techTree = mUnit->GetPlayer()->GetTechTree();

    mAnalyzers.clear();
    for (S32 i = unitClass->mBuildTechCount - 1; i >= 0; i--) {
        EETechTreeNode *node = techTree->FUN_004019a1(unitClass->mBuildTechs[i]);

        if (node->mData->mKind == kTechCalamity) {
            analyzer = NULL;
            analyzer = Slot84(node->GetId(), node->GetField_cc());
            if (analyzer != NULL)
                mAnalyzers.push_back(analyzer);
        }
    }
}

bool EECPASGUProphet::Slot7c(EEUGCastCalamity *goal)
{
    GE3DPoint location;
    bool isSo = false;

    if (goal == NULL)
        goal = dynamic_cast<EEUGCastCalamity *>(mUnit->GetUnknown1ec());

    EECalamityClass *calamityClass = NULL;

    if (goal != NULL) {
        EETechTreeNode *node = mUnit->GetPlayer()->GetTechTree()->FUN_004019a1(goal->GetCalamityType());

        if (node != NULL) {
            EECalamityManager::Instance()->FindCalamityClass(node->GetField_cc(), calamityClass);
            if (calamityClass != NULL) {
                goal->FUN_0060aaf0(location);
                isSo = calamityClass->FUN_004a8952(mUnit, location, (S32)location.GetX(), (S32)location.GetY(), true,
                                                   goal->GetTargetUnit()) == 0;
            }
        }
    }
    return isSo;
}

// What it casts already is kept unless the best one is 2.59 times as good. The
// loop goes through all of them, but always looks at the best one only, and if
// what it casts isn't among them it's kept, too (docs/BUGS.md).
bool EECPASGUProphet::FUN_0046286f()
{
    typedef std::multimap<float, EECPASGUProphetCalamityAnalyzerBase *, std::greater<float> > Best;

    Best best;
    float current = 0.0f;
    Best::iterator it;
    Best::iterator other;
    bool isCast = false;
    bool isCasting = false;
    S32 x = 0;
    S32 y = 0;

    if (mUnit->mPower > 0 && mUnit->mTile != NULL) {
        if (mAnalyzers.empty())
            Slot88();
        for (S32 i = mAnalyzers.size() - 1; i >= 0; i--)
            if (mAnalyzers[i]->FUN_00409d66() && mAnalyzers[i]->Slot18()) {
                mAnalyzers[i]->Slot14();
                SPEND(5, mAnalyzers.size());
                if (mAnalyzers[i]->mValue > 0.0f)
                    best.insert(std::make_pair(mAnalyzers[i]->GetValue(), mAnalyzers[i]));
            }
        if (best.size() > 0) {
            EEUGCastCalamity *goal = dynamic_cast<EEUGCastCalamity *>(mUnit->GetUnknown1ec());

            if (goal != NULL) {
                isCasting = Slot7c(goal);
                if (isCasting) {
                    x = goal->mTileX;
                    y = goal->mTileY;
                }
            }
            for (it = best.begin(); it != best.end() && !isCast; ++it) {
                EECPASGUProphetCalamityAnalyzerBase *analyzer = best.begin()->second;
#ifdef PORT
                analyzer = it->second;
#endif

                if (isCasting) {
                    if (analyzer->mTechnology == goal->GetCalamityType()) {
                        if (x == analyzer->mTile.GetX() && y == analyzer->mTile.GetY())
                            break;
                    } else {
                        for (other = best.begin(); other != best.end(); ++other)
                            if (other->second->mTechnology == goal->GetCalamityType()) {
                                current = other->first;
                                break;
                            }
                        if (current == 0.0f)
                            continue;
                        if (!(current * 2.59f < analyzer->GetValue()))
                            break;
                    }
                }
                isCast = true;
                if (EEWorld::DAT_00918300.GetMap()->FUN_0040dd00(analyzer->mTile) != NULL) {
                    goal = new EEUGCastCalamity(mUnit, analyzer->GetTarget(), analyzer->mTile.GetX(), analyzer->mTile.GetY(),
                                                analyzer->GetTechnology(), true);
                    if (!mGroup->FUN_0045cbea(mUnit, goal, false, kStatePrepareToMove))
                        delete goal;
                }
            }
        }
    }
    return isCast;
}

void EECPASGUProphet::FUN_00462981()
{
    EECPAttackSubGroupUnit::FUN_00462981();
}

void EECPASGUProphet::FUN_00463688(S32 state, U32 time)
{
    mState = state;
    switch (state) {
    case 300:
        FUN_0046286f();
        mUnknown78 = time + gPhysicsThread->FUN_005531c2(10000, 20000);
        break;
    default:
        EECPAttackSubGroupUnit::FUN_00463688(state, time);
        break;
    }
}

// It goes 4 to 12 tiles away from what it has cast the calamity on.
void EECPASGUProphet::Slot80()
{
    GE3DPoint target;
    GE3DPoint from;
    U2DPoint<S32> tile;
    GE2DPoint to;
    EEUGCastCalamity *goal = dynamic_cast<EEUGCastCalamity *>(mUnit->GetCurrentGoal());
    bool isFound = false;

    if (goal != NULL) {
        goal->FUN_0060aaf0(target);
        mUnit->FUN_00616b0c(from);

        float yaw = FUN_0062d528(target, from);
        yaw = FUN_00637b76(yaw, -20.0f, 20.0f);
        U16 area = DAT_00917bc8.FUN_00425f9f(mUnit->GetTilePoint(), 2);

        for (S32 i = 12; i >= 0 && !isFound; i--) {
            float distance = gPhysicsThread->FUN_005531a8(4.0f, 12.0f);

            to.SetX(from.GetX() + UMCos(yaw) * distance);
            to.SetY(UMSin(yaw) * distance + from.GetY());
            tile.SetXY((S32)to.GetX(), (S32)to.GetY());
            if ((U32)tile.GetX() < DAT_00917bc8.mWidth && (U32)tile.GetY() < DAT_00917bc8.mHeight)
                isFound = area == DAT_00917bc8.FUN_00425f9f(tile, 2);
        }
        if (isFound == true) {
            EEUGLocation *location = new EEUGLocation(to, true, true, false, 0.0f, false, 0);

            if (!mGroup->FUN_0045cbea(mUnit, location, false, kStatePrepareToMove))
                delete location;
        }
    }
}

bool EECPASGUProphet::FUN_0046428a(S32 condition, U32 time)
{
    bool isSo;

    switch (condition) {
    case 1:
        isSo = Slot7c(NULL);
        break;
    default:
        isSo = EECPAttackSubGroupUnit::FUN_0046428a(condition, time);
        break;
    }
    return isSo;
}

void EECPASGUProphet::FUN_004637de(U32 time)
{
    bool isDone;

    if (mAnalyzers.empty())
        Slot88();
    if (mUnit->mTileX == kOffTheMap && mState != 700)
        mState = 700;
    switch (mState) {
    case 300:
        isDone = !FUN_0046428a(3, time);
        if (isDone)
            FUN_00463688(0, time);
        if (!isDone) {
            isDone = !FUN_0046428a(1, time);
            if (!isDone)
                isDone = FUN_0046428a(6, time);
            if (isDone)
                FUN_00463688(800, time);
            if (!isDone) {
                if (FUN_0046428a(904, time))
                    FUN_00463688(905, time);
                else if (FUN_0046428a(5, time) || FUN_0046428a(6, time))
                    FUN_00463688(300, time);
            }
        }
        break;
    case 905:
        isDone = !FUN_0046428a(3, time);
        if (isDone)
            FUN_00463688(0, time);
        if (!isDone) {
            isDone = !FUN_0046428a(904, time);
            if (isDone)
                FUN_00463688(800, time);
            if (!isDone && FUN_0046428a(900, time))
                FUN_00463688(905, time);
        }
        break;
    default:
        EECPAttackSubGroupUnit::FUN_004637de(time);
        break;
    }
}

bool EECPASGUProphet::FUN_00463b0d(EECPASTargetUnit *target)
{
    bool isSo = false;

    for (S32 i = mAnalyzers.size() - 1; i >= 0 && !isSo; i--)
        if (!mAnalyzers[i]->mUnknown35) {
            EEUnitSet *set = mAnalyzers[i]->mSet;

            if (set != NULL)
                isSo = set->FUN_0052bfa4(target->mUnit->mClass->mIndex);
        }
    if (!isSo)
        isSo = EECPAttackSubGroupUnit::FUN_00463b0d(target);
    return isSo;
}

inline bool IsMadeAgainst(EEUnitClass *unitClass, U32 index) { return unitClass->FUN_00409835(index); }

// (our name) whether a class can be hurt by a kind of ammunition
#define CAN_BE_HURT(unitClass, family, ammoType) \
    ((unitClass)->FUN_00605664() && DAT_008d200c[family][ammoType] != 0.0f)

// It has nothing to cast, and an enemy that can hurt it is within six tiles, or
// the square of the distance within twice the enemy's range (docs/BUGS.md). If it can't hurt that one, that's enough; or else it
// has to be down to 40 % or to what its caution allows, and the last of the
// enemies that attack it has to be the stronger one.
// How near an enemy may come, by its range; for the square of a distance
#ifdef PORT
#define TWICE_THE_RANGE(range) \
    (IsFixed(kFixProphetsAndHeroesFleeInTime) ? ((range) + (range)) * ((range) + (range)) : (range) + (range))
#else
#define TWICE_THE_RANGE(range) (range) + (range)
#endif

bool EECPASGUProphet::Slot74()
{
    bool isSo = true;
    bool isArmed = mUnit->mUpgrade->mAttack != 0.0f;
    S32 i;

    SPEND(39, mAnalyzers.size());
    for (i = mAnalyzers.size() - 1; i >= 0; i--) {
        if (isSo != true)
            break;
        if (mAnalyzers[i]->mFoundNone)
            mAnalyzers[i]->mFoundNone = false;
        else
            isSo = !(mAnalyzers[i]->FUN_00409d66() && mAnalyzers[i]->Slot18());
    }
    if (isSo) {
        isSo = false;
        for (i = mGroup->mTargets.size() - 1; i >= 0; i--) {
            EEComplexUnit *enemy = mGroup->mTargets[i]->GetUnit();
            EEUnitClass *unitClass = mUnit->mClass;
            S32 ammoType = enemy->mClass->mAmmoType;
            S32 family = unitClass->mFamily;

            if (CAN_BE_HURT(unitClass, family, ammoType)) {
                KEPT distance = mUnit->FUN_00406d5e(enemy);

                if (distance <= 36.0f || distance <= TWICE_THE_RANGE(enemy->mUpgrade->mRange)) {
                    EEUnitClass *enemyClass = enemy->mClass;
                    S32 ownAmmoType = mUnit->mClass->mAmmoType;
                    S32 enemyFamily = enemyClass->mFamily;

                    isSo = true;
                    isArmed = CAN_BE_HURT(enemyClass, enemyFamily, ownAmmoType);
                    if (isArmed)
                        break;
                }
            }
        }
        if (isSo && isArmed) {
            KEPT share = (KEPT)mUnit->mHitPoints / mUnit->mUpgrade->mHitPoints;

            if (share > 0.4f && share > 1.0f - mUnknown60)
                isSo = false;
            else {
                float attack = mUnit->mUpgrade->mAttack;

                isSo = false;
                for (i = mGroup->mTargets.size() - 1; i >= 0; i--) {
                    EEComplexUnit *enemy = mGroup->mTargets[i]->GetUnit();
                    EEUnitClass *unitClass = mUnit->mClass;
                    S32 ammoType = enemy->mClass->mAmmoType;
                    S32 family = unitClass->mFamily;

                    if (CAN_BE_HURT(unitClass, family, ammoType)) {
                        EEUnitGoal *goal = enemy->mCurrentGoal;

                        if (goal != NULL && goal->mKind == kGoalAttackUnit
                            && ((EEUGAttackUnit *)goal)->GetTargetUnit() == mUnit)
                            isSo = IsMadeAgainst(mUnit->mClass, enemy->mClass->GetIndex()) || enemy->mUpgrade->mAttack > attack
                                || (enemy->mUpgrade->mAttack == attack && mUnit->mHitPoints < enemy->mHitPoints);
                    }
                }
            }
        }
    }
    return isSo;
}

EEComplexUnit *EECPAttackSubGroupUnit::FUN_0040986c() const
{
    return mUnit;
}
