#include "EEGraphicalGoal.h"

#include "../lle/GETransformation.h"
#include "EEE3DIcon.h"
#include "EEE3DMarchingLine.h"
#include "EEEffectManager.h"
#include "EEGraphicEffect.h"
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

S32 EEGraphicalGoalManager::FUN_00628e89(U32 major, U32 minor)
{
    return keseOK;
}

void EEGraphicalGoalManager::FUN_004fcd9c(U32 player, U32 index, U32 kind)
{
    if (index >= FUN_004fe03c(player, kind))
        FUN_004fe020(player, kind).push_back(EEGraphicalGoal(kind, player));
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
