#include "EECPUSFavoriteUnitsScreen.h"

#include "EEAIFOUnitSelectionScreener.h"
#include "EECPCivilizationManager.h"
#include "EECPExplorationManager.h"
#include "EECPUMGatherUnitsScreenBase.h"
#include "EECPUnitManager.h"
#include "EEComputerPlayer.h"
#include "EETechTree.h"
#include "EEUnitClass.h"
#include "EEUnitSet.h"
#include "UnitAIWords.h"
#include "UnitClassRows.h"
#include "UnitFamilies.h"
#ifdef PORT
#include "../common/Edition.h"
#endif

// EEUnitSetManager's sets of what fights where (our names)
enum { kSetFightsOnLand = 0x73, kSetFightsAtSea = 0x74, kSetFightsInAir = 0x75 };
#ifdef PORT
enum { kSetFightsInSpace = 0x98 };
#endif

bool EEAIFOFavoriteUnitScreener::FUN_0042d99d(EEUnitClass *unitClass) const
{
    bool result = false;
    EECPUSFavoriteUnitsScreen screen(mInAir, mOnWater, mOnLand);

    if (unitClass->mEpoch <= mEpoch && mEpoch - unitClass->mEpoch <= mAge && unitClass->mSpeed != 0.0f
        && unitClass->mAttack > 0 && unitClass->mClassType != kClassLandCitizen
        && unitClass->mClassType != kClassNavalCitizen) {
        if (unitClass->mTerrain & kUnitInAir)
            result = mInAir;
        else if (unitClass->mTerrain & kUnitOnWater)
            result = mOnWater;
#ifdef PORT
        else if (unitClass->mTerrain & kUnitInSpace)
            result = mInSpace;
#endif
        else
            result = mOnLand;
        if (result) {
            S32 technology = unitClass->GetTech();
            EETechTree *techTree = mPlayer->GetTechTree();

            result = false;

            EETechTreeNode *node = techTree->FUN_004019a1(technology);

            if (node != NULL && !node->FUN_005be74a() && !node->mIsObsoleteInEditor) {
                EEUnitClass *building = EEUnitClass::DAT_009418a0[node->FUN_0042e31f(0)];

                if (building != NULL) {
                    EETechTreeNode *maker = mPlayer->GetTechTree()->FUN_004019a1(building->GetTech());

                    if (maker != NULL) {
                        if (maker->FUN_005be74a() || node->mIsObsoleteInEditor) {
                            // it can't build where that is made, but may have one
                            EECPUnitManager *units = mPlayer->mCivilization->mUnits;
                            std::deque<EEComplexUnit *> *buildings = units->FUN_0048f8af(node->FUN_0042e31f(0));

                            result = buildings != NULL && buildings->size() > 0;
                            if (!result)
                                goto done;
                        }
                        if (unitClass->mTerrain & kUnitInAir)
                            result = screen.FUN_0042d629(unitClass);
                        else if (unitClass->mTerrain & kUnitOnWater)
                            result = screen.FUN_0042d732(unitClass);
#ifdef PORT
                        else if (unitClass->mTerrain & kUnitInSpace)
                            result = screen.FightsInSpace(unitClass);
#endif
                        else
                            result = screen.FUN_0042d833(unitClass);
                    }
                }
            }
        }
    }
done:
    return result;
}

bool EECPUSFavoriteUnitsScreen::FUN_0042d629(EEUnitClass *unitClass)
{
    bool result = false;
    S32 family = unitClass->mField_224;

    if (unitClass->mSpeed != 0.0f && unitClass->mAttack > 0) {
        if (family == kFamilyHero || unitClass->mUnknown61f || unitClass->mConversionPercent != 0.0f
            || unitClass->mClassType == kClassLandPriest || unitClass->mClassType == kClassNavalPriest
            || unitClass->mClassType == kClassHelicopterPriest || unitClass->mAmmoType == 7 || unitClass->mIsInSet81
            || family == kFamily3 || unitClass->FUN_00404b37() || unitClass->mFamily == 22) {
            result = false;
        } else {
            result = true;
            switch (unitClass->mField_224) {
            case kFamily3:
            case kFamily16:
            case kFamily20:
            case kFamily28:
            case kFamily30:
                result = false;
                break;
            default:
                if (!DAT_00917570.FUN_0040dd73(kSetFightsInAir)->FUN_0042e394())
                    result = DAT_00917570.FUN_0040dd73(kSetFightsInAir)->FUN_0052bfa4(unitClass->mIndex) == false;
            }
        }
    }
    return result;
}

bool EECPUSFavoriteUnitsScreen::FUN_0042d732(EEUnitClass *unitClass)
{
    bool result = false;
    S32 family = unitClass->mField_224;

    if (unitClass->mSpeed != 0.0f && unitClass->mAttack > 0) {
        if (family == kFamilyHero || unitClass->mIsInSet81 || unitClass->mUnknown61f
            || unitClass->mConversionPercent != 0.0f || unitClass->mClassType == kClassLandPriest
            || unitClass->mClassType == kClassNavalPriest || unitClass->mClassType == kClassHelicopterPriest
            || family == kFamily3 || unitClass->FUN_00404b37() || unitClass->mFamily == 22) {
            result = false;
        } else {
            result = true;
            switch (unitClass->mField_224) {
            case kFamily3:
            case kFamily13:
            case kFamily16:
            case kFamily20:
            case kFamily28:
            case kFamily30:
                result = false;
                break;
            default:
                if (!DAT_00917570.FUN_0040dd73(kSetFightsAtSea)->FUN_0042e394())
                    result = DAT_00917570.FUN_0040dd73(kSetFightsAtSea)->FUN_0052bfa4(unitClass->mIndex) == false;
            }
        }
    }
    return result;
}

bool EECPUSFavoriteUnitsScreen::FUN_0042d833(EEUnitClass *unitClass)
{
    bool result = false;
    S32 family = unitClass->mField_224;

    if (unitClass->mSpeed != 0.0f && unitClass->mAttack > 0) {
        if (family == kFamilyHero || unitClass->mIsInSet81 || unitClass->mUnknown61f
            || unitClass->mConversionPercent != 0.0f || family == kFamily1
            || family == kFamily3 || family == kFamily20
            || family == kFamily13 || family == kFamily16 || unitClass->FUN_00404b37()
            || unitClass->mFamily == 22) {
            result = false;
        } else {
            result = true;
            switch (unitClass->mField_224) {
            case kFamily3:
            case kFamily13:
            case kFamily16:
            case kFamily20:
            case kFamily28:
            case kFamily30:
                result = false;
                break;
            default:
                if (!DAT_00917570.FUN_0040dd73(kSetFightsOnLand)->FUN_0042e394())
                    result = DAT_00917570.FUN_0040dd73(kSetFightsOnLand)->FUN_0052bfa4(unitClass->mIndex) == false;
                if (result == true && unitClass->FUN_006264ed()
                    && !DAT_00917570.FUN_0040dd73(kSetFightsInAir)->FUN_0042e394())
                    result = DAT_00917570.FUN_0040dd73(kSetFightsInAir)->FUN_0052bfa4(unitClass->mIndex) == false;
            }
        }
    }
    return result;
}

#ifdef PORT
// aoc:0042ad11
bool EECPUSFavoriteUnitsScreen::FightsInSpace(EEUnitClass *unitClass)
{
    if (unitClass->mSpeed == 0.0f || unitClass->mAttack <= 0 || unitClass->mIsInSet81 || unitClass->mUnknown61f
        || unitClass->mConversionPercent != 0.0f || unitClass->GetIsPriest() || unitClass->FUN_00404b37()
        || unitClass->mFamily == 22)
        return false;
    switch (unitClass->mField_224) {
    case kFamily3:
    case kFamily13:
    case kFamily16:
    case kFamily20:
    case kFamilyHero:
    case kFamily28:
    case kFamily30:
        return false;
    }

    EEUnitSet *others = DAT_00917570.FUN_0040dd73(kSetFightsInSpace);

    return others->FUN_0042e394() || !others->FUN_0052bfa4(unitClass->mIndex);
}
#endif

bool EEAIFOCurrentlyBuildableUnitScreener::FUN_0042d99d(EEUnitClass *unitClass) const
{
    bool result = false;

    if (unitClass->mEpoch <= mPlayer->GetTechTree()->GetCurrentEpoch() && unitClass->mSpeed != 0.0f
        && (unitClass->mField_2eb || unitClass->mField_2ec || unitClass->FUN_00404b37())) {
        EETechTreeNode *node = mPlayer->GetTechTree()->FUN_004019a1(unitClass->GetTech());

        if (node != NULL && !node->FUN_005be74a() && !node->mIsObsoleteInEditor) {
            EEUnitClass *building = EEUnitClass::DAT_009418a0[node->FUN_0042e31f(0)];

            if (building != NULL) {
                EETechTreeNode *maker = mPlayer->GetTechTree()->FUN_004019a1(building->GetTech());

                if (maker != NULL) {
                    if (maker->FUN_005be74a() || node->mIsObsoleteInEditor) {
                        EECPUnitManager *units = mPlayer->mCivilization->mUnits;
                        std::deque<EEComplexUnit *> *buildings = units->FUN_0048f8af(node->FUN_0042e31f(0));

                        result = buildings != NULL && buildings->size() > 0;
                        if (!result)
                            goto done;
                    }
                    if (unitClass->mTerrain & kUnitInAir
#ifdef PORT
                        && (IsConquest() ? building->mClassType == kClassNavalBuilding && building->mField_344 != 0
                                         : building->mIndex == kAircraftCarrier1 || building->mIndex == kAircraftCarrier2)) {
#else
                        && (building->mIndex == kAircraftCarrier1 || building->mIndex == kAircraftCarrier2)) {
#endif
                        // what flies from a carrier only with one
                        EEComputerPlayer *player = mPlayer;
                        EECPUGatheAircraftCarriersCount gather(player, true, true);

                        player->mCivilization->mUnits->FUN_0048f18f(gather);
                        S32 total = gather.GetTotal();

                        result = total != 0;
                        if (!result)
                            goto done;
                    }
                    switch ((U32)unitClass->mClassType) {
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
#ifdef PORT
                    case kClassCapitalShip:
                    case kClassSpaceCarrier:
                    case kClassSpaceTransport:
                    case kClassSpaceFighter:
#endif
                        result = unitClass->mFamily != 22;
                        break;
                    default:
                        result = false;
                    }
                }
            }
        }
    }
done:
    return result;
}

// Nothing for a fight, and nothing older than the epoch before the player's.
bool EEAIFOAcceptableComputerPlayerExplorerUnitScreener::FUN_0042d99d(EEUnitClass *unitClass) const
{
    bool result = EEAIFOCurrentlyBuildableUnitScreener::FUN_0042d99d(unitClass);

    if (result) {
        if (unitClass->mClassType == kClassLandCitizen || unitClass->mClassType == kClassNavalCitizen
            || unitClass->mEpoch < mPlayer->GetTechTree()->GetCurrentEpoch() - 1 || unitClass->FUN_00605692() > 1
            || unitClass->FUN_00622017(kStateFindUnexploredArea) == NULL || unitClass->mUnknown61f
            || unitClass->mField_3a0 != 0.0f || unitClass->mIsInSet81
#ifdef PORT
            || (IsConquest() && (unitClass->mIndex == kSpaceTransport || unitClass->mField_224 == kFamilyMedievalFieldWeapon))
#endif
            ) {
            result = false;
        } else {
            result = true;
            switch ((U32)unitClass->mField_224) {
            case kFamily1:
            case kFamily3:
            case kFamily10:
            case kFamily13:
            case 14:
            case kFamily15:
            case kFamily16:
            case kFamily20:
            case 25:
            case 26:
            case kFamilyHero:
                result = false;
                break;
            }
        }
    }
    return result;
}
