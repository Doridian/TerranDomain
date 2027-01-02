#include "EETechTree.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FSFileSpec.h"
#include "../lle/UString.h"
#include "DbRowReader.h"
#include "DbRows.h"
#include "EEButtonObject.h"
#include "EEEvent.h"
#include "EEGameVariant.h"
#include "EEComputerPlayer.h"
#include "EEPlayer.h"
#include "EETechTreeUpgrades.h"
#include "EEWorld.h"

const UString EETechTreeEpoch::DAT_00941018("EETechTreeEpoch-EpochsCurrentSOL");      // not used either

EETechTreeEpoch::EETechTreeEpoch()
    : mField_fc(0), mField_100(0), mCurrentSOL(0), mField_f8(0), mUnknown50(false)
{
}

EETechTreeEpoch::~EETechTreeEpoch()
{
}

S32 EETechTreeEpoch::Load(FSFileSpec &file, EETechTree *tree)
{
    U32 read = 0;
    U32 techs = 0;
    U32 count = 0;
    DbTechTreeRow row;
    S32 result;
    U32 i;

    mTree = tree;
    mData = new TechData_005bd8cf;
    for (i = 0; i < kCostCount; i++)
        mData->mCosts[i] = 0;
    file.Read(techs);
    DbReadRowBytes(file, row, read);
    result = file.Read(count);
    mData->mObjects.resize(count);
    for (i = 0; i < count; i++)
        file.Read(mData->mObjects[i]);
    mData->mCosts[kStone] = row.costStone;
    mData->mCosts[kGold] = row.costGold;
    mData->mCosts[kWood] = row.costWood;
    mData->mCosts[kFood] = row.costFood;
    mData->mCosts[kIron] = row.costIron;
    mData->mId = row.id;
    mEpoch = row.fromEpoch;
    mToEpoch = row.toEpoch;
    mData->mEvent = row.event;
    mData->mField_78 = row.field_78;
    mData->mTimeMs = row.timeMs;
    mData->mField_9c = row.field_9c;
    mData->mField_a0 = row.field_a0;
    mData->mField_a4 = row.field_a4;
    mData->mField_a8 = row.field_a8;
    mData->mObject = row.object;
    mData->mMakesObject = row.makesObject;
    mField_fc = row.field_fc;
    mField_100 = row.field_100;
    mData->mField_104 = row.field_104;
    mField_f8 = row.field_f8;
    mData->mNameString = row.nameString;
    mData->mField_b5 = row.field_b5;
    mCurrentSOL = 0;
    mData->mKind = row.kind;
    mData->mField_cc = row.field_cc;
    mData->mField_d0 = row.field_d0;
    mData->mField_c0 = row.field_c0;
    mData->mField_c4 = row.field_c4;
    mData->mField_c8 = row.field_c8;
    mUnknown50 = false;
    mData->mField_f5 = row.field_f5;
    mData->mField_f4 = row.field_f4;
    mButton = EEButtonObject::FUN_005bb037(row.button);
    mTechs.resize(techs);
    if (result == keseOK) {
        for (U32 j = 0; j < techs; j++)
            result = mTechs[j].Load(file, mTree);
    }
    return result;
}

S32 EETechTreeEpoch::FUN_005bd681() const
{
    return mCurrentSOL;
}

S32 EETechTreeEpoch::FUN_005bd8fa()
{
    for (U32 i = 0; i < mTechs.size(); i++)
        mTechs[i].FUN_005be88a();
    if (mData != NULL) {
        delete mData;
        mData = NULL;
    }
    return keseOK;
}

void EETechTreeEpoch::FUN_005bd94c(std::vector<S32> *ids)
{
    for (U32 i = 0; i < mTechs.size(); i++) {
        S32 id = mTechs[i].GetId();
        if (id > kEpochCount) {
            S32 copy = id;
            ids->push_back(copy);
        }
    }
}

EETechTreeNode *EETechTreeEpoch::FUN_005bdfc1(S32 id)
{
    EETechTreeNode *node = NULL;

    if (id == mData->mId) {
        node = this;
    } else {
        U32 index = id - mField_100;
        if (index < mTechs.size())
            node = &mTechs[index];
    }
    return node;
}

S32 EETechTreeEpoch::FUN_005be8b4(S32 cost, U32 object, float factor)
{
    U32 epochs = mTree->mCurrentEpoch - mTree->mStartEpoch;
    S32 result;

    if (epochs > 1)
        result = EETechTreeNode::FUN_005be8b4(cost, object, EEGameVariant::Get(EEWorld::DAT_00918300.mOptions.mGameVariant)->GetField_c0() * factor);
    else if (epochs > 0)
        result = EETechTreeNode::FUN_005be8b4(cost, object, (KEPT)(EEGameVariant::Get(EEWorld::DAT_00918300.mOptions.mGameVariant)->GetField_c0() * factor)
                                                              * EEWorld::DAT_00918300.FUN_005be772()->GetField_d4());
    else
        result = EETechTreeNode::FUN_005be8b4(cost, object, (KEPT)(EEWorld::DAT_00918300.FUN_005be772()->GetField_c0() * factor)
                                                              * EEWorld::DAT_00918300.FUN_005be772()->GetField_d0());
    return result;
}

S32 EETechTreeEpoch::FUN_005be76b()
{
    if (mTree->FUN_005bc148()->Slot74() == true)
        return mData->mTimeMs;
#ifdef PORT
    else if (mTree->FUN_005bc148()->mComputerPlayer != NULL && mTree->FUN_005bc148()->mComputerPlayer->PlaysFair())
        return mData->mTimeMs;
#endif
    else
        return mData->mTimeMs / 2;
}

bool EETechTreeEpoch::FUN_005be746()
{
    return mUnknown06 && !FUN_005be74a() && !mIsResearched;
}

bool EETechTreeEpoch::FUN_005be74a()
{
    return mIsObsolete;
}

void EETechTreeEpoch::FUN_005bd9b8()
{
    if (mTree != NULL && mData->mId <= mTree->mEndEpoch && mUnknown50) {
        mCurrentSOL++;
        if (mCurrentSOL >= mField_fc && !mUnknown06) {
            mUnknown06 = true;
            FUN_005ba072(kEventEpochReady, mTree->mPlayer, mData->mId, mTree->mOwner);
            mTree->FUN_005bc95a(false);
        }
    }
}

S32 EETechTreeEpoch::FUN_005bda10(U32 major, U32 minor, FSFile &file)
{
    EETechTree::Class_0052c625 sol;

    sol.mEpoch = 0;
    sol.mSOL = 0;
    S32 result = file.Read(mCurrentSOL);
    sol.mEpoch = mData->mId;
    sol.mSOL = mCurrentSOL;
    mTree->mUnknown4d0.push_back(sol);
    mUnknown50 = false;
    return result;
}

void EETechTreeEpoch::FUN_005bda5d(EEPlayer *player)
{
    U32 flags;

    for (U32 i = 0; i < mTechs.size(); i++) {
        if (mTechs[i].mData->mId > kEpochCount && mTree->FUN_005bc148()->mPlayerNumber > 0
            && mTechs[i].FUN_005bf041() == true && !mTechs[i].FUN_005be74a() && !mTechs[i].mUnknown1f)
            EETechTree::FUN_005bbd39(mTree, mTechs[i].mData->mObject, flags);
    }
}

void EETechTreeEpoch::FUN_005bf168(EEPlayer *player)
{
    for (U32 i = 0; i < mTechs.size(); i++) {
        EETechTreeNode &node = mTechs[i];
        if (node.mData->mId > kEpochCount && node.FUN_005bf041() == true) {
            player->FUN_00558cb6(mTechs[i].mData->mObject, 0x7f);
            mUnknown30.push_back(mTechs[i].GetMadeObject());
        }
    }
    EETechTreeNode::FUN_005bf168(player);
}

void EETechTreeEpoch::FUN_005bdb5a(S32 kind)
{
    for (U32 i = 0; i < mTechs.size(); i++) {
        if (mTechs[i].mData->mKind == kind)
            mTechs[i].FUN_005bf168(mTree->FUN_005bc148());
    }
}

void EETechTreeEpoch::FUN_005bdbac(S32 id)
{
    if (id != mData->mId) {
        U32 index = id - mField_100;
        if (index < mTechs.size())
            mTechs[index].FUN_005bf4c8(true, false);
    } else if (!mIsObsolete && mTree->mCurrentEpoch < id) {
        mIsObsolete = true;
        FUN_005ba072(mData->mField_78, mTree->mPlayer, mData->mId, mTree->mOwner);
        mTree->FUN_005bc95a(false);
    }
}

void EETechTreeEpoch::FUN_005bdc1d()
{
    S32 epoch = mTree->mCurrentEpoch;

    for (S32 i = mTechs.size() - 1; i >= 0; i--) {
        if (!mTechs[i].mIsObsolete && mTechs[i].mToEpoch < epoch)
            mTechs[i].FUN_005bf4c8(true, false);
    }
}

void EETechTreeEpoch::FUN_005bdc72(S32 id, S32 researched)
{
    S32 index = id - mField_100;

    if (id >= 0 && index < (S32)mTechs.size())
        mTechs[index].FUN_005bf283(researched);
}

void EETechTreeEpoch::FUN_005bdcaa()
{
    mIsObsolete = false;
    mCurrentSOL = mField_fc;
    mUnknown06 = true;
    mTree->FUN_005bc95a(false);
    for (U32 i = 0; i < mTechs.size(); i++) {
#ifdef PORT
        if (!mTechs[i].FUN_005be74a() && !mTechs[i].mData->mComesWithEpoch)
            mTechs[i].FUN_005bf283(mData->mId);
        else
#endif
        if (!mTechs[i].FUN_005be74a())
            mTechs[i].FUN_005bf31e();
    }
}

void EETechTreeEpoch::FUN_005bdcfe()
{
    if (mTree != NULL && mData->mId <= mTree->mEndEpoch && mCurrentSOL >= mField_fc) {
        if (!mUnknown06) {
            mUnknown06 = true;
            FUN_005ba072(kEventEpochReady, mTree->mPlayer, mData->mId, mTree->mOwner);
            mTree->FUN_005bc95a(false);
        }
        for (U32 i = 0; i < mTechs.size(); i++)
            mTechs[i].FUN_005bf283(mData->mId);
    }
}

S32 EETechTreeEpoch::FUN_005bf335()
{
    return FUN_005bde0f(mData->mId);
}

void EETechTreeEpoch::FUN_005bdd8a()
{
    FUN_005bddf9();
    for (U32 i = 0; i < mTechs.size(); i++)
#ifdef PORT
        if (mTechs[i].mData->mComesWithStart)
#endif
        mTechs[i].FUN_005bf335();
}

void EETechTreeEpoch::FUN_005bddbd(S32 kind)
{
    for (U32 i = 0; i < mTechs.size(); i++) {
#ifdef PORT
        if (mTechs[i].mData->mKind == kind && mTechs[i].mData->mComesWithStart)
#else
        if (mTechs[i].mData->mKind == kind)
#endif
            mTechs[i].FUN_005bf335();
    }
}

void EETechTreeEpoch::FUN_005bddf9()
{
    if (!mUnknown06)
        mUnknown06 = true;
    FUN_005bde0f(mData->mId);
}

S32 EETechTreeEpoch::FUN_005bde0f(S32 id)
{
    S32 result;

    if (id != mData->mId) {
        U32 index = id - mField_100;
        if (index < mTechs.size())
            result = mTechs[index].FUN_005bf335();
        else
            result = kErrorFailed;
    } else {
        if (mIsResearched) {
            result = kErrorAlreadyDone;
        } else if (mUnknown06 && mData->mId <= mTree->mEndEpoch) {
            mIsResearched = true;
            for (U32 i = 0; i < mTechs.size(); i++)
                mTechs[i].FUN_005bf283(mData->mId);
            FUN_005ba072(mData->mEvent, mTree->mPlayer, mData->mId, mTree->mOwner);
            mTree->mCurrentEpoch = mData->mId;
            mTree->FUN_005bc417();
            mTree->FUN_005bc95a(true);
            result = keseOK;
            mTree->FUN_005bc3b1(mData->mId);
            FUN_005bda5d(mTree->FUN_005bc148());
        } else {
            result = kErrorFailed;
        }
    }
    return result;
}

S32 EETechTreeEpoch::FUN_005bdf13(U32 major, U32 minor, FSFile &file)
{
    return file.Write(mCurrentSOL);
}

void EETechTreeEpoch::FUN_005bf592(EEPlayer *player)
{
    for (U32 i = 0; i < mUnknown30.size(); i++)
        player->FUN_0055c0a2(mUnknown30[i]);
    mUnknown30.clear();
    EETechTreeNode::FUN_005bf592(player);
}

void EETechTreeEpoch::FUN_005bdf6f(S32 kind)
{
    for (U32 i = 0; i < mTechs.size(); i++) {
        if (mTechs[i].mData->mKind == kind)
            mTechs[i].FUN_005bf592(mTree->FUN_005bc148());
    }
}

EETechTreeEpoch &EETechTreeEpoch::operator=(const EETechTreeEpoch &other)
{
    mData = other.mData;
    mEpoch = other.mEpoch;
    mToEpoch = other.mToEpoch;
    mIsResearched = other.mIsResearched;
    mIsObsolete = other.mIsObsolete;
    mUnknown06 = other.mUnknown06;
    mField_100 = other.mField_100;
    mField_fc = other.mField_fc;
    mUnknown1d = other.mUnknown1d;
    mButton = other.mButton;
    mCurrentSOL = other.mCurrentSOL;
    mField_f8 = other.mField_f8;
    mMet = other.mMet;
    mIsResearched = other.mIsResearched;
    mIsObsolete = other.mIsObsolete;
    mUnknown06 = other.mUnknown06;
    mUnknown50 = false;
    mTechs.resize(other.mTechs.size());
    for (U32 i = 0; i < other.mTechs.size(); i++) {
        mTechs[i] = other.mTechs[i];
        mTechs[i].mTree = mTree;
    }
    return *this;
}
