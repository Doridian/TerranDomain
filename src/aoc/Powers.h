// The Art of Conquest's powers: bonuses of a civilization that do something of their own, db\dbcivpowers.dat. A player has one
// when his civilization has bought it, like any other bonus (EECivilizationManager).
#ifndef AOC_POWERS_H
#define AOC_POWERS_H

#include "../common/Types.h"

class EECivilizationManager;
class EEComplexUnit;
class EEPlayer;
class EEUGAttackUnit;
class EEUnit;
class EEUnitClass;
class EEUnitGoal;
struct DbCivPowerRow;

// The kinds of bonuses from EECivilizationManager.h's kFirstPower on, named by the table
enum {
    kPowerFlamingArrows = 38,
    kPowerSlavery = 39,
    kPowerPriestTower = 40,
    kPowerCrusaders = 41,
    kPowerFanaticism = 42,
    kPowerEmissaries = 43,
    kPowerExploration = 44,
    kPowerInsurance = 45,
    kPowerMetallurgy = 46,
    kPowerAdvancedMining = 47,
    kPowerPathfinding = 48,
    kPowerCamouflage = 49,
    kPowerBundeswehr = 50,
    kPowerSAS = 51,
    kPowerParatroopers = 52,
    kPowerMarket = 53,
    kPowerCyberNinja = 54,
    kPowerMissileBase = 55,
    kPowerCloaking = 56,
    kPowerAdaptation = 57,
    kPowerExpansionism = 58,
    kPowerConquistadors = 59,
    kPowerJustInTimeManufacturing = 60,
    kPowersEnd
};

const S32 kPowerNames = 0x800c;         // strings of Language.dll: a power's is its number more

// Reads the table, and adds the category whose bonuses are the powers
void AddPowerCategory(EECivilizationManager &manager);
const DbCivPowerRow *GetPower(U32 power);       // NULL without, as for all in Empire Earth
bool HasPower(EEPlayer *player, U32 power);
bool GrantPower(EEPlayer *player, U32 power);   // what it does at once

void Explore(EEPlayer *player, EEUnit *built);  // Exploration: what a new capitol or town center sees of the map
void CountForSlavery(EEComplexUnit *dead);      // for each enemy of its player
void PayInsurance(EEComplexUnit *dead);

// Fanaticism
bool CanBeFanatic(EEComplexUnit *unit);         // of the units it's for
void GoFanatic(EEComplexUnit *unit);
bool IsFanatic(EEComplexUnit *unit);
float GetFanaticDamage();                       // times what it does otherwise

// Crusaders are priests that fight, unless they are told to convert
bool IsCrusader(const EEUnitClass *unitClass);
bool IsToConvert(EEComplexUnit *unit, EEUGAttackUnit *goal);

// Adaptation
bool CanAdapt(EEComplexUnit *priest, EEUnit *target);           // it may convert that center
// What a converted unit becomes for its new player, and what he learns from it
EEUnitClass *ConvertedClass(EEUnit *unit, EEPlayer *player);

// Just In Time Manufacturing
bool CanHurry(const EEUnitClass *building);
S32 GetHurryTime();                             // of a tournament, in ms: not before
float GetHurryPrice();                          // times what it costs otherwise

S32 GetMarketPrice(EEPlayer *player, S32 resource, bool isSale);        // of a hundred, in gold

// Paratroopers: one plane more can wait for orders at an airport
void SetAirportGoal(EEComplexUnit *airport, EEUnitGoal *goal, bool isQueued);      // a goal for each of its kinds of planes

// Bundeswehr: a citizen researches what makes him a soldier
void ResearchTicks(EEComplexUnit *citizen);
void StartTowerEffects(EEComplexUnit *tower);   // while a priest tower converts
void EndTowerEffects(EEComplexUnit *tower);

void BecomeSoldier(EEComplexUnit *citizen, S32 technology);      // at once, from what he does

// Camouflage: some units can't be seen once they have stood still for a while, as long as their player has buildings
bool IsCamouflaged(EEComplexUnit *unit);        // or in between, when cloaking by other units has no say
void StartCamouflage(EEPlayer *player);
void EndCamouflage(EEPlayer *player);
void CamouflageChanges(EEComplexUnit *unit, S32 state);     // it goes to another state
void PowerTicks(EEComplexUnit *unit);           // this and Fanaticism
void TakeCamouflage(EEComplexUnit *unit, EEComplexUnit *from);

#endif
