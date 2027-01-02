// EECivilizationManager: the civilizations that the game brings, and the bonuses that one can have
#include "EECivilizationManager.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FSFileSpec.h"
#include "../lle/NESynchronousCommunications.h"
#include "../lle/UIListBox.h"
#include "../lle/UResourceFile.h"
#include "../lle/UWideString.h"
#include "DbRowReader.h"
#include "EECBUIListBox.h"
#include "EEGameVariant.h"
#include "EEPlayer.h"
#include "EESelectedGroup.h"
#include "EETechTreeUpgrades.h"
#include "EEUnit.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#ifdef PORT
#include "../aoc/Powers.h"
#endif

#include <algorithm>
#include <mbstring.h>
#include <string.h>

EECivilizationManager::EECivilizationManager()
{
    memset(mCategories, 0, sizeof(mCategories));
    mCategoryCount = 0;
}

EECivilizationManager::~EECivilizationManager()
{
}

void EECivilizationManager::FUN_00669263(const DbCivilizationRow &row)
{
    memcpy(&mCategories[mCategoryCount], &row, sizeof(row));
    mCategoryCount++;
}

S32 EECivilizationManager::FUN_00669292(FSFileSpec &file)
{
    U32 count = 0;
    U32 read;

    file.Open(kfsaRead);

    S32 result = file.Read(count);

    if (result == keseOK) {
        for (U32 i = 0; i < count; i++) {
            DbCivilizationRow row;

            memset(&row, 0, sizeof(row));
            result = DbReadRow(file, row, read);
            if (row.index > 0)
                FUN_00669263(row);
        }
    }
    file.Close();
#ifdef PORT
    if (IsConquest() && result == keseOK)
        AddPowerCategory(*this);
#endif
    return result;
}

S32 EECivilizationManager::FUN_0066932b(FSFileSpec &file)
{
    std::vector<DbPremadeCivRow> civilizations;
    U32 count = 0;
    U32 read;

    civilizations.clear();
    mEpochStrings.clear();
    mCivilizations.clear();
    file.Open(kfsaRead);

    S32 result = file.Read(count);

    if (result == keseOK) {
        for (U32 i = 0; i < count; i++) {
            DbPremadeCivRow row;

            memset(&row, 0, sizeof(row));
            result = DbReadRow(file, row, read);
            civilizations.push_back(row);
        }
    }
    file.Close();
    if (civilizations.size() > 0) {
        std::sort(civilizations.begin(), civilizations.end(), EECMPremadeCivSorter());
        for (U32 j = 0; j < civilizations.size(); j++) {
            if (std::find(mEpochStrings.begin(), mEpochStrings.end(), (U32)civilizations[j].epochsString)
                == mEpochStrings.end())
                mEpochStrings.push_back(civilizations[j].epochsString);
            mCivilizations.push_back(civilizations.begin()[j]);
        }
    }
    return result;
}

S32 EECivilizationManager::FUN_0066952c(unsigned short bonus)
{
    U32 category = 0;

    FUN_00669a6a(bonus, &category, NULL);
#ifdef PORT
    if (category >= kBonusCategoryCount)
        return 0;
#endif
    return mCategories[category].costIncrease;
}

U32 EECivilizationManager::FUN_00669557(unsigned short bonus, const std::vector<unsigned short> &bonuses)
{
    U32 category = 0;
    U32 other = 0;
    U32 count = 0;

    FUN_00669a6a(bonus, &category, NULL);
    for (std::vector<unsigned short>::const_iterator i = bonuses.begin(); i != bonuses.end(); ++i) {
        FUN_00669a6a(*i, &other, NULL);
        if (other == category)
            count++;
    }
    return count;
}

void EECivilizationManager::FUN_006695b2(std::vector<DbPremadeCivRow> &civilizations)
{
    civilizations.clear();
    for (U32 i = 0; i < mCivilizations.size(); i++)
        civilizations.push_back(mCivilizations[i]);
}

void EECivilizationManager::FUN_006695fe(std::vector<DbPremadeCivRow> &civilizations, S32 epochsString)
{
    civilizations.clear();
    for (U32 i = 0; i < mCivilizations.size(); i++) {
        if (mCivilizations[i].epochsString == epochsString)
            civilizations.push_back(mCivilizations[i]);
    }
}

// The list is an EECBUIListBox: the parts of its lines that aren't shown are empty here
void EECivilizationManager::FUN_00669654(EECBUIListBox *list)
{
    std::vector<DbPremadeCivRow> civilizations;
    UWideString epochs;
    UWideString name;

    list->DeleteAllEntries();
    for (U32 i = 0; i < GetEpochStrings().size(); i++) {
        if (gResource->GetString(GetEpochStrings()[i], epochs) == keseOK) {
            list->FUN_00665b2f(epochs + EECBUIListBox::DAT_00943418 + "0" + EECBUIListBox::DAT_00943418
                             + EECBUIListBox::DAT_00943400);
            FUN_006695fe(civilizations, GetEpochStrings()[i]);
            for (U32 j = 0; j < civilizations.size(); j++) {
                if (gResource->GetString(civilizations[j].nameString, name) == keseOK)
                    list->FUN_00665b2f(epochs + EECBUIListBox::DAT_00943418 + name + UWideString("/ / / / / "));
            }
        }
    }
    if (list->GetTabable() == true)
        list->ChangeSelectionIndex(0, false, false);
}

// The checksum is the sum of the name's letters and the bonuses' numbers and count
bool EECivilizationManager::FUN_0066987e(const UWideString &name, const UWideString &nameInFile,
                                         const std::vector<unsigned short> &bonuses, S32 *nameString)
{
    bool isSame = false;

    *nameString = 0;

    U32 count = bonuses.size();
    S32 checksum = count;

    for (U32 i = 0; i < nameInFile.GetLength(); i++)
        checksum += nameInFile[(int)i];
    for (std::vector<unsigned short>::const_iterator j = bonuses.begin(); j != bonuses.end(); ++j)
        checksum += *j;
    for (U32 k = 0; k < DAT_00913bd8.FUN_0056b36e(); k++) {
        DbPremadeCivRow row = DAT_00913bd8.GetCivilization(k);

        if (_mbscmp((const unsigned char *)(const char *)name, (const unsigned char *)row.name) == 0) {
            if (row.checksum == checksum)
                isSame = true;
            *nameString = row.nameString;
            break;
        }
    }
    return isSame;
}

bool EECivilizationManager::FUN_0066994b(U32 category, S32 *nameString)
{
    bool isThere = false;

    if (category < kBonusCategoryCount) {
        *nameString = mCategories[category].nameString;
        isThere = true;
    }
    return isThere;
}

void EECivilizationManager::FUN_0066996b(EECMUpgradeFunctor &functor)
{
    bool goesOn = true;

    for (U32 i = 0; i < kBonusCategoryCount && goesOn; i++)
        goesOn = FUN_0066998e(i, functor);
}

bool EECivilizationManager::FUN_0066998e(U32 category, EECMUpgradeFunctor &functor)
{
    bool result = false;
    bool goesOn = true;

    if (category < kBonusCategoryCount) {
        for (S32 i = 1; i < kBonusKindCount && goesOn; i++)
        {
            unsigned short bonus = FUN_00669a55(category, i);

            goesOn = functor(bonus, category, i);
        }
        result = goesOn;
    }
    return result;
}

bool EECivilizationManager::FUN_006699d1(unsigned short bonus, float *amount, float *cost)
{
    return FUN_006699f0(bonus >> 6, bonus & 0x3f, amount, cost);
}

bool EECivilizationManager::FUN_006699f0(U32 category, U32 kind, float *amount, float *cost)
{
    DbCivilizationRow *row = NULL;
    bool isThere = FUN_00669a32(category, &row);

#ifdef PORT
    if (kind >= (U32)kBonusKindCount)
        isThere = false;
#endif
    if (isThere) {
        U32 at = (kind - 1) * 2;

#ifdef PORT
        if (kind >= (U32)kFirstPower) {
            at = (kind - kFirstPower) * 2;
            if (amount != NULL)
                *amount = row->powerBonuses[at];
            if (cost != NULL)
                *cost = row->powerBonuses[at + 1];
            return true;
        }
#endif
        // kind 0 isn't one, but is there all the same: a saved game's bonuses end at the first that isn't
        if (amount != NULL)
            *amount = row->bonuses[(S32)at];
        if (cost != NULL)
            *cost = row->bonuses[(S32)(at + 1)];
        isThere = true;
    }
    return isThere;
}

bool EECivilizationManager::FUN_00669a32(U32 category, DbCivilizationRow **row)
{
    bool isThere = false;

    if (category < mCategoryCount) {
        *row = &mCategories[category];
        isThere = true;
    }
    return isThere;
}

U32 EECivilizationManager::FUN_00669a55(U32 category, unsigned char kind)
{
    return (kind & 0x3f) + (category << 6);
}

void EECivilizationManager::FUN_00669a6a(unsigned short bonus, U32 *category, U32 *kind)
{
    if (category != NULL)
        *category = bonus >> 6;
    if (kind != NULL)
        *kind = bonus & 0x3f;
}

std::vector<unsigned short> EECivilizationManager::FUN_00669a90()
{
    EECMGetUpgrades functor;

    FUN_0066996b(functor);
    return functor.mBonuses;
}

bool EECivilizationManager::FUN_00669ade(unsigned short bonus, U32 player)
{
    float amount = 0.0f;
    bool isDone = false;
    U32 category;
    U32 kind;

    FUN_00669a6a(bonus, &category, &kind);

#ifdef PORT
    if (category >= kBonusCategoryCount)
        return false;
#endif
#ifdef PORT
    if (kind >= (U32)kFirstPower)
        return GrantPower((EEPlayer *)EEWorld::DAT_00918300.GetPlayer(player), kind);
#endif
    U32 set = mCategories[category].unitSet;

    if (FUN_006699d1(bonus, &amount, NULL)) {
        EECBProcessUpgrade *functor = new EECBProcessUpgrade(player, kind, amount);

        DAT_00917570.FUN_0066ad2f(set, functor);
        delete functor;
        isDone = true;
    }
    return isDone;
}

// The nearest whole number (our name)
static inline S32 Rounded(float value)
{
    return (S32)(value + 0.5f);
}

static void FUN_0066a00d(EEUnitClassUpgrade *upgrade, S32 kind, float share)
{
    S32 armor = Rounded(upgrade->mUnitClass->mArmor[kind] * share);

    if (armor < 1)
        armor = 1;
    upgrade->mArmor[kind] += armor;
}

void EECivilizationManager::FUN_00669b64(EEUnitClassUpgrade *upgrade, U32 kind, U32 unitClass, float amount, EEPlayer *player)
{
    U32 count = DAT_0091984c->GetNumberOfCTsProcessedInPhysics();

    if (kind == kBonusRange) {
        for (EEUnit *unit = (EEUnit *)player->mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext) {
            if (unit->mClass->mIndex == unitClass)
                unit->FUN_005f34b5();
        }
    }
    switch (kind) {
    case kBonusAttack: {
        S32 attack = upgrade->mUnitClass->mAttack;

        if (attack != 0) {
            KEPT more = attack * amount;

            if (more < 1.0f)
                more = 1.0f;
            upgrade->mAttack = upgrade->GetAttack() + more;
        }
        break;
    }
    case kBonusHitPoints:
        FUN_00638c1b(upgrade, unitClass, amount, player);
        break;
    case kBonusReloadTime:
        upgrade->mReloadTime -= Rounded(upgrade->mUnitClass->GetReloadTime() * amount);
        break;
    case kBonusArmor:
        FUN_0066a00d(upgrade, 0, amount);
        FUN_0066a00d(upgrade, 1, amount);
        FUN_0066a00d(upgrade, 2, amount);
        FUN_0066a00d(upgrade, 3, amount);
        FUN_0066a00d(upgrade, 4, amount);
        FUN_0066a00d(upgrade, 5, amount);
        break;
    case kBonusRange: {
        KEPT more = upgrade->mUnitClass->GetRange() * amount;

        if (more < 1.0f)
            more = 1.0f;
        upgrade->FUN_0062814d(upgrade->GetRange() + more);
        more = upgrade->mUnitClass->GetLineOfSight() * amount;
        if (more < 1.0f)
            more = 1.0f;
        upgrade->mLineOfSight = upgrade->GetLineOfSight() + more;
        break;
    }
    case kBonusSpeed:
        upgrade->FUN_00628051(upgrade->GetSpeed() + upgrade->mUnitClass->GetSpeed() * amount);
        break;
    case kBonusFlightTime: {
        S32 more = Rounded(upgrade->mUnitClass->mFlightTime * amount);

        if (more < 1)
            more = 1;
        upgrade->mFlightTime += more;
        break;
    }
    case kBonusAreaEffect:
        upgrade->mAreaEffect = upgrade->GetAreaEffect() + upgrade->mUnitClass->GetAreaEffect() * amount;
        break;
    case kBonusTime3:
        if (upgrade->mUnitClass->mClassType != kClassNavalCitizen) {
            upgrade->mTimes[5] -= Rounded(upgrade->mUnitClass->mTimes[5] * amount);
            upgrade->mTimes[4] -= Rounded(upgrade->mUnitClass->mTimes[4] * amount);
        }
        break;
    case kBonusTime0:
        upgrade->mTimes[0] -= Rounded(upgrade->mUnitClass->mTimes[0] * amount);
        break;
    case kBonusTime2:
        upgrade->mTimes[2] -= Rounded(upgrade->mUnitClass->mTimes[2] * amount);
        break;
    case kBonusTime6:
        upgrade->mTimes[6] -= Rounded(upgrade->mUnitClass->mTimes[6] * amount);
        break;
    case kBonusTime1:
        upgrade->mTimes[1] -= Rounded(upgrade->mUnitClass->mTimes[1] * amount);
        break;
    case kBonusTime4:
        upgrade->mTimes[3] -= Rounded(upgrade->mUnitClass->mTimes[3] * amount);
        break;
    case kBonusUnknown94:
        upgrade->mUnknown94 *= 1.0f - amount;
        break;
    case kBonusUnknowna34:
        player->mUnknowna34 = player->GetUnknowna34() * amount;
        break;
    case kBonusFishingTime:
        if (upgrade->mUnitClass->mClassType == kClassNavalCitizen)
            upgrade->mTimes[4] -= Rounded(upgrade->mUnitClass->mTimes[4] * amount);
        break;
    case kBonusRepairRate: {
        S32 more = Rounded(upgrade->mUnitClass->mRepairRate * amount);

        if (more < 1)
            more = 1;
        upgrade->mRepairRate += more;
        break;
    }
    case kBonusUnknown84: {
        KEPT more = upgrade->mUnitClass->GetUnknown428() * amount;

        if (more < 1.0f)
            more = 1.0f;
        upgrade->mUnknown84 = upgrade->GetUnknown84() + more;
        player->FUN_0055c00e();
        player->mPredictedSelection->FUN_005f969d();
        break;
    }
    case kBonusUnknowna3c:
        player->mUnknowna3c = player->GetUnknowna3c() + amount;
        break;
    case kBonusPopulation:
        player->FUN_00556ebc(0);
        player->mUnknownb1c += Rounded(player->FUN_00556ebc(0) * amount);
        player->FUN_00556ebc(0);
        break;
    case 22:
        break;
    case kBonusCost:
        upgrade->mUnknown90 *= 1.0f - amount;
        break;
    }
    if (kind == kBonusRange) {
        for (EEUnit *unit = (EEUnit *)player->mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext) {
            if (unit->mClass->mIndex == unitClass)
                unit->FUN_005f3467();
        }
    }
}

EECBProcessUpgrade::EECBProcessUpgrade(U32 player, U32 kind, float amount)
{
    mPlayer = EEWorld::DAT_00918300.GetPlayer(player);
    mKind = kind;
    mAmount = amount;
}

bool EECBProcessUpgrade::operator()(U32 unitClass)
{
    if (EEUnitClass::DAT_009418a0[unitClass] != NULL) {
        EEUnitClassUpgrade *upgrade = mPlayer->GetUpgrade(unitClass);
        KEPT amount;

        if (mKind == kBonusHitPoints)
            amount = (EEWorld::DAT_00918300.FUN_005be772()->FUN_0040f834(unitClass) + 1.0f) * mAmount;
        else
            amount = mAmount;
        DAT_00913bd8.FUN_00669b64(upgrade, mKind, unitClass, amount, mPlayer);
    }
    return true;
}

bool EECMGetUpgrades::operator()(unsigned short bonus, U32 category, U32 kind)
{
    mBonuses.push_back(bonus);
    return true;
}

bool EEUnitSetManager::FUN_0066ad2f(U32 set, EEUnitSetFunctor *functor)
{
    if (mSets[set] != NULL)
        mSets[set]->FUN_0052bf39(functor);
    return true;
}
