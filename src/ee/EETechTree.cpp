#include "EETechTree.h"

#include "../lle/ESChecksum.h"
#include "../lle/ErrorSystem.h"
#include "../lle/FSFileSpec.h"
#include "DbRowReader.h"
#include "DbRows.h"
#include "EEButtonObject.h"
#include "EEPlayer.h"
#include "EEWorld.h"

bool EETechTree::GetTechIDState(S32 id, bool &isResearched, bool &isObsolete, bool &isObsoleteInEditor)
{
    bool found = false;
    EETechTreeNode *node = FUN_004019a1(id);

    if (node != NULL) {
        isResearched = node->mIsResearched;
        isObsolete = node->FUN_005be74a();
        isObsoleteInEditor = node->mIsObsoleteInEditor;
        found = true;
    }
    return found;
}

EETechTree::EETechTree()
    : mOwner(NULL), mCurrentEpoch(0), mStartEpoch(0), mEndEpoch(kEpochCount - 1), mUnknown4f4(0), mUnknown4f8(30145),
      mUnknown4fc(false)
{
    mUnknown4f0 = 1;
}

EETechTree::~EETechTree()
{
}

S32 EETechTree::Create(FSFileSpec &file)
{
    S32 result;

    file.Open(kfsaRead);
    for (S32 i = 0; i < kEpochCount; i++)
        result = mEpochs[i].Load(file, this);
    mStartEpoch = 0;
    mUnknown4fc = false;
    mEndEpoch = kEpochCount - 1;
    file.Close();
    return result;
}

void EETechTree::FUN_005bb8ad()
{
    for (S32 i = 0; i < kEpochCount; i++)
        mEpochs[i].FUN_005bd8fa();
}

void EETechTree::FUN_005bbad8(std::vector<U32> *ids)
{
    for (S32 i = 0; i < kEpochCount; i++)
        FUN_005bbaf5(i, ids);
}

void EETechTree::FUN_005bbaf5(S32 epoch, std::vector<U32> *ids)
{
    if (epoch >= 0 && epoch < kEpochCount)
        mEpochs[epoch].FUN_005bd94c(ids);
}

void EETechTree::FUN_005bbb15(ESChecksum &checksum)
{
    std::vector<U32> ids;
    U32 sum = 0;
    bool isObsolete = false;
    bool isResearched = false;
    bool isObsoleteInEditor = false;

    FUN_005bbad8(&ids);
    S32 weight = kEpochCount;
    for (S32 i = 0; i < kEpochCount; i++)
        ids.push_back(mEpochs[i].mData->mId);
    for (std::vector<U32>::iterator theIterator = ids.begin(); theIterator != ids.end(); ++theIterator, weight++) {
        if (!GetTechIDState(*theIterator, isResearched, isObsolete, isObsoleteInEditor))
            ESVerify("C:\\sssi development\\Empire Earth\\Tech Tree\\EETechTree.cpp", 509,
                     "this->GetTechIDState(*theIterator, theCurrentNodeIsResearched, theCurrentNodeIsObsolete, "
                     "theScenEditorObsoleted)");
        S32 state = 0;
        if (isResearched)
            state |= 1;
        if (isObsolete)
            state += 2;
        sum += *theIterator * state * weight;
    }
    checksum.AddChecksum("EETechTree", sum);
}

EEPlayer *EETechTree::FUN_005bc148()
{
    if (mOwner != NULL)
        return mOwner;
    return EEWorld::DAT_00918300.GetPlayer(mPlayer);
}

EETechTreeEpoch::EETechTreeEpoch()
    : mField_fc(0), mField_100(0), mUnknown48(0), mField_f8(0), mUnknown50(false)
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
    mUnknown48 = 0;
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
    return mUnknown48;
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

void EETechTreeEpoch::FUN_005bd94c(std::vector<U32> *ids)
{
    for (U32 i = 0; i < mTechs.size(); i++) {
        S32 id = mTechs[i].mData->mId;
        if (id > kEpochCount)
            ids->push_back(id);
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
