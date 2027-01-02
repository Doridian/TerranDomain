#include "EECPResearchManager.h"

#include "../common/Edition.h"
#include "../common/Spend.h"
#include "../lle/ErrorSystem.h"
#include "../lle/FSFile.h"
#include "../lle/UFloat.h"
#include "../lle/UString.h"
#include "../lle/UWideString.h"
#include "EECPBuildManager.h"
#include "EECPCivilizationManager.h"
#include "EECPResourceManager.h"
#include "EECPUnitManager.h"
#include "EEComputerPlayer.h"
#include "EEEvent.h"
#include "EEUnitClass.h"
#include "EEWorld.h"
#include "UnitClassRows.h"
#include "UnitFunctions.h"

#include <algorithm>
#include <string.h>

// never used
const UString EECPResearchManager::DAT_008cf660("EECPResearchManager-Data");

const S32 kTechnologyLeftOut = 2027;            // of dbtechtree: it never researches this one
const U32 kStateWaiting = 5000;                 // of a building's script: it has nothing to do
const U32 kStateWaiting2 = 12008;

U32 DAT_008cf670 = 0;                           // how many were chosen

// (our name) what it costs and which it is: the cheapest first
typedef std::pair<S32, S32> Priced;

struct CheapestSorter {
    bool operator()(const Priced &a, const Priced &b) const { return a.first < b.first; }
};

// (our name) whether it's an epoch itself
inline bool IsEpoch(S32 technology) { return technology >= 0 && technology < kEpochCount; }

EECPResearchManager::EECPResearchManager(EECPCivilizationManager *civilization)
{
    mCivilization = civilization;
    mPlayer = civilization->mPlayer;
    mTechTree = mPlayer->GetTechTree();
    mNextTime = 0;
    mEpoch = -1;
    mIsFirst = false;
    mHasStarted = false;
    mIsActive = false;
}

EECPResearchManager::~EECPResearchManager()
{
}

void EECPResearchManager::FUN_004858d9()
{
    EETechTreeNode *node = NULL;
    S32 technology = kNoTechnology;
    bool isFound = false;
    bool canPay = true;
    U32 j;

    if (mIsActive) {
        for (U32 i = 0, count = mCandidates.size(); i < count && !isFound; i++) {
            technology = mCandidates[i];
            node = mTechTree->FUN_004019a1(technology);
            if (node != NULL && mPlayer->FUN_0055574d(technology, node->FUN_0042e31f(0), true, true, 3, NULL)) {
                EEEvent *event = EEEvent::Get(node->GetEvent());

                if (event != NULL) {
                    U32 effects = event->GetEffectCount();

                    for (j = 0; j < effects && !isFound; j++) {
                        DbEffectRow *effect = GetEffect(event->FUN_005bd4cb(j));

                        // the original's bug: NULL without an effect
                        isFound = effect->type == kEffectAttribute
                            && (effect->object == kCitizen || effect->object == kFemaleCitizen)
                            && (effect->attribute == kAttributeTime0 || effect->attribute == kAttributeTime1
                                || effect->attribute == kAttributeTime2 || effect->attribute == kAttributeTime3
                                || effect->attribute == kAttributeTime5 || effect->attribute == kAttributeTime6
                                || effect->attribute == kAttributeTime4);
                    }
                }
            }
        }
        if (!isFound) {
            FUN_00486c58(mCandidates.begin(), mCandidates.end());
            for (U32 i = 0, count = mCandidates.size(); i < count && !isFound; i++) {
                technology = mCandidates[i];
                node = mTechTree->FUN_004019a1(technology);
                if (node != NULL && mPlayer->FUN_0055574d(technology, node->FUN_0042e31f(0), true, true, 3, NULL))
                    for (j = 0; j < node->FUN_00487268() && !isFound; j++) {
                        EECPUnitManager *units = mCivilization->mUnits;

                        isFound = units->FUN_0048f885(node->FUN_0042e31f(j)) > 0;
                    }
            }
        }
        if (isFound) {
            S32 costs[kCostCount];

            memset(costs, 0, sizeof(costs));
            mTechTree->FUN_005bbc04(technology, node->FUN_0042e31f(0), costs);
            for (U32 i = kFood; i < kCostCount && canPay; i++)
                canPay = mCivilization->FUN_0046d68f(i, mPlayer->FUN_004a0229(costs[i]));
            if (canPay) {
                FUN_00485f57(technology);
                FUN_00486b90(technology);

                std::vector<S32>::iterator at = std::find(mCandidates.begin(), mCandidates.end(), technology);

                if (at != mCandidates.end())
                    mCandidates.erase(at);
            }
        }
    }
}

void EECPResearchManager::FUN_00485c17()
{
    std::vector<S32>::iterator at;

    mCandidates.clear();
    for (S32 epoch = mEpoch; epoch >= 0; epoch--)
        mTechTree->FUN_005bbaf5(epoch, &mCandidates);
    at = mCandidates.begin();
    while (at != mCandidates.end()) {
        EETechTreeNode *node = mTechTree->FUN_004019a1(*at);

        if (FUN_004869b1(*at) && (node == NULL || !node->mIsResearched))
            ++at;
        else
            at = mCandidates.erase(at);
    }
}

bool EECPResearchManager::FUN_00485c8f(EETechTreeNode *node, S32 &cost)
{
    S32 i;

    cost = 0;
    for (i = kFood; i < kCostCount; i++) {
        S32 price = mPlayer->FUN_004a0229(node->FUN_005be8b4(i, kCitizen, 1.0f));

        mPlayer->mResources[i] += price;
        cost += node->FUN_005be8b4(i, kCitizen, 1.0f);
    }

    S32 technology = node->GetId();
    bool result = mPlayer->FUN_0055574d(technology, node->FUN_0042e31f(0), true, true, 3, NULL);

    for (i = kFood; i < kCostCount; i++) {
        S32 price = mPlayer->FUN_004a0229(node->FUN_005be8b4(i, kCitizen, 1.0f));

        mPlayer->mResources[i] -= price;
    }
    return result;
}

S32 EECPResearchManager::FUN_00485d95(U32 major, U32 minor, FSFile &file)
{
#ifdef PORT
    U32 epochs = GetSavedEpochs(major, minor);
#else
    const U32 epochs = kEpochCount;
#endif
    S32 result = keseOK;
    U32 count;
    S32 technology;
    U32 i;
    U32 j;

    mTechTree = mPlayer->GetTechTree();
    result = file.Read(count);
    if (result == keseOK) {
        mCandidates.clear();
        for (i = 0; i < count && result == keseOK; i++) {
            result = file.Read(technology);
            if (result == keseOK) {
                EETechTreeNode *node = mTechTree->FUN_004019a1(technology);

                if (node != NULL && !node->mData->mMakesObject)
                    mCandidates.push_back(technology);
            }
        }
    }
    if (result == keseOK)
        for (i = 0; i < epochs && result == keseOK; i++) {
            result = file.Read(count);
            if (result == keseOK) {
                mToResearch[i].clear();
                for (j = 0; j < count && result == keseOK; j++) {
                    result = file.Read(technology);
                    if (result == keseOK) {
                        EETechTreeNode *node = mTechTree->FUN_004019a1(technology);

                        if (node != NULL && !node->mData->mMakesObject)
                            mToResearch[i].push_back(technology);
                    }
                }
            }
        }
    if (result == keseOK)
        result = file.Read(mNextTime);
    if (result == keseOK)
        result = file.Read(mEpoch);
    if (result == keseOK)
        result = file.Read(mIsActive);
    return result;
}

bool EECPResearchManager::FUN_00485ef7()
{
    bool result = false;

    for (S32 epoch = mEpoch + 1; epoch < kEpochCount && !result; epoch++)
        if (mToResearch[epoch].size() > 0)
            result = true;
    return result;
}

void EECPResearchManager::FUN_00485f32(S32 unitClass)
{
    FUN_00485f57(EEUnitClass::GetTechOf(unitClass));
}

void EECPResearchManager::FUN_00485f57(S32 technology)
{
    bool canResearch = false;
    U32 i;

    if (FUN_004869b1(technology)) {
        EETechTreeNode *node = mTechTree->FUN_004019a1(technology);

        for (i = 0; i < node->FUN_00487268() && !canResearch; i++) {
            S32 building = node->FUN_0042e31f(i);
            EECPUnitManager *units = mCivilization->mUnits;

            // a pointer, compared like a number
            canResearch = units->FUN_0048f8af(building) > (void *)NULL;
        }
        if (!canResearch)
            for (i = 0; i < node->FUN_00487268() && !canResearch; i++) {
                S32 building = node->FUN_0042e31f(i);

                if (building != kTownCenter && building != kCapitol && EEUnitClass::DAT_009418a0[building] != NULL) {
                    if (EEUnitClass::DAT_009418a0[building]->Slot54())
                        mCivilization->mBuild->FUN_0046802d(building, false, false);
                    else
                        mCivilization->mUnits->FUN_0048fb70(building, 1, 0, 0);
                    canResearch = true;
                }
            }
        if (canResearch) {
            S32 epoch = IsEpoch(technology) ? technology - 1 : TechEpoch(technology);

            if (IsEpoch(technology))
                mToResearch[epoch].insert(mToResearch[epoch].begin(), technology);
            else
                mToResearch[epoch].push_back(technology);
            if (!IsEpoch(technology))
                mCivilization->mResources->FUN_0048b9e9(node, 1);
        }
    }
}

#ifdef PORT
// Whether The Art of Conquest would build it for the next epoch: if it has a place (aoc:0048a91e)
bool EECPResearchManager::MayBePlaced(S32 building)
{
    U2DPoint<S32> place;

    if (!IsConquest() || building < 0 || EEUnitClass::DAT_009418a0[building] == NULL
        || !EEUnitClass::DAT_009418a0[building]->Slot54())
        return true;
    if (building == kRoboticFarm
        || ((building == kDock || building == kNavalYard) && EEWorld::DAT_00918300.GetMap()->GetIsWithoutSea()))
        return false;
    return mCivilization->mBuild->FUN_00467b1e(building, place);
}
#endif

void EECPResearchManager::FUN_004860d6(U32 count)
{
    std::vector<S32> technologies;
    std::vector<S32> chosen;
    std::vector<Priced> priced;
    U32 i;
    U32 all;
    S32 cost;
    bool isAgain = false;

    SPEND(18, technologies.size());
    for (S32 epoch = mEpoch; epoch >= 0; epoch--)
        mTechTree->FUN_005bbaf5(epoch, &technologies);
    for (i = 0, all = technologies.size(); i < all; i++) {
        EETechTreeNode *node = mTechTree->FUN_004019a1(technologies[i]);

#ifdef PORT
        if (!MayBePlaced(node->mData->mObject))
            continue;
#endif
        switch (node->mData->mObject) {
        case kTownCenter:                       // what it has anyway
        case kCapitol:
        case kFarm:
        case kSettlement:
        case kGranary:
            break;
        default:
            if (node->mData->mObject != -1 && node->mData->mField_b5 && node->mData->mMakesObject
                && node->mData->mKind != 4 && node->mData->mKind != 6 && FUN_00485c8f(node, cost))
                priced.push_back(std::make_pair(cost, technologies[i]));
        }
    }
    if (priced.size() == 0) {
        for (i = 0, all = technologies.size(); i < all; i++) {
            EETechTreeNode *node = mTechTree->FUN_004019a1(technologies[i]);

#ifdef PORT
            if (!MayBePlaced(node->mData->mObject))
                continue;
#endif
            switch (node->mData->mObject) {
            case kTownCenter:
            case kCapitol:
            case kFarm:
            case kSettlement:
            case kGranary:
                break;
            default:
                if (node->mData->mObject != -1 && node->mData->mField_b5 && node->mData->mMakesObject
                    && node->mData->mKind != 4 && node->mData->mKind != 6)
                    priced.push_back(std::make_pair(0, technologies[i]));
            }
        }
        if (priced.size() == 0) {
#ifdef PORT
            if (mPlayer->PlaysFair())
                return;
#endif
            // nothing to be had: it's given what it lacks
            EETechTreeEpoch *epoch = mTechTree->GetEpoch(mTechTree->GetCurrentEpoch() + 1);

            for (i = 0; i < count; i++)
                epoch->FUN_005bd9b8();
            return;
        }
    }
    std::sort(priced.begin(), priced.end(), CheapestSorter());
    cost = priced[0].first;
    for (i = 0, all = priced.size(); i < all && chosen.size() < count; i++) {
        EETechTreeNode *node = mTechTree->FUN_004019a1(priced[i].second);

        if (!node->mIsResearched && EEUnitClass::DAT_009418a0[node->GetMadeObject()] != NULL)
            chosen.push_back(priced[i].second);
    }
    for (i = 0; chosen.size() < count;) {
        chosen.push_back(priced.begin()[i++].second);
        isAgain = true;
        if (i >= priced.size())
            i = 0;
    }
    for (i = 0, count = chosen.size(); i < count; i++) {
        EETechTreeNode *node = mTechTree->FUN_004019a1(chosen[i]);

        if (node->mData->mMakesObject) {
            S32 object = node->GetMadeObject();

            if (EEUnitClass::DAT_009418a0[object]->Slot54())
                mCivilization->mBuild->FUN_0046802d(object, isAgain, false);
            else
                mCivilization->mUnits->FUN_0048fb70(object, 1, 0, 0);
        } else {
            FUN_00485f57(chosen.begin()[i]);
        }
    }
}

void EECPResearchManager::FUN_00486511()
{
    std::vector<S32>::iterator at;
    S32 count = 0;
    S32 cost;

    FUN_00485c17();
    for (S32 epoch = 0; epoch <= mEpoch; epoch++)
        for (at = mToResearch[epoch].begin(); at != mToResearch[epoch].end(); ++at) {
            EETechTreeNode *node = mTechTree->FUN_004019a1(*at);

            if (node->mData->mField_b5 && node->mData->mMakesObject && !FUN_00485c8f(node, cost)) {
                mToResearch[epoch].erase(at--);
                count++;
            }
        }
    if (count > 0)
        FUN_004860d6(count);
}

S32 EECPResearchManager::FUN_004865bc(U32 major, U32 minor)
{
    mTechTree = mPlayer->GetTechTree();
    return keseOK;
}

bool EECPResearchManager::FUN_004865d3(S32 technology)
{
    bool result = false;
    std::deque<EEComplexUnit *>::iterator at;
    EETechTreeNode *node = mTechTree->FUN_004019a1(technology);

    if (node->FUN_005be746())
        for (U32 i = 0; i < node->FUN_00487268() && !result; i++) {
            SPEND(16, node->mData->mObjects.size());

            EETechTreeNode *maker = mTechTree->FUN_004019a1(EEUnitClass::GetTechOf(node->FUN_0042e31f(i)));

            if (maker != NULL) {
                S32 object = maker->GetMadeObject();

                if (object != kCitizen && object != kFemaleCitizen) {
                    std::deque<EEComplexUnit *> *units = mCivilization->mUnits->FUN_0048f8af(object);

                    if (units != NULL) {
                        S32 count = units->size();

                        if (count == 0) {
                            if (IsEpoch(technology)) {
                                mCivilization->StopAdvancing();
                            } else if (EEUnitClass::DAT_009418a0[object]->Slot54()) {
                                mCivilization->mBuild->FUN_0046802d(object, false, false);
                            } else {
                                mCivilization->mUnits->FUN_0048fb70(object, 1, 0, 0);
                            }
                        } else if ((S32)units->size() > 1) {
                            for (at = units->begin(); at != units->end() && !result; ++at) {
                                EEComplexUnit *unit = *at;

                                if ((unit->GetState() == kStateWaiting || unit->GetState() == kStateWaiting2)
                                    && unit->mUnknown340) {
                                    unit->FUN_005e8908(technology, IsEpoch(technology));
                                    result = true;
                                }
                            }
                        } else {
                            at = units->begin();

                            EEComplexUnit *unit = *at;

                            if (unit->mUnknown340) {
                                unit->FUN_005e8908(technology, IsEpoch(technology));
                                result = true;
                            }
                        }
                    }
                } else if (node->mData->mMakesObject) {
                    mCivilization->mBuild->FUN_0046802d(node->GetMadeObject(), false, false);
                    result = true;
                }
            }
        }
    return result;
}

S32 EECPResearchManager::FUN_00486808(U32 major, U32 minor, FSFile &file)
{
    S32 result = keseOK;
    U32 count = mCandidates.size();
    U32 i;
    U32 j;

    result = file.Write(count);
    if (result == keseOK)
        for (i = 0; i < count && result == keseOK; i++)
            result = file.Write(mCandidates[i]);
    if (result == keseOK)
        for (i = 0; i < kEpochCount && result == keseOK; i++) {
            count = mToResearch[i].size();
            result = file.Write(count);
            if (result == keseOK)
                for (j = 0; j < count && result == keseOK; j++)
                    result = file.Write(mToResearch[i][j]);
        }
    if (result == keseOK)
        result = file.Write(mNextTime);
    if (result == keseOK)
        result = file.Write(mEpoch);
    if (result == keseOK)
        result = file.Write(mIsActive);
    return result;
}

void EECPResearchManager::SetNextRandomResearchTime(U32 time)
{
    S32 seconds = mPlayer->mResearchSeconds;

    seconds = URound(seconds * mPlayer->FUN_0043118f());

    mNextTime = time + seconds * 1000;
    ESDebugOut("EECPResearchManager::SetNextRandomResearchTime  setting next research time to %d (%f)\n", mNextTime,
               seconds);
}

void EECPResearchManager::FUN_00486977(S32 technology)
{
    if (IsEpoch(technology)) {
        if (!EEWorld::DAT_00918300.mUnknownb98) {
            mCivilization->StopAdvancing();
        }
        mTechTree->ClearSOL();
    }
}

bool EECPResearchManager::FUN_004869b1(S32 technology)
{
    EETechTree *techTree = mPlayer->GetTechTree();
    EETechTreeNode *node = techTree->FUN_004019a1(technology);

    if (node == NULL || node->GetId() <= 0 || node->mData->mMakesObject)
        return false;
    else if (node->GetId() == kTechnologyLeftOut)
        return false;

    bool result = false;

    for (U32 i = 0; i < node->FUN_00487268() && !result; i++) {
        S32 building = node->FUN_0042e31f(i);
        EETechTreeNode *maker = techTree->FUN_004019a1(EEUnitClass::GetTechOf(building));

        result = maker != NULL && !IsEpoch(maker->GetId()) && building != kCitizen && building != kFemaleCitizen;
    }
    return result;
}

void EECPResearchManager::Update(U32 time)
{
    std::vector<S32>::iterator at;

    if (!mHasStarted) {
        mIsFirst = false;
        for (U32 i = 0, count = EEWorld::DAT_00918300.mPlayerCount; i < count; i++) {
            EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(i);

            if (player->mComputerPlayer != NULL) {
                if (player->mPlayerNumber == mPlayer->mPlayerNumber)
                    mIsFirst = true;
                break;
            }
        }
        SetNextRandomResearchTime(time);
        mHasStarted = true;
    }
    if (mEpoch != mTechTree->GetCurrentEpoch()) {
        mEpoch = mTechTree->GetCurrentEpoch();
        FUN_00485c17();
    }

    S32 epoch = 0;
    bool hasBegun = false;

    for (; epoch <= mEpoch && !hasBegun; epoch++)
        for (at = mToResearch[epoch].begin(); at != mToResearch[epoch].end() && !hasBegun; ++at)
            if (FUN_004865d3(*at)) {
                mToResearch[epoch].erase(at);
                hasBegun = true;
            }
    if (time > mNextTime) {
        ESDebugOut("EECPResearchManager::Update  attempting random research at %d\n", time);
        FUN_004858d9();
        SetNextRandomResearchTime(time);
    }
}

void EECPResearchManager::FUN_00486b90(S32 technology)
{
    UWideString name;           // nothing uses these two
    UWideString text;

    if (mIsFirst) {
        DAT_008cf670++;
        if (mChosen.size() == 5)
            mChosen.erase(mChosen.end() - 1);
        mChosen.insert(mChosen.begin(), std::make_pair(DAT_008cf670, technology));
    }
}
