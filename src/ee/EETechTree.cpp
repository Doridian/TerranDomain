#include "EETechTree.h"

#include "../common/Edition.h"
#include "../lle/ESChecksum.h"
#include "../lle/ErrorSystem.h"
#include "../lle/FSFileSpec.h"
#include "../lle/UString.h"
#include "EEEvent.h"
#include "EEPlayer.h"
#include "EETechTreeUpgrades.h"
#include "EEUIManager.h"
#include "EEUserInterface.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

#include <algorithm>

// The names of a tree's fields in a save by names. Nothing uses them.
const UString EETechTree::DAT_00941000("EETechTree-NumEpochs");
const UString EETechTree::DAT_00940fe8("EETechTree-NumTechIDs");
const UString EETechTree::DAT_00940fd8("EETechTree-TechNodeID");
const UString EETechTree::DAT_00940fc8("EETechTree-NodeIsResearched");
const UString EETechTree::DAT_00940fb8("EETechTree-NodeIsObsolete");
const UString EETechTree::DAT_00940fa8("EETechTree-CurrentEpoch");
const UString EETechTree::DAT_00940f98("EETechTree-StartEpoch");
const UString EETechTree::DAT_00940f88("EETechTree-EndEpoch");

static std::map<S32, Upgrades_005bca73> DAT_00940f78;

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

void EETechTree::FUN_005bb475()
{
    std::vector<S32> ids;

    for (S32 epoch = 0; epoch < kEpochCount; epoch++) {
        ids.clear();
        DAT_00917de8.FUN_005bbaf5(epoch, &ids);
        ids.push_back(epoch);
        for (U32 i = 0; i < ids.size(); i++) {
            EETechTreeNode *node = DAT_00917de8.FUN_004019a1(ids[i]);
            if (node != NULL && node->mData->mEvent > 0) {
                EEEvent *event = EEEvent::Get(node->mData->mEvent);
                if (event != NULL) {
                    for (U32 j = 0; j < event->GetEffectCount(); j++) {
                        EEUnitClass *unitClass = EEUnitClass::Get(GetEffect(event->FUN_005bd4cb(j))->object);
                        if (unitClass != NULL) {
                            switch (GetEffect(event->FUN_005bd4cb(j))->type) {
                            case kEffectGraphic:
                                DAT_00940f78[unitClass->GetIndex()].mGraphics.push_back(ids[i]);
                                break;
                            case kEffectSound15:
                                DAT_00940f78[unitClass->GetIndex()].mSounds15.push_back(ids[i]);
                                break;
                            case kEffectSound16:
                                DAT_00940f78[unitClass->GetIndex()].mSounds16.push_back(ids[i]);
                                break;
                            case kEffectSound17:
                                DAT_00940f78[unitClass->GetIndex()].mSounds17.push_back(ids[i]);
                                break;
                            case kEffectSound18:
                                DAT_00940f78[unitClass->GetIndex()].mSounds18.push_back(ids[i]);
                                break;
                            case kEffectSound20:
                                DAT_00940f78[unitClass->GetIndex()].mSounds20.push_back(ids[i]);
                                break;
                            case kEffectSound21:
                                DAT_00940f78[unitClass->GetIndex()].mSounds21.push_back(ids[i]);
                                break;
                            case kEffectObsolete: {
                                EETechTreeNode *obsolete = DAT_00917de8.FUN_004019a1(GetEffect(event->FUN_005bd4cb(j))->tech);
                                if (obsolete != NULL) {
                                    EEUnitClass *made = EEUnitClass::FUN_005e7c16(obsolete->GetMadeObject());
                                    if (made != NULL)
                                        DAT_00940f78[made->GetIndex()].mObsoleteBy = ids[i];
                                }
                                break;
                            }
                            }
                        } else if (GetEffect(event->FUN_005bd4cb(j))->type == kEffectObsolete) {
                            EETechTreeNode *obsolete = DAT_00917de8.FUN_004019a1(GetEffect(event->FUN_005bd4cb(j))->tech);
                            if (obsolete != NULL) {
                                EEUnitClass *made = EEUnitClass::FUN_005e7c16(obsolete->GetMadeObject());
                                if (made != NULL)
                                    DAT_00940f78[made->GetIndex()].mObsoleteBy = ids[i];
                            }
                        }
                    }
                }
            }
        }
    }
}

void EETechTree::FUN_005bb8ad()
{
    for (S32 i = 0; i < kEpochCount; i++)
        mEpochs[i].FUN_005bd8fa();
}

void EETechTree::FUN_005bb8c5()
{
    std::vector<S32> unused;
    std::vector<S32> alsoUnused;
    std::vector<S32>::iterator i;
    EETechTreeNode *node;

    for (i = mUnknown4b0.begin(); i != mUnknown4b0.end(); ++i) {
        node = FUN_004019a1(*i);
        if (node != NULL)
            node->FUN_005bf4c8(true, true);
    }
    for (i = mUnknown4a0.begin(); i != mUnknown4a0.end(); ++i) {
        node = FUN_004019a1(*i);
        if (node != NULL) {
            node->mUnknown06 = true;
            node->FUN_005bf335();
        }
    }
}

void EETechTree::FUN_005bb959()
{
    std::vector<S32> ids;
    std::vector<S32> others;
    std::vector<S32>::iterator i;
    S32 index;
    EETechTreeNode *node;

    FUN_005bbad8(&ids);
    for (index = ids.size() - 1; index >= 0; index--) {
        node = FUN_004019a1(ids[index]);
        if (node != NULL && node->mData->mField_f5 == true) {
            S32 id = node->GetId();
            i = std::find(mUnknown4c0.begin(), mUnknown4c0.end(), id);
            if (i == mUnknown4c0.end())
                others.push_back(ids[index]);
        }
    }
    for (i = mUnknown4c0.begin(); i != mUnknown4c0.end(); ++i) {
        node = FUN_004019a1(*i);
        if (node != NULL)
            node->FUN_005bf3b3(true, true);
    }
    for (index = others.size() - 1; index >= 0; index--) {
        node = FUN_004019a1(others[index]);
        if (node != NULL)
            node->FUN_005bf3b3(false, true);
    }
}

void EETechTree::FUN_005bbad8(std::vector<S32> *ids)
{
    for (S32 i = 0; i < kEpochCount; i++)
        FUN_005bbaf5(i, ids);
}

void EETechTree::FUN_005bbaf5(S32 epoch, std::vector<S32> *ids)
{
    if (epoch >= 0 && epoch < kEpochCount)
        mEpochs[epoch].FUN_005bd94c(ids);
}

void EETechTree::FUN_005bbb15(ESChecksum &checksum)
{
    std::vector<S32> ids;
    U32 sum = 0;
    bool isObsolete = false;
    bool isResearched = false;
    bool isObsoleteInEditor = false;

    FUN_005bbad8(&ids);
    S32 weight = 0;
    for (; weight < kEpochCount; weight++)
        ids.push_back(mEpochs[weight].GetId());
    for (std::vector<S32>::iterator theIterator = ids.begin(); theIterator != ids.end(); ++theIterator, weight++) {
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

void EETechTree::FUN_005bbc04(S32 id, U32 object, S32 *costs)
{
    if (id >= 0 && id < kNoTechnology) {
        EETechTreeNode *node = FUN_004019a1(id);
        if (node->FUN_005be746() && !node->mIsResearched) {
            for (U32 cost = kFood; cost < kCostCount; cost++)
                costs[cost] += node->FUN_005be8b4(cost, object, 1.0f);
            EETechTreeNode *maker = FUN_004019a1(EEUnitClass::GetTechOf(node->FUN_0042e31f(0)));
            if (maker != NULL && maker->FUN_0042e31f(0) != 0 && EEUnitClass::GetTechOf(maker->FUN_0042e31f(0)) != id)
                FUN_005bbc04(maker->mData->mId, object, costs);
            FUN_005bbc04(node->mData->mField_9c, object, costs);
            FUN_005bbc04(node->mData->mField_a0, object, costs);
            FUN_005bbc04(node->mData->mField_a4, object, costs);
            FUN_005bbc04(node->mData->mField_a8, object, costs);
        }
    }
}

bool EETechTree::FUN_005bbd39(EETechTree *tree, S32 object, U32 &flags)
{
    bool result = true;

    flags = 0x7f;
    if (!(DAT_00940f78.find(object) == DAT_00940f78.end())) {
        if (DAT_00940f78[object].mObsoleteBy != kNoTechnology) {
            EETechTreeNode *node = tree->FUN_004019a1(DAT_00940f78[object].mObsoleteBy);
            if (node != NULL && node->mEpoch < tree->mStartEpoch && !node->mIsObsoleteInEditor)
                result = false;
        } else {
            if (DAT_00940f78[object].mGraphics.size() > 0
                && tree->FUN_004019a1(DAT_00940f78[object].mGraphics[0])->mEpoch < tree->mStartEpoch)
                flags &= ~0x40;
            if (DAT_00940f78[object].mSounds15.size() > 0
                && tree->FUN_004019a1(DAT_00940f78[object].mSounds15[0])->mEpoch < tree->mStartEpoch)
                flags &= ~1;
            if (DAT_00940f78[object].mSounds20.size() > 0
                && tree->FUN_004019a1(DAT_00940f78[object].mSounds20[0])->mEpoch < tree->mStartEpoch)
                flags &= ~2;
            if (DAT_00940f78[object].mSounds16.size() > 0
                && tree->FUN_004019a1(DAT_00940f78[object].mSounds16[0])->mEpoch < tree->mStartEpoch)
                flags &= ~4;
            if (DAT_00940f78[object].mSounds17.size() > 0
                && tree->FUN_004019a1(DAT_00940f78[object].mSounds17[0])->mEpoch < tree->mStartEpoch)
                flags &= ~8;
            if (DAT_00940f78[object].mSounds18.size() > 0
                && tree->FUN_004019a1(DAT_00940f78[object].mSounds18[0])->mEpoch < tree->mStartEpoch)
                flags &= ~0x10;
            if (DAT_00940f78[object].mSounds21.size() > 0
                && tree->FUN_004019a1(DAT_00940f78[object].mSounds21[0])->mEpoch < tree->mStartEpoch)
                flags &= ~0x20;
        }
    }
    return result;
}

bool EETechTree::FUN_005bc011(EETechTree *tree, S32 id, S32 object, S32 effectType)
{
    std::vector<S32> *technologies = NULL;
    bool result = true;

    switch (effectType) {
    case kEffectGraphic:
        technologies = &DAT_00940f78[object].mGraphics;
        break;
    case kEffectSound15:
        technologies = &DAT_00940f78[object].mSounds15;
        break;
    case kEffectSound16:
        technologies = &DAT_00940f78[object].mSounds16;
        break;
    case kEffectSound17:
        technologies = &DAT_00940f78[object].mSounds17;
        break;
    case kEffectSound18:
        technologies = &DAT_00940f78[object].mSounds18;
        break;
    case kEffectSound20:
        technologies = &DAT_00940f78[object].mSounds20;
        break;
    case kEffectSound21:
        technologies = &DAT_00940f78[object].mSounds21;
        break;
    }
    std::vector<S32>::iterator i;
    i = std::find(technologies->begin(), technologies->end(), id);
    for (++i; i != technologies->end(); ++i) {
        EETechTreeNode *node = tree->FUN_004019a1(*i);
        if (node->mEpoch < tree->mStartEpoch && !node->mIsObsoleteInEditor) {
            result = false;
            break;
        }
    }
    return result;
}

EEPlayer *EETechTree::FUN_005bc148()
{
    if (mOwner != NULL)
        return mOwner;
    return EEWorld::DAT_00918300.GetPlayer(mPlayer);
}

void EETechTree::FUN_005bc15d()
{
    S32 epoch = mCurrentEpoch + 1;

    if (epoch <= mEndEpoch)
        FUN_005bc893(epoch);
}

void EETechTree::FUN_005bc173(bool isLoaded, bool all)
{
    if (isLoaded == true)
        FUN_005bb959();
    FUN_005bc8d9(mStartEpoch, mEndEpoch);
    if (all)
        FUN_005bb8c5();
    for (std::vector<Class_0052c625>::iterator i = mUnknown4d0.begin(); i != mUnknown4d0.end(); ++i) {
        if (i->mEpoch >= 0 && i->mEpoch < kEpochCount)
            mEpochs[i->mEpoch].mCurrentSOL = i->mSOL;
    }
    for (S32 epoch = 0; epoch < kEpochCount; epoch++) {
        mEpochs[epoch].FUN_005bdcfe();
        mEpochs[epoch].mUnknown50 = true;
    }
    FUN_005bc95a(true);
}

S32 EETechTree::FUN_005bc1f2(U32 major, U32 minor, FSFile &file)
{
#ifdef PORT
    S32 epochs = GetSavedEpochs(major, minor);
#else
    const S32 epochs = kEpochCount;
#endif
    S32 theNumEpochs = 0;
    S32 theNumTechIDs = 0;
    S32 theCurrentTechID;
    bool theCurrentNodeIsResearched;
    bool theCurrentNodeIsObsolete;
    bool theScenEditorObsoleted;
    S32 epoch;
    S32 theResult;

    mUnknown4b0.clear();
    mUnknown4a0.clear();
    mUnknown4c0.clear();
    mUnknown4d0.clear();
    theResult = file.Read(theNumEpochs);
    if (theResult == keseOK) {
        theResult = file.Read(mUnknown4f0);
        if (theResult == keseOK) {
            mUnknown4fc = true;
            if (theNumEpochs > kEpochCount)
                ESVerify("C:\\sssi development\\Empire Earth\\Tech Tree\\EETechTree.cpp", 923, "theNumEpochs <= keettidEpochAll");
            theResult = file.Read(theNumTechIDs);
            if (theResult == keseOK) {
                for (S32 i = 0; i < theNumTechIDs; i++) {
                    if (file.Read(theCurrentTechID) == keseOK && file.Read(theCurrentNodeIsResearched) == keseOK
                        && file.Read(theCurrentNodeIsObsolete) == keseOK) {
                        if (theCurrentNodeIsResearched)
                            FUN_005bc490(theCurrentTechID);
                        if (theCurrentNodeIsObsolete)
                            FUN_005bc47d(theCurrentTechID);
                        if (file.Read(theScenEditorObsoleted) == keseOK && theScenEditorObsoleted == true)
                            FUN_005bc4a3(theCurrentTechID);
                    }
                }
                theResult = file.Read(mCurrentEpoch);
                if (theResult == keseOK) {
                    theResult = file.Read(mStartEpoch);
                    if (theResult == keseOK)
                        theResult = file.Read(mEndEpoch);
                }
                for (epoch = 0; epoch < epochs; epoch++)
                    mEpochs[epoch].FUN_005bda10(major, minor, file);
                for (epoch = mCurrentEpoch; epoch >= 0; epoch--)
                    mUnknown4a0.insert(mUnknown4a0.begin(), epoch);
            }
        }
    }
    return theResult;
}

void EETechTree::FUN_005bc3b1(S32 id)
{
    EEPlayer *player = FUN_005bc148();

    if (player != NULL) {
        player->FUN_0055a569(id);
        player->mStatistics.FUN_0055dbcf(kStatisticTechnologies, 1);
    }
}

void EETechTree::FUN_005bc3de(S32 id)
{
    S32 epoch = TechEpoch(id);

    if (epoch >= 0 && epoch < kEpochCount)
        mEpochs[epoch].FUN_005bdbac(id);
}

void EETechTree::FUN_005bc417()
{
    for (S32 i = 0; i <= mCurrentEpoch; i++)
        mEpochs[i].FUN_005bdc1d();
}

void EETechTree::FUN_005bc440(S32 id, S32 researched)
{
    S32 epoch = TechEpoch(id);

    if (epoch >= 0 && epoch < kEpochCount)
        mEpochs[epoch].FUN_005bdc72(id, researched);
}

void EETechTree::FUN_005bc47d(S32 id)
{
    mUnknown4b0.push_back(id);
}

void EETechTree::FUN_005bc490(S32 id)
{
    mUnknown4a0.push_back(id);
}

void EETechTree::FUN_005bc4a3(S32 id)
{
    mUnknown4c0.push_back(id);
}

void EETechTree::FUN_005bc4b6(S32 id)
{
    S32 epoch = TechEpoch(id);
    S32 next = mCurrentEpoch + 1;

    if (epoch >= 0 && epoch < kEpochCount) {
        S32 result = mEpochs[epoch].FUN_005bde0f(id);
        if (result == kErrorAlreadyDone || result == keseOK) {
            if (id >= 0 && id < kEpochCount) {
                mOwner->mStatistics.FUN_0055dbcf(kStatisticEpoch, 1);
            } else {
                EETechTreeNode *node = FUN_004019a1(id);
                if (node != NULL && node->mData->mField_b5 && next >= 0 && next < kEpochCount)
                    mEpochs[next].FUN_005bd9b8();
            }
        }
    }
}

#ifdef PORT
void EETechTree::ResearchBy(S32 id, EEComplexUnit *unit)
{
    mResearcher = unit;
    FUN_005bc4b6(id);
    mResearcher = NULL;
}
#endif

void EETechTree::FUN_005bc54d(S32 epoch)
{
    DAT_008af394 = false;
    if (epoch >= 0 && epoch < kEpochCount) {
        if (epoch != 0) {
            for (S32 i = 0; i < epoch; i++) {
                mEpochs[i].FUN_005bdcaa();
                mEpochs[i].FUN_005bdd8a();
                if (i + 1 == epoch && i + 1 < kEpochCount) {
                    mEpochs[i + 1].FUN_005bdcaa();
                    mEpochs[i + 1].FUN_005bddf9();
                }
            }
        } else {
            mEpochs[0].FUN_005bdcaa();
            mEpochs[0].FUN_005bddf9();
        }
        mEpochs[epoch].FUN_005bddbd(kTechUnitUpgrade);
        if (EEWorld::DAT_00918300.GetPlayer(mPlayer) == EEWorld::DAT_00918300.GetOwnPlayer()) {
            mUnknown4f8 = mEpochs[epoch].mData->mId + kEpochNames;
            gUserInterfaceThread->FUN_00661b54();
            if (gUIManager->mUnknown12c != NULL)
                gUIManager->mUnknown12c->mUnknown5df = true;
        }
    }
    DAT_008af394 = true;
}

S32 EETechTree::FUN_005bc632(U32 major, U32 minor, FSFile &file)
{
    std::vector<S32> ids;
    bool theCurrentNodeIsResearched = false;
    bool theCurrentNodeIsObsolete = false;
    bool theScenEditorObsoleted = false;
    S32 theCurrentTechID = 0;
    S32 theNumEpochs = kEpochCount;
    S32 i;

    S32 theResult = file.Write(theNumEpochs);
    if (theResult == keseOK) {
        theResult = file.Write(mUnknown4f0);
        if (theResult == keseOK) {
            FUN_005bbad8(&ids);
            for (i = 0; i < kEpochCount; i++) {
                theCurrentTechID = mEpochs[i].GetId();
                ids.push_back(theCurrentTechID);
            }
            std::vector<S32>::iterator theIterator = ids.begin();
            while (theIterator != ids.end()) {
                if (!GetTechIDState(*theIterator, theCurrentNodeIsResearched, theCurrentNodeIsObsolete, theScenEditorObsoleted))
                    ESVerify("C:\\sssi development\\Empire Earth\\Tech Tree\\EETechTree.cpp", 1308,
                             "this->GetTechIDState(*theIterator, theCurrentNodeIsResearched, theCurrentNodeIsObsolete,"
                             "theScenEditorObsoleted)");
                if ((theCurrentNodeIsResearched && TechEpoch(*theIterator) >= mStartEpoch) || theCurrentNodeIsObsolete
                    || theScenEditorObsoleted)
                    ++theIterator;
                else
                    theIterator = ids.erase(theIterator);
            }
            theResult = file.Write((S32)ids.size());
            if (theResult == keseOK) {
                for (theIterator = ids.begin(); theIterator != ids.end() && theResult == keseOK; ++theIterator) {
                    theCurrentTechID = *theIterator;
                    if (!GetTechIDState(theCurrentTechID, theCurrentNodeIsResearched, theCurrentNodeIsObsolete, theScenEditorObsoleted))
                        ESVerify("C:\\sssi development\\Empire Earth\\Tech Tree\\EETechTree.cpp", 1331,
                                 "this->GetTechIDState(theCurrentTechID, theCurrentNodeIsResearched, theCurrentNodeIsObsolete, "
                                 "theScenEditorObsoleted)");
                    theResult = file.Write(theCurrentTechID);
                    if (theResult == keseOK) {
                        theResult = file.Write(theCurrentNodeIsResearched);
                        if (theResult == keseOK) {
                            theResult = file.Write(theCurrentNodeIsObsolete);
                            if (theResult == keseOK)
                                theResult = file.Write(theScenEditorObsoleted);
                        }
                    }
                }
                if (theResult == keseOK) {
                    theResult = file.Write(mCurrentEpoch);
                    if (theResult == keseOK) {
                        theResult = file.Write(mStartEpoch);
                        if (theResult == keseOK)
                            theResult = file.Write(mEndEpoch);
                    }
                }
            }
        }
    }
    for (theCurrentTechID = 0; theCurrentTechID < kEpochCount; theCurrentTechID++) {
        theResult = mEpochs[theCurrentTechID].FUN_005bdf13(major, minor, file);
        if (theResult != keseOK)
            ESVerify("C:\\sssi development\\Empire Earth\\Tech Tree\\EETechTree.cpp", 1370, "theResult == keseOK");
    }
    return theResult;
}

void EETechTree::FUN_005bc893(S32 epoch)
{
    if (epoch >= 0 && epoch < kEpochCount && epoch >= mCurrentEpoch) {
        mCurrentEpoch = epoch;
        if (epoch != 0)
            mOwner->mStatistics.FUN_0055dc0d(kStatisticEpoch, epoch);
        FUN_005bc54d(epoch);
    }
}

void EETechTree::FUN_005bc8d9(S32 start, S32 end)
{
    mStartEpoch = start;
    mEndEpoch = end;
    FUN_005bc54d(start);
}

void EETechTree::FUN_005bc8f6(S32 start, S32 end)
{
    mStartEpoch = start;
    mEndEpoch = end;
    mCurrentEpoch = start;
    mOwner->mStatistics.FUN_0055dc0d(kStatisticEpoch, start);
}

void EETechTree::FUN_005bc927(S32 id, bool canBe)
{
    EETechTreeNode *node = FUN_004019a1(id);

    if (node != NULL)
        node->mUnknown06 = canBe;
}

void EETechTree::FUN_005bc93e(EEPlayer *player)
{
    mOwner = player;
    if (player != NULL)
        FUN_005bd4e4(player->mPlayerNumber);
}

void EETechTree::FUN_005bc95a(bool isNew)
{
    if (EEWorld::DAT_00918300.GetOwnPlayer() != NULL && mPlayer == EEWorld::DAT_00918300.GetOwnPlayer()->mPlayerNumber) {
        if (isNew) {
            mUnknown4f8 = mCurrentEpoch + kEpochNames;
            gUserInterfaceThread->FUN_00661b54();
        }
        if (gUIManager->mUnknown12c != NULL)
            gUIManager->mUnknown12c->mUnknown5df = true;
    }
}

EETechTree &EETechTree::operator=(const EETechTree &other)
{
    mCurrentEpoch = other.mCurrentEpoch;
    mStartEpoch = other.mStartEpoch;
    mEndEpoch = other.mEndEpoch;
    mPlayer = other.mPlayer;
    mOwner = other.mOwner;
    for (S32 i = 0; i < kEpochCount; i++) {
        mEpochs[i].mTree = this;
        mEpochs[i] = other.mEpochs[i];
    }
    mUnknown4fc = false;
    return *this;
}

EETechTreeNode *EEUnit::FUN_0040dce7()
{
    return GetPlayer()->GetTechTree()->FUN_004019a1(mClass->GetTech());
}
