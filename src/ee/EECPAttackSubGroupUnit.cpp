#define U2DPOINT_INLINE
#include "EECPAttackSubGroupUnit.h"
#include "../lle/FSFile.h"
#include "DbAIUnitTargeting.h"
#include "DbFamily.h"
#include "EEAEManager.h"
#include "EEAIContinentManager.h"
#include "EECPASTargetUnit.h"
#include "EECPAttackCommander.h"
#include "EECPAttackGroup.h"
#include "EECPAttackSubGroup.h"
#include "EECPCivilizationManager.h"
#include "EECPUnitManager.h"
#include "EEComputerPlayer.h"
#include "EEAIPathSubSector.h"
#include "EESelectedGroup.h"
#include "EEFOLocationScreen.h"
#include "EEFleeFromLocationScreen.h"
#include "EEPathManager.h"
#include "EEPhysics.h"
#include "EETechTree.h"
#include "EEUGAttackUnit.h"
#include "EEUGLocation.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "UnitAIWords.h"
#include "UnitFunctions.h"
#include <map>
#include <set>

// calls that take from what the compiler inlines in the rest of a function
#define SPEND4(items) (items).size(), (items).size(), (items).size(), (items).size()

// (our names) from its mUpgrade, the square of how far a unit is thought to shoot by its row of the table
const float kFarForPlane = 256.0f;
const float kFarForSighted = 400.0f;
const float kFarForBlind = 576.0f;
const float kLevelShare = 0.1f;
const float kWorthWeight = 8.0f;
const float kPerLevel = 1.0f / 12.0f;

// (our names)
// (our names) EECPAttackSubGroup::FUN_004447b7 and EEPlayer::IsNoEnemy, which
// VC6 doesn't inline here
#define ATTACKED_PLAYER(group) ((EEPlayer *)EEWorld::DAT_00918300.mPlayers[(group)->mTask.GetPlayerNumber()])
#define IS_NO_ENEMY(player, other) \
    ((other) == (player) || (player)->mIsEnemy[(other)->mPlayerNumber] == 0)

#define IS_IN_RANGE(unit, other, upgrade) ((unit)->FUN_00406d5e(other) <= (upgrade)->GetRange() * (upgrade)->GetRange())

inline bool IsMadeAgainst(EEUnitClass *unitClass, U32 index) { return unitClass->FUN_00409835(index); }

#define AT_MOST_ONE(value) (1.0f < (value) ? 1.0f : (value))

bool EECPAttackSubGroupUnitPrejudice::FUN_00461518(EEUnitClass *unitClass) const
{
    bool isSo;

    if (mUnknown8 != 0)
        isSo = unitClass->mField_224 == mUnknown8;
    else if (mUnknownc != 0)
        isSo = unitClass->mFamily == mUnknownc;
    else
        isSo = unitClass->mIndex == mUnknown4;
    return isSo;
}

EECPAttackSubGroupUnit::EECPAttackSubGroupUnit(EEComplexUnit *unit, EECPAttackSubGroup *group)
    : mUnit(unit), mKind(kSubGroupUnitAny)
{
    EEUnitClass *unitClass = unit->mClass;
    EEUnitClassUpgrade *upgrade = unit->mUpgrade;
    S32 factor = 1;

    mUnit->Reference();
    mGroup = group;
    if (group != NULL)
        group->Reference();
    mTarget = NULL;
    mUnknown6c = 0.5f;
    mUnknown78 = 0;
    mUnknown64 = 0.5f;
    mUnknown80 = false;
    mUnknown60 = 0.5f;
    mUnknown82 = false;
    mUnknown68 = 0.5f;
    mUnknown81 = false;
    mNextUpdate = 0;
    mUnknown74 = 0;
    mKind = kSubGroupUnitAny;
    mState = 0;
    mUnknown50 = NULL;
    mUnknown5c = 0;
    mUnknown7c = unitClass->mField_370;
    if (unitClass->mField_224 == 27)
        factor = 76;
    if (unitClass->mField_224 == 20)
        factor += 3;
    if (unitClass->mUnknown61f)
        factor += 5;
    if (upgrade->mRange > 3.0f)
        factor += 2;
    mUnknown7c *= factor;
    FUN_00463340();
}

EECPAttackSubGroupUnit::EECPAttackSubGroupUnit(EECPAttackSubGroup *group)
    : mGroup(group)
{
    mGroup->Reference();
    mUnknown6c = 0.5f;
    mUnknown64 = 0.5f;
    mUnit = NULL;
    mUnknown60 = 0.5f;
    mUnknown7c = 0;
    mTarget = NULL;
    mUnknown68 = 0.5f;
    mUnknown78 = 0;
    mUnknown80 = false;
    mUnknown82 = false;
    mUnknown81 = false;
    mNextUpdate = 0;
    mUnknown74 = 0;
    mKind = kSubGroupUnitAny;
    mUnknown50 = NULL;
    mState = 0;
    mUnknown5c = 0;
}

EECPAttackSubGroupUnit::~EECPAttackSubGroupUnit()
{
    FUN_00406d8f();
    if (mUnit != NULL)
        mUnit->FUN_004fcad3();
    mUnit = NULL;
    if (mUnknown50 != NULL)
        mUnknown50->Dereference();
    mUnknown50 = NULL;
    FUN_00464072();
}

// how suited it is to the target: 0 for one that is made against it, 1 for one
// that it is made against
float EECPAttackSubGroupUnit::FUN_00461768(EECPASTargetUnit *target)
{
    float suits = 0.5f;


    if (IsMadeAgainst(mUnit->mClass, target->mUnit->mClass->mIndex))
        suits = 0.0f;
    else if (IsMadeAgainst(target->mUnit->mClass, mUnit->mClass->mIndex))
        suits = 1.0f;
    return suits;
}

float EECPAttackSubGroupUnit::FUN_004617c3(EECPASTargetUnit *target)
{
    float share = (float)target->mUnit->mHitPoints / target->mUnit->mUpgrade->mHitPoints;

    float hurt = 1.0f - (AT_MOST_ONE(share));

    return hurt;
}

float EECPAttackSubGroupUnit::FUN_004617ec(EECPASTargetUnit *target)
{
    float worth = 0.0f;
    S32 own = mUnit->mClass->mField_370;

    if (own > 0) {
        S32 its = target->mUnit->mClass->mField_370;

        if (its > 0)
            worth = (float)its / own;
    }
    return worth;
}

void EECPAttackSubGroupUnit::FUN_00461827()
{
    EEComplexUnit *target = FUN_00461ec5(true);

    if (target != NULL) {
        SetTarget(target);
        FUN_00463eac(target, false, false);
    }
}

// What it thinks of a target: 0 for one that it can't hit.
float EECPAttackSubGroupUnit::FUN_00461854(EECPASTargetUnit *target)
{
    float value = 0.0f;
    EEComplexUnit *enemy = target->mUnit;
    float chance = FUN_00464f8a(target);

    if (chance > 0.0f) {
        EEUnitClassUpgrade *upgrade = mUnit->mUpgrade;

        value = chance * 9.0f;

        float points = (float)FUN_00463173(target);
        float most;
        float reach;

        if (mUnit->mClass->mField_3b0) {
            most = (float)DAT_008cfa28[0]->mField_9c;
            reach = kFarForPlane;
        } else if (upgrade->GetRange() <= upgrade->GetLineOfSight() + 0.5f) {
            most = (float)DAT_008cfa28[1]->mField_9c;
            reach = kFarForSighted;
        } else {
            most = (float)DAT_008cfa28[2]->mField_9c;
            reach = kFarForBlind;
        }

        points = points / (most * 3.0f) * 20.0f;
        if (20.0f < points)
            points = 20.0f;
        value += points;

        float distance = mUnit->FUN_00406d5e(target->mUnit) / reach;

        if (distance >= 1.0f)
            distance = 1.0f;
        value += (1.0f - distance) * 20.0f;

        float worth = FUN_004617ec(target) * 0.5f;

        if (1.0f < worth)
            worth = 1.0f;
        value += worth * kWorthWeight;
        value += FUN_004617c3(target) * kWorthWeight;
        if (mUnit->mUpgrade->GetAttack() != 0.0f && target->mUnit->mUpgrade->GetAttack() != 0.0f) {
            float ratio = target->mUnit->mUpgrade->GetAttack() / mUnit->mUpgrade->GetAttack();

            value += (ratio > 1.5f ? 1.5f : ratio < 0.01f ? 0.01f : ratio) * 9.0f;
        }

        float suits = FUN_00461768(target);

        value = suits * 12.0f + value;
        value = suits * 9.0f + value;

        float level = enemy->mUnknown332 * kPerLevel;

        if (level >= 1.0f)
            level = 1.0f;
        value = level + value;
        if (enemy->mUpgrade->GetAreaEffect() > 1.0f)
            value += 5.0f;
        if (upgrade->GetAreaEffect() > 1.0f)
            value += 10.0f;
        if (enemy->mClass->mIsInSet9 && mGroup->mState == 2002) {
            EECPASGLand *group = dynamic_cast<EECPASGLand *>(mGroup);

            // the wall that its group goes through
            if (group != NULL && group->mUnknown234.GetX() == enemy->GetTileX() && group->mUnknown234.GetY() == enemy->GetTileY())
                value = value < 0.0f ? value * 0.25f : value * 1.75f;
        }
        if (mUnit->mClass->mField_224 == 20 && enemy->mClass->mUnknown61e)
            value += 40.0f;
        if (enemy->FUN_0042e347() != 0)
            value += enemy->FUN_0042e347() * 5.0f;
        if (enemy->mClass->mField_224 == 3)
            value += 8.0f;
        if (IS_NO_ENEMY(enemy->GetPlayer(), ATTACKED_PLAYER(mGroup)))
            value += 10.0f;
        if (enemy->mClass->Slot54() && enemy->mClass->mSpeed == 0.0f
            && !enemy->mClass->FUN_00409835(mUnit->GetClass()->GetIndex())) {
            if (value < 0.0f)
                value = enemy->mClass->mIsInSet9 ? value * 2.1f : value * 1.4f;
            else
                value = value * 0.4f;
        }

        if (IS_IN_RANGE(mUnit, enemy, upgrade)) {
            if (mUnit->mClass->mField_3b0)
                value *= 1.1f;
            else if (value > 0.0f || (mUnit->mClass->mTerrain & kUnitOnWater) != 0)
                value = mUnit->mClass->mField_224 == 10 ? value * 6.75f : value * 1.4f;
        }
        // its group is to destroy a wonder
        if (mGroup->mTask.mUnknown30 && mGroup->mTask.mTarget != NULL && mGroup->mTask.mTarget->FUN_0040dce7() != NULL
            && mGroup->mTask.mTarget->FUN_0040dce7()->mData->mKind == kTechWonder) {
            float wonder = value;

            if (enemy->FUN_0040dce7() != NULL && enemy->FUN_0040dce7()->mData->mKind == kTechWonder) {
                wonder = wonder * 3.0f;
                if (wonder < 0.0f)
                    wonder = -wonder;
            }
            if (IS_NO_ENEMY(enemy->GetPlayer(), ATTACKED_PLAYER(mGroup)))
                value = wonder > 0.0f ? wonder * 5.0f : wonder * 0.1f;
            else
                value = wonder > 0.0f ? wonder * 0.25f : wonder * 1.25f;
        }
        // not all at the same one
        if (value != 0.0f && enemy->mUnknown318 > 0) {
            double crowd;                           // doubles, to round where the original does

            if (mGroup->mTargets.size() != 0) {
                S32 targets = mGroup->mTargets.size();
                double average = (double)mGroup->FUN_00409870() / targets;

                float attackers = (float)enemy->mUnknown318;

                crowd = attackers;
                if (average < attackers)
                    crowd = attackers - average + average;      // so in the original (docs/BUGS.md)
            } else
                crowd = enemy->mUnknown318;

            double less = crowd * 0.068f;

            if (less != 0.0f && (mUnit->mClass->mField_224 == 10 || mUnit->mClass->mField_224 == 20)) {
                float rounded = (float)less;

                less = IS_IN_RANGE(mUnit, enemy, upgrade) ? rounded * 0.5f : rounded;
            }
            if (less >= 0.98f)
                less = 0.98f;
            if (value > 0.0f)
                value = (float)((1.0f - less) * value);
            else
                value = (float)((less + 1.0f) * value);
            if (value == 0.0f)
                value = 1.0f;
        }
    }
    mUnit->FUN_00406d5e(enemy);
    return value;
}

float EECPAttackSubGroupUnit::FUN_00461ebc(EECPASTargetUnit *target)
{
    return 1.0f;
}

EEComplexUnit *EECPAttackSubGroupUnit::FUN_00461ec5(bool isAny)
{
    std::multimap<float, EEComplexUnit *, std::greater<float> > best;
    std::vector<U32> bits;
    EEComplexUnit *found = NULL;

    SPEND4(mUnknown14), SPEND4(mUnknown14), SPEND4(mUnknown14), mUnknown14.size(), mUnknown14.size(), mUnknown14.size();
    if (mUnit->mUnknown250 != 0) {
        FUN_0062f971(mUnit->mUnknown250, bits);
        for (S32 i = mGroup->mTargets.size() - 1; i >= 0 && found == NULL; i--) {
            EEComplexUnit *enemy = mGroup->mTargets[i]->mUnit;

            if (DAT_00917548.FUN_00663cba(3, enemy->GetTileX(), enemy->GetTileY(), mUnit->GetPlayer()->GetPlayerNumber()))
                continue;
            for (S32 j = bits.size() - 1; j >= 0; j--) {
                if ((enemy->mUnknown250 & bits.begin()[j]) != 0 || !enemy->mClass->FUN_0061e45d(bits.begin()[j]))
                    continue;
                if (!isAny) {
                    found = enemy;
                    break;
                }

                float value = mGroup->mTargets[i]->mUnknownc * 10.0f;
                float distance = mUnit->FUN_00406d5e(enemy);

                if (distance <= 25.0f)
                    value += 40.0f;
                else if (distance <= 81.0f)
                    value += 20.0f;
                else
                    value += 5.0f;
                best.insert(std::pair<const float, EEComplexUnit *>(
                    gPhysicsThread->FUN_005531a8(5.0f, 25.0f) + value, enemy));
            }
        }
        if (best.size() > 0)
            found = best.begin()->second;
    }
    return found;
}

// (our name) a building that can't shoot: units go for others first
#define IS_HARMLESS(target) \
    ((target)->mUnit->mClass->Slot54() && (target)->mUnit->mClass->mSpeed == 0.0f && (target)->mUnit->mClass->mAttack == 0)

// The best target, from the group's (aircraft of the kind 20 have the lesser
// ones first), and in from where to attack it, 0, 0 where it's enough to go.
// One that it can't get to is left out for half a minute, and so is what else
// is in the same subsector.
EECPASTargetUnit *EECPAttackSubGroupUnit::FUN_004620df(bool isAny, U2DPoint<S32> &from)
{
    typedef std::multimap<float, EECPASTargetUnit *, std::greater<float> > Best;

    SPEND4(mUnknown14), SPEND4(mUnknown14), SPEND4(mUnknown14), SPEND4(mUnknown14), SPEND4(mUnknown14), SPEND4(mUnknown14), SPEND4(mUnknown14), SPEND4(mUnknown14), SPEND4(mUnknown14), SPEND4(mUnknown14), SPEND4(mUnknown14), SPEND4(mUnknown14), SPEND4(mUnknown14), SPEND4(mUnknown14), SPEND4(mUnknown14), SPEND4(mUnknown14), SPEND4(mUnknown14), SPEND4(mUnknown14), SPEND4(mUnknown14), SPEND4(mUnknown14), SPEND4(mUnknown14), SPEND4(mUnknown14), SPEND4(mUnknown14), SPEND4(mUnknown14), SPEND4(mUnknown14), mUnknown14.size(), mUnknown14.size(), mUnknown14.size();
    Best best;
    std::set<U16> tried;
    U2DPoint<S32> at;
    U2DPoint<S32> beside;
    EECPASTargetUnit *found = NULL;
    EECPASTargetUnit *current = NULL;
    EEAIPathSubSector *own = DAT_00917bc8.FUN_0042c52f(mUnit->GetTileX(), mUnit->GetTileY());
    float currentValue = 0.0f;
    EEUnit *between = NULL;
    S32 x = 0;
    S32 y = 0;
    S32 pass;
    bool isDone = false;
    S32 kind;

    mUnknown74 = -1;
    from.SetXY(0, 0);
    if (mTarget != NULL && !FUN_0046441c()) {
        EEPlayer *player = EEWorld::DAT_00918300.GetOwnPlayer();

        // whether it's selected here; the original does nothing with it
        if ((player->mUnknown9dc == NULL || player->mUnknown9dc != mUnit) && player->mPredictedSelection != NULL)
            player->mPredictedSelection->FUN_005f6507(mUnit);
        FUN_00406d8f();
    }

    float range = mUnit->mUpgrade->mRange * mUnit->mUpgrade->mRange;
    float least = mUnit->mClass->mMinRange * mUnit->mClass->mMinRange;

    if (mUnit->mClass->mField_3b0)
        kind = 0;
    else {
        kind = 1;
        if (mUnit->mUpgrade->GetRange() > mUnit->mUpgrade->GetLineOfSight())
            kind = 2;
    }
    for (pass = 0; !isDone && pass < 2; pass++) {
        std::vector<EECPASTargetUnit *> *list;

        if (pass == 0)
            list = mUnit->mClass->mField_224 == 20 ? &mGroup->mLesserTargets : &mGroup->mTargets;
        else
            list = mUnit->mClass->mField_224 == 20 ? &mGroup->mTargets : &mGroup->mLesserTargets;

        std::vector<EECPASTargetUnit *> &targets = *list;

        for (S32 i = targets.size() - 1; i >= 0; i--) {
            if (mUnit->FUN_005ec9bb(targets[i]->mUnit, true))
                continue;

            float value = FUN_00461854(targets[i]);

            if (value == 0.0f)
                continue;
            if (targets[i]->mUnit == mTarget) {
                currentValue = value;
                current = targets[i];
            }
            best.insert(std::pair<const float, EECPASTargetUnit *>(value, targets[i]));
            if (isAny)
                break;
        }
        if (best.size() > 0) {
            while (!isDone && best.size() > 0) {
                Best::iterator where = best.begin();
                float value = (*where).first;

                found = (*where).second;

                bool isHarmless = IS_HARMLESS(found);
                bool isCurrentHarmless = current != NULL && IS_HARMLESS(current);

                if (isHarmless) {
                    if (!isCurrentHarmless) {
                        Best::iterator next = best.begin();

                        for (++next; next != best.end(); ++next)
                            if (!IS_HARMLESS((*next).second)) {
                                found = (*next).second;
                                where = next;
                                break;
                            }
                    } else if (found->mUnit->mClass->mIsInSet9 || !current->mUnit->mClass->mIsInSet9
                        || currentValue + 28.0f > value)
                        found = current;
                } else if (current != NULL && !isCurrentHarmless && currentValue + 28.0f > value)
                    found = current;            // it stays with what it attacks
                isDone = true;
                from.SetXY(0, 0);
                if (found != NULL && found != current) {
                    EEComplexUnit *enemy = found->mUnit;
                    U16 id = DAT_00917bc8.FUN_0044650d(enemy);

                    if (id != 0 && tried.find(id) != tried.end()) {
                        found = NULL;
                        isDone = false;
                        mUnit->FUN_005e8651(enemy);
                    } else {
                        float distance = mUnit->FUN_00406d5e(enemy);
                        float twice = range + range;

                        if (distance < twice
                            && ((enemy->mVelocity == 0.0f && kind == 1 && distance >= range) || distance < least
                                || (!mUnit->mClass->mShootsHigh && !mUnit->mUpgrade->mField_219
                                    && FUN_00637f5a(mUnit, enemy, &between, &x, &y)))
                            && between != enemy) {
                            found = NULL;
                            isDone = false;
                            mUnit->FUN_005e8651(enemy);
                        }
                        if (found != NULL && found != current) {
                            bool isWall = false;

                            enemy = found->mUnit;
                            mGroup->mGroup->mCommander->mUpdated++;
                            isDone = FUN_0062a522(mUnit, found->mUnit, at, true, -1);
                            if (isDone && enemy->mClass->mIsInSet9) {
                                isWall = true;
                                isDone = FUN_0062d696(mUnit, enemy, beside);
                            }
                            if (!isDone) {
                                mUnit->FUN_005e8651(found->mUnit);
                                id = DAT_00917bc8.FUN_0044650d(found->mUnit);
                                if (id != 0 && !isWall)
                                    tried.insert(id);
                                found = NULL;
                            } else {
                                EEAIPathSubSector *its =
                                    DAT_00917bc8.FUN_0042c52f(found->mUnit->GetTileX(), found->mUnit->GetTileY());

                                isDone = false;
                                if (its != NULL) {
                                    if (its == own || (at.GetX() == 0 && at.GetY() == 0))
                                        isDone = true;
                                    else {
                                        EEAIPathSubSector *last = DAT_00917bc8.FUN_0042c52f(at.GetX(), at.GetY());

                                        if (last == NULL || last == its)
                                            isDone = true;
                                        else {
                                            if (its->mKind == 13 || its->mKind == 14 || its->mKind == 12) {
                                                isDone = last->FUN_0041e7c3(its);
                                                if (isDone) {
                                                    Passable_0061e60c passable;

                                                    mUnit->mClass->FUN_0061e60c(mUnit, passable);
                                                    isDone = its->FUN_0042eae8(last, passable);
                                                }
                                            }
                                            if (!isDone && !mUnit->mClass->mField_3b0
                                                && at.FUN_0041210d(found->mUnit->GetTilePoint()) < twice) {
                                                if (mUnit->mClass->mShootsHigh || mUnit->mUpgrade->mField_219
                                                    || !FUN_00637d65(at.GetX(), at.GetY(), enemy->GetTileX(), enemy->GetTileY(),
                                                                     &between, &x, &y)) {
                                                    from = at;
                                                    isDone = true;
                                                } else if (between != enemy) {
                                                    mUnit->FUN_005e8651(enemy);
                                                    tried.insert(its->mID);
                                                    enemy = NULL;
                                                }
                                            }
                                        }
                                    }
                                }
                                if (!isDone) {
                                    found = NULL;
                                    if (enemy != NULL)
                                        mUnit->FUN_005e8651(enemy);
                                }
                            }
                        }
                    }
                }
                if (isDone)
                    mUnknown74 = 1;
                else
                    best.erase(where);
            }
        }
    }
    return found;
}

bool EECPAttackSubGroupUnit::FUN_0046286f()
{
    U2DPoint<S32> from;
    EECPASTargetUnit *target = FUN_004620df(false, from);

    SPEND4(mUnknown14), SPEND4(mUnknown14), SPEND4(mUnknown14), mUnknown14.size(), mUnknown14.size(), mUnknown14.size();
    if (target != NULL && mUnit->mClass->FUN_00622017(kStateInitialAttackState) != NULL) {
        bool isNew = mTarget != target->mUnit;

        if (!isNew) {
            EEUnitGoal *current = mUnit->mUnknown1ec;
            EEUGAttackUnit *goal = dynamic_cast<EEUGAttackUnit *>(current);

            if (goal == NULL && mUnit->GetGoalQueues().begin()[0].mGoals.size() > 0) {
                current = mUnit->GetGoalQueues().begin()[0].mGoals.back();
                goal = dynamic_cast<EEUGAttackUnit *>(current);
            }
            if (goal == NULL || goal->GetTargetUnit() != target->mUnit)
                isNew = true;
        }
        if (isNew) {
            SetTarget(target->mUnit);
            mGroup->FUN_00459ca3(this, mTarget->GetComplexUnit(), from);
        }
    }
    return mTarget != NULL;
}

// (our name) whether a unit gets such a place on the other side of a place
#define FLEE_SCREEN(unit) EEFleeFromLocationScreenCheckPathAreaID screen( \
        DAT_00917bc8.FUN_00425f9f(U2DPoint<S32>((unit)->GetTileX(), (unit)->GetTileY()), \
                                  ((unit)->mClass->mTerrain & kUnitOnWater) != 0 ? 1 : 2), \
        ((unit)->mClass->mTerrain & kUnitOnWater) == 0)

// Gets away: from a calamity to a building of type 39 (whose effect of kind 3 covers
// it: the university, as it seems) or away from who can
// cast one; else on from the middle of its group, or from the nearest target
// if it's idle.
void EECPAttackSubGroupUnit::FUN_00462981()
{
    std::multimap<float, EEComplexUnit *> around;
    GE3DPoint at(0.0f, 0.0f, 0.0f);
    U2DRectangle<S32> area;
    GE3DPoint to(0.0f, 0.0f, 0.0f);
    U2DPoint<S32> tile;
    EEComplexUnit *nearest = NULL;
    float distance = 0.0f;
    float best = 0.0f;
    EEUnitGoal *goal;

    SPEND4(mUnknown14), SPEND4(mUnknown14), SPEND4(mUnknown14), SPEND4(mUnknown14), SPEND4(mUnknown14), SPEND4(mUnknown14), SPEND4(mUnknown14), mUnknown14.size(), mUnknown14.size();
    if (mState == 901) {
        std::deque<EEComplexUnit *> *units = mGroup->mUnknown190->mCivilization->mUnits->FUN_0048f8af(39);

        if (units != NULL) {
            for (std::deque<EEComplexUnit *>::iterator i = units->begin(); !(i == units->end()); ++i) {
                distance = mUnit->FUN_00406d5e(*i);
                if (nearest == NULL || distance < best) {
                    best = distance;
                    nearest = *i;
                }
            }
            // how far the last one is, not the nearest (docs/BUGS.md)
            if (best != 0.0f && !(distance > 256.0f) && nearest != NULL
                && DAT_00917bc8.FUN_0042c49a(nearest) == DAT_00917bc8.FUN_0042c49a(mUnit)
                && FUN_00630a21(3, nearest, area)) {
                bool isAtSea = (mUnit->mClass->mTerrain & kUnitOnWater) != 0;
                EEFOLocationScreenEnsureContinentAndPathOverlay screen(DAT_00917bc8.FUN_0041e111(mUnit), !isAtSea);

                if (FUN_00633277(area, tile, gPhysicsThread->mRandom, screen, 15)) {
                    goal = new EEUGLocation(gPhysicsThread->FUN_005531a8(0.05f, 0.95f) + tile.GetX(),
                                            gPhysicsThread->FUN_005531a8(0.05f, 0.95f) + tile.GetY(), 0.0f, true, true,
                                            false, 0.0f, false, 0);
                    if (mGroup->FUN_0045cbea(mUnit, goal, false, kStatePrepareToMove))
                        return;
                    if (goal != NULL)
                        delete goal;
                }
            }
        }
        std::vector<EECPASTargetUnit *> &targets = mGroup->mTargets;

        for (S32 i = targets.size() - 1; i >= 0; i--) {
            if (targets[i]->mUnit->mUnknown250 != 0) {
                U32 flags = 0;

                mUnit->FUN_005e9131(targets[i]->mUnit, &flags);
                if (flags != 0)
                    around.insert(std::pair<const float, EEComplexUnit *>(
                        mUnit->FUN_00406d5e(targets[i]->mUnit), targets[i]->mUnit));
            }
        }
        if (around.size() > 0) {
            FLEE_SCREEN(mUnit);

            (*around.begin()).second->FUN_00616b0c(at);
            if (mUnit->FUN_005ec141(at, to, 12, -18.0f, 18.0f, 3.0f, 8.0f, screen)) {
                goal = new EEUGLocation(to, true, true, false, 0.0f, false, 0);
                if (mGroup->FUN_0045cbea(mUnit, goal, false, kStatePrepareToMove))
                    return;
                if (goal != NULL)
                    delete goal;
            }
        }
    }
    tile = mGroup->FUN_0045a065(false);
    if (EEWorld::DAT_00918300.GetMap()->FUN_004039ac(tile.GetX(), tile.GetY()) != NULL
        && (tile.GetX() != mUnit->GetTileX() || tile.GetY() != mUnit->GetTileY())
        && tile.DistanceToSquared(mUnit->GetTilePoint()) > 400) {
        FLEE_SCREEN(mUnit);

        at.SetX(tile.GetX() + 0.5f);
        at.SetY(tile.GetY() + 0.5f);
        mUnit->FUN_00616b0c(to);

        float yaw = FUN_0062d528(to, at);

        at.SetX(UMCos(yaw) * 2.0f + to.GetX());
        at.SetY(UMSin(yaw) * 2.0f + to.GetY());
        if (mUnit->FUN_005ec141(at, to, 12, -18.0f, 18.0f, 3.0f, 8.0f, screen)) {
            goal = new EEUGLocation(to, true, true, false, 0.0f, false, 0);
            if (!mGroup->FUN_0045cbea(mUnit, goal, false, kStatePrepareToMove)) {
                if (goal != NULL)
                    delete goal;
                return;
            }
        }
    }
    mUnit->mClass->FUN_00620687(mUnit);
    if (mUnit->GetState() == kStateIdle) {
        best = 0.0f;
        nearest = NULL;

        std::vector<EECPASTargetUnit *> &targets = mGroup->mTargets;

        for (S32 i = targets.size() - 1; i >= 0; i--) {
            float way = mUnit->FUN_00406d5e(targets[i]->mUnit);

            if (best == 0.0f || way < best) {
                best = way;
                nearest = targets[i]->mUnit;
            }
        }
        if (nearest != NULL) {
            FLEE_SCREEN(mUnit);

            nearest->FUN_00616b0c(at);
            mUnit->FUN_00616b0c(to);
            if (mUnit->FUN_005ec141(at, to, 12, -18.0f, 18.0f, 3.0f, 8.0f, screen)) {
                goal = new EEUGLocation(to, true, true, false, 0.0f, false, 0);
                if (!mGroup->FUN_0045cbea(mUnit, goal, false, kStatePrepareToMove) && goal != NULL)
                    delete goal;
            }
        }
    }
}

bool EEFleeFromLocationScreenCheckPathAreaID::FUN_00463114(const GE3DPoint &location)
{
    U2DPoint<S32> tile;

    tile.SetX((S32)location.GetX());
    tile.SetY((S32)location.GetY());
    if (tile.GetX() < DAT_00917bc8.mWidth && tile.GetY() < DAT_00917bc8.mHeight
        && mArea == DAT_00917bc8.FUN_00425f9f(tile, mIsOnLand ? 2 : 1))
        return true;
    return false;
}

S32 EECPAttackSubGroupUnit::FUN_00463173(EECPASTargetUnit *target)
{
    EEComplexUnit *enemy = target->mUnit;
    EEUnitClassUpgrade *upgrade = mUnit->mUpgrade;
    EEUnitClassUpgrade *its = enemy->mUpgrade;
    float range = upgrade->GetRange();
    float reach = range * range;
    S32 row = 2;
    // its own class, not the enemy's, is taken for the one that is hit (docs/BUGS.md)
    float toHit = DAT_00917de0.FUN_004d5f2c(mUnit->GetClass()->GetAmmoType(), mUnit->GetClass(),
                                           mUnit->GetPlayer()->GetPlayerNumber(),
                                           enemy->GetPlayer()->GetPlayerNumber());
    S32 x = enemy->mTileX;
    S32 y = enemy->mTileY;
    S32 points = 5;

    mUnit->FUN_0061680d(enemy, &x, &y);

    S32 alongX = mUnit->mTileX - x;
    S32 alongY = mUnit->mTileY - y;
    float distance = (float)(alongX * alongX + alongY * alongY);

    if (!(distance > 0.0f))
        distance = 1.0f;
    if (!(range > 2.0f))
        row = 0;
    else if (upgrade->GetLineOfSight() + 0.5f >= range)
        row = 1;

    EEUGAttackUnit *goal = dynamic_cast<EEUGAttackUnit *>(enemy->GetCurrentGoal());

    if (goal != NULL && goal->GetTargetUnit()->GetComplexUnit() == mUnit)
        points = DAT_008cfa28[row]->mField_6c + 5;
    if (distance <= reach)
        points += DAT_008cfa28[row]->mField_74;
    if (upgrade->GetAttack() < its->GetAttack())
        points += DAT_008cfa28[row]->mField_7c;
    if (upgrade->GetSpeed() < its->GetSpeed())
        points += DAT_008cfa28[row]->mField_78;
    if (its->GetSpeed() == 0.0f)
        points += DAT_008cfa28[row]->mField_8c;
    if (!enemy->mClass->Slot54())
        points += (S32)(DAT_008cfa28[row]->mField_88 / distance);
    points += (S32)(DAT_008cfa28[row]->mField_84 * toHit);
    return points;
}

void EECPAttackSubGroupUnit::FUN_00463340()
{
    mUnknown68 = gPhysicsThread->FUN_005531a8(0.0f, 1.0f);
    mUnknown64 = gPhysicsThread->FUN_005531a8(0.0f, 1.0f);
    mUnknown60 = gPhysicsThread->FUN_005531a8(0.0f, 1.0f);
    mUnknown6c = gPhysicsThread->FUN_005531a8(0.0f, 1.0f);
    if (mUnit->mClass->mAttack != 0) {
        if (mUnit->mClass->mField_3b0) {
            mUnknown68 = gPhysicsThread->FUN_005531a8(0.45f, 0.95f);
            mUnknown6c = gPhysicsThread->FUN_005531a8(0.01f, 0.1f);
            if (!mUnit->mClass->mUnknown61f)
                mUnknown60 = gPhysicsThread->FUN_005531a8(0.75f, 1.0f);
            else
                mUnknown60 = gPhysicsThread->FUN_005531a8(0.05f, 0.25f);
            if (gPhysicsThread->mRandom.Generate() > 0.1f)
                mUnknown64 = gPhysicsThread->FUN_005531a8(0.45f, 0.95f);
            else
                mUnknown64 = gPhysicsThread->FUN_005531a8(0.65f, 1.0f);
        } else {
            if (mUnit->mUpgrade->mAreaEffect != 0.0f)
                mUnknown6c = gPhysicsThread->FUN_005531a8(0.69f, 1.0f);
            else
                mUnknown6c = gPhysicsThread->FUN_005531a8(0.35f, 0.7f);
            if (mUnit->mUpgrade->mSpeed > 0.5f) {
                mUnknown60 = gPhysicsThread->FUN_005531a8(0.5f, 1.0f);
                if (mUnit->mUpgrade->mSpeed > 0.75f)
                    mUnknown64 = gPhysicsThread->FUN_005531a8(0.35f, 1.0f);
                else
                    mUnknown64 = gPhysicsThread->FUN_005531a8(0.35f, 0.55f);
            } else {
                mUnknown64 = gPhysicsThread->FUN_005531a8(0.05f, 0.8f);
                mUnknown60 = gPhysicsThread->FUN_005531a8(0.25f, 0.75f);
            }
            if (mUnit->mUnknown332 > 10) {
                float most = mUnknown6c + 0.1f;

                mUnknown6c = AT_MOST_ONE(most);
            }
        }
    } else {
        mUnknown68 = 0.0f;
        mUnknown64 = gPhysicsThread->FUN_005531a8(0.5f, 1.0f);
        mUnknown60 = 0.0f;
        mUnknown6c = gPhysicsThread->FUN_005531a8(0.0f, 1.0f);
    }
    if (mUnit->mUnknown332 > 10) {
        float more = mUnit->mUnknown332 * kLevelShare * 0.1f;

        if (more > 0.0f) {
            float most = more + mUnknown6c;

            mUnknown6c = AT_MOST_ONE(most);
        }
        more = mUnit->mUnknown332 * kLevelShare * 0.1f;
        if (more > 0.0f) {
            float most = more + mUnknown60;

            mUnknown60 = AT_MOST_ONE(most);
        }
    }
}

void EECPAttackSubGroupUnit::FUN_00463688(S32 state, U32 time)
{
    mState = state;
    switch (state) {
    case 0:
        if (mUnknown50 != NULL)
            mUnknown50->Dereference();
        mUnknown50 = NULL;
        FUN_00406d8f();
        mUnknown5c = 0;
        break;
    case 101:
        FUN_00463eac(mUnknown50 != NULL ? mUnknown50->mUnit : NULL, true, false);
        break;
    case 105:
    case 901:
        FUN_00462981();
        break;
    case 300:
        FUN_0046286f();
        // the more there are to look for one, the later it looks again
        if (mUnit->mClass->mField_224 != 10) {
            U32 updated = mGroup->mGroup->mCommander->mUpdated;
            U32 players = EEWorld::DAT_00918300.mPlayerCount;

            mUnknown78 = time + gPhysicsThread->FUN_005531c2(4000, 8000) + (players + (updated + players * 4)) * 100;
        } else
            mUnknown78 = time + gPhysicsThread->FUN_005531c2(2000, 4000);
        break;
    case 301:
        FUN_00461827();
        break;
    case 800:
        FUN_00406d8f();
        if (mUnknown74 == -1 && (mTarget == NULL || mTarget->mHitPoints <= 0)) {
            mUnknown74 = 0;
            mUnknown5c = 1;
        } else
            mUnknown5c = 2;
        break;
    case 905:
        FUN_00464417();
        break;
    }
}

void EECPAttackSubGroupUnit::FUN_004637de(U32 time)
{
    S32 next;

    if (mUnit->mTileX == kOffTheMap && mState != 700)
        mState = 700;
    switch (mState) {
    case 0:
        if (FUN_0046428a(3, time))
            FUN_00463688(800, time);
        break;
    case 105:
        if (!FUN_0046428a(3, time))
            FUN_00463688(0, time);
        else if (FUN_0046428a(6, time))
            FUN_00463688(105, time);
        else if (FUN_0046428a(900, time))
            FUN_00463688(0, time);
        break;
    case 300:
        if (!FUN_0046428a(3, time))
            FUN_00463688(0, time);
        else if (FUN_0046428a(901, time) && FUN_0046428a(301, time))
            FUN_00463688(301, time);
        else if (FUN_0046428a(902, time))
            FUN_00463688(901, time);
        else if (FUN_0046428a(904, time))
            FUN_00463688(905, time);
        else if (!FUN_0046428a(1, time))
            FUN_00463688(800, time);
        else if (FUN_0046428a(5, time))
            FUN_00463688(300, time);
        break;
    case 301:
        if (!FUN_0046428a(3, time))
            FUN_00463688(0, time);
        else if (FUN_0046428a(302, time)) {
            next = 0;
            if (FUN_0046428a(901, time) && FUN_0046428a(301, time))
                next = 301;
            FUN_00463688(next, time);
        }
        break;
    case 700:
        if (FUN_0046428a(700, time))
            FUN_00463688(0, time);
        break;
    case 800: {
        bool isDone = !FUN_0046428a(3, time);

        if (isDone)
            FUN_00463688(0, time);
        else
            switch (mUnknown5c) {
            case 1:
                FUN_00463688(105, time);
                isDone = true;
                break;
            case 2:
                FUN_00463688(300, time);
                isDone = true;
                break;
            case 5:
                FUN_00463688(700, time);
                isDone = true;
                break;
            }
        if (!isDone && FUN_0046428a(904, time))
            FUN_00463688(905, time);
        break;
    }
    case 901:
        if (!FUN_0046428a(3, time))
            FUN_00463688(0, time);
        else {
            if (FUN_0046428a(901, time)) {
                if (FUN_0046428a(301, time)) {
                    FUN_00463688(301, time);
                    break;
                }
                if (!FUN_0046428a(902, time)) {
                    FUN_00463688(0, time);
                    break;
                }
            }
            if (FUN_0046428a(900, time)) {
                if (FUN_0046428a(902, time))
                    FUN_00463688(901, time);
                else
                    FUN_00463688(0, time);
            }
        }
        break;
    case 905:
        if (!FUN_0046428a(3, time))
            FUN_00463688(0, time);
        else if (!FUN_0046428a(904, time))
            FUN_00463688(800, time);
        else if (FUN_0046428a(900, time))
            FUN_00463688(905, time);
        break;
    }
    mNextUpdate = time + 1000;
}

bool EECPAttackSubGroupUnit::FUN_00463b0d(EECPASTargetUnit *target)
{
    EEUnitClass *unitClass = target->mUnit->mClass;
    S32 ammoType = mUnit->mClass->mAmmoType;
    S32 family = unitClass->mFamily;
    bool isSo = false;

    if (unitClass->FUN_00605664() && DAT_008d200c[family][ammoType] != 0.0f)
        isSo = !mUnit->FUN_005ec9bb(target->GetUnit(), true);
    return isSo;
}

bool EECPAttackSubGroupUnit::FUN_00463b77()
{
    bool isSo = false;

    if ((float)mUnit->mHitPoints / mUnit->mUpgrade->mHitPoints < 0.25f) {
        isSo = mUnit->mUnknown1dc != NULL;
        if (!isSo)
            for (S32 i = mGroup->mTargets.size() - 1; i >= 0 && !isSo; i--) {
                EEUnitGoal *goal = mGroup->mTargets.begin()[i]->mUnit->mCurrentGoal;

                if (goal != NULL && goal->mKind == kGoalAttackUnit)
                    isSo = ((EEUGAttackUnit *)goal)->GetTargetUnit() == mUnit;
            }
    }
    return isSo;
}

bool EECPAttackSubGroupUnit::FUN_00463beb()
{
    std::vector<U32> bits;
    bool isSo = false;

    if (mGroup->mTargetStats.mHaveCalamity)
        for (S32 i = mGroup->mTargets.size() - 1; i >= 0 && !isSo; i--) {
            EEComplexUnit *enemy = mGroup->mTargets[i]->mUnit;

            if (enemy->mUnknown250 != 0
                && !DAT_00917548.FUN_00663cba(3, mUnit->GetTileX(), mUnit->GetTileY(), enemy->GetPlayer()->GetPlayerNumber())
                && mUnit->FUN_00406d5e(enemy) <= 64.0f) {
                bits.clear();
                FUN_0062f971(enemy->mUnknown250, bits);
                isSo = false;
                for (S32 j = bits.size() - 1; j >= 0 && !isSo; j--) {
                    U32 bit = bits[j];

                    if ((mUnit->mUnknown250 & bit) == 0 && mUnit->GetClass()->FUN_0061e45d(bit))
                        isSo = true;
                    else
                        isSo = false;
                }
            }
        }
    return isSo;
}

bool EECPAttackSubGroupUnit::FUN_00463d1f(EECPASTargetUnit *target)
{
    bool isSo = false;

    for (S32 i = mUnknown14.size() - 1; i >= 0 && !isSo; i--)
        isSo = mUnknown14[i].FUN_00461518(target->mUnit->GetClass());
    return isSo;
}

S32 EECPAttackSubGroupUnit::FUN_00463d6d(U32 major, U32 minor, FSFile &file)
{
    U32 id = 0;
    S32 result = mUnknown24.FUN_0047c5f9(major, minor, file);

    id = 0;
    if (result == keseOK)
        result = file.Read(id);
    mUnit = (EEComplexUnit *)id;                    // until FUN_00463fae
    id = 0;
    if (result == keseOK)
        result = file.Read(id);
    mTarget = (EEComplexUnit *)id;
    if (result == keseOK)
        result = file.Read(mUnknown78);
    if (result == keseOK)
        result = file.Read(mUnknown7c);
    if (result == keseOK)
        result = file.Read(mUnknown80);
    if (result == keseOK)
        result = file.Read(mUnknown81);
    if (result == keseOK)
        result = file.Read(mUnknown82);
    if (result == keseOK)
        result = file.Read(mKind);
    if (result == keseOK)
        result = file.Read(mUnknown6c);
    if (result == keseOK)
        result = file.Read(mUnknown64);
    if (result == keseOK)
        result = file.Read(mUnknown60);
    if (result == keseOK)
        result = file.Read(mUnknown68);
    if (result == keseOK) {
        id = 0;
        result = file.Read(id);
        mUnknown50 = (EECPAttackSubGroupUnit *)id;
    }
    if (result == keseOK)
        result = file.Read(mState);
    if (result == keseOK)
        result = file.Read(mUnknown5c);
    return result;
}

void EECPAttackSubGroupUnit::FUN_00463eac(EEComplexUnit *unit, bool isPeaceful, bool isAhead)
{
    std::vector<U2DPoint<S32> > tiles;
    GE3DPoint to(0.0f, 0.0f, 0.0f);

    if (unit != NULL && unit->mUnknown1d8 == NULL) {
        U2DPoint<S32> tile;

        if (isAhead && !unit->mWaypoints.empty())
            tile.SetXY((S32)unit->mWaypoints.back().mLocation.GetX(), (S32)unit->mWaypoints.back().mLocation.GetY());
        else
            tile.SetXY(unit->mTileX, unit->mTileY);
        to.SetX(tile.GetX() + 0.5f);
        to.SetY(tile.GetY() + 0.5f);

        EEUnitGoal *goal = new EEUGLocation(to, true, !isPeaceful, false, 0.0f, false, 0);

        if (!mGroup->FUN_0045cbea(GetUnit(), goal, false, kStatePrepareToMove) && goal != NULL)
            delete goal;
    }
}

S32 EECPAttackSubGroupUnit::FUN_00463fae(U32 major, U32 minor)
{
    mUnknown24.FUN_0047c676(major, minor);
    if ((U32)mUnit != 0xffffffff) {
        mUnit = dynamic_cast<EEComplexUnit *>(EEWorld::DAT_00918300.GetUnit((U32)mUnit));
        if (mUnit != NULL)
            mUnit->Reference();
    } else
        mUnit = NULL;
    if ((U32)mTarget != 0xffffffff) {
        mTarget = dynamic_cast<EEComplexUnit *>(EEWorld::DAT_00918300.GetUnit((U32)mTarget));
        if (mTarget != NULL)
            mTarget->Reference();
    } else
        mTarget = NULL;
    if ((U32)mUnknown50 != 0xffffffff) {
        mUnknown50 = mGroup->FUN_0045c44b(
            dynamic_cast<EEComplexUnit *>(EEWorld::DAT_00918300.GetUnit((U32)mUnknown50)));
        if (mUnknown50 != NULL)
            mUnknown50->Reference();
    } else
        mUnknown50 = NULL;
    return keseOK;
}

void EECPAttackSubGroupUnit::FUN_00464072()
{
    if (mGroup != NULL)
        mGroup->Dereference();
    mGroup = NULL;
}

S32 EECPAttackSubGroupUnit::FUN_00464088(U32 major, U32 minor, FSFile &file)
{
    U32 id = 0;
    S32 result = mUnknown24.FUN_0047c680(major, minor, file);

    if (result == keseOK) {
        id = mUnit != NULL ? mUnit->GetUnitID() : 0xffffffff;
        result = file.Write(id);
    }
    id = mTarget != NULL ? mTarget->GetUnitID() : 0xffffffff;
    if (result == keseOK)
        result = file.Write(id);
    if (result == keseOK)
        result = file.Write(mUnknown78);
    if (result == keseOK)
        result = file.Write(mUnknown7c);
    if (result == keseOK)
        result = file.Write(mUnknown80);
    if (result == keseOK)
        result = file.Write(mUnknown81);
    if (result == keseOK)
        result = file.Write(mUnknown82);
    if (result == keseOK)
        result = file.Write(mKind);
    if (result == keseOK)
        result = file.Write(mUnknown6c);
    if (result == keseOK)
        result = file.Write(mUnknown64);
    if (result == keseOK)
        result = file.Write(mUnknown60);
    if (result == keseOK)
        result = file.Write(mUnknown68);
    if (result == keseOK) {
        id = mUnknown50 != NULL ? mUnknown50->mUnit->GetUnitID() : 0xffffffff;
        result = file.Write(id);
    }
    if (result == keseOK)
        result = file.Write(mState);
    if (result == keseOK)
        result = file.Write(mUnknown5c);
    return result;
}

bool EECPAttackSubGroupUnit::FUN_00464207()
{
    std::vector<U32> bits;
    bool isSo = false;

    isSo = mTarget == NULL || mTarget->mHitPoints <= 0 || mTarget->mUnknown1d8 != NULL;
    if (!isSo && mUnit->mUnknown250 != 0) {
        FUN_0062f971(mUnit->mUnknown250, bits);
        isSo = DAT_00917548.FUN_00663cba(3, mTarget->GetTileX(), mTarget->GetTileY(), mUnit->GetPlayer()->GetPlayerNumber()) ? true : false;
    }
    return isSo;
}

bool EECPAttackSubGroupUnit::FUN_0046428a(S32 condition, U32 time)
{
    bool isSo = false;

    switch (condition) {
    case 0:
        isSo = true;
        break;
    case 2:
        if (mUnknown50 != NULL && mUnknown50->mUnit->mHitPoints > 0)
            isSo = true;
        break;
    case 1:
        if (mTarget != NULL && mTarget->mHitPoints > 0)
            isSo = true;
        break;
    case 3:
        isSo = mGroup->FUN_0045b1c9() > 0;
        break;
    case 5:
        isSo = time >= mUnknown78;
        break;
    case 6:
        isSo = FUN_00463b77();
        break;
    case 301:
        isSo = FUN_00461ec5(false) != NULL;
        break;
    case 302:
        isSo = FUN_00464207();
        break;
    case 700:
        isSo = mUnit->mTileX != kOffTheMap;
        break;
    case 800:
        isSo = mUnknown5c == 2;
        break;
    case 801:
        isSo = mUnknown5c == 1;
        break;
    case 900:
        isSo = mUnit->GetWaypointCount() <= 2;
        break;
    case 901:
        isSo = mUnit->mUnknown250 != 0;
        break;
    case 902:
        isSo = FUN_00463beb();
        break;
    case 904:
        isSo = Slot74();
        break;
    }
    return isSo;
}

bool EECPAttackSubGroupUnit::FUN_0046438b(float distance)
{
    GE3DPoint at(0.0f, 0.0f, 0.0f);
    GE3DPoint its(0.0f, 0.0f, 0.0f);
    bool isSo = false;

    if (mUnknown50 != NULL) {
        mUnknown50->mUnit->FUN_00616b0c(its);
        if (mUnit->GetWaypointCount() > 0)
            at = mUnit->mWaypoints.back().mLocation;
        else
            mUnit->FUN_00616b0c(at);
        isSo = at.DistanceToSquared(its) > distance;
    }
    return isSo;
}

bool EECPAttackSubGroupUnit::FUN_0046441c()
{
    bool isSo = true;

    if (mTarget != NULL) {
        if (mTarget->mHitPoints <= 0)
            isSo = false;
        else if (mGroup->mUnknown190->IsNoEnemy(mTarget->GetPlayer()))
            isSo = false;
        else if (mTarget->mTileX == kOffTheMap)
            isSo = false;
        else if (mUnit->mUnknown1ec == NULL)
            isSo = false;
        else if (mUnit->mUnknown1ec->mKind != kGoalAttackUnit
            && (mUnit->GetGoalQueue(0).mGoals.back() == NULL
                || mUnit->GetGoalQueue(0).mGoals.back()->mKind != kGoalAttackUnit))
            isSo = false;
    }
    return isSo;
}

void EECPAttackSubGroupUnit::FUN_00464417()
{
    FUN_00462981();
}

float EECPAttackSubGroupUnit::FUN_00464f8a(EECPASTargetUnit *target)
{
    return DAT_00917de0.FUN_004d5f2c(mUnit->GetClass()->GetAmmoType(), target->mUnit->GetClass(),
                                    mUnit->GetPlayer()->GetPlayerNumber(),
                                    target->mUnit->GetPlayer()->GetPlayerNumber());
}

void EECPAttackSubGroupUnit::FUN_00406d8f()
{
    if (mTarget != NULL)
        mTarget->FUN_004fcad3();
    mTarget = NULL;
    mUnknown78 = 0;
}

bool EECPAttackSubGroupUnit::FUN_004447a1() const
{
    return mUnknown82 || mUnit->mHitPoints == 0;
}
