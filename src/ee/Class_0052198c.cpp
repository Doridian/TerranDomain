// A player's civilization: what its bonuses cost, and giving them to the player
#include "Class_0052198c.h"

#include "../lle/FSFile.h"
#include "../lle/UFloat.h"
#include "EECivilizationManager.h"
#include "EEGameOptions.h"
#include "EEPlayer.h"
#include "EEWorld.h"

UString Class_0052198c::DAT_009132e8("EECivilization-NumPurchasedUpgrades");
UString Class_0052198c::DAT_009132d0("EECivilization-PurchasedUpgrade");
UString Class_0052198c::DAT_009132c0("EECivilization-AvailablePoints");
UString Class_0052198c::DAT_009132b0("EECivilization-MaxPoints");
UString Class_0052198c::DAT_009132a0("EECivilization-CivBuilderLastVisited");
UString Class_0052198c::DAT_00913290("EECivilization-IsDefaultCiv");

Class_0052198c::Class_0052198c()
{
    mName = "";
    mPoints = 0;
    mAllPoints = 0;
    mUnknown3c = true;
    mIsUnchosen = true;
    mLater.clear();
}

U32 Class_0052198c::FUN_005219e8(S32 cost, S32 costIncrease, U32 count)
{
    return cost + costIncrease * count;
}

// Without civilizations of the players' own, nobody asks for the price
bool Class_0052198c::FUN_005219f8(unsigned short bonus, U32 *cost, const std::vector<unsigned short> *bought)
{
    bool canBuy = false;
    U32 first = FUN_00521acb(bonus);
    S32 increase = FUN_00521b0d(bonus);
    U32 total = FUN_005219e8(first, increase, FUN_00521b1e(bonus, bought));

    if (cost != NULL)
        *cost = total;
    if (total <= mPoints || !EEWorld::DAT_00918300.mUnknown51c.mAllowCustomCivs)
        canBuy = true;
    return canBuy;
}

// Each for itself: what those before it cost isn't taken from the points
bool Class_0052198c::FUN_00521a57(const std::vector<unsigned short> &bonuses)
{
    std::vector<unsigned short> bought;
    unsigned short bonus = 0;
    bool canBuy = true;
#ifdef PORT
    U32 total = 0;
#endif

    bought = mBonuses;
    for (std::vector<unsigned short>::const_iterator i = bonuses.begin(); i != bonuses.end(); ++i) {
        bonus = *i;
#ifdef PORT
        // all of them together
        U32 cost = 0;

        canBuy = FUN_005219f8(bonus, &cost, &bought);
        total += cost;
        if (total > mPoints && EEWorld::DAT_00918300.mUnknown51c.mAllowCustomCivs)
            canBuy = false;
#else
        canBuy = FUN_005219f8(bonus, NULL, &bought);
#endif
        if (!canBuy)
            break;
        bought.push_back(bonus);
    }
    return canBuy;
}

U32 Class_0052198c::FUN_00521acb(unsigned short bonus)
{
    float cost = 0.0f;
    U32 points = 0;

    if (DAT_00913bd8.FUN_006699d1(bonus, NULL, &cost)) {
        cost *= 100.0f;
        points = URound(cost);
    }
    return points;
}

bool Class_0052198c::FUN_00521b09() const
{
    return mUnknown3c;
}

S32 Class_0052198c::FUN_00521b0d(unsigned short bonus)
{
    return DAT_00913bd8.FUN_0066952c(bonus);
}

U32 Class_0052198c::FUN_00521b1e(unsigned short bonus, const std::vector<unsigned short> *bought)
{
    const std::vector<unsigned short> *bonuses = &mBonuses;

    if (bought != NULL)
        bonuses = bought;
    return DAT_00913bd8.FUN_00669557(bonus, *bonuses);
}

bool Class_0052198c::FUN_00521b3b() const
{
    return mIsUnchosen;
}

void Class_0052198c::FUN_00521b3f(U32 points)
{
    mPoints += points;
    mAllPoints += points;
    mUnknown3c = false;
}

S32 Class_0052198c::FUN_00521b50(U32 major, U32 minor, FSFile &file)
{
    UString name;
    U32 count = 0;
    S32 result = file.Read(count);

    if (result == keseOK) {
        for (U32 i = 0; i < count && result == keseOK; i++) {
            U32 bonus;

            result = file.Read(bonus);
            if (result == keseOK)
                mBonuses.push_back(bonus);
        }
        if (result == keseOK)
            result = file.Read(mPoints);
        if (result == keseOK)
            result = file.Read(mAllPoints);
        if (result == keseOK)
            result = file.Read(mUnknown3c);
        if (result == keseOK)
            result = file.Read(mIsUnchosen);
        if (result == keseOK) {
            if (major == 0 && minor < 216) {
                result = name.Load(file);
                mName = name;
            } else {
                result = mName.Load(file);
            }
        }
    }
    return result;
}

bool Class_0052198c::FUN_00521c4b(unsigned short bonus, U32 player, bool isBought)
{
    bool isDone = false;
    U32 cost = 0;

    if (!isBought || FUN_005219f8(bonus, &cost, NULL)) {
        if (isBought) {
            mPoints -= cost;
            mBonuses.push_back(bonus);
        }
        DAT_00913bd8.FUN_00669ade(bonus, player);
        mIsUnchosen = false;
        isDone = true;
    }
    return isDone;
}

void Class_0052198c::FUN_00521c9c(const std::vector<unsigned short> &bonuses, U32 player, bool isBought)
{
    bool isDone = true;

    for (std::vector<unsigned short>::const_iterator i = bonuses.begin(); i != bonuses.end() && isDone; ++i)
        isDone = FUN_00521c4b(*i, player, isBought);
}

// The population's bonuses, for the world's own player: what counts them is his own
void Class_0052198c::FUN_00521cd2()
{
    U32 category;
    U32 kind;

    for (std::vector<unsigned short>::const_iterator i = mBonuses.begin(); i != mBonuses.end(); ++i) {
        unsigned short bonus = *i;

        DAT_00913bd8.FUN_00669a6a(bonus, &category, &kind);
        if (kind == kBonusPopulation)
            DAT_00913bd8.FUN_00669ade(bonus, 0);
    }
}

S32 Class_0052198c::FUN_00521d1a(EEPlayer *player, U32 major, U32 minor)
{
    bool isDone = true;
    unsigned short bonus = 0;
    S32 result = keseOK;
    U32 number = player->GetPlayerNumber();
    U32 category;
    U32 kind;

    for (std::vector<unsigned short>::const_iterator i = mBonuses.begin(); i != mBonuses.end() && isDone; ++i) {
        bonus = *i;
        DAT_00913bd8.FUN_00669a6a(bonus, &category, &kind);
        if (kind == kBonusPopulation)
            mLater.push_back(bonus);
        else
            isDone = DAT_00913bd8.FUN_00669ade(bonus, number);
    }
    if (!isDone)
        result = 13;
    return result;
}

S32 Class_0052198c::FUN_00521da5(EEPlayer *player, U32 major, U32 minor)
{
    bool isDone = true;
    S32 result = keseOK;
    U32 number = player->GetPlayerNumber();

    for (std::vector<unsigned short>::const_iterator i = mLater.begin(); i != mLater.end() && isDone; ++i) {
        unsigned short bonus = *i;

        isDone = DAT_00913bd8.FUN_00669ade(bonus, number);
    }
    if (!isDone)
        result = 13;
    else
        mLater.clear();
    return result;
}

S32 Class_0052198c::FUN_00521df2(FSFile &file)
{
    U32 count = mBonuses.size();
    S32 result = file.Write(count);

    if (result == keseOK) {
        for (std::vector<unsigned short>::const_iterator i = mBonuses.begin(); i != mBonuses.end(); ++i) {
            U32 bonus = *i;

            result = file.Write(bonus);
        }
        if (result == keseOK)
            result = file.Write(mPoints);
        if (result == keseOK)
            result = file.Write(mAllPoints);
        if (result == keseOK)
            result = file.Write(mUnknown3c);
        if (result == keseOK)
            result = file.Write(mIsUnchosen);
        if (result == keseOK)
            result = mName.Save(file);
    }
    return result;
}

void Class_0052198c::FUN_00521e9d(U32 points)
{
    mPoints = points;
}

void Class_0052198c::FUN_00521ea7(U32 points)
{
    mAllPoints = points;
    mPoints = points;
}

void Class_0052198c::FUN_00521eb4(const UWideString &name)
{
    mName = name;
    mIsUnchosen = false;
}

// the same code as others, which the linker folds
const std::vector<unsigned short> &Class_0052198c::FUN_00672f8e() const
{
    return mBonuses;
}

U32 Class_0052198c::FUN_004aab0a() const
{
    return mPoints;
}

U32 Class_0052198c::FUN_004a9a9e() const
{
    return mAllPoints;
}
