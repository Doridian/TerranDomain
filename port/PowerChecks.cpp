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
#include "../src/ee/EEUCTransport.h"
#include "../src/ee/EEUGBuildRepair.h"
#include "../src/ee/EEUGLoadTransport.h"
#include "../src/ee/EEUGUnloadTransport.h"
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
const S32 kTechBaseMissile = 13019;
const S32 kTechSpaceDock = 15000;
const S32 kTechDamageControl = 15025;
const S32 kTechRoboticFarming = 15036;
const S32 kDockShip = 730;

class Checks : public GameChecks {
public:
    Checks() : GameChecks("power") {}
    void Tick(U32 tick);

private:
    S32 CountCitizens();
    void Train(const char *base);               // a missile, at once
    S32 CountMissiles();
    bool IsPopulationRight();
    bool FillsTexts();
    EEComplexUnit *FindFarm(S32 number);        // a robotic one, of the eight around the granary
    S32 CountFarms(S32 hitPoints);              // those with at least as many

    S32 mBefore;
    bool mHasConverted = false;
    S32 mHitPoints;                             // of what the missile hits
    U2DPoint<S32> mTarget;                      // of the second one
    U2DPoint<S32> mFar;                         // where the teleporter sends to
};

// Free land for all of it, next to the player's capitol
S32 Checks::CountCitizens()
{
    S32 count = 0;
    for (EEUnit *unit = (EEUnit *)mOwn->mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext)
        count += unit->mClass->mIndex == kCitizen || unit->mClass->mIndex == kFemaleCitizen;
    return count;
}

EEComplexUnit *Checks::FindFarm(S32 number)
{
    U2DPoint<S32> place;

    FUN_00636c0e(U2DPoint<S32>(At("granary")->GetTileX(), At("granary")->GetTileY()), number, place);
    for (EEUnit *unit = (EEUnit *)mOwn->mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext)
        if (unit->mClass->mIndex == kRoboticFarm && place.IsAt(U2DPoint<S32>(unit->mTileX, unit->mTileY)))
            return unit->mComplexUnit;
    return NULL;
}

S32 Checks::CountFarms(S32 hitPoints)
{
    S32 count = 0;
    for (S32 i = 1; i <= 8; i++)
        count += FindFarm(i) != NULL && FindFarm(i)->mHitPoints >= hitPoints;
    return count;
}

// A scenario's text with numbers in it: of an object and a condition that are only there for this
void Checks::Train(const char *base)
{
    mOwn->mTechTree->FUN_004019a1(kTechBaseMissile)->FUN_005bf31e();
    At(base)->FUN_005f077c(kTechBaseMissile);
    At(base)->SetUnknown27c(100);
}

S32 Checks::CountMissiles()
{
    S32 count = 0;

    for (EEUnit *unit = (EEUnit *)mOwn->mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext)
        count += unit->mClass->mIndex == kBaseMissile && unit->mHitPoints > 0;
    return count;
}

// What the player counts as it goes is what there is
bool Checks::IsPopulationRight()
{
    S32 population = 0;

    for (EEUnit *unit = (EEUnit *)mOwn->mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext)
        if (unit->mHitPoints > 0)
            population += unit->mClass->FUN_00605692();
    return population == mOwn->mUnknownb10;
}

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
        Say("no space docks without space", !mOwn->mTechTree->FUN_004019a1(kTechSpaceDock)->mUnknown1d);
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
    if (tick == kBegin + 410 && FindPlace(6)) {
        mOwn->mTechTree->FUN_004019a1(kTechRoboticFarming)->FUN_005bf31e();
        mOwn->mTechTree->FUN_005bc4b6(kTechRoboticFarming);
        EETechTreeNode *node = mOwn->mTechTree->FUN_004019a1(EEUnitClass::DAT_009418a0[kRoboticFarm]->mTech);
        node->FUN_005bf31e();
        node->mEpoch = mOwn->mTechTree->GetCurrentEpoch();
        Make("granary", kGranary, mOwn, mX, mY, true);
        Make("builder", kCitizen, mOwn, mX - 5, mY);
    }
    if (tick == kBegin + 420 && FindPlace(5)) {
        Make("teleporter", kTeleporter, mOwn, mX, mY, true);
        Make("traveller", kMarine, mOwn, mX + 3, mY);
        Make("watcher", kMarine, mOwn, mX + 2, mY + 3);
    }
    if (tick == kBegin + 422) {
        std::vector<EEComplexUnit *> units(1, At("traveller"));
        At("teleporter")->SetPower(kTeleportPower);
        EEUGLoadTransport *load = new EEUGLoadTransport(At("teleporter"), units, true);
        At("teleporter")->FUN_005f05bd(load, false, 0);
        At("teleporter")->EnterState(kStatePrepareToMove);
        At("traveller")->FUN_005f05bd(load->FUN_0060a9cf(), false, 0);
        At("traveller")->EnterState(kStatePrepareToMove);
        mFar = U2DPoint<S32>(At("granary")->GetTileX() - 4, At("granary")->GetTileY() - 4);
    }
    if (tick == kBegin + 700) {
        EEComplexUnit *teleporter = At("teleporter");
        Say("the teleporter is entered", teleporter->FUN_0042e347() == 1);
        Say("only to what is seen", teleporter->GetClass()->FUN_00404b37()
                                        && dynamic_cast<EEUCTransport *>(teleporter->GetClass())->FUN_0060a15b(teleporter, mFar.GetX(), mFar.GetY())
                                        && !dynamic_cast<EEUCTransport *>(teleporter->GetClass())->FUN_0060a15b(teleporter, 1, 1));
        mBefore = teleporter->mPower;
        teleporter->FUN_005f05bd(new EEUGUnloadTransport(teleporter, mFar.GetX(), mFar.GetY(), true), false, 0);
        teleporter->EnterState(kStatePrepareToMove);
    }
    if (tick == kBegin + 720) {
        EEComplexUnit *traveller = At("traveller");
        Say("the teleporter sends", At("teleporter")->FUN_0042e347() == 0 && traveller != NULL && abs(traveller->GetTileX() - mFar.GetX()) <= 2
                                        && abs(traveller->GetTileY() - mFar.GetY()) <= 2);
        Say("for power", At("teleporter")->mPower < mBefore);
        Say("one teleporter each", !mOwn->FUN_0055574d(EEUnitClass::DAT_009418a0[kTeleporter]->mTech, 32, 1, false, 0, NULL)
                                       && mOwn->mTeleporters == 1);
    }
    if (tick == kBegin + 424 && FindPlace(6)) {
        Make("base", kMissileBaseOfPower, mOwn, mX - 4, mY - 4, true);
        Make("bombed", kTownCenter, mOther, mX + 4, mY + 4, true);
        Make("spotter", kMarine, mOwn, mX - 1, mY + 2);
        mTarget = U2DPoint<S32>(mX + 2, mY - 4);
    }
    if (tick == kBegin + 426)
        Train("base");
    if (tick == kBegin + 440) {
        Say("a missile is made in its base", At("base")->FUN_0042e347() == 1 && CountMissiles() == 1);
        Say("and counts as one of the player's units", IsPopulationRight());
        mHitPoints = At("bombed")->mHitPoints;
        Attack("base", "bombed", false);
    }
    if (tick == kBegin + 800) {
        Say("it's launched and hits", At("base")->FUN_0042e347() == 0 && CountMissiles() == 0
                                          && (At("bombed") == NULL || At("bombed")->mHitPoints < mHitPoints));
        Say("and is gone", IsPopulationRight());
        Train("base");
    }
    if (tick == kBegin + 810) {
        Make("bystander", kMarine, mOther, mTarget.GetX(), mTarget.GetY());
        Make("neighbour", kSettlement, mOther, mTarget.GetX() + 2, mTarget.GetY(), true);
    }
    if (tick == kBegin + 812) {
        mHitPoints = At("neighbour")->mHitPoints;
        Attack("base", "bystander", false);
    }
    if (tick == kBegin + 830)                   // it goes on to where he was
        At("bystander")->FUN_00616c31(true, false, false);
    if (tick == kBegin + 1100) {
        Say("one whose target dies hits the ground", CountMissiles() == 0
                                                         && (At("neighbour") == NULL || At("neighbour")->mHitPoints < mHitPoints));
        Say("and is gone as well", IsPopulationRight());
    }
    if (tick == kBegin + 412)
        At("granary")->mClass->FUN_0061efd9(At("granary"), mOwn);
    if (tick == kBegin + 414) {
        EEComplexUnit *corner = FindFarm(1);
        EEComplexUnit *between = FindFarm(2);
        Say("a granary's robotic farms", CountFarms(1) == 8);
        Say("they face their granary", corner != NULL && between != NULL && corner->GetAnimation() != between->GetAnimation());
        if (corner != NULL) {
            At("builder")->FUN_005f05bd(new EEUGBuildRepair(mOwn, corner, false), false, 0);
            At("builder")->EnterState(kStateMoveToRepairSite);
        }
    }
    if (tick > kBegin + 2 && At("convert") != NULL)
        At("convert")->FUN_005f0c73();         // his player would send him away
    // it's another unit when it's the other player's
    if (tick > kBegin + 2 && At("convert") == NULL && At("converter") != NULL && At("converter")->mPower < At("converter")->mUpgrade->GetPower())
        mHasConverted = true;
    if (tick == kBegin + 1100) {
        Say("Crusaders convert", mHasConverted);
        Say("a citizen builds them, and goes on by itself", CountFarms(100) == 1 && CountFarms(2) == 2);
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
