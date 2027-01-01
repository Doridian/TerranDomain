#define GE3DPOINT_ADD_IMPORTED

#include "EEGraphicalGoal.h"

#include "../lle/GETransformation.h"
#include "../lle/UMath.h"
#include "EEComplexUnit.h"
#include "EEE3DIcon.h"
#include "EEE3DMarchingLine.h"
#include "EEEffectManager.h"
#include "EEGraphicEffect.h"
#include "EEMap.h"
#include "EEPlayer.h"
#include "EESelectedGroup.h"
#include "EETechTree.h"
#include "EEUGAttackUnit.h"
#include "EEUGLoadGarrison.h"
#include "EEUGLocation.h"
#include "EEUnitClass.h"
#include "EEWorld.h"

EEGraphicalGoal::EEGraphicalGoal(U32 kind, U32 player) : mKind(kind)
{
    EEGraphicEffect *graphic;

    switch (mKind) {
    case 0:
        graphic = EEGraphicEffect::FUN_00404c83(96);
        EEWorld::DAT_00918300.GetEffects()->FUN_004fbc68(mFrom, mTo, graphic, &mEffect);
        break;
    case 1:
        graphic = EEGraphicEffect::FUN_00404c83(98);
        EEWorld::DAT_00918300.GetEffects()->FUN_004fb842(mFrom, graphic, &mEffect);
        break;
    case 2:
        graphic = EEGraphicEffect::FUN_00404c83(210);
        EEWorld::DAT_00918300.GetEffects()->FUN_004fb842(mFrom, graphic, &mEffect);
        break;
    case 3:
        graphic = EEGraphicEffect::FUN_00404c83(212);
        EEWorld::DAT_00918300.GetEffects()->FUN_004fb842(mFrom, graphic, &mEffect);
        break;
    case 4:
        graphic = EEGraphicEffect::FUN_00404c83(213);
        EEWorld::DAT_00918300.GetEffects()->FUN_004fb842(mFrom, graphic, &mEffect);
        break;
    case 5:
        graphic = EEGraphicEffect::FUN_00404c83(214);
        EEWorld::DAT_00918300.GetEffects()->FUN_004fb842(mFrom, graphic, &mEffect);
        break;
    }

    EEEffect *effect = EEWorld::DAT_00918300.GetEffects()->FUN_004fbe3e(mEffect);

    if (effect != NULL) {
        effect->mIsSaved = false;
        effect->mIsForPlayer = true;
        effect->mPlayer = player;
    }
}

EEGraphicalGoal::~EEGraphicalGoal()
{
}

void EEGraphicalGoal::FUN_004fcc1a()
{
    EEWorld::DAT_00918300.GetEffects()->FUN_004fbeb2(mEffect);
}

void EEGraphicalGoal::FUN_004fcc29()
{
    if (mHasMoved) {
        switch (mKind) {
        case 0: {
            EEE3DMarchingLine *line = (EEE3DMarchingLine *)EEWorld::DAT_00918300.GetEffects()->FUN_004fbe3e(mEffect);

            line->FUN_004ea2dc(mFrom);
            line->FUN_004ea305(mTo);

            GETransformation transformation;

            transformation.SetX(mFrom.GetX());
            transformation.SetY(mFrom.GetY());
            transformation.SetZ(mFrom.GetZ());
            line->SetTransformation(transformation);
            break;
        }
        case 1:
            ((EEE3DIcon *)EEWorld::DAT_00918300.GetEffects()->FUN_004fbe3e(mEffect))->FUN_004e8c34(mTo);
            break;
        case 2:
        case 3:
        case 4:
        case 5:
            ((EEE3DIcon *)EEWorld::DAT_00918300.GetEffects()->FUN_004fbe3e(mEffect))->FUN_004e8c34(mTo);
            break;
        }
        mHasMoved = false;
    }
}

EEGraphicalGoalManager::EEGraphicalGoalManager()
{
    mGoals.clear();
}

EEGraphicalGoalManager::~EEGraphicalGoalManager()
{
    Players::iterator player;
    Kinds::iterator kind;

    for (player = mGoals.begin(); player != mGoals.end(); player++)
        for (kind = (*player).second.begin(); kind != (*player).second.end(); kind++)
            for (std::vector<EEGraphicalGoal>::iterator goal = (*kind).second.begin(); goal != (*kind).second.end();
                 goal++)
                (*goal).FUN_004fcc1a();
    mGoals.clear();
}

S32 EEGraphicalGoalManager::FUN_004e2e19(U32 major, U32 minor, FSFile *file)
{
    return keseOK;
}

S32 EEGraphicalGoalManager::FUN_00628e89(U32 major, U32 minor)
{
    return keseOK;
}

void EEGraphicalGoalManager::FUN_004fcd9c(U32 player, U32 index, U32 kind)
{
    if (index >= FUN_004fe03c(player, kind))
        FUN_004fe020(player, kind).push_back(EEGraphicalGoal(kind, player));
}

void EEGraphicalGoalManager::FUN_004fcdf9(U32 player)
{
    GE3DPoint offset;
    EEPlayer *owner = EEWorld::DAT_00918300.GetPlayer(player);
    EEUnit *target = NULL;
    GE3DPoint shownFrom;
    GE3DPoint shownTo;
    GE3DPoint from;
    GE3DPoint to;
    bool hasFourth = owner->mTechTree->GetCurrentEpoch() >= 10;
    std::map<U32, U32> counts;
    EESelectedGroup *group = owner->mPredictedSelection;

    counts.clear();

    U32 unitCount = group->FUN_0055d82a();

    for (U32 i = 0; i < unitCount; i++) {
        EEComplexUnit *unit = group->FUN_0055d81b(i);
        bool isOther = false;
        bool isBuilding = false;
        bool isAirport = false;
        bool isAirplane = false;
        bool isCarrier = false;

        if (IsPlaneClass(unit->mClass->mClassType))
            isAirplane = true;
        else if (unit->mClass->mIndex == kUnitAirport)
            isAirport = true;
#ifdef PORT
        else if (unit->mClass->HoldsPlanes() && IsShipClass(unit->mClass->mClassType))
#else
        else if (unit->mClass->IsCarrier())
#endif
            isCarrier = true;
        else if (unit->mClass->mClassType == kClassBuilding)
            isBuilding = true;
        else
            isOther = true;

        bool isOnMap = unit->mTile != NULL;
        bool isInside = unit->mUnknown1d8 != NULL;

        if ((isAirport || isBuilding || isCarrier || owner->mUnknownb49) && (isOnMap || isInside)) {
            for (U32 queue = 0; queue < unit->FUN_004446d3(); queue++) {
                U32 last = -1;

                for (U32 j = 0; j < unit->GetGoalQueue(queue).mGoals.size(); j++) {
                    EEUnitGoal *goal = unit->GetGoalQueue(queue).mGoals[j];

                    if (goal->mKind == kGoalLocation && dynamic_cast<EEUGLocation *>(goal)->mIsAutoWaypoint)
                        continue;

                    EEUnitGoal *previous = NULL;

                    if (j > 0 && last != -1)
                        previous = unit->GetGoalQueue(queue).FUN_004fdff9(last);
                    if (previous == NULL) {
                        if (isOnMap) {
                            GE3DPoint location(unit->mModel.GetLocation());

                            from = location;
                        } else if (isInside) {
                            GE3DPoint location(unit->mUnknown1d8->mModel.GetLocation());

                            from = location;
                        }
                    } else {
                        previous->FUN_0060aaf0(from);
                    }
                    goal->FUN_0060aaf0(to);

                    if (goal->mKind == kGoalLoadGarrison) {
                        EEUGLoadGarrison *garrison = dynamic_cast<EEUGLoadGarrison *>(goal);

                        if (garrison != NULL)
                            target = garrison->mContainer;
                    } else if (goal->mKind == kGoalAttackUnit) {
                        EEUGAttackUnit *attack = dynamic_cast<EEUGAttackUnit *>(goal);

                        if (attack != NULL)
                            target = attack->mTargetUnit;
                    } else {
                        target = NULL;
                    }
                    if (target != NULL) {
                        if (target->mLink != NULL)
                            target = target->mComplexUnit->GetFirstPart();
                        if (target->mClass->Slot54()) {
                            if (target != NULL && target->mLink != NULL && target->mClass->Slot54()) {
                                to.SetX(target->mComplexUnit->mModel.GetLocation().GetX());
                                to.SetY(target->mComplexUnit->mModel.GetLocation().GetY());
                            }
                            to.SetX(to.GetX() + target->mClass->mField_194 * 0.5f - 0.25f);
                            to.SetY(to.GetY() - target->mClass->mField_194 * 0.5f + 0.25f);
                        }
                    }

                    for (U32 kind = 0; kind < kGoalKindCount; kind++) {
                        offset = GE3DPoint(0.0f, 0.0f, DAT_0082c23c);
                        switch (kind) {
                        case 0:
                            if (!((isOther && queue == 0) || (isAirport && queue != 0 && (queue == 3 ? hasFourth : true))
                                  || (isBuilding && queue == 1 && FUN_004fe03c(player, 2) > queue) || isAirplane
                                  || (isCarrier && owner->mUnknownb49)))
                                continue;
                            if (isAirport)
                                offset.SetX((S32)(queue - 2) * DAT_0082c238);
                            break;
                        case 1:
                            if (!((isOther && queue == 0) || (isCarrier && owner->mUnknownb49 && queue == 0) || isAirplane))
                                continue;
                            break;
                        case 2:
                            if (!(isBuilding && queue == 1))
                                continue;
                            break;
                        case 3:
                            if (!((isAirport || isAirplane || isCarrier) && queue == 1))
                                continue;
                            if (isAirport)
                                offset.SetX(DAT_0082c238 * -1.0f);
                            break;
                        case 4:
                            if (!(isAirport && queue == 2))
                                continue;
                            offset.SetX(0.0f);
                            break;
                        case 5:
                            if (!(isAirport && hasFourth && queue == 3))
                                continue;
                            offset.SetX(DAT_0082c238);
                            break;
                        default:
                            continue;
                        }
                        FUN_004fcd9c(player, counts[kind], kind);
                        if (EEWorld::DAT_00918300.GetMap()->GetTile(UMFloor(from.GetX()), UMFloor(from.GetY())) != NULL
                            && j > 0)
                            EEWorld::DAT_00918300.GetMap()->FUN_004c0201(from, shownFrom);
                        else
                            shownFrom = from;
                        if (j > 0)
                            shownFrom += offset;
                        if (shownFrom.GetZ() < 0.0f)
                            shownFrom.SetZ(0.0f);
                        if (EEWorld::DAT_00918300.GetMap()->GetTile(UMFloor(to.GetX()), UMFloor(to.GetY())) != NULL)
                            EEWorld::DAT_00918300.GetMap()->FUN_004c0201(to, shownTo);
                        else
                            shownTo = to;
                        shownTo += offset;
                        if (shownTo.GetZ() < 0.0f)
                            shownTo.SetZ(0.0f);
                        FUN_004fe020(player, kind)[counts[kind]].SetFrom(shownFrom);
                        FUN_004fe020(player, kind)[counts[kind]].SetTo(shownTo);
                        counts[kind]++;
                    }
                    last = j;
                }
            }
        }
    }

    for (U32 other = 0; other < EEWorld::DAT_00918300.mPlayerCount; other++) {
        for (U32 kind = 0; kind < kGoalKindCount; kind++) {
            if (other != player)
                FUN_004fd659(other, 0, kind);
            else
                FUN_004fd659(player, counts[kind], kind);
        }
    }
}

void EEGraphicalGoalManager::FUN_004fd659(U32 player, U32 count, U32 kind)
{
    std::vector<EEGraphicalGoal>::iterator goal = FUN_004fe020(player, kind).begin();

    while (FUN_004fe03c(player, kind) > count) {
        (*goal).FUN_004fcc1a();
        goal = FUN_004fe020(player, kind).erase(goal);
    }
}

void EEGraphicalGoalManager::FUN_004fd6c5()
{
    Players::iterator player;
    Kinds::iterator kind;

    FUN_004fcdf9(EEWorld::DAT_00918300.mOwnPlayer);
    for (player = mGoals.begin(); player != mGoals.end(); player++)
        for (kind = (*player).second.begin(); kind != (*player).second.end(); kind++)
            for (std::vector<EEGraphicalGoal>::iterator goal = (*kind).second.begin(); goal != (*kind).second.end();
                 goal++)
                (*goal).FUN_004fcc29();
}

const float EEGraphicalGoalManager::DAT_0082c238 = 0.4f;
const float EEGraphicalGoalManager::DAT_0082c23c = 0.02f;
