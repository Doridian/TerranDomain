// The Art of Conquest's powers of civilizations. Where what's here comes from is beside each function.
#include "Powers.h"

#include "../ee/Class_0052198c.h"
#include "../ee/DbRowReader.h"
#include "../ee/DbRows.h"
#include "../ee/EECivilizationManager.h"
#include "../ee/EEComplexUnit.h"
#include "../ee/EEEffectManager.h"
#include "../ee/EEGoalQueueContainer.h"
#include "../ee/EEGraphicEffect.h"
#include "../ee/EEMiniMap.h"
#include "../ee/EEPhysics.h"
#include "../ee/EEPlayer.h"
#include "../ee/EESoundObject.h"
#include "../ee/EETechTree.h"
#include "../ee/EEUCBasicPriest.h"
#include "../ee/EEUGAttackUnit.h"
#include "../ee/EEUnitAction.h"
#include "../ee/EEUnitClass.h"
#include "../ee/EEUnitSet.h"
#include "../ee/EEUserInterface.h"
#include "../ee/EEWorld.h"
#include "../ee/EEWorldTable.h"
#include "../ee/EmpireEarth.h"
#include "../ee/UnitAIWords.h"
#include "../ee/UnitClassRows.h"
#include "../ee/UnitFunctions.h"
#include "../lle/FSFileSpec.h"
#include "../lle/FSPath.h"
#include "../lle/UResourceFile.h"

#include <algorithm>
#include <stdio.h>
#include <string.h>

// Rows of the tables that the program knows by their numbers (our names)
enum {
    kPowerCategoryCostRow = 86,         // dbworld: how much more each power costs after another
    kCamouflageRow = 85,                // how long a unit stands still first, and how long it stays hidden when it goes
    kValidDeadCitizenSet = 146,         // dbunitset
    kAllCivilizationsSet = 102,
    kDisbandEffect = 188,               // dbgfxeffects
    kSoldierDustEffect = 21,
    kSoldierSmokeEffect = 171,
    kSoldierEffect = 236,
    kSoldierSound = 374,                // dbsounds
    kInsuranceSound = 1049,             // dbsounds
    kSlaverySound = 1058,
    kShortSwordCrusader = 742,          // dbobjects
    kKnightCrusader = 745,
    kTechTownCenter = 1025,             // dbtechtree
    kTechSettlement = 1028
};
const S32 kPowerCategoryName = 0x8052;  // strings of Language.dll
const S32 kInsurancePaid = 0x16e4;      // and the one after
const S32 kLearntString = 0x8084;
const S32 kBonusNames = 0x7414;

static std::vector<DbCivPowerRow> sPowers;

// aoc:00683124, aoc:00681514
void AddPowerCategory(EECivilizationManager &manager)
{
    FSFileSpec *file = NULL;
    U32 count = 0;
    U32 read;
    DbCivilizationRow category;

    sPowers.clear();
    if (DAT_0091978c->FindFile(UString("db\\dbcivpowers.dat"), file) != keseOK)
        return;
    file->Open(kfsaRead);
    if (file->Read(count) == keseOK)
        for (U32 i = 0; i < count; i++) {
            DbCivPowerRow row;
            if (DbReadRow(*file, row, read) != keseOK)
                break;
            sPowers.push_back(row);
        }
    file->Close();
    delete file;

    manager.mPowerCategory = manager.mCategoryCount;
    memset(&category, 0, sizeof(category));
    category.index = manager.mCategoryCount + 1;
    category.nameString = kPowerCategoryName;
    category.costIncrease = DAT_00917bb0.GetField_10(kPowerCategoryCostRow);
    category.unitSet = kAllCivilizationsSet;
    for (U32 power = kFirstPower; power < kPowersEnd; power++) {
        const DbCivPowerRow *row = GetPower(power);
        if (row != NULL) {
            category.powerBonuses[(power - kFirstPower) * 2] = 0.01f;       // it isn't 0: it's offered
            category.powerBonuses[(power - kFirstPower) * 2 + 1] = row->cost;
        }
    }
    manager.FUN_00669263(category);
}

// aoc:006831d0
const DbCivPowerRow *GetPower(U32 power)
{
    for (size_t i = 0; i < sPowers.size(); i++)
        if (sPowers[i].number == (S32)power)
            return &sPowers[i];
    return NULL;
}

// aoc:00683248
bool HasPower(EEPlayer *player, U32 power)
{
    if (!IsConquest() || player == NULL)
        return false;

    const std::vector<unsigned short> &bonuses = player->mUnknown468.FUN_00672f8e();
    for (size_t i = 0; i < bonuses.size(); i++) {
        U32 kind;
        DAT_00913bd8.FUN_00669a6a(bonuses[i], NULL, &kind);
        if (kind == power)
            return true;
    }
    return false;
}

// Units as they come out of buildings with the power, from when what they are upgraded from is there already
static void ResearchAfter(EEPlayer *player, S32 first, S32 then)
{
    EETechTreeNode *node = player->mTechTree->FUN_004019a1(first);
    EETechTreeNode *next = player->mTechTree->FUN_004019a1(then);

    if (node != NULL && node->mIsResearched && next != NULL)
        next->FUN_005bf335();
}

// It sees as far as that for a moment, which leaves the map explored
static void LookAround(EEComplexUnit *unit, float distance)
{
    if (unit == NULL)
        return;
    unit->FUN_005f34b5();
    unit->mConquest250 = distance - unit->mUpgrade->GetLineOfSight();
    unit->FUN_005f3467();
    unit->FUN_005f34b5();
    unit->mConquest250 = 0.0f;
    unit->FUN_005f3467();
}

static bool IsCenter(EEUnit *unit)
{
    return unit->mClass->mIndex == kTownCenter || unit->mClass->mIndex == kCapitol;
}

// aoc:006832a3
bool GrantPower(EEPlayer *player, U32 power)
{
    const DbCivPowerRow *row = GetPower(power);

    if (row == NULL || player == NULL)
        return false;
    if (row->tech > 0)
        player->mTechTree->FUN_005bc4b6(row->tech);
    switch (power) {
    case kPowerFlamingArrows:
        ResearchAfter(player, 3060, 3059);
        ResearchAfter(player, 5080, 5081);
        ResearchAfter(player, 6080, 6078);
        break;
    case kPowerCrusaders:
        ResearchAfter(player, 4081, 4080);
        ResearchAfter(player, 6081, 6079);
        ResearchAfter(player, 6087, 6094);
        break;
    case kPowerExploration:
        for (EEUnit *unit = (EEUnit *)player->mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext)
            if (IsCenter(unit))
                LookAround(unit->mComplexUnit, row->field_aoc_84);
        break;
    case kPowerAdvancedMining:
        player->mMostGatherers = row->field_aoc_78;
        break;
    case kPowerCamouflage:
        StartCamouflage(player);
        break;
    case kPowerExpansionism:
        player->mTechTree->FUN_004019a1(kTechSettlement)->mUnknown1d = false;
        player->mTechTree->FUN_004019a1(kTechSettlement)->FUN_005bf4c8(true, false);
        player->mTechTree->FUN_004019a1(kTechTownCenter)->mUnknown1d = true;
        break;
    }
    return true;
}

// aoc:00564003, aoc:0056b88f, aoc:00569b26
void Explore(EEPlayer *player, EEUnit *built)
{
    if (IsConquest() && IsCenter(built) && HasPower(player, kPowerExploration))
        LookAround(built->mComplexUnit, GetPower(kPowerExploration)->field_aoc_84);
}

// aoc:005656d7
static void CountSlave(EEPlayer *player)
{
    if (!HasPower(player, kPowerSlavery) || ++player->mConquestae8 < player->mConquestaec)
        return;

    static const U32 kFrom[] = { kCapitol, kTownCenter };
    for (U32 i = 0; i < 2; i++) {
        for (EEUnit *unit = (EEUnit *)player->mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext) {
            if (unit->mClass->mIndex != (S32)kFrom[i] || unit->mComplexUnit == NULL)
                continue;
            U32 citizen = gPhysicsThread->GetRandomPart() < 0.5f ? kFemaleCitizen : kCitizen;
            if (!unit->mClass->MakeForFree(unit->mComplexUnit, EEUnitClass::DAT_009418a0[citizen]))
                continue;
            player->mConquestae8 = 0;
            player->mConquestaec++;
            if (player == EEWorld::DAT_00918300.GetOwnPlayer()) {
                EESoundObject *sound = EESoundObject::FUN_00405a58(kSlaverySound);
                if (sound != NULL)
                    sound->FUN_004d4a51();
            }
            return;
        }
    }
}

// aoc:005fb383
void CountForSlavery(EEComplexUnit *dead)
{
    EEUnitSet *set;

    if (!IsConquest() || EEWorld::DAT_00918300.mUnknownb99
        || (set = DAT_00917570.FUN_0040dd73(kValidDeadCitizenSet)) == NULL || !set->FUN_0052bfa4(dead->mClass->mIndex))
        return;
    for (U32 i = 0; i < EEWorld::DAT_00918300.mPlayerCount; i++) {
        EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(i);
        if (player != NULL && player->mIsEnemy[dead->GetPlayer()->GetPlayerNumber()] == 1)
            CountSlave(player);
    }
}

// What to show of a sum that grows: each time at first, then only as it passes one of these. 0 for nothing
static S32 GetMilestone(S32 before, S32 now)
{
    static const S32 kMilestones[] = { 100, 200, 300, 400, 500, 1000, 2000, 3000, 4000, 5000, 10000 };
    S32 milestone = 0;

    if (now < 20)
        return now;
    for (U32 i = 0; i < sizeof(kMilestones) / sizeof(kMilestones[0]); i++)
        if (before < kMilestones[i] && kMilestones[i] <= now)
            milestone = kMilestones[i];
    return milestone;
}

// aoc:005fb383, aoc:005f65bd
void PayInsurance(EEComplexUnit *dead)
{
    EEPlayer *player = dead->GetPlayer();
    S32 before[5];
    EETechTreeNode *technology;

    if (!HasPower(player, kPowerInsurance))
        return;
    const DbCivPowerRow *row = GetPower(kPowerInsurance);
    if (!DAT_00917570.FUN_004a7618(dead->mClass->mIndex, row->unitSet)
        || (dead->mClass->mIndex == kFarm && !dead->mUnknown340)
        || (technology = player->mTechTree->FUN_004019a1(dead->mClass->mTech)) == NULL)
        return;
    for (U32 i = 0; i < 5; i++)
        before[i] = player->mResources[kFood + i];
    player->FUN_005546f5(technology, dead->mClass->mIndex, row->field_aoc_84);
    if (player == EEWorld::DAT_00918300.GetOwnPlayer())
        EEWorld::DAT_00918300.GetEffects()->FUN_004fae07(dead, EEGraphicEffect::FUN_00404c83(kDisbandEffect), 0, true, 0, 0);
    for (U32 i = 0; i < 5; i++) {
        S32 &paid = player->mConquestb64[i];
        S32 paidBefore = paid;
        paid += player->mResources[kFood + i] - before[i];
        if (player != EEWorld::DAT_00918300.GetOwnPlayer() || paid == paidBefore)
            continue;
        S32 shown = GetMilestone(paidBefore, paid);
        if (shown == 0)
            continue;
        UWideString text;
        UWideString part;
        char number[16];
        snprintf(number, sizeof(number), "%d ", shown);
        gResource->GetString(kInsurancePaid, text);
        text += number;
        gResource->GetString(kFoodName + i, part);
        text += part;
        gResource->GetString(kInsurancePaid + 1, part);
        text += part;
        gUserInterfaceThread->FUN_00661e91(player->mColor, UWideString(""), text, 5000, 2);
        EESoundObject *sound = EESoundObject::FUN_00405a58(kInsuranceSound);
        if (sound != NULL)
            sound->FUN_004d4a51();
    }
}

static bool CanCamouflage(EEComplexUnit *unit)
{
    if (!HasPower(unit->GetPlayer(), kPowerCamouflage))
        return false;
    EEUnitSet *set = DAT_00917570.FUN_0040dd73(GetPower(kPowerCamouflage)->unitSet);
    return set != NULL && set->FUN_0052bfa4(unit->mClass->mIndex);
}

// EEComplexUnit::mConquest328 is how long until it's hidden, and this once it is
const U32 kIsCamouflaged = 0x80000000;

static void Cloak(EEComplexUnit *unit, bool isHidden)
{
    for (EEComplexUnit *part = unit; part != NULL; part = part->mUnknown1d0) {
        part->SetUnknown339(isHidden);
        part->SetUnknown33a(isHidden);
    }
}

static void Uncloak(EEComplexUnit *unit)
{
    bool wasHidden = unit->IsHidden() && FUN_00631a70(unit, EEWorld::DAT_00918300.GetOwnPlayer());

    Cloak(unit, false);
    unit->mConquest328 = 0;
    unit->mConquest32c = 0;
    if (wasHidden)                      // on the small map it's to be seen again
        DAT_009428a8->FUN_00515d68(unit, kOffTheMap, kOffTheMap, unit->GetTileX(), unit->GetTileY());
}

// aoc:0067ab53
bool IsCamouflaged(EEComplexUnit *unit)
{
    return IsConquest() && CanCamouflage(unit)
           && ((unit->GetState() == kStateIdle && (unit->mConquest328 & ~kIsCamouflaged) == 0) || unit->mConquest32c != 0);
}

// aoc:0056c548
void StartCamouflage(EEPlayer *player)
{
    if (!HasPower(player, kPowerCamouflage))
        return;
    for (EEUnit *unit = (EEUnit *)player->mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext)
        if (unit->mComplexUnit != NULL && CanCamouflage(unit->mComplexUnit) && unit->mComplexUnit->GetState() == kStateIdle)
            unit->mComplexUnit->mConquest328 = DAT_00917bb0.GetField_10(kCamouflageRow);
}

// aoc:0056c5f9
void EndCamouflage(EEPlayer *player)
{
    if (!HasPower(player, kPowerCamouflage))
        return;
    for (EEUnit *unit = (EEUnit *)player->mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext)
        if (unit->mComplexUnit != NULL && CanCamouflage(unit->mComplexUnit))
            Uncloak(unit->mComplexUnit);
}

// aoc:005ff6b4
void CamouflageChanges(EEComplexUnit *unit, S32 state)
{
    if (!IsConquest() || unit->GetPlayer() == NULL || !CanCamouflage(unit))
        return;
    if (unit->GetPlayer()->mConquestb78 <= 0) {
        Uncloak(unit);
    } else if (unit->GetState() == kStateIdle && state != kStateIdle) {
        unit->mConquest328 = 0;
        unit->mConquest32c = DAT_00917bb0.GetField_14(kCamouflageRow);
    } else if (unit->GetState() != kStateIdle && state == kStateIdle) {
        unit->mConquest328 = DAT_00917bb0.GetField_10(kCamouflageRow);
        unit->mConquest32c = 0;
    }
}

// aoc:0063978b
static void CamouflageTicks(EEComplexUnit *unit)
{
    if (!CanCamouflage(unit))
        return;
    if (!unit->mUnknown339 && unit->mUnknown218 < 1.0f && unit->GetState() != kStateFadingOutInSpace) {
        float shown = unit->mUnknown218 + gPhysicsThread->GetTickTime() * 0.4f;     // as FUN_00625842 does while it's cloaked
        unit->SetUnknown218(shown < 1.0f ? shown : 1.0f);
    }
    if ((unit->mConquest328 & ~kIsCamouflaged) == 0 && unit->mConquest32c == 0)
        return;

    U32 passed = gPhysicsThread->mTickMilliseconds;
    if (unit->GetPlayer()->mConquestb78 <= 0) {
        Uncloak(unit);
    } else if (unit->mConquest32c != 0) {
        if (unit->mConquest32c <= passed)
            Uncloak(unit);
        else
            unit->mConquest32c -= passed;
    } else if (unit->mConquest328 <= passed) {
        unit->mConquest328 = kIsCamouflaged;
        Cloak(unit, true);
        if (FUN_00631a70(unit, EEWorld::DAT_00918300.GetOwnPlayer()))
            DAT_009428a8->FUN_00515d68(unit, unit->GetTileX(), unit->GetTileY(), kOffTheMap, kOffTheMap);
    } else {
        unit->mConquest328 -= passed;
    }
}

// aoc:005f713d: it becomes another unit, as it is upgraded
void TakeCamouflage(EEComplexUnit *unit, EEComplexUnit *from)
{
    if (!IsConquest() || !CanCamouflage(unit) || !CanCamouflage(from))
        return;
    unit->mUnknown339 = from->mUnknown339;
    unit->mConquest328 = from->mConquest328;
    unit->mConquest32c = from->mConquest32c;
}

const U32 kFanaticismSet = 47;                  // dbunitset
const U32 kFanaticismEffect = 253;              // dbgfxeffects: its two colors, and how long it takes from one to the other
const U32 kFanaticismRow = 88;                  // dbworld: the hit points it costs, the damage, and how long

bool CanBeFanatic(EEComplexUnit *unit)
{
    return HasPower(unit->GetPlayer(), kPowerFanaticism)
           && DAT_00917570.FUN_004a7618(unit->mClass->mIndex, kFanaticismSet);
}

// mUnknown31c is until when. Wonders use it, too, for something else. aoc:005fa96c
bool IsFanatic(EEComplexUnit *unit)
{
    return IsConquest() && unit->mUnknown31c != 0 && !unit->mClass->Slot54();
}

// aoc:005fa906
void GoFanatic(EEComplexUnit *unit)
{
    if (IsFanatic(unit))
        return;
    unit->mUnknown31c = gPhysicsThread->mTime + DAT_00917bb0.GetField_10(kFanaticismRow);
    S32 left = (S32)((1.0f - DAT_00917bb0.GetField_0(kFanaticismRow)) * unit->mHitPoints);
    unit->FUN_00616f30(left < 1 ? 1 : left);
    unit->mUnknown33d = true;
}

float GetFanaticDamage()
{
    return DAT_00917bb0.GetField_4(kFanaticismRow);
}

// aoc:005fa98c
static void FanaticTicks(EEComplexUnit *unit)
{
    if (!IsFanatic(unit))
        return;
    U32 now = gPhysicsThread->mTime;
    if (unit->mUnknown31c < now) {
        unit->mUnknown31c = 0;
        unit->mUnknown33d = false;
        return;
    }
    EEGraphicEffect *effect = EEGraphicEffect::FUN_00404c83(kFanaticismEffect);
    if (effect == NULL || effect->mField_94 <= 0)
        return;
    S32 period = effect->mField_94;
    S32 at = (unit->mUnknown31c - now) % (period * 2);
    if (at > period)
        at = period * 2 - at;
    float share = (float)at / period;
    unit->mUnknown1ac.SetRed(effect->mField_b0 * share + effect->mField_bc * (1.0f - share));
    unit->mUnknown1ac.SetGreen(effect->mField_b4 * share + effect->mField_c0 * (1.0f - share));
    unit->mUnknown1ac.SetBlue(effect->mField_b8 * share + effect->mField_c4 * (1.0f - share));
}

void PowerTicks(EEComplexUnit *unit)
{
    if (!IsConquest() || unit->GetPlayer() == NULL)
        return;
    CamouflageTicks(unit);
    FanaticTicks(unit);
}

// aoc:0045b96d
bool IsCrusader(const EEUnitClass *unitClass)
{
    return IsConquest() && unitClass->mIndex >= kShortSwordCrusader && unitClass->mIndex <= kKnightCrusader;
}

bool IsToConvert(EEComplexUnit *unit, EEUGAttackUnit *goal)
{
    return !IsCrusader(unit->mClass) || goal->mConquest40;
}

// The buildings that Adaptation is for
static bool IsConverted(const EEUnitClass *unitClass)
{
    return unitClass->mIndex == kTownCenter || unitClass->mIndex == kSettlement;
}

// aoc:0060da86
bool CanAdapt(EEComplexUnit *priest, EEUnit *target)
{
    return IsConverted(target->mClass) && !IsCrusader(priest->mClass) && priest->mClass->mClassType != kClassPriestTower
           && HasPower(priest->GetPlayer(), kPowerAdaptation);
}

// Takes over the first power or bonus that its owner has and the new one lacks. aoc:0064e7da
static void Learn(EEPlayer *player, EEPlayer *from)
{
    const std::vector<unsigned short> bonuses = from->mUnknown468.FUN_00672f8e();
    const std::vector<unsigned short> &own = player->mUnknown468.FUN_00672f8e();
    S32 learnt = -1;

    for (U32 power = kFirstPower; power < kPowersEnd && learnt < 0; power++)
        if (HasPower(from, power) && !HasPower(player, power))
            learnt = DAT_00913bd8.FUN_00669a55(DAT_00913bd8.mPowerCategory, power);
    if (learnt < 0) {
        std::vector<unsigned short> sorted = bonuses;
        std::sort(sorted.begin(), sorted.end());
        for (size_t i = 0; i < sorted.size() && learnt < 0; i++)
            if (std::find(own.begin(), own.end(), sorted[i]) == own.end())
                learnt = sorted[i];
    }
    if (learnt < 0)
        return;

    Class_0052198c &civilization = player->mUnknown468;
    U32 points = civilization.FUN_004aab0a();
    U32 all = civilization.FUN_004a9a9e();
    U32 cost = 0;
    civilization.FUN_005219f8(learnt, &cost, NULL);
    civilization.FUN_00521ea7(all + cost);      // it costs him nothing
    civilization.FUN_00521c4b(learnt, player->GetPlayerNumber(), true);
    civilization.FUN_00521e9d(points);
    if (player != EEWorld::DAT_00918300.GetOwnPlayer())
        return;

    UWideString name;
    UWideString format;
    UWideString text;
    U32 category;
    U32 kind;
    S32 nameString;
    float amount = 0.0f;
    DAT_00913bd8.FUN_00669a6a(learnt, &category, &kind);
    if (kind >= (U32)kFirstPower) {
        gResource->GetString(kPowerNames + kind, name);
    } else {
        UWideString of;
        gResource->GetString(kBonusNames + kind, name);
        DAT_00913bd8.FUN_006699d1(learnt, &amount, NULL);
        if (DAT_00913bd8.FUN_0066994b(category, &nameString) && gResource->GetString(nameString, of) == keseOK)
            name = of + " - " + name;
        char share[16];
        snprintf(share, sizeof(share), ": %d%%", (S32)(amount * 100.0f + 0.5f));
        name += share;
    }
    gResource->GetString(kLearntString, format);
    sprintf(text, (const char *)format, (const char *)name);
    gUserInterfaceThread->FUN_00661e91(from->mColor, from->mName, text, DAT_00917bb0.GetField_10(25) * 2, 0);
}

// aoc:0064e7da
EEUnitClass *ConvertedClass(EEUnit *unit, EEPlayer *player)
{
    // what it is without the power that it takes
    static const struct {
        S32 mIndex;
        S32 mPlain;
        U32 mPower;
    } kPlain[] = {
        { 726, 10, kPowerFlamingArrows },   { 729, 15, kPowerFlamingArrows },   { 733, 17, kPowerFlamingArrows },
        { 742, 22, kPowerCrusaders },       { 743, 23, kPowerCrusaders },       { 744, 137, kPowerCrusaders },
        { 745, 139, kPowerCrusaders },      { 724, kPriest, kPowerEmissaries },
    };
    EEUnitClass *unitClass = unit->mClass;

    if (!IsConquest())
        return NULL;
    if (IsConverted(unit->mClass) && HasPower(player, kPowerAdaptation) && unit->mComplexUnit->mUnknown340) {
        Learn(player, unit->GetPlayer());
        if (unitClass->mIndex == kTownCenter)
            unitClass = EEUnitClass::DAT_009418a0[kSettlement];
    }
    for (U32 i = 0; i < sizeof(kPlain) / sizeof(kPlain[0]); i++)
        if (unitClass->mIndex == kPlain[i].mIndex && !HasPower(player, kPlain[i].mPower))
            return EEUnitClass::DAT_009418a0[kPlain[i].mPlain];
    return unitClass;
}

// aoc:005cf0a2
bool CanHurry(const EEUnitClass *building)
{
    EEUnitClass *unitClass = const_cast<EEUnitClass *>(building);
    return (unitClass->Slot54() && unitClass->mField_234) || (IsShipClass(unitClass->mClassType) && unitClass->mField_344 != 0)
           || unitClass->mIndex == kMissileBaseOfPower;
}

// aoc:005cef26
float GetHurryPrice()
{
    return DAT_00917bb0.GetField_0(EEWorld::DAT_00918300.mOptions.mGameVariant == 4 ? 93 : 90);
}

S32 GetHurryTime()
{
    return DAT_00917bb0.GetField_10(94) * 1000;
}

// It rises with what has been bought so far, and falls with what was sold. aoc:0063cc42
S32 GetMarketPrice(EEPlayer *player, S32 resource, bool isSale)
{
    S32 traded = player->mConquestb50[resource - kFood];
    float base = 1.0f;

    switch (resource) {
    case kFood:
        base = DAT_00917bb0.GetField_0(92);
        break;
    case kWood:
        base = DAT_00917bb0.GetField_4(92);
        break;
    case kStone:
        base = DAT_00917bb0.GetField_0(91);
        break;
    case kIron:
        base = DAT_00917bb0.GetField_4(91);
        break;
    }
    // how much of it there is for a gold: base at first, two thirds of that after 5000, and never beyond the limit
    float limit = traded < 0 ? 1000.0f : 0.01f;
    float least = base * 0.6666667f - limit;
    float amount = (base - limit) * least * 5000.0f / (least * 5000.0f + (base - base * 0.6666667f) * traded) + limit;
    float price = 100.0f / amount + (isSale ? -1.0f : 1.0f);

    if (price < 1.0f)
        price = 1.0f;
    if (price > 1000.0f)
        price = 1000.0f;
    return (S32)(price + 0.5f);
}

// aoc:005fca21, aoc:005fe42b
void SetAirportGoal(EEComplexUnit *airport, EEUnitGoal *goal, bool isQueued)
{
    U32 queues = HasPower(airport->GetPlayer(), kPowerParatroopers) ? 4 : 3;

    for (U32 queue = 1; queue <= queues; queue++) {
        EEUnitGoal *own = queue == 1 ? goal : goal->FUN_0060a9cf();
        if (!isQueued) {
            airport->FUN_005eae25(queue);
            airport->FUN_005e9664(queue);
        }
        if (airport->FUN_005e154f(queue) != NULL)
            airport->FUN_004412d4(own, queue);
        else
            airport->FUN_005f05bd(own, false, queue);
    }
}

// aoc:0060ccb8
void BecomeSoldier(EEComplexUnit *citizen, S32 technology)
{
    EEPlayer *player = citizen->GetPlayer();
    GE3DPoint location;

    if (citizen->mHitPoints <= 0)
        return;
    bool isBusy = false;
    EEGoalQueueContainer &goals = citizen->GetGoalQueue(0);
    for (size_t i = 0; i < goals.mGoals.size(); i++) {
        U32 kind = goals.mGoals[i]->mKind;
        isBusy |= kind != kGoalLocation && kind != kGoalAttackUnit && kind != kGoalLoadTransport && kind != kGoalExplore;
    }
    citizen->SetResourceAmount(0);              // soldiers don't carry any
    if (isBusy) {
        citizen->FUN_005efcf0(kStateIdle);
        citizen->mClass->FUN_0061ad41(citizen);
    }
    citizen->FUN_005f077c(100000);
    citizen->SetUnknown27c(0);
    citizen->FUN_00616b0c(location);
    player->mTechTree->ResearchBy(technology, citizen);
    if (citizen->mHitPoints > 0)
        return;

    U32 id;
    S32 epoch = player->mTechTree->GetCurrentEpoch();
    bool isEarly = epoch >= 0 && epoch < 4;
    EEEffectManager *effects = EEWorld::DAT_00918300.GetEffects();
    effects->FUN_004fb842(location, EEGraphicEffect::FUN_00404c83(isEarly ? kSoldierDustEffect : kSoldierEffect), &id);
    for (U32 i = isEarly ? 3 : 1; i > 0; i--)
        effects->FUN_004fb842(location, EEGraphicEffect::FUN_00404c83(kSoldierSmokeEffect), &id);
    EESoundObject *sound = EESoundObject::FUN_00405a58(kSoldierSound);
    if (sound != NULL) {
        float loudness = 1.0f;
        float pan = 0.0f;
        float pitch = 0.0f;
        FUN_0062ecd1(1.0f, location, &loudness, &pan, &pitch, 4.0f);
        sound->FUN_004d4a69(loudness, pan, pitch);
    }
}

// aoc:0060e16a
void StartTowerEffects(EEComplexUnit *tower)
{
    const U32 kSwirlEffect = 247;               // dbgfxeffects
    const U32 kSmokeEffect = 256;
    const S32 kTowerSound = 1052;               // dbsounds

    if (tower->mClass->mClassType != kClassPriestTower || tower->mUnknown31c != 0)
        return;

    EEEffectManager *effects = EEWorld::DAT_00918300.GetEffects();
    U32 id = 0;

    if (effects->FUN_004fae07(tower, EEGraphicEffect::FUN_00404c83(kSwirlEffect), &id, 0, 0, 0) == keseOK)
        tower->mUnknown31c = id;
    if (effects->FUN_004fae07(tower, EEGraphicEffect::FUN_00404c83(kSmokeEffect), &id, 0, 0, 0) == keseOK)
        tower->SetUnknown314(id);

    EESoundObject *sound = EESoundObject::FUN_00405a58(kTowerSound);
    if (sound != NULL) {
        float loudness = 1.0f;
        float pan = 0.0f;
        float pitch = 0.0f;
        GE3DPoint location(0.0f, 0.0f, 0.0f);

        tower->FUN_00616b0c(location);
        FUN_0062ecd1(sound->GetField_7c(), location, &loudness, &pan, &pitch, 4.0f);
        sound->FUN_004d4a69(loudness, pan, pitch);
    }
}

// aoc:0060e274
void EndTowerEffects(EEComplexUnit *tower)
{
    if (tower->mClass->mClassType != kClassPriestTower)
        return;
    if (tower->mUnknown31c != 0)
        EEWorld::DAT_00918300.GetEffects()->FUN_004fbeb2(tower->mUnknown31c);
    if (tower->mUnknown314 != 0)
        EEWorld::DAT_00918300.GetEffects()->FUN_004fbeb2(tower->mUnknown314);
    tower->mUnknown31c = 0;
    tower->SetUnknown314(0);
}

// aoc:0060d361
void ResearchTicks(EEComplexUnit *citizen)
{
    if (!IsConquest() || citizen->mUnknown25c == 100000 || citizen->mHitPoints <= 0)
        return;
    EEPlayer *player = citizen->GetPlayer();
    S32 passed = gPhysicsThread->mTickMilliseconds;
    S32 left = citizen->mUnknown27c - (passed != 0 ? passed : 1);
    if (left > 0 && !player->mUnknownb41)
        return citizen->SetUnknown27c(left);

    S32 technology = citizen->mUnknown25c;
    EETechTreeNode *node = player->mTechTree->FUN_004019a1(technology);
    citizen->SetUnknown27c(0);
    if (node == NULL || node->mData->mMakesObject)
        return;
    const DbCivPowerRow *row = GetPower(kPowerBundeswehr);
    if (node->IsRepeated() && row != NULL && row->tech == node->mData->mField_9c) {
        BecomeSoldier(citizen, technology);
    } else {
        citizen->FUN_005f077c(100000);
        player->mTechTree->ResearchBy(technology, citizen);
    }
}
