#include "EEDataPreLoading.h"

#include "../lle/ErrorSystem.h"
#include "../lle/TMTimer.h"
#include "../lle/TSLocks.h"
#include "../lle/TSScheduler.h"
#include "../lle/TSThread.h"
#include "../lle/UMath.h"
#include "EEClient.h"
#include "EEGameState.h"
#include "EEGraphics.h"
#include "EEMessages.h"
#include "EEPhysics.h"
#include "EEPlayer.h"
#include "EETechTree.h"
#include "EEUIManager.h"
#include "EEUnitClass.h"
#include "EEUserInterface.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

#include <windows.h>


#define EE_FILE "C:\\sssi development\\Empire Earth\\Data Pre-Loading Thread\\EEDataPreLoading.cpp"

EEDataPreLoading::EEDataPreLoading(S32 inThreadPriority)
{
    ES_VERIFY_AT(EE_FILE, 46, TSScheduler::CreateEvent(this->mThreadCreated) == keseOK);
    ES_VERIFY_AT(EE_FILE, 47, TSScheduler::CreateEvent(this->mThreadDone) == keseOK);
    ES_VERIFY_AT(EE_FILE, 48, TSScheduler::CreateEvent(this->mMessageQueueDone) == keseOK);
    mIsQuitting = false;
    mIsHolding = false;
    mHeldMessages.clear();
    ES_VERIFY_AT(EE_FILE, 56, TSScheduler::CreateThread(this->mThread, EEDataPreLoading::Main, (void*)this) == keseOK);
    ES_VERIFY_AT(EE_FILE, 57, this->mThread->SetPriority(inThreadPriority) == keseOK);
    mThreadCreated->Wait(INFINITE);
    mThread->SetName(DAT_00913a88);
}

EEDataPreLoading::~EEDataPreLoading()
{
    TSScheduler::DestroyEvent(mThreadCreated);
    TSScheduler::DestroyEvent(mThreadDone);
    TSScheduler::DestroyEvent(mMessageQueueDone);
    for (std::vector<Message_004cee30 *>::iterator message = mHeldMessages.begin(); message != mHeldMessages.end();
         ++message)
        delete *message;
    mHeldMessages.clear();
    TSScheduler::DestroyThread(mThread);
}

U32 EEDataPreLoading::Main(void *inThisPointer)
{
    EEDataPreLoading *loading = (EEDataPreLoading *)inThisPointer;
    U32 message;
    void *first;
    void *second;
    S32 result;

    loading->mThread->Receive(message, first, second);      // makes the queue
    loading->mThreadCreated->Set();
    UMSetFloatingPointPrecision(kDoublePrecision);
    while (!loading->mIsQuitting) {
        do {
            result = loading->mThread->Receive(message, first, second);
            if (UMGetFloatingPointPrecision() != kDoublePrecision)
                UMSetFloatingPointPrecision(kDoublePrecision);
            if (UMGetFloatingPointRoundingMode() != 0)
                UMSetFloatingPointRoundingMode(0);
            if (result == keseOK) {
                if (loading->mIsHolding)
                    loading->FUN_004cee30(message, first, second);
                else
                    loading->FUN_004cea02(message, first, second);
            }
            Sleep(1);
        } while (result == keseOK);
    }
    loading->mThreadDone->Set();
    return 0;
}

void EEDataPreLoading::FUN_004cea02(U32 message, void *first, void *second)
{
    switch (message) {
    case kPreLoadQuit:
        mIsQuitting = true;
        break;
    case kPreLoadHold:
        FUN_004cedf2();
        break;
    case kPreLoadGoOn:
        FUN_004cedf7();
        break;
    case kPreLoadUnitClass:
    case kPreLoadFreeUnitClass: {
        EEPlayer *player = EEWorld::DAT_00918300.GetPlayer((U32)first);

        if (player != NULL) {
            EEUnitClass *unitClass = EEUnitClass::DAT_009418a0[(U32)second];

            if (unitClass != NULL)
                FUN_004ceb03(player, unitClass, message == kPreLoadUnitClass);
        }
        break;
    }
    case kPreLoadTechnology:
    case kPreLoadFreeTechnology: {
        EEPlayer *player = EEWorld::DAT_00918300.GetPlayer((U32)first);

        if (player != NULL) {
            EETechTreeNode *node = player->mTechTree->FUN_004019a1((S32)second);

            if (node != NULL)
                FUN_004ceb47(player, node, message == kPreLoadTechnology);
        }
        break;
    }
    case kPreLoadGame:
        FUN_004ceb70((U32)first > 0, (U32)second > 0);
        break;
    case kPreLoadFinish:
        mMessageQueueDone->Set();
        break;
    }
}

void EEDataPreLoading::FUN_004ceb03(EEPlayer *player, EEUnitClass *unitClass, bool isLoading)
{
    if (isLoading == true) {
        player->FUN_00558cb6(unitClass->mIndex, 127);
        player->FUN_00558c93(unitClass->mIndex);
    } else {
        player->FUN_0055c0a2(unitClass->mIndex);
        player->FUN_0055c07f(unitClass->mIndex);
    }
}

void EEDataPreLoading::FUN_004ceb47(EEPlayer *player, EETechTreeNode *node, bool isLoading)
{
    TMGetTime();        // for a measurement that isn't there any more
    if (isLoading == true)
        node->FUN_005bf168(player);
    else
        node->FUN_005bf592(player);
    TMGetTime();
}

static void FUN_004cede4(UPTR)
{
    gUserInterfaceThread->FUN_00661bfe(false);
}

void EEDataPreLoading::FUN_004ceb70(bool isLoaded, bool freesOld)
{
    EEGameOptions options(EEWorld::DAT_00918300.mUnknown51c);
    UWideString error;
    S32 priority = mThread->GetPriority();
    bool isOwnMap;

    mThread->SetPriority(1);
    gUserInterfaceThread->FUN_006620a1(0.0f);
    gUserInterfaceThread->FUN_0066214c(0x7653);
    if (!isLoaded)
        FUN_00534d67();
    if (EEWorld::DAT_00918300.mUnknown51c.mGameType == kGameTypeCampaign || EEWorld::DAT_00918300.mUnknown51c.mGameType == kGameTypeScenario
        || EEWorld::DAT_00918300.mUnknown51c.mGameType == kGameTypeSavedGame) {
        isOwnMap = true;
        EEWorld::DAT_00918300.mUnknownb98 = true;
    } else {
        isOwnMap = false;
    }

    bool isThere = DAT_00917588.FUN_0052599b(options, error);

    if (isThere) {
        if (freesOld == true) {
            gGraphicsThread->FUN_004ffd92();
            gGraphicsThread->FUN_004ffe0b();
            EEWorld::DAT_00918300.mLock->WriteLock();
            EEWorld::DAT_00918300.FUN_0053b7ab();
            gPhysicsThread->FUN_00545c3d();
            EEWorld::DAT_00918300.mLock->WriteUnlock();
        }
        gUserInterfaceThread->FUN_006620a1(0.6f);
        gUserInterfaceThread->FUN_0066214c(0x7656);
        EEWorld::DAT_00918300.FUN_0052e7c8(&DAT_00917588, false);
        gUserInterfaceThread->FUN_006622b2();
    }
    DAT_00917588.FUN_00526a78();
    if (isOwnMap)
        EEWorld::DAT_00918300.mUnknownb98 = false;
    if (isThere) {
        if (!DAT_0091984c->GetIsMultiplayerSession())
            gUserInterfaceThread->FUN_0066214c(0x7658);
        else
            gUserInterfaceThread->FUN_0066214c(0x778e);
        gUserInterfaceThread->FUN_006620a1(1.0f);

        EEMStartLoadingResponse *response;

        if (DAT_0091984c->IsClient())
            response = new EEMStartLoadingResponse(((EEClient *)DAT_0091984c)->GetMySendToSlot(),
                                                   EEWorld::DAT_00918300.GetOwnPlayer()->GetPlayerNumber(), 0);
        else
            response = new EEMStartLoadingResponse(kNESlotServer, EEWorld::DAT_00918300.GetOwnPlayer()->GetPlayerNumber(), 0);
        DAT_0091984c->ProcessLocalUserInput(response, kNESlotAll);
        if (DAT_0091984c->IsClient())
            ((EEClient *)DAT_0091984c)->mHasLoaded = true;
    } else {
        FUN_00663432();
        gUIManager->FUN_0065c6a9(error, 1, 0, FUN_004cede4, true);
    }
    mThread->SetPriority(priority);
}

void EEDataPreLoading::FUN_004cedf2()
{
    mIsHolding = true;
}

void EEDataPreLoading::FUN_004cedf7()
{
    mIsHolding = false;
    for (std::vector<Message_004cee30 *>::iterator message = mHeldMessages.begin(); message != mHeldMessages.end();
         ++message) {
        FUN_004cea02((*message)->mMessage, (*message)->mFirst, (*message)->mSecond);
        delete *message;
    }
    mHeldMessages.clear();
}

void EEDataPreLoading::FUN_004cee30(U32 message, void *first, void *second)
{
    if (message == kPreLoadGoOn) {
        FUN_004cedf7();
    } else {
        Message_004cee30 *held = new Message_004cee30;

        held->mMessage = message;
        held->mFirst = first;
        held->mSecond = second;
        mHeldMessages.push_back(held);
    }
}

void EEDataPreLoading::FUN_004cee7a(bool isLoaded, bool freesOld)
{
    mThread->Post(kPreLoadGame, (void *)(isLoaded == true), (void *)(freesOld == true), true);
}

void EEDataPreLoading::FUN_004ceea3(U32 player, S32 technology)
{
    mThread->Post(kPreLoadTechnology, (void *)player, (void *)technology, true);
}

void EEDataPreLoading::FUN_004ceebe(U32 player, U32 unitClass)
{
    mThread->Post(kPreLoadUnitClass, (void *)player, (void *)unitClass, true);
}

void EEDataPreLoading::FUN_004ceed9(U32 player, S32 technology)
{
    mThread->Post(kPreLoadFreeTechnology, (void *)player, (void *)technology, true);
}

void EEDataPreLoading::FUN_004ceef4(U32 player, U32 unitClass)
{
    mThread->Post(kPreLoadFreeUnitClass, (void *)player, (void *)unitClass, true);
}

S32 EEDataPreLoading::FUN_004cef0f()
{
    S32 result = mThread->Post(kPreLoadFinish, NULL, NULL, true);

    if (result == keseOK) {
        mMessageQueueDone->Wait(INFINITE);
        mMessageQueueDone->Clear();
    }
    return result;
}
