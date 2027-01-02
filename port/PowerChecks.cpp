// What The Art of Conquest's powers do, played through in a game.
#include "PowerChecks.h"

#include "GameChecks.h"

#include "../src/aoc/PowerMessages.h"
#include "../src/aoc/Powers.h"
#include "../src/ee/Class_0052198c.h"
#include "../src/ee/DbRows.h"
#include "../src/ee/EECivilizationManager.h"
#include "../src/ee/EEComplexUnit.h"
#include "../src/ee/EEMap.h"
#include "../src/ee/EEMessages.h"
#include "../src/ee/EEPhysics.h"
#include "../src/ee/EEPlayer.h"
#include "../src/ee/EESMCondition.h"
#include "../src/ee/EESMEffect.h"
#include "../src/ee/EESMObject.h"
#include "../src/ee/EEScenarioManager.h"
#include "../src/ee/EESelectedGroup.h"
#include "../src/ee/EETechTree.h"
#include "../src/ee/EEUnitClass.h"
#include "../src/ee/EEUnitClassUpgrade.h"
#include "../src/ee/EEWorld.h"
#include "../src/ee/EmpireEarth.h"
#include "../src/ee/RTSTile.h"
#include "../src/ee/UnitAIWords.h"
#include "../src/ee/UnitClassRows.h"
#include "../src/ee/UnitFunctions.h"

namespace {

const U32 kBegin = 40;
const S32 kFanatic = 24;                        // dbobjects: what the checks make
const S32 kMarine = 31;
const S32 kKnight = 744;                        // a crusader
const S32 kSoldier = 679;
const S32 kTechSoldier = 9094;                  // dbtechtree
const S32 kTechDamageControl = 15025;
const S32 kDockShip = 730;

class Checks : public GameChecks {
public:
    Checks() : GameChecks("power") {}
    void Tick(U32 tick);

private:
    S32 CountCitizens();
    bool FillsTexts();

    S32 mBefore;
    bool mHasConverted = false;
};

// Free land for all of it, next to the player's capitol
S32 Checks::CountCitizens()
{
    S32 count = 0;
    for (EEUnit *unit = (EEUnit *)mOwn->mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext)
        count += unit->mClass->mIndex == kCitizen || unit->mClass->mIndex == kFemaleCitizen;
    return count;
}

// A scenario's text with numbers in it: of an object and a condition that are only there for this
bool Checks::FillsTexts()
{
    const U32 kObject = 9001;
    const U32 kCondition = 9002;
    EEScenarioManager *manager = EEWorld::DAT_00918300.mScenarioManager;
    EEComplexUnit *priest = At("priest");
    EESMObject object;
    EESMCondition condition;
    EESMEffect effect;

    object.mID = kObject;
    object.mUnits.push_back(priest->mUnitID);
    object.mInRange = 1;
    object.mRangeTo = 1000000;
    condition.mID = kCondition;
    condition.mKind = kConditionQuantity;
    condition.mQuantity = kMostGatherers;
    condition.mPlayers = mOwn->mPlayerNumber + 6;
    effect.mText = "a /#OA9001 b /#PA9002 c /#OC9001/#OC9003 d /#OA";
    manager->mObjects.push_back(&object);
    manager->mConditions.push_back(&condition);

    std::string text(effect.GetFilledText());

    manager->mObjects.pop_back();
    manager->mConditions.pop_back();
    return text == "a " + std::to_string(priest->mHitPoints) + " b " + std::to_string(mOwn->mMostGatherers) + " c 1 d /#OA";
}

void Checks::Tick(U32 tick)
{
    FindMade();

    if (tick == kBegin) {
        FindPlayers();
        Say("place", FindPlace(9));
        bool hasAll = true;
        for (U32 power = kPowerFlamingArrows; power < kPowersEnd; power++) {
            if (power == kPowerSlavery) {       // he learns that one
                Give(mOther, power);
                continue;
            }
            Give(mOwn, power);
            hasAll &= HasPower(mOwn, power);
        }
        Say("given", hasAll && HasPower(mOther, kPowerSlavery) && !HasPower(mOwn, kPowerSlavery));
        for (S32 resource = kFood; resource <= kIron; resource++)
            mOwn->FUN_0042f783(resource, 20000);

        EEUnitClassUpgrade *marine = mOwn->GetUpgrade(kMarine);
        Say("Pathfinding", marine->CanEnter(kTerrainCliff) && marine->CanEnter(EEUnitClassUpgrade::kThroughWoods)
                               && mOther->GetUpgrade(kMarine)->CanEnter(kTerrainCliff) == HasPower(mOther, kPowerPathfinding));
        Say("Conquistadors", mOwn->GetUpgrade(312)->GetPower() == 100);

        S32 price = GetMarketPrice(mOwn, kFood, false);
        S32 food = mOwn->mResources[kFood];
        S32 gold = mOwn->mResources[kGold];
        Order(EEMExchangeResources(false, kFood, false));
        Say("Market buys", mOwn->mResources[kFood] == food + 100 && mOwn->mResources[kGold] == gold - price);
        for (U32 i = 0; i < 10; i++)
            Order(EEMExchangeResources(false, kFood, true));
        Say("Market's price rises", GetMarketPrice(mOwn, kFood, false) > price);
        gold = mOwn->mResources[kGold];
        Order(EEMExchangeResources(true, kWood, true));
        Say("Market sells", mOwn->mResources[kGold] > gold);

        Make("fanatic", kFanatic, mOwn, mX - 7, mY - 6);
        Make("hidden", kMarine, mOwn, mX - 6, mY + 7);
        Make("citizen", kCitizen, mOwn, mX + 7, mY + 7);
        Make("converter", kKnight, mOwn, mX - 9, mY);
        Make("convert", kCitizen, mOther, mX - 6, mY);
        Make("fighter", kKnight, mOwn, mX + 8, mY - 5);
        Make("victim", kCitizen, mOther, mX + 6, mY - 5);
        Make("farm", kRoboticFarm, mOwn, mX, mY - 6, true);
        Make("priest", kPriest, mOwn, mX, mY + 1);
        Make("center", kTownCenter, mOther, mX + 4, mY + 2, true);
        Make("airport", kAirport, mOwn, mX - 2, mY + 6, true);
        Make("lost", kMarine, mOwn, mX + 8, mY - 1);
    }
    if (tick == kBegin + 2) {
        Say("texts with numbers", FillsTexts());
        At("priest")->SetPower(At("priest")->mUpgrade->GetPower());
        At("converter")->SetPower(At("converter")->mUpgrade->GetPower());
        mBefore = At("fanatic")->mHitPoints;
        Select("fanatic");
        Order(EEMGoFanatic());
        Say("Fanaticism begins", IsFanatic(At("fanatic")) && At("fanatic")->mHitPoints == (S32)(mBefore * 0.75f));
        Attack("converter", "convert", true);
        Attack("fighter", "victim", false);
        Attack("priest", "center", false);
        Attack("airport", "center", false);
        Say("Paratroopers", At("airport")->FUN_005e154f(4) != NULL);

        S32 food = mOwn->mResources[kFood];
        At("lost")->FUN_00616c31(true, false, false);
        Say("Insurance", mOwn->mResources[kFood] > food);
        EEComplexUnit *citizen = At("citizen");
        mOwn->mTechTree->FUN_004019a1(kTechSoldier)->FUN_005bf31e();     // whatever the epoch
        mOwn->mTechTree->FUN_004019a1(kTechDamageControl)->FUN_005bf31e();
        citizen->FUN_005f077c(kTechSoldier);
        citizen->SetUnknown27c(100);
        mOwn->mTechTree->FUN_005bc4b6(kTechDamageControl);
        Say("Damage Control", mOwn->GetUpgrade(kDockShip)->mRegeneration == 10);
    }
    if (tick == kBegin + 10) {
        EEComplexUnit *capitol = Find(mOwn, kCapitol)->mComplexUnit;
        EETechTreeNode *node = mOwn->mTechTree->FUN_004019a1(EEUnitClass::DAT_009418a0[kCitizen]->mTech);
        Say("Bundeswehr", Find(mOwn, kSoldier) != NULL && At("citizen") == NULL);
        mOwn->mSelection->FUN_005f6dfc();
        mOwn->mSelection->FUN_005f9329(capitol, false);
        S32 price = node->FUN_005be8b4(100, kCapitol, 1.0f);
        Order(EEMJITManufacturing());
        Say("Just In Time costs", mOwn->mIsInHurry && node->FUN_005be8b4(100, kCapitol, 1.0f) == (S32)(price * GetHurryPrice()));
        mBefore = CountCitizens();
        capitol->FUN_005e8908(node->mData->mId, false);
        EEMSelectUnit message(capitol->GetUnitID());
        message.SetOriginatingSlot(mOwn->mUnknown464);
        message.mSelectionSerial = 0;           // as it is: the orders after it are for the same selection
        message.FUN_004b18c5();
        Say("Just In Time ends", !mOwn->mIsInHurry);
    }
    if (tick == kBegin + 20)
        Say("Just In Time", CountCitizens() > mBefore);
    if (tick == kBegin + 400) {
        Say("Crusaders fight", At("victim") == NULL || At("victim")->mHitPoints < At("victim")->mUpgrade->mHitPoints);
        Say("Camouflage", IsCamouflaged(At("hidden")) && At("hidden")->IsHidden());
    }
    if (tick > kBegin + 2 && At("convert") != NULL)
        At("convert")->FUN_005f0c73();         // his player would send him away
    // it's another unit when it's the other player's
    if (tick > kBegin + 2 && At("convert") == NULL && At("converter") != NULL && At("converter")->mPower < At("converter")->mUpgrade->GetPower())
        mHasConverted = true;
    if (tick == kBegin + 1100) {
        Say("Crusaders convert", mHasConverted);
        Say("Fanaticism ends", At("fanatic") != NULL && !IsFanatic(At("fanatic")));
        // it takes him about a hundred times to convert a center
        EEComplexUnit *priest = At("priest");
        EEComplexUnit *center = At("center");
        Say("Adaptation begins", priest->GetState() == kStateConvertEnemyUnit);
        EEComplexUnit *settlement = FUN_00638670(center, mOwn->mPlayerNumber, true);
        Say("Adaptation", settlement->mClass->mIndex == kSettlement && settlement->GetPlayer() == mOwn && HasPower(mOwn, kPowerSlavery));
    }
}

Checks sChecks;

}

void CheckPowers(U32 tick)
{
    sChecks.Tick(tick);
}
