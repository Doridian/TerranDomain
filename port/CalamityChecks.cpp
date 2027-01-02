#include "CalamityChecks.h"

#include "GameChecks.h"

#include "../src/aoc/Calamities.h"
#include "../src/aoc/EEPMSpaceship.h"
#include "../src/aoc/Paratroopers.h"
#include "../src/ee/EEAirTrafficControl.h"
#include "../src/ee/EEAIContinentManager.h"
#include "../src/ee/EEComplexUnit.h"
#include "../src/ee/EEMap.h"
#include "../src/ee/EEMessages.h"
#include "../src/ee/EEUnitClass.h"
#include "../src/ee/EEUnitClassUpgrade.h"
#include "../src/ee/EETechTree.h"
#include "../src/ee/EEWorld.h"
#include "../src/ee/RTSTile.h"
#include "../src/ee/UnitAIWords.h"
#include "../src/ee/UnitClassRows.h"
#include "../src/lle/GETransformation.h"
#include "../src/lle/GEVector.h"

#include <stdlib.h>

namespace {

const U32 kBegin = 40;
const S32 kMarine = 31;                         // dbobjects
const S32 kBowman = 733;
const S32 kSenator = 761;
const S32 kRiotPolice = 754;
const S32 kNinja = 748;
const S32 kExplosiveExpert = 771;
const S32 kProphet = 216;
const S32 kCuirassier = 312;

const S32 kTechFlamingArrows = 1045;            // dbtechtree
const S32 kTechCloaking = 1085;
const S32 kTechMeteorStorm = 1089;
const S32 kTechConscription = 1920;
const S32 kTechPilum = 4100;
const S32 kTechConquistadors = 7020;
const S32 kTechExplosives = 10106;
const S32 kTechParatroopers = 10107;
const S32 kTechMindControl = 13207;
const S32 kTechSpaceDock = 15000;
const S32 kTechLogicBomb = 15016;
const S32 kTechShipWeapon = 15017;

class Checks : public GameChecks {
public:
    Checks() : GameChecks("calamity") {}
    void Tick(U32 tick);
    void Loaded(U32 tick);                      // of the same game, saved in the middle

private:
    void Cast(const char *who, const char *whom, S32 x, S32 y, S32 technology);
    void CastAt(const char *who, const char *whom, S32 technology);
    bool FindSpace();
    bool IsHurt(const char *name) { return At(name) == NULL || At(name)->mHitPoints < At(name)->mUpgrade->mHitPoints; }
    U32 Count(S32 unitClass);                   // of all players'
    U32 CountOutside(S32 unitClass);            // the first player's
    EEUnit *FindPlane() { return Find((EEPlayer *)EEWorld::DAT_00918300.mPlayers[0], kParatrooperPlane); }

    S32 mSpaceX = 0;
    S32 mSpaceY = 0;
    S32 mSoldier = 0;                           // the class of the paratroopers, and how many there were before
    U32 mSoldiers = 0;
    bool mHasBurned = false;
    bool mHasShot = false;
    bool mHasHacked = false;
    bool mHasHalted = false;
    bool mHasDropped = false;
    bool mHasMeteors = false;
    bool mHasPlane = false;
    bool mHasParachute = false;
    bool mHasHidden = false;
};

void Checks::Cast(const char *who, const char *whom, S32 x, S32 y, S32 technology)
{
    if (At(who) == NULL || (whom != NULL && At(whom) == NULL))
        return;
    Select(who);
    Order(EEMCastCalamity(At(who)->GetUnitID(), whom != NULL ? At(whom)->GetUnitID() : kNoUnit, x, y, technology));
}

void Checks::CastAt(const char *who, const char *whom, S32 technology)
{
    if (At(whom) != NULL)
        Cast(who, whom, At(whom)->mTileX, At(whom)->mTileY, technology);
}

// How high its right side is
static float Lean(EEComplexUnit *unit)
{
    GEVector side;

    unit->GetLocation().Apply(GEVector(1.0f, 0.0f, 0.0f), side);
    return side.GetZ();
}

// Space for two ships, as near as there is
bool Checks::FindSpace()
{
    const S32 kAround = 4;
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    S32 nearest = 1 << 30;

    for (S32 x = kAround; x < map->mSize - kAround; x++) {
        for (S32 y = kAround; y < map->mSize - kAround; y++) {
            S32 distance = (x - mX) * (x - mX) + (y - mY) * (y - mY);
            bool isFree = distance < nearest;
            for (S32 i = -kAround; i <= kAround && isFree; i++) {
                for (S32 j = -kAround; j <= kAround && isFree; j++) {
                    RTSTile *tile = map->GetTile(x + i, y + j);
                    isFree = tile != NULL && !map->IsOnEdge(x + i, y + j) && tile->mTerrainType == kTerrainSpace
                             && tile->mFirstUnit == NULL;
                }
            }
            if (isFree) {
                nearest = distance;
                mSpaceX = x;
                mSpaceY = y;
            }
        }
    }
    return nearest != 1 << 30;
}

U32 Checks::Count(S32 unitClass)
{
    U32 count = 0;
    for (size_t i = 0; i < sizeof(EEWorld::DAT_00918300.mPlayers) / sizeof(EEWorld::DAT_00918300.mPlayers[0]); i++) {
        EEPlayer *player = (EEPlayer *)EEWorld::DAT_00918300.mPlayers[i];
        for (EEUnit *unit = player != NULL ? (EEUnit *)player->mFirstUnit : NULL; unit != NULL; unit = (EEUnit *)unit->mNext)
            count += unit->mClass->mIndex == unitClass && unit->mHitPoints > 0;
    }
    return count;
}

U32 Checks::CountOutside(S32 unitClass)
{
    U32 count = 0;
    for (EEUnit *unit = (EEUnit *)mOwn->mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext)
        count += unit->mClass->mIndex == unitClass && unit->mHitPoints > 0 && unit->mTile != NULL;
    return count;
}

void Checks::Tick(U32 tick)
{
    FindMade();
    if (tick == kBegin) {
        FindPlayers();
        Say("place", FindPlace(7));
        Say("space", FindSpace());
        EEComplexUnit *center = Find(mOwn, kCapitol)->mComplexUnit;
        const EEAIContinentManager &continents = DAT_00917bc8;
        U16 home = continents.GetPlanetAt(center->mTileX, center->mTileY);
        bool isApart = false;
        bool isTogether = true;
        for (S32 x = 0; x < EEWorld::DAT_00918300.GetMap()->mSize; x++)
            for (S32 y = 0; y < EEWorld::DAT_00918300.GetMap()->mSize; y++)
                if (continents.GetPlanetAt(x, y) != 0) {
                    bool isOther = continents.IsOnOtherPlanet(center, x, y);
                    isApart |= isOther;
                    isTogether &= isOther == (continents.GetPlanetAt(x, y) != home);
                }
        Say("a planet's weapons don't reach another", home != 0 && isApart && isTogether);
        Say("space docks can be built", mOwn->mTechTree->FUN_004019a1(kTechSpaceDock)->mUnknown1d);
        for (S32 resource = kFood; resource <= kIron; resource++)
            mOwn->FUN_0042f783(resource, 20000);
        Make("bowman", kBowman, mOwn, mX - 7, mY);
        Make("center", kTownCenter, mOther, mX - 4, mY - 2, true);
        Make("legionnaire", kLegionnaire, mOwn, mX - 1, mY - 6);
        Make("stabbed", kCitizen, mOther, mX + 2, mY - 6);
        Make("police", kRiotPolice, mOwn, mX + 6, mY - 2);
        Make("hacked", kMarine, mOther, mX + 6, mY + 2);
        Make("senator", kSenator, mOwn, mX + 3, mY - 3);
        Make("conscript", kCitizen, mOwn, mX + 4, mY - 1);
        Make("ninja", kNinja, mOwn, mX + 3, mY + 6);
        Make("house", kHouse, mOther, mX, mY + 4, true);
        Make("expert", kExplosiveExpert, mOwn, mX - 5, mY + 4);
        Make("bombed", kHouse, mOther, mX - 3, mY + 3, true);
        Make("cuirassier", kCuirassier, mOwn, mX, mY);
        Make("radio", kRadioMan, mOwn, mX - 1, mY + 1);
        EEUnit *capitol = Find(mOwn, kCapitol);
        Make("guard", kMarine, mOwn, capitol->mTileX - 1, capitol->mTileY - 1);
        Make("prophet", kProphet, mOwn, mX + 1, mY + 1);
        Make("ship", kCapitalShip, mOwn, mSpaceX - 3, mSpaceY);
        Make("enemy", kCapitalShip, mOther, mSpaceX + 3, mSpaceY);
    }
    if (tick == kBegin + 2) {
        const char *casters[] = {"bowman", "legionnaire", "police", "senator", "ninja", "expert", "cuirassier", "radio", "prophet", "ship"};
        for (const char *name : casters) {
            if (At(name) != NULL)
                At(name)->SetPower(100.0f);
            else
                Say(name, false);
        }
        EEComplexUnit *capitol = Find(mOwn, kCapitol)->mComplexUnit;
        capitol->SetPower(100.0f);
        mMade["capitol"] = capitol->GetUnitID();
        CastAt("bowman", "center", kTechFlamingArrows);
        CastAt("legionnaire", "stabbed", kTechPilum);
        CastAt("police", "hacked", kTechMindControl);
        CastAt("senator", "conscript", kTechConscription);
        CastAt("ninja", "house", kTechLogicBomb);
        CastAt("expert", "bombed", kTechExplosives);
        CastAt("ship", "enemy", kTechShipWeapon);
        Cast("cuirassier", NULL, mX, mY, kTechConquistadors);
        Cast("capitol", NULL, capitol->mTileX, capitol->mTileY, kTechCloaking);
        Cast("radio", NULL, mX + 2, mY + 1, kTechParatroopers);
        Cast("prophet", NULL, mSpaceX, mSpaceY, kTechMeteorStorm);
    }
    if (tick > kBegin + 2) {
        if (At("hacked") != NULL && !mHasHacked)
            At("hacked")->FUN_005f0c73();       // his player would send him away
        mHasBurned |= Count(kFlamingArrow) > 0;
        mHasShot |= Count(kSpecialShipWeapon) > 0;
        mHasHacked |= At("hacked") != NULL && IsHacked(At("hacked")) && At("hacked")->mConquest358 == kHaltedByMindControl;
        mHasHalted |= At("house") != NULL && IsHacked(At("house")) && At("house")->mConquest358 == kHaltedByLogicBomb;
        mHasDropped |= Count(kDroppedBomb) > 0;
        mHasMeteors |= Count(805) > 0;
        if (!mHasPlane && FindPlane() != NULL && FindPlane()->mComplexUnit->FUN_0042e347() > 0) {
            mHasPlane = true;
            mSoldier = FindPlane()->mComplexUnit->GetPassenger(0)->mClass->mIndex;
            mSoldiers = CountOutside(mSoldier);
        }
        mHasParachute |= Count(kParachuteBomb) > 0;
        mHasHidden |= At("guard") != NULL && At("guard")->IsHidden();
    }
    if (tick == kBegin + 150) {
        Say("Conquistadors", At("cuirassier") != NULL && At("cuirassier")->mConquest250 > 0.0f);
        Say("Conscription", At("conscript") == NULL && At("senator") != NULL);
    }
    if (tick == kBegin + 1100) {
        Say("Flaming Arrows", mHasBurned && IsHurt("center"));
        Say("Pilum", IsHurt("stabbed") && At("legionnaire") != NULL && !At("legionnaire")->mConquest355);
        Say("Mind Control", mHasHacked);
        Say("Logic Bomb", mHasHalted);
        Say("Planted Explosives", mHasDropped && IsHurt("bombed"));
        Say("Capital Ship Weapon", IsHurt("enemy"));
        Say("Cloaking", mHasHidden);
        Say("Meteor Storm", mHasMeteors);
    }
    if (tick == kBegin + 1900) {
        Say("a plane comes", mHasPlane);
        Say("paratroopers jump", mHasParachute && CountOutside(mSoldier) >= mSoldiers + 6);
        Say("the plane leaves", Count(kParatrooperPlane) == 0);
        Say("Conquistadors ends", At("cuirassier") != NULL && At("cuirassier")->mConquest250 == 0.0f);
        Say("Mind Control ends", At("hacked") == NULL || !IsHacked(At("hacked")));
        Say("Cloaking ends", At("guard") != NULL && !At("guard")->IsHidden());
        Make("carrier", kSpaceCarrier, mOwn, mSpaceX, mSpaceY);
        // for the saved game
        if (At("capitol") != NULL) {
            At("capitol")->SetPower(100.0f);
            Cast("capitol", NULL, At("capitol")->mTileX, At("capitol")->mTileY, kTechCloaking);
        }
    }
    EEComplexUnit *ship = At("ship");
    if (tick == kBegin + 1904) {
        RockShip(ship);
        Say("a hit rocks a ship", ship != NULL && ship->mRoll != 0.0f);
        EEComplexUnit *carrier = At("carrier");
        EEAirTrafficControl *control = carrier != NULL ? mOwn->mAirTrafficControls[carrier->mClass->mField_344 - 1] : NULL;
        const S32 places = control != NULL ? control->mUnknown18 : 0;
        if (carrier != NULL)
            carrier->FUN_00616c31(true, false, false);
        Say("a carrier's places go with it", control != NULL && control->mUnknown18 == places - carrier->mClass->mField_1b0);
        Make("missile", kBaseMissile, mOwn, mX, mY);        // only for now: it has no target
        EEUnit *missile = mNew["missile"];
        if (missile != NULL)
            missile->FUN_006172bc(NULL, missile->mHitPoints, mOther->mPlayerNumber, 1);
        Say("a base's missile explodes", missile != NULL && missile->mHitPoints == 0);
    }
    if (tick == kBegin + 1907)
        Say("it's drawn leaning", ship != NULL && Lean(ship) != 0.0f);
    if (tick == kBegin + 1940)
        Say("until it's calm", ship != NULL && ship->mRoll == 0.0f && Lean(ship) == 0.0f);
}

void Checks::Loaded(U32 tick)
{
    if (tick != 10)
        return;
    FindPlayers();
    EEUnit *capitol = Find(mOwn, kCapitol);
    bool isHidden = false;
    for (EEUnit *unit = (EEUnit *)mOwn->mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext)
        isHidden |= unit->mClass->mIndex == kMarine && unit->mComplexUnit->IsHidden() && abs(unit->mTileX - capitol->mTileX) < 4;
    Say("Cloaking goes on", isHidden);
}

Checks sChecks;

}

void CheckCalamities(U32 tick, bool isLoaded)
{
    if (isLoaded)
        sChecks.Loaded(tick);
    else
        sChecks.Tick(tick);
}
