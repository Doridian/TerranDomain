// EECBEditableCivilization, EECBCivilizationCreator: a civilization while it's put together
#include "EECBEditableCivilization.h"

#include "../lle/NESynchronousCommunications.h"
#include "../lle/UResourceFile.h"
#include "Class_0052198c.h"
#include "EECivilizationManager.h"
#include "EEMessages.h"
#include "EEPlayer.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

#include <algorithm>

const S32 kStringNoName = 0x7454;               // of a civilization that has none (our name)

EECBCivilizationCreator::EECBCivilizationCreator(Class_0052198c *civilization, bool countsUp)
    : EECBEditableCivilization(civilization, 0)
{
    mCountsUp = countsUp;
    if (countsUp)
        mPoints = 0;
}

U32 EECBCivilizationCreator::FUN_004a7482()
{
    if (mCountsUp)
        return 0;
    return EECBEditableCivilization::FUN_004a7482();
}

U32 EECBCivilizationCreator::FUN_00665432()
{
    if (mCountsUp)
        return mPoints;
    return EECBEditableCivilization::FUN_00665432();
}

bool EECBCivilizationCreator::FUN_00665446(unsigned short bonus)
{
    bool isDone = false;

    if (bonus > 0) {
        U32 cost = FUN_00665265(bonus);

        if (mCountsUp) {
            mBonuses.push_back(bonus);
            mPoints += cost;
            isDone = true;
        } else if (cost <= FUN_004a7482()) {
            mBonuses.push_back(bonus);
            mPoints -= cost;
            isDone = true;
        }
    }
    return isDone;
}

bool EECBCivilizationCreator::FUN_00665484(unsigned short bonus)
{
    bool isDone = false;
    std::vector<unsigned short>::iterator i = std::find(mBonuses.begin(), mBonuses.end(), bonus);

    if (i != mBonuses.end()) {
        U32 cost = FUN_0066529f(bonus);

        if (mCountsUp)
            mPoints -= cost;
        else
            mPoints += cost;
        mBonuses.erase(i);
        isDone = true;
    }
    return isDone;
}

EECBEditableCivilization::EECBEditableCivilization(Class_0052198c *civilization, unsigned char player)
    : mCivilization(civilization), mPlayer(player)
{
    FUN_006652de();
    mName = civilization->mName;
}

bool EECBEditableCivilization::FUN_006651d9()
{
    UWideString name = mName;
    bool isSent = false;

    if (FUN_006653fc()) {
        EEMCivUpgradesRequested *message = new EEMCivUpgradesRequested(mPlayer, mBonuses, name, 0);

        if (DAT_0091984c->GetIsMultiplayerSession()) {
            DAT_0091984c->ProcessLocalUserInput(message, kNESlotServer);
        } else {
            message->Execute();
            message->Dereference();
        }
        isSent = true;
    }
    return isSent;
}

U32 EECBEditableCivilization::FUN_00665265(unsigned short bonus)
{
    U32 cost = mCivilization->FUN_00521acb(bonus);
    S32 increase = mCivilization->FUN_00521b0d(bonus);

    return mCivilization->FUN_005219e8(cost, increase, FUN_00665331(bonus));
}

U32 EECBEditableCivilization::FUN_0066529f(unsigned short bonus)
{
    U32 cost = mCivilization->FUN_00521acb(bonus);
    S32 increase = mCivilization->FUN_00521b0d(bonus);
    U32 count = FUN_00665331(bonus);

    if (count > 0)
        count--;
    return mCivilization->FUN_005219e8(cost, increase, count);
}

void EECBEditableCivilization::FUN_006652de()
{
    UWideString name;

    gResource->GetString(kStringNoName, name);
    mName = name;
    mPoints = mCivilization->FUN_004aab0a();
    mBonuses.clear();
}

U32 EECBEditableCivilization::FUN_00665331(unsigned short bonus)
{
    U32 count = DAT_00913bd8.FUN_00669557(bonus, mBonuses);

    return count + mCivilization->FUN_00521b1e(bonus, NULL);
}

bool EECBEditableCivilization::FUN_0066535e()
{
    bool canChange = false;

    if (DAT_0091984c->GetIsMultiplayerSession()) {
        if (mCivilization->FUN_00521b3b())
            canChange = true;
    } else {
        canChange = EEWorld::DAT_00918300.GetOwnPlayer()->mUnknowna30 == 0;
    }
    return canChange;
}

std::vector<unsigned short> EECBEditableCivilization::FUN_00665394()
{
    std::vector<unsigned short> bonuses;

    bonuses = mBonuses;
    for (std::vector<unsigned short>::const_iterator i = mCivilization->FUN_00672f8e().begin();
         i != mCivilization->FUN_00672f8e().end(); ++i)
        bonuses.push_back(*i);
    return bonuses;
}

bool EECBEditableCivilization::FUN_006653fc()
{
    return mBonuses.size() > 0 || mName != mCivilization->mName;
}

bool EECBEditableCivilization::FUN_0066542a()
{
    return mCivilization->FUN_00521b3b();
}

U32 EECBEditableCivilization::FUN_00665432()
{
    return mCivilization->FUN_004a9a9e();
}

UWideString &EECBEditableCivilization::FUN_0066543a()
{
    return mName;
}

const std::vector<unsigned short> &EECBEditableCivilization::FUN_0066543e()
{
    return mCivilization->FUN_00672f8e();
}

bool EECBEditableCivilization::FUN_00665446(unsigned short bonus)
{
    bool isDone = false;

    if (bonus > 0) {
        U32 cost = FUN_00665265(bonus);

        if (cost <= FUN_004a7482()) {
            mBonuses.push_back(bonus);
            mPoints -= cost;
            isDone = true;
        }
    }
    return isDone;
}

bool EECBEditableCivilization::FUN_00665484(unsigned short bonus)
{
    bool isDone = false;
    std::vector<unsigned short>::iterator i = std::find(mBonuses.begin(), mBonuses.end(), bonus);

    if (i != mBonuses.end()) {
        mPoints += FUN_0066529f(bonus);
        mBonuses.erase(i);
        isDone = true;
    }
    return isDone;
}

void EECBEditableCivilization::FUN_00665500(const UWideString &name)
{
    mName = name;
}

// the same code as others, which the linker folds
U32 EECBEditableCivilization::FUN_004a7482()
{
    return mPoints;
}
