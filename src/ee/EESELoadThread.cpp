#include "EESELoadThread.h"

#include "../common/Spend.h"
#include "../lle/ErrorSystem.h"
#include "../lle/TSLocks.h"
#include "../lle/TSScheduler.h"
#include "../lle/TSThread.h"
#include "../lle/UFloat.h"
#include "../lle/UResourceFile.h"
#include "../lle/UString.h"
#include "../lle/UWideString.h"
#include "EEAQuickSaveLoad.h"
#include "EEGhostUnit.h"
#include "EEMap.h"
#include "EEPlayer.h"
#include "EESEAChangeLoadText.h"
#include "EESEUnit.h"
#include "EETechTree.h"
#include "EETerrainTable.h"
#include "EEUIFScenarioEditor.h"
#include "EEUnitClass.h"
#include "EEUserInterface.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "RTSPhysics.h"

#define EE_FILE "C:\\sssi development\\Empire Earth\\Scenario Editor\\EESELoadThread.cpp"

// strings of Language.dll: what is shown, and the epochs' names (our names)
enum {
    kStringFirstEpoch = 0x75c1,
    kStringLoadingEpoch = 0x7659,
    kStringLoadingClass = 0x765a,
    kStringLoadingTerrain = 0x7b27
};

EESELoadThread::EESELoadThread(EEUIFScenarioEditor *inEditor, S32 inThreadPriority)
    : mEditor(inEditor), mIsQuitting(false)
{
    ES_VERIFY_AT(EE_FILE, 76, TSScheduler::CreateEvent(this->mThreadCreated) == keseOK);
    ES_VERIFY_AT(EE_FILE, 77, TSScheduler::CreateEvent(this->mThreadDone) == keseOK);
    ES_VERIFY_AT(EE_FILE, 78, TSScheduler::CreateEvent(this->mMessageQueueDone) == keseOK);
    ES_VERIFY_AT(EE_FILE, 81, TSScheduler::CreateThread(this->mThread, EESELoadThread::Main, (void*)this) == keseOK);
    ES_VERIFY_AT(EE_FILE, 82, this->mThread->SetPriority(inThreadPriority) == keseOK);
    mThreadCreated->Wait(INFINITE);
    mThread->SetName(DAT_00913a68);
    mText = new EESEAChangeLoadText;
}

void EESELoadThread::FUN_0056295d()
{
    mText->Dereference();
    TSScheduler::DestroyEvent(mThreadCreated);
    TSScheduler::DestroyEvent(mThreadDone);
    TSScheduler::DestroyEvent(mMessageQueueDone);
    TSScheduler::DestroyThread(mThread);
}

void EESELoadThread::FUN_0056298e(U32 number, U32 epochs)
{
    UWideString format;
    UWideString text;
    UWideString name;

    EEWorld::DAT_00918300.mLock->ReadLock();
    EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(number);
    EEWorld::DAT_00918300.mLock->ReadUnlock();
    gResource->GetString(kStringLoadingEpoch, format);
    if (format.GetLength() > 0) {
        gResource->GetString(kStringFirstEpoch, name);
        sprintf(text, format, (const char *)name, number);
    }
    mText->Show(text);
    player->FUN_00558c38();
    for (U32 i = 0; i < epochs; i++) {
        if (format.GetLength() > 0) {
            gResource->GetString(kStringFirstEpoch + i, name);
            sprintf(text, format, (const char *)name, number);
        }
        mText->Show(text);
        player->mTechTree->FUN_004019a1(i)->FUN_005bf168(player);
    }
    mText->Show(UWideString(""));
}

void EESELoadThread::FUN_00562afb(U32 index, bool isUnloading)
{
    UWideString format;
    UWideString text;
    UWideString name;
    EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(0);
    EETerrainTable *terrain = EETerrainTable::FUN_004d5d21(index);

    SPEND(2, terrain->mObjects.size());
    if (terrain != NULL && EEWorld::DAT_00918300.GetMap() != NULL) {
        if (!isUnloading) {
            gResource->GetString(kStringLoadingTerrain, format);
            gResource->GetString(EETerrainTable::FUN_004d5d21(index)->GetNameString(), name);
            sprintf(text, format, (const char *)name);
            mText->Show(text);
            terrain->FUN_004d579a(EEWorld::DAT_00918300.GetMap()->GetTerrainMesh());
            if (terrain->GetObjectCount() > 0) {
                for (U32 i = 0; i < terrain->GetObjectCount(); i++) {
                    if (EEUnitClass::DAT_009418a0[terrain->GetObjectAt(i)] != NULL) {
                        player->FUN_00558cb6(terrain->GetObjectAt(i), 0x7f);
                        player->FUN_00558c93(terrain->GetObjectAt(i));
                    }
                }
            }
            mText->Show(UWideString(""));
        } else {
            terrain->FUN_004d5acb(EEWorld::DAT_00918300.GetMap()->GetTerrainMesh());
            if (terrain->GetObjectCount() > 0) {
                for (U32 i = 0; i < terrain->GetObjectCount(); i++) {
                    if (EEUnitClass::DAT_009418a0[terrain->GetObjectAt(i)] != NULL) {
                        player->FUN_0055c0a2(terrain->GetObjectAt(i));
                        player->FUN_0055c07f(terrain->GetObjectAt(i));
                    }
                }
            }
        }
    }
}

void EESELoadThread::FUN_00562d07(U32 index, U32 number)
{
    UWideString format;
    UWideString name;
    UWideString text;

    EEWorld::DAT_00918300.mLock->ReadLock();
    EEUnitClass *unitClass = EEUnitClass::DAT_009418a0[index];
    EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(number);
    EEWorld::DAT_00918300.mLock->ReadUnlock();
    if (unitClass != NULL && player != NULL) {
        gResource->GetString(kStringLoadingClass, format);
        gResource->GetString(unitClass->mNameString, name);
        if (format.GetLength() > 0)
            sprintf(text, format, (const char *)name, number);
        mText->Show(text);
        player->FUN_00558cb6(unitClass->mIndex, 0x7f);
        FUN_005f4608(mEditor->GetMouseLocation(), unitClass->mIndex, player,
                     !unitClass->Slot54() ? mEditor->FUN_00405a81()->FUN_0058bef0() : 0.0f, false);
        player->FUN_0055c0a2(unitClass->mIndex);
        mText->Show(UWideString(""));
    }
}

U32 EESELoadThread::Main(void *inThisPointer)
{
    EESELoadThread *thread = (EESELoadThread *)inThisPointer;
    U32 message;
    void *first;
    void *second;
    S32 result;

    thread->mThreadCreated->Set();
    thread->mThread->SetPriority(1);
    UMSetFloatingPointPrecision(kDoublePrecision);
    while (!thread->mIsQuitting) {
        result = thread->mThread->Receive(message, first, second);
        if (UMGetFloatingPointPrecision() != kDoublePrecision)
            UMSetFloatingPointPrecision(kDoublePrecision);
        if (UMGetFloatingPointRoundingMode() != 0)
            UMSetFloatingPointRoundingMode(0);
        if (result == keseOK)
            thread->FUN_00562f24(message, first, second);
        Sleep(1);
    }
    delete thread;
    return 0;
}

void EESELoadThread::FUN_00562f24(U32 message, void *first, void *second)
{
    switch (message) {
    case kLoadQuit:
        gUserInterfaceThread->FUN_00661c19();
        mIsQuitting = true;
        break;
    case kLoadUnitClass:
        FUN_00562d07((U32)first, (U32)second);
        break;
    case kLoadEpochs:
        FUN_0056298e((U32)first, (U32)second);
        break;
    case kLoadPlayer:
        FUN_0056302f((U32)first, (U32)second > 0);
        break;
    case kLoadTestScenario:
        gUserInterfaceThread->FUN_00661bb9();
        mIsQuitting = true;
        break;
    case kLoadProcessEvent:
        gUserInterfaceThread->FUN_00661cf8((UIEvent *)first, NULL);
        ((UIEvent *)first)->Dereference();
        break;
    case kLoadTerrain:
        FUN_00562afb((U32)first, false);
        break;
    case kLoadQuickSaveLoad:
        gUserInterfaceThread->FUN_00661de6((EEAQuickSaveLoad *)first);
        ((EEAQuickSaveLoad *)first)->Dereference();
        break;
    case kLoadStartGame:
        gUserInterfaceThread->FUN_00661e33();
        mIsQuitting = true;
        break;
    case kLoadUnloadEpochs:
        FUN_00563183((U32)first, (U32)second);
        break;
    case kLoadUnloadTerrain:
        FUN_00562afb((U32)first, true);
        break;
    case kLoadSync:
        mMessageQueueDone->Set();
        break;
    }
}

void EESELoadThread::FUN_0056302f(U32 number, bool keepsState)
{
    EEWorld::DAT_00918300.mLock->WriteLock();
    EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(number);
    player->FUN_0055a781(keepsState);
    EEWorld::DAT_00918300.FUN_0053b8ac();
    player->FUN_0055f8bb(false, false);
    player->FUN_0055f947();
    player->FUN_0055fa26();
    EEWorld::DAT_00918300.mLock->WriteUnlock();
}

void EESELoadThread::FUN_00563085()
{
    mThread->Post(kLoadTestScenario, NULL, NULL, true);
}

void EESELoadThread::FUN_0056309a()
{
    mThread->Post(kLoadQuit, NULL, NULL, true);
}

void EESELoadThread::FUN_005630af(UIEvent *event)
{
    event->Reference();
    mThread->Post(kLoadProcessEvent, event, NULL, true);
}

void EESELoadThread::FUN_005630cc(EEAQuickSaveLoad *action)
{
    action->Reference();
    mThread->Post(kLoadQuickSaveLoad, action, NULL, true);
}

void EESELoadThread::FUN_005630e9(U32 terrain)
{
    mThread->Post(kLoadTerrain, (void *)terrain, NULL, true);
}

void EESELoadThread::FUN_00563102(U32 player, U32 epochs)
{
    mThread->Post(kLoadEpochs, (void *)player, (void *)epochs, true);
}

void EESELoadThread::FUN_0056311d(U32 player, bool keepsState)
{
    mThread->Post(kLoadPlayer, (void *)player, (void *)keepsState, true);
}

void EESELoadThread::FUN_0056313a(U32 unitClass, U32 player)
{
    mThread->Post(kLoadUnitClass, (void *)unitClass, (void *)player, true);
}

void EESELoadThread::FUN_00563155()
{
    mThread->Post(kLoadStartGame, NULL, NULL, true);
}

void EESELoadThread::FUN_0056316a(U32 terrain)
{
    mThread->Post(kLoadUnloadTerrain, (void *)terrain, NULL, true);
}

void EESELoadThread::FUN_00563183(U32 number, U32 epochs)
{
    EEWorld::DAT_00918300.mLock->ReadLock();
    EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(number);
    EEWorld::DAT_00918300.mLock->ReadUnlock();
    player->FUN_0055c03c();
    for (U32 i = 0; i < epochs; i++)
        player->mTechTree->FUN_004019a1(i)->FUN_005bf592(player);
}

void EESELoadThread::FUN_005104ad(U32 player, U32 epochs)
{
    mThread->Post(kLoadUnloadEpochs, (void *)player, (void *)epochs, true);
}
