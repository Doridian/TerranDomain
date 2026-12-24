#include "EETechTree.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FSFileSpec.h"
#include "DbRowReader.h"
#include "DbRows.h"
#include "EEButtonObject.h"
#include "EEPlayer.h"

EETechTreeNode::EETechTreeNode()
    : mData(NULL), mTree(NULL), mButton(NULL), mEpoch(0), mToEpoch(kEpochCount - 1), mUnknown1d(true),
      mIsObsoleteInEditor(false), mUnknown1f(false)
{
}

EETechTreeNode::~EETechTreeNode()
{
    if (mUnknown1f == true && mTree->FUN_005bc148() != NULL)
        mTree->FUN_005bc148()->FUN_0055c0a2(mData->mObject);
    if (mData != NULL) {
        for (U32 i = 0; i < mData->mObjects.size(); i++) {
            if (mTree->FUN_005bc148() != NULL)
                mTree->FUN_005bc148()->FUN_00555a56(mData->mObjects[i], mButton, 0);
        }
    }
    FUN_005be841();
}

void EETechTreeNode::FUN_005be841()
{
    std::map<U32, S32 *>::iterator i;

    if (mData != NULL) {
        for (i = mData->mCostsAfter.begin(); i != mData->mCostsAfter.end(); ++i)
            delete[] i->second;
        mData->mCostsAfter.clear();
    }
}

S32 EETechTreeNode::FUN_005be88a()
{
    if (mData != NULL) {
        delete mData;
        mData = NULL;
    }
    return keseOK;
}

S32 EETechTreeNode::Load(FSFileSpec &file, EETechTree *tree)
{
    U32 read = 0;
    U32 count = 0;
    DbTechTreeRow row;
    S32 result;
    U32 i;

    mData = new TechData_005bd8cf;
    for (i = 0; i < kCostCount; i++)
        mData->mCosts[i] = 0;
    mTree = tree;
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
    mData->mField_104 = row.field_104;
    mData->mField_b5 = row.field_b5;
    mData->mNameString = row.nameString;
    mData->mKind = row.kind;
    mData->mField_c0 = row.field_c0;
    mData->mField_c4 = row.field_c4;
    mData->mField_c8 = row.field_c8;
    mData->mField_cc = row.field_cc;
    mData->mField_d0 = row.field_d0;
    mData->mField_f5 = row.field_f5;
    mData->mField_f4 = row.field_f4;
    for (i = 0; i < mData->mObjects.size(); i++) {
        S32 *costs = new S32[kCostCount];
        float factor;
        switch (i) {
        case 1:
            factor = row.field_e4;
            break;
        case 2:
            factor = row.field_e8;
            break;
        case 3:
            factor = row.field_ec;
            break;
        case 4:
            factor = row.field_f0;
            break;
        default:
            factor = 1.0f;
            break;
        }
        costs[0] = (S32)(mData->mCosts[0] * factor);
        costs[1] = (S32)(mData->mCosts[1] * factor);
        costs[kStone] = (S32)(mData->mCosts[kStone] * factor);
        costs[kGold] = (S32)(mData->mCosts[kGold] * factor);
        costs[kWood] = (S32)(mData->mCosts[kWood] * factor);
        costs[kFood] = (S32)(mData->mCosts[kFood] * factor);
        costs[kIron] = (S32)(mData->mCosts[kIron] * factor);
        mData->mCostsAfter.insert(std::map<U32, S32 *>::value_type(mData->mObjects[i], costs));
    }
    if (mData->mField_f5 == true)
        mIsObsoleteInEditor = true;
    mEpoch = TechEpoch(mData->mId);
    mButton = EEButtonObject::FUN_005bb037(row.button);
    mUnmet = 0;
    if (mData->mField_9c == 0)
        mUnmet = 2;
    if (mData->mField_a0 == 0)
        mUnmet |= 4;
    if (mData->mField_a4 == 0)
        mUnmet |= 8;
    if (mData->mField_a8 == 0)
        mUnmet |= 16;
    return result;
}
