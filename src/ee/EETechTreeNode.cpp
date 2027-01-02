#include "EETechTree.h"

#include "../common/Spend.h"
#include "../lle/ErrorSystem.h"
#include "../lle/FSFileSpec.h"
#include "../lle/UResourceFile.h"
#include "../lle/UWideString.h"
#include "DbRowReader.h"
#include "DbRows.h"
#include "EEAEManager.h"
#include "EEButtonObject.h"
#include "EEEvent.h"
#include "EEGameVariant.h"
#include "EEGraphicObject.h"
#include "EEPlayer.h"
#include "EETechTreeUpgrades.h"
#include "EESoundObject.h"
#include "EEUnitSet.h"
#include "EEWorld.h"
#include "EEWorldTable.h"
#include "EmpireEarth.h"
#ifdef PORT
#include "../aoc/Powers.h"
#endif

#include <algorithm>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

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
#ifdef PORT
    mData->mComesWithEpoch = !IsConquest() || row.field_aoc_f6;
    mData->mComesWithStart = !IsConquest() || row.field_aoc_f7;
    mData->mFactors[0] = 1.0f;
    mData->mFactors[1] = row.field_e4;
    mData->mFactors[2] = row.field_e8;
    mData->mFactors[3] = row.field_ec;
    mData->mFactors[4] = row.field_f0;
#endif
    for (i = 0; i < mData->mObjects.size(); i++) {
        S32 *costs = new S32[kCostCount];
        KEPT factor;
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
    mMet = 0;
    if (mData->mField_9c == 0)
        mMet = 2;
    if (mData->mField_a0 == 0)
        mMet |= 4;
    if (mData->mField_a4 == 0)
        mMet |= 8;
    if (mData->mField_a8 == 0)
        mMet |= 16;
    return result;
}

S32 EETechTreeNode::FUN_005be8b4(S32 cost, U32 object, float factor)
{
    EEPlayer *player = mTree->FUN_005bc148();
    std::map<U32, S32 *>::iterator i;

    i = mData->mCostsAfter.find(object);
    S32 amount = i != mData->mCostsAfter.end() ? i->second[cost] : mData->mCosts[cost];

#ifdef PORT
    // the original has lost mCostsAfter by the time anybody asks: see operator=
    if ((EEWorld::DAT_00918300.mOptions.mDifficultyLevel & kRulePricesByPlace) != 0) {
        U32 place = std::find(mData->mObjects.begin(), mData->mObjects.end(), object) - mData->mObjects.begin();
        amount = mData->mCosts[cost];
        if (place < mData->mObjects.size() && place < sizeof mData->mFactors / sizeof *mData->mFactors)
            amount = (S32)(amount * mData->mFactors[place]);
    }
#endif
    if (mData->mMakesObject) {
        EEUnitClassUpgrade *upgrade = player->GetUpgrade(mData->mObject);
        if (mData->mKind == kTechWonder && mEpoch != 0)
            factor = ((mTree->mCurrentEpoch - mEpoch) * DAT_00917bb0.GetField_0(80) + 1.0f) * factor;
        if (DAT_00917570.FUN_0040dd73(EEGameVariant::Get(EEWorld::DAT_00918300.mOptions.mGameVariant)->GetField_dc()) != NULL
            && DAT_00917570.FUN_0040dd73(EEGameVariant::Get(EEWorld::DAT_00918300.mOptions.mGameVariant)->GetField_dc())->FUN_0052bfa4(GetMadeObject()))
            factor *= EEWorld::DAT_00918300.FUN_005be772()->GetField_d8();
        if (upgrade != NULL) {
            KEPT times = upgrade->mUnknown90;
            amount = (S32)(times * amount * factor + 0.0001f);
        }
    } else {
        amount = (S32)(amount * factor + 0.0001f);
    }
#ifdef PORT
    if (player->mIsInHurry && mData->mMakesObject && (S32)object < kUnitClassCount && EEUnitClass::DAT_009418a0[object] != NULL
        && CanHurry(EEUnitClass::DAT_009418a0[object]))
        amount = (S32)(amount * GetHurryPrice());
#endif
    return amount;
    SPEND(3, mData->mObjects.size());
}

void EETechTreeNode::FUN_005be9f9(UWideString &text, S32 object, float factor)
{
    UWideString name;
    char number[32];

    text = "";
    if (FUN_005be8b4(kFood, object, 1.0f) > 0) {
        gResource->GetString(kFoodName, name);
        text = name;
        text += ": ";
        _itoa(FUN_005be8b4(kFood, object, factor), number, 10);
        text += number;
        text += " ";
    }
    if (FUN_005be8b4(kGold, object, 1.0f) > 0) {
        gResource->GetString(kFoodName + kGold - kFood, name);
        text += name;
        text += ": ";
        _itoa(FUN_005be8b4(kGold, object, factor), number, 10);
        text += number;
        text += " ";
    }
    if (FUN_005be8b4(kIron, object, 1.0f) > 0) {
        gResource->GetString(kFoodName + kIron - kFood, name);
        text += name;
        text += ": ";
        _itoa(FUN_005be8b4(kIron, object, factor), number, 10);
        text += number;
        text += " ";
    }
    if (FUN_005be8b4(kStone, object, 1.0f) > 0) {
        gResource->GetString(kFoodName + kStone - kFood, name);
        text += name;
        text += ": ";
        _itoa(FUN_005be8b4(kStone, object, factor), number, 10);
        text += number;
        text += " ";
    }
    if (FUN_005be8b4(kWood, object, 1.0f) > 0) {
#ifdef PORT
        gResource->GetString(EEWorld::DAT_00918300.mUsesCarbon ? kCarbonName : kFoodName + kWood - kFood, name);
#else
        gResource->GetString(kFoodName + kWood - kFood, name);
#endif
        text += name;
        text += ": ";
        _itoa(FUN_005be8b4(kWood, object, factor), number, 10);
        text += number;
        text += " ";
    }
}

bool EETechTreeNode::FUN_005be746()
{
    return mUnknown06 && !FUN_005be74a() && !mIsObsoleteInEditor && mEpoch <= mTree->mCurrentEpoch
#ifdef PORT
        && (mData->mMakesObject || !mIsResearched || IsRepeated())
#else
        && (mData->mMakesObject || !mIsResearched)
#endif
        && (mData->mKind != kTechWonder || mTree->mCurrentEpoch == mTree->mEndEpoch
            || mTree->mCurrentEpoch - mTree->mStartEpoch >= mTree->mUnknown4f0);
}

bool EETechTreeNode::FUN_005befcb(U32 object)
{
    std::vector<U32>::iterator i;

    i = std::find(mData->mObjects.begin(), mData->mObjects.end(), object);
    return i != mData->mObjects.end();
}

bool EETechTreeNode::FUN_005be74a()
{
    return mIsObsolete || mToEpoch < mTree->mCurrentEpoch;
}

bool EETechTreeNode::FUN_005bf041() const
{
    if (mData->mObject > 0) {
        EEUnitClass *unitClass = EEUnitClass::FUN_005e7c16(mData->mObject);
        if (unitClass != NULL && (unitClass->mFamily == 3 || unitClass->mFamily == 22) && !mIsObsoleteInEditor
            && mToEpoch >= mTree->mStartEpoch)
            return true;
    }
    return false;
}

bool EETechTreeNode::FUN_005bf080(S32 id)
{
    bool result = id == mData->mId;
    EETechTreeNode *node;

    if (!result) {
        result = id == mData->mField_9c;
        if (!result && mData->mField_9c != mData->mId) {
            node = mTree->FUN_004019a1(mData->mField_9c);
            if (node != NULL) {
                result = node->FUN_005bf080(id);
                if (!result && mData->mField_a0 != mData->mId) {
                    result = id == mData->mField_a0;
                    if (!result) {
                        node = mTree->FUN_004019a1(mData->mField_a0);
                        if (node != NULL) {
                            result = node->FUN_005bf080(id);
                            if (!result && mData->mField_a4 != mData->mId) {
                                result = id == mData->mField_a4;
                                if (!result) {
                                    node = mTree->FUN_004019a1(mData->mField_a4);
                                    if (node != NULL) {
                                        result = node->FUN_005bf080(id);
                                        if (!result && mData->mField_a8 != mData->mId) {
                                            result = id == mData->mField_a8;
                                            if (!result) {
                                                node = mTree->FUN_004019a1(mData->mField_a8);
                                                if (node != NULL)
                                                    result = node->FUN_005bf080(id);
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    return result;
}

void EETechTreeNode::FUN_005bf168(EEPlayer *player)
{
    if (mData->mMakesObject) {
        player->FUN_00558cb6(mData->mObject, 0x7f);
        player->FUN_00558c93(mData->mObject);
    }
    EEEvent *event = EEEvent::Get(mData->mEvent);
    if (event != NULL) {
        for (U32 i = 0; i < event->GetEffectCount(); i++) {
            DbEffectRow *effect = GetEffect(event->FUN_005bd4cb(i));
            switch (effect->type) {
            case kEffectButton:
                EEButtonObject::FUN_005bb037(effect->button)->FUN_004cfdcd();
                break;
            case kEffectAttribute:
                if (effect->attribute == 40)
                    DAT_00917548.FUN_00663cd4(effect->behavior);
                break;
            case kEffectGraphic:
                EEGraphicObject::FUN_00406a4f(effect->graphic)->FUN_004d29bc();
                break;
            case kEffectSound15:
            case kEffectSound16:
            case kEffectSound17:
            case kEffectSound18:
            case kEffectSound20:
            case kEffectSound21:
                EESoundObject::FUN_00405a58(effect->sound)->FUN_004d49a6();
                break;
            case kEffectReplace:
                player->FUN_00558cb6(effect->newObject, 0x7f);
                break;
            }
            Sleep(1);
        }
    }
    player->FUN_0043d2fd(mData->mId);
}

void EETechTreeNode::FUN_005bf283(S32 id)
{
    if (!mUnknown06) {
        if (id >= 0 && id < kEpochCount)
            mMet |= 1;
        else if (id == mData->mField_9c)
            mMet |= 2;
        else if (id == mData->mField_a0)
            mMet |= 4;
        else if (id == mData->mField_a4)
            mMet |= 8;
        else if (id == mData->mField_a8)
            mMet |= 16;
        if (mMet == kMetAll) {
            mUnknown06 = true;
            FUN_005ba072(kEventTechReady, mTree->mPlayer, mData->mId, mTree->mOwner);
            EEPlayer *player = mTree->FUN_005bc148();
            player->mStatistics.FUN_0055dbcf(kStatisticTechnologiesReady, 1);
            mTree->FUN_005bc95a(false);
        }
    }
}

void EETechTreeNode::FUN_005bf31e()
{
    mIsObsolete = false;
    mMet = kMetAll;
    mUnknown06 = true;
    mTree->FUN_005bc95a(false);
}

S32 EETechTreeNode::FUN_005bf335()
{
    S32 result;

#ifdef PORT
    if (mTimesSkipped > 0) {
        mTimesSkipped--;
        return kErrorFailed;
    }
    if (IsConquest() && IsRepeated() && mUnknown06 && !mIsObsoleteInEditor)
        mIsResearched = false;
    if (mData->mKind == 5 || (mData->mKind == 3 && !IsConquest()) ||
#else
    if (mData->mKind == 5 || mData->mKind == 3 ||
#endif
        mData->mId < kTechsPerEpoch
        || mData->mId >= (kEpochCount + 1) * kTechsPerEpoch || mIsObsoleteInEditor) {
        result = kErrorFailed;
    } else if (mIsResearched) {
        result = kErrorAlreadyDone;
    } else if (mUnknown06) {
        mIsResearched = true;
        FUN_005ba072(mData->mEvent, mTree->mPlayer, mData->mId, mTree->mOwner);
        result = keseOK;
        mTree->FUN_005bc95a(false);
        mTree->FUN_005bc3b1(mData->mId);
    } else {
        result = kErrorFailed;
    }
    return result;
}

void EETechTreeNode::FUN_005bf3b3(bool isObsolete, bool withOthers)
{
    std::vector<S32> ids;
    U32 i;

    if (isObsolete != mIsObsoleteInEditor) {
        if (withOthers == true && mData->mId != 0) {
            mTree->FUN_005bbad8(&ids);
            if (isObsolete == true) {
                for (i = 0; i < ids.size(); i++) {
                    EETechTreeNode *node = mTree->FUN_004019a1(ids[i]);
                    if (node != NULL && node->mData->mId != mData->mId
                        && (node->mData->mField_9c == mData->mId || node->mData->mField_a0 == mData->mId
                            || node->mData->mField_a4 == mData->mId || node->mData->mField_a8 == mData->mId))
                        node->FUN_005bf3b3(true, true);
                }
            } else {
                for (i = 0; i < ids.size(); i++) {
                    EETechTreeNode *node = mTree->FUN_004019a1(ids[i]);
                    if (node != NULL && node->mData->mId != mData->mId
                        && (mData->mField_9c == node->mData->mId || mData->mField_a0 == node->mData->mId
                            || mData->mField_a4 == node->mData->mId || mData->mField_a8 == node->mData->mId))
                        node->FUN_005bf3b3(isObsolete, true);
                }
            }
        }
        mIsObsoleteInEditor = isObsolete;
    }
}

void EETechTreeNode::FUN_005bf4c8(bool isObsolete, bool keepMedia)
{
    if (isObsolete) {
        if (!mIsObsolete) {
            mIsObsolete = true;
            FUN_005ba072(mData->mField_78, mTree->mPlayer, mData->mId, mTree->mOwner);
            mTree->FUN_005bc95a(false);
            if (!keepMedia && FUN_005bf041() == true && mUnknown1f == true) {
                mTree->FUN_005bc148()->FUN_0055c0a2(mData->mObject);
                mUnknown1f = false;
            }
        }
    } else {
        mIsObsolete = false;
    }
}

void EETechTreeNode::FUN_005bf53b(S32 button)
{
    for (U32 i = 0; i < mData->mObjects.size(); i++)
        mTree->FUN_005bc148()->FUN_00555a56(GetObjects()[i], mButton, EEButtonObject::FUN_005bb037(button));
    mButton = EEButtonObject::FUN_005bb037(button);
}

void EETechTreeNode::FUN_005bf592(EEPlayer *player)
{
    if (mData->mMakesObject) {
        player->FUN_0055c0a2(mData->mObject);
        player->FUN_0055c07f(mData->mObject);
    }
    EEEvent *event = EEEvent::Get(mData->mEvent);
    if (event != NULL) {
        for (U32 i = 0; i < event->GetEffectCount(); i++) {
            DbEffectRow *effect = GetEffect(event->FUN_005bd4cb(i));
            switch (effect->type) {
            case kEffectButton:
                EEButtonObject::FUN_005bb037(effect->button)->FUN_004d031c();
                break;
            case kEffectAttribute:
                if (effect->attribute == 40)
                    DAT_00917548.FUN_00663cd4(effect->behavior);
                break;
            case kEffectGraphic:
                EEGraphicObject::FUN_00406a4f(effect->graphic)->FUN_004d343b();
                break;
            case kEffectSound15:
            case kEffectSound16:
            case kEffectSound17:
            case kEffectSound18:
            case kEffectSound20:
            case kEffectSound21:
                EESoundObject::FUN_00405a58(effect->sound)->FUN_004d4aee();
                break;
            case kEffectReplace:
                player->FUN_0055c0a2(effect->newObject);
                break;
            }
        }
    }
    player->FUN_0043f8e7(mData->mId);
}

EETechTreeNode &EETechTreeNode::operator=(const EETechTreeNode &other)
{
    std::map<U32, S32 *>::iterator i;

    if (&other == this)
        return *this;
    mData = other.mData;
    mEpoch = other.mEpoch;
    mToEpoch = other.mToEpoch;
    mMet = other.mMet;
    mData->mMakesObject = other.mData->mMakesObject;
    mIsResearched = other.mIsResearched;
    mIsObsolete = other.mIsObsolete;
    mUnknown06 = other.mUnknown06;
    mUnknown1d = other.mUnknown1d;
    mUnknown1f = other.mUnknown1f;
    mIsObsoleteInEditor = other.mIsObsoleteInEditor;
    FUN_005be841();
    i = other.mData->mCostsAfter.begin();
    while (true) {
        if (i == other.mData->mCostsAfter.end())
            break;
        S32 *costs = new S32[kCostCount];
        memcpy(costs, i->second, kCostCount * sizeof(S32));
        mData->mCostsAfter.insert(std::map<U32, S32 *>::value_type(i->first, costs));
        ++i;
    }
    mButton = other.mButton;
    return *this;
}
