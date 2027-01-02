#include "ComputerAttacks.h"

#include "../common/Edition.h"
#include "../ee/DbRows.h"
#include "../ee/EEAIContinent.h"
#include "../ee/EEAIContinentManager.h"
#include "../ee/EECPASTargetUnit.h"
#include "../ee/EECPAttackSubGroup.h"
#include "../ee/EECPAttackSubGroupUnit.h"
#include "../ee/EECalamityClass.h"
#include "../ee/EECalamityManager.h"
#include "../ee/EEComplexUnit.h"
#include "../ee/EEPhysics.h"
#include "../ee/EEPlayer.h"
#include "../ee/EETechTree.h"
#include "../ee/EEUCBasicPriest.h"
#include "../ee/EEUCGate.h"
#include "../ee/EEUGCastCalamity.h"
#include "../ee/EEUGUnloadTransport.h"
#include "../ee/EEUnitClass.h"
#include "../ee/EEUnitSet.h"
#include "../ee/EEWorldTable.h"
#include "../ee/EmpireEarth.h"
#include "../ee/UnitAIWords.h"
#include "../ee/UnitClassRows.h"
#include "Calamities.h"
#include "Paratroopers.h"
#include "Powers.h"

const float kConversionChance = 0.35f;
const U32 kSpecialsRow = 84;                    // dbworld: the chances of flaming arrows and of Fanaticism
const float kCapitalShipChance = 0.25f;
const S32 kCapitalShipCalamity = 30;            // dbcalamity
const S32 kLogicBombCalamity = 28;
const S32 kExplosivesCalamity = 29;
const S32 kLogicBombTechnology = 15016;         // dbtechtree
const S32 kExplosivesTechnology = 10106;
const S32 kCyberNinja = 748;                    // dbobjects
const S32 kExplosivesExpert = 771;
const float kSabotageChance = 0.65f;

static float GetPart()
{
    return gPhysicsThread->mRandom.Generate();
}

bool ConvertsTarget(EEComplexUnit *unit, EEComplexUnit *target)
{
    if (!IsCrusader(unit->mClass))
        return false;
    EEUCBasicPriest *priest = dynamic_cast<EEUCBasicPriest *>(unit->mClass);
    bool isProtected = false;

    return priest != NULL && priest->FUN_00600381(unit, target, &isProtected) && GetPart() <= kConversionChance;
}

static bool CanPay(EEComplexUnit *unit, EECalamityClass *calamity)
{
    return calamity != NULL && unit->mPower >= calamity->FUN_004a8a22();
}

// The next shot is the special one
static void TakeSpecial(EEComplexUnit *unit, EECalamityClass *calamity)
{
    unit->mPower -= calamity->FUN_004a8a22();
    unit->mConquest355 = true;
}

// in aoc:0045b5e6
void UseSpecialAttack(EEComplexUnit *unit, EEComplexUnit *target)
{
    if (!IsConquest())
        return;
    const S32 kind = unit->mClass->mIndex;
    EECalamityManager *calamities = EECalamityManager::Instance();

    if ((kind == kFlamingSimpleBowman || kind == kFlamingCompositeBow || kind == kFlamingLongBow) && target->mClass->Slot54()) {
        EECalamityClass *arrows = calamities->FUN_004a8fb7(kFlamingArrowsCalamity);

        if (CanPay(unit, arrows) && DAT_00917570.FUN_004a7618(target->mClass->mIndex, arrows->FUN_004a8a2c())
            && GetPart() <= DAT_00917bb0.GetField_0(kSpecialsRow))
            TakeSpecial(unit, arrows);
        return;
    }
    if (CanBeFanatic(unit) && !IsFanatic(unit) && GetPart() <= DAT_00917bb0.GetField_4(kSpecialsRow)) {
        GoFanatic(unit);
        return;
    }
    if (IsCapitalShip(unit->mClass)) {
        EECalamityClass *special = calamities->FUN_004a8fb7(kCapitalShipCalamity);

        // not for what an ordinary shot destroys
        if (unit->mClass->mField_dc != NULL && target->mHitPoints > unit->mClass->mField_dc->mAttack && CanPay(unit, special)
            && GetPart() <= kCapitalShipChance)
            TakeSpecial(unit, special);
    }
}

// How good a building is for a logic bomb or explosives. aoc:0046307d
static float GetSabotageValue(EEComplexUnit *target)
{
    EETechTreeNode *node = target->FUN_0040dce7();

    if (node != NULL && node->mData->mKind == kTechWonder)
        return 1.0f;
    if (target->mClass->mUnknown61e)
        return 0.9f;
    if (dynamic_cast<EEUCGate *>(target->mClass) != NULL)
        return 0.8f;
    switch (target->mClass->mIndex) {
    case 62:
        return 0.6f;
    case 60:
        return 0.5f;
    case 39:
        return 0.4f;
    case 34: case 36: case 54: case 63: case 64: case 65: case 66: case 68: case 69: case 586: case kSpaceDock:
        return (float)target->mHitPoints / (target->mClass->GetHitPoints() * 100.0f) + 0.7f;      // where units are made
    }
    return 0.0f;
}

bool SabotagesBuilding(EECPAttackSubGroupUnit *unit)
{
    if (!IsConquest() || unit->mUnit == NULL)
        return false;
    EEComplexUnit *from = unit->mUnit;
    const bool isBomb = from->mClass->mIndex == kCyberNinja;

    if ((!isBomb && from->mClass->mIndex != kExplosivesExpert) || GetPart() > kSabotageChance)
        return false;
    EEUnitCalamityClass *calamity = dynamic_cast<EEUnitCalamityClass *>(
        EECalamityManager::Instance()->FUN_004a8fb7(isBomb ? kLogicBombCalamity : kExplosivesCalamity));
    if (!CanPay(from, calamity))
        return false;

    EEComplexUnit *best = NULL;
    float bestValue = 0.0f;
    for (S32 i = (S32)unit->mGroup->mTargets.size() - 1; i >= 0; i--) {
        EEComplexUnit *target = unit->mGroup->mTargets[i]->mUnit;

        if (from->FUN_005ec9bb(target, true) || !calamity->Slot4c(from, target))
            continue;
        float value = GetSabotageValue(target);
        if (value > bestValue) {
            bestValue = value;
            best = target;
        }
    }
    if (best == NULL)
        return false;
    unit->SetTarget(best);

    EEUnitGoal *goal = new EEUGCastCalamity(from, best, from->GetTileX(), from->GetTileY(),
                                            isBomb ? kLogicBombTechnology : kExplosivesTechnology, true);
    if (unit->mGroup->FUN_0045cbea(from, goal, 0, kStatePrepareToMove))
        return true;
    delete goal;
    return false;
}

bool DropsAtTarget(EECPAttackSubGroupUnit *unit, EEComplexUnit *target)
{
    const U2DPoint<S32> tile = target->GetTilePoint();
    EEAIContinent *continent = DAT_00917bc8.FUN_0041c537(tile.GetX(), tile.GetY());

    if (continent == NULL || continent->mKind != kContinentLand)
        return false;
    EEUGUnloadTransport *goal = new EEUGUnloadTransport(unit->mUnit, tile.GetX(), tile.GetY(), false);
    if (goal->FUN_00615cbc()) {
        unit->SetTarget(target);
        if (unit->mGroup->FUN_0045cbea(unit->mUnit, goal, 0, kStateFly))
            return true;
    }
    delete goal;
    return unit->mTarget != NULL;
}

// in aoc:00478dc8
int GetCitizensSoldier(EEComplexUnit *citizen)
{
    const DbCivPowerRow *row = HasPower(citizen->GetPlayer(), kPowerBundeswehr) ? GetPower(kPowerBundeswehr) : NULL;

    if (row == NULL)
        return 0;
    for (S32 i = citizen->mClass->mBuildTechCount - 1; i >= 0; i--) {
        EETechTreeNode *node = citizen->GetPlayer()->mTechTree->FUN_004019a1(citizen->mClass->mBuildTechs[i]);

        if (node != NULL && node->mData->mKind == kTechOrder && node->mData->mField_9c == row->tech && node->FUN_005be746())
            return node->GetId();
    }
    return 0;
}
