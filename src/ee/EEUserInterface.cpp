#include "EEUserInterface.h"

#include "../common/Spend.h"
#include "../lle/ErrorSystem.h"
#include "../lle/FSFileSpec.h"
#include "../lle/GEColor.h"
#include "../lle/GERasterizer.h"
#include "../lle/GERectangle.h"
#include "../lle/GEScreen.h"
#include "../lle/GEWindow.h"
#include "../lle/InputSystem.h"
#include "../lle/ISKeyboard.h"
#include "../lle/ISMouse.h"
#include "../lle/NEMessages.h"
#include "../lle/SECD.h"
#include "../lle/SEConductor.h"
#include "../lle/SESoundManager.h"
#include "../lle/TMTimer.h"
#include "../lle/TSLocks.h"
#include "../lle/TSScheduler.h"
#include "../lle/TSThread.h"
#include "../lle/UIBlinkingButton.h"
#include "../lle/UICheckBox.h"
#include "../lle/UIEditBox.h"
#include "../lle/UIEvent.h"
#include "../lle/UIForm.h"
#include "../lle/UIIMECandidate.h"
#include "../lle/UIStatusBar.h"
#include "../lle/UITextLabel.h"
#include "../lle/UMath.h"
#include "../lle/UResourceFile.h"
#include "CivilizationBuilder.h"
#include "EEWonNet.h"
#include "EEAmbientSoundManager.h"
#include "Class_0052198c.h"
#include "EEGameState.h"
#include "Class_0052aa81.h"
#include "Class_005c2cc2.h"
#include "EEABootClientFromCanceledGame.h"
#include "EEAction.h"
#include "EEAIContinentManager.h"
#include "EEAQuickSaveLoad.h"
#include "EEARemovePlayer.h"
#include "EEArtificialIntelligence.h"
#include "EEClient.h"
#include "EEComplexUnit.h"
#include "EEComputerPlayer.h"
#include "EEDataPreLoading.h"
#include "EEEffect.h"
#include "EEEffectManager.h"
#include "EEGameOptions.h"
#include "EEGraphicEffect.h"
#include "EEGraphics.h"
#include "EEMap.h"
#include "EEMessages.h"
#include "EEMiniMap.h"
#include "EEMouse.h"
#include "EEMusicManager.h"
#include "EEPathManager.h"
#include "EEPhysics.h"
#include "EEPlayer.h"
#include "EEPSaveGameHeader.h"
#include "EERenderObject.h"
#include "EEROUserInterface.h"
#include "EEScenarioManager.h"
#include "EESelectedGroup.h"
#include "EEServer.h"
#include "EESMDialogMessage.h"
#include "EETechTree.h"
#include "EEUIBSavedGroup.h"
#include "EEUIEGameSetupEvents.h"
#include "EEUIEPDCSFormClose.h"
#include "EEUIEPDCSFormOpen.h"
#include "EEUIEWNSSOpenScreen.h"
#include "EEUIFMainGame.h"
#include "EEUIFScenarioEditor.h"
#include "EEUIManager.h"
#include "EEUISCIFormManager.h"
#include "EEWorld.h"
#include "EEWorldTable.h"
#include "EmpireEarth.h"
#include "LobbyWindow.h"
#include "RTSMousePointer.h"
#include "SavedGames.h"
#include "UnitFunctions.h"
#ifdef PORT
#include "../common/Look.h"
#endif

#include <imm.h>
#include <locale.h>
#include <string.h>
#include <vector>

#define VERIFY(line, condition)                                                                                       \
    if (!(condition))                                                                                                 \
        ESVerify("C:\\sssi development\\Empire Earth\\User Interface Thread\\EEUserInterface.cpp", line, #condition)

// where the world shows between the bars, on a screen of 1600 by 1200 units
static const float DAT_00835990 = 0.0f;
static const float DAT_00835994 = 1600.0f;
static const float DAT_00835998 = 35.0f;
static const float DAT_0083599c = 1085.0f;

RTSRenderObject *DAT_00943304;
RTSRenderObject *DAT_00943308;
RTSRenderObject *DAT_0094330c;
RTSRenderObject *DAT_00943310;
RTSRenderObject *DAT_00943314;
RTSRenderObject *DAT_00943318;
static S32 DAT_00943320;            // the size of the next
static char *DAT_00943324;          // what the input method answers
static U32 DAT_00943328;            // the last percent of loading that was posted
static bool DAT_0094332c;           // the window is minimised: there is no sound
static bool DAT_0094332d;           // Ctrl is down
static bool DAT_0094332e;           // and Alt

EEUserInterface::EEUserInterface()
{
    mThread = TSScheduler::GetCurrentThread();
    mUnknown5c = false;
    mReadsInput = true;
    mIsQuitting = false;
    mSeed = TMGetTime();
    mIsSelectionPosted = false;
    VERIFY(0xad, TSScheduler::CreateCriticalSection(this->mActionLock) == keseOK);
    VERIFY(0xae, TSScheduler::CreateCriticalSection(this->mRedoLock) == keseOK);
    VERIFY(0xaf, TSScheduler::CreateCriticalSection(this->mUndoLock) == keseOK);
    VERIFY(0xb0, TSScheduler::CreateEvent(this->mMessageQueueDone) == keseOK);
}

EEUserInterface::~EEUserInterface()
{
    while (FUN_0065ff35(mActions, mActionLock) > 0)
        FUN_0066086a(mActions, mActionLock)->Dereference();
    while (FUN_0065ff35(mUndo, mUndoLock) > 0)
        FUN_0066086a(mUndo, mUndoLock)->Dereference();
    while (FUN_0065ff35(mRedo, mRedoLock) > 0)
        FUN_0066086a(mRedo, mRedoLock)->Dereference();
    TSScheduler::DestroyCriticalSection(mActionLock);
    TSScheduler::DestroyCriticalSection(mRedoLock);
    TSScheduler::DestroyCriticalSection(mUndoLock);
    TSScheduler::DestroyEvent(mMessageQueueDone);
}

void EEUserInterface::FUN_0065f21a(U32 rasterizer, U32 screen)
{
    U32 i;
    S32 theResult;

    DAT_009197a4->GetClientOrigin();
    gMousePointerThread->mThread->Post(kMousePointerHide, NULL, NULL, true);
    while (gMousePointerThread->mIsShown)
        Sleep(1);
    for (i = 0; i < DAT_00919794->GetScreenCount(); i++)
        DAT_00919794->GetScreen(i)->Release(DAT_009197a4);
    EEEffect::FUN_004f8b26();
    theResult = DAT_00919794->Deactivate();
    VERIFY(0xfb, theResult == keseOK);
    DAT_00919794 = GERasterizer::GetRasterizer(rasterizer);
    gGraphicsThread->FUN_005104ad(DAT_00919794, screen);
    gUIManager->ChangeRasterizer(DAT_00919794);
    FUN_0065f314(1024, 768, true, false);
}

void EEUserInterface::FUN_0065f314(U32 width, U32 height, bool isForced, bool unknown)
{
    bool isPointerShown = gMousePointerThread->mIsShown;

#ifdef PORT
    if (width != 800 || height != 600)
        LookChooseSize(width, height);
#endif
    if (width != DAT_009197a4->GetWidth() || height != DAT_009197a4->GetHeight() || isForced) {
        gMousePointerThread->mThread->Post(kMousePointerHide, NULL, NULL, true);
        while (gMousePointerThread->mIsShown)
            Sleep(1);
        while (gMousePointerThread->mIsShown)
            Sleep(1);
        FUN_0053529d(width, height, unknown);
        gUIManager->RelayoutAllForms();
        if (isPointerShown)
            gMousePointerThread->mThread->Post(kMousePointerShow, NULL, NULL, true);
        if (DAT_009428a8 != NULL) {
            EEWorld::DAT_00918300.mLock->WriteLock();
            DAT_009428a8->FUN_00515a8e();
            EEWorld::DAT_00918300.mLock->WriteUnlock();
        }
    }
}

#ifdef PORT
// Has the picture follow the window, once that has kept its new size for a moment. A message box that
// is open gets what it says only when it's made, so it is waited for; till then the window shows the picture scaled
void EEUserInterface::FollowWindow()
{
    static U32 sWidth, sHeight, sSince;
    U32 width = gLook.mWidth;
    U32 height = gLook.mHeight;

    if (width == 0)
        return;
    LookChooseSize(width, height);
    if (width != sWidth || height != sHeight) {
        sWidth = width;
        sHeight = height;
        sSince = TMGetTime();
    }
    if ((width == gLook.mWidth && height == gLook.mHeight) || TMGetTime() - sSince < 200 || gGraphicsThread->IsPaused()
        || gUIManager->HasMessageBox())
        return;
    FUN_00660819();
    FUN_0065f314(width, height, false, gLook.mHasZBuffer);
    if (gUIManager->mUnknown12c != NULL)
        gUIManager->mUnknown12c->FollowSize();
    gUIManager->RedrawAll();
    FUN_006622b2();
}
#endif

void EEUserInterface::FUN_0065f3f0()
{
    UWideString text;

    if (EEWorld::DAT_00918300.GetOwnPlayer() != NULL) {
        EETechTree *techTree = EEWorld::DAT_00918300.GetOwnPlayer()->mTechTree;
        if (techTree != NULL) {
            gResource->GetString(techTree->GetUnknown4f8(), text);
            gUIManager->mUnknown12c->FUN_0064e0a8(text);
        }
    }
}

void EEUserInterface::FUN_0065f44e(const UWideString &first, const UWideString &second)
{
    gUIManager->LockUIForCopyData();
    UIForm *form = gUIManager->GetFormByID(0x1e);
    if (gUIManager->IsFormVisible(form) == true) {
        UITextLabel *label = (UITextLabel *)form->GetControl(0x1d);
        label->SetDisplayMode(1);
        label->DeleteArray();
        label->AppendText(first);
        label->AppendText(second);
    }
    gUIManager->UnlockUIForCopyData();
}

void EEUserInterface::FUN_0065f4c6()
{
    GERectangle view;
    U32 i;

    FUN_00660819();
    view.SetLeft(DAT_00835990);
    view.SetTop(DAT_00835998);
    view.SetRight(DAT_00835994);
    view.SetBottom(DAT_0083599c);
    EEWorld::DAT_00918300.mLock->WriteLock();
    EEWorld::DAT_00918300.mUnknownb97 = true;
    DAT_00917bc8.FUN_00426a47(EEWorld::DAT_00918300.mMap);
    DAT_00917bc8.FUN_00427d42(EEWorld::DAT_00918300.mMap);
    if (EEWorld::DAT_00918300.GetPlayer(0) != NULL) {
        EEWorld::DAT_00918300.GetPlayer(0)->FUN_00556d0d();
        EEWorld::DAT_00918300.GetPlayer(0)->FUN_005560c3();
    }
    for (i = 1; i < EEWorld::DAT_00918300.mPlayerCount; i++) {
        if (EEWorld::DAT_00918300.GetPlayer(i) != NULL) {
            EEWorld::DAT_00918300.GetPlayer(i)->FUN_00556d6e();
            EEWorld::DAT_00918300.GetPlayer(i)->FUN_0055618a();
        }
    }
    DAT_00917d00.FUN_004a332b();
    for (i = 1; i < EEWorld::DAT_00918300.mPlayerCount; i++) {
        EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(i);
        if (player != NULL) {
            if (player->mComputerPlayer != NULL)
                player->mComputerPlayer->FUN_0043d74b();
            else
                player->FUN_0055c7c0();
        }
    }
    if (EEWorld::DAT_00918300.mEnvironment != NULL)
        EEWorld::DAT_00918300.mEnvironment->FUN_005248d4();
    EEComplexUnit::DAT_008b0fa8 = true;
    EEWorld::DAT_00918300.FUN_0052d9e8();
    EEWorld::DAT_00918300.mLock->WriteUnlock();
    FUN_0065f314(DAT_00918ea8.mValues.mGameWindowWidth, DAT_00918ea8.mValues.mGameWindowHeight, true, true);
    gUIManager->SwapForm(gUIManager->mUnknown12c);
    EEWorld::DAT_00918300.mLock->WriteLock();
    DAT_009428a8->FUN_005150f2();
    DAT_009428a8->FUN_00515611();
    EEWorld::DAT_00918300.mLock->WriteUnlock();
    FUN_005351e8(view);
    DAT_009174e0.FUN_0051ae6a(DAT_00918ea8.mValues.mAmbientSounds);
    DAT_009174e0.FUN_0051af3c();
    FUN_006622b2();
    gPhysicsThread->mThread->Post(kPhysicsStart, NULL, NULL, true);
    gMusicManager->FUN_005272b5();
}

void EEUserInterface::FUN_0065f6ad()
{
    if (DAT_00918ea8.mValues.mUseCandidateWindow == true)
        gUIManager->CloseIMECandidateWindow();
}

void EEUserInterface::FUN_0065f6c2()
{
    gUIManager->CloseIMECompositionString();
}

void EEUserInterface::FUN_0065f6cd()
{
    FSFileSpec file;
    GERectangle view;
    UString name;
    U32 i;
    S32 result;

    FUN_00660819();
    view.SetLeft(DAT_00835990);
    view.SetTop(DAT_00835998);
    view.SetRight(DAT_00835994);
    view.SetBottom(DAT_0083599c);
    EEWorld::DAT_00918300.mLock->WriteLock();
    EEWorld::DAT_00918300.mUnknownb97 = true;
    EEWorld::DAT_00918300.mMap->FUN_00517e3a();
    DAT_00917bc8.FUN_00426a47(EEWorld::DAT_00918300.mMap);
    DAT_00917bc8.FUN_00427d42(EEWorld::DAT_00918300.mMap);
    if (gUIManager->mUnknown130 != NULL)
        gUIManager->mUnknown130->FUN_005248d4();
    name = UString("ScenDefault") + DAT_00919718;
    result = FUN_00540aca(name, TMGetTime(), true, UString("data\\") + UString("Scenarios\\"));
    if (result != keseOK)
        gUIManager->FUN_0065c6a9(DAT_00919ae8, 1, 0, NULL, true);
    EEWorld::DAT_00918300.mOptions.mGameType = 1;
    EEWorld::DAT_00918300.mOptions.mMapType = UWideString(name);
    EEWorld::DAT_00918300.FUN_0053ba28(EEWorld::DAT_00918300.mUnknownb8c);
    gArtificialIntelligence->FUN_0042f30a();
    if (EEWorld::DAT_00918300.GetPlayer(0) != NULL) {
        EEWorld::DAT_00918300.GetPlayer(0)->FUN_00556d0d();
        EEWorld::DAT_00918300.GetPlayer(0)->FUN_005560c3();
    }
    for (i = 1; i < EEWorld::DAT_00918300.mPlayerCount; i++) {
        if (EEWorld::DAT_00918300.GetPlayer(i) != NULL) {
            EEWorld::DAT_00918300.GetPlayer(i)->FUN_00556d6e();
            EEWorld::DAT_00918300.GetPlayer(i)->FUN_0055618a();
        }
    }
    DAT_00917d00.FUN_004a332b();
    for (i = 1; i < EEWorld::DAT_00918300.mPlayerCount; i++) {
        EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(i);
        if (player != NULL) {
            if (player->mComputerPlayer != NULL)
                player->mComputerPlayer->FUN_0043d74b();
            else
                player->FUN_0055c7c0();
        }
    }
    if (EEWorld::DAT_00918300.mEnvironment != NULL)
        EEWorld::DAT_00918300.mEnvironment->FUN_005248d4();
    EEComplexUnit::DAT_008b0fa8 = true;
    EEWorld::DAT_00918300.FUN_0052d9e8();
    EEWorld::DAT_00918300.mLock->WriteUnlock();
    FUN_0065f314(DAT_00918ea8.mValues.mGameWindowWidth, DAT_00918ea8.mValues.mGameWindowHeight, false, true);
    EEWorld::DAT_00918300.mLock->WriteLock();
    gUIManager->SwapForm(gUIManager->mUnknown12c);
    FUN_005351e8(view);
    DAT_009428a8->FUN_005150f2();
    DAT_009428a8->FUN_00515611();
    EEWorld::DAT_00918300.mLock->WriteUnlock();
    DAT_009174e0.FUN_0051ae6a(DAT_00918ea8.mValues.mAmbientSounds);
    DAT_009174e0.FUN_0051af3c();
    FUN_006622b2();
    gPhysicsThread->mThread->Post(kPhysicsStart, NULL, NULL, true);
    gMusicManager->FUN_005272b5();
}

void EEUserInterface::FUN_0065f9ec(std::deque<EEAction *> &queue, TSCriticalSection *lock)
{
    lock->Enter();
    while (FUN_0065ff35(queue, lock) > 0)
        FUN_0066086a(queue, lock)->Dereference();
    lock->Leave();
}

void EEUserInterface::FUN_0065fa2f(UIForm *form, bool changesResolution)
{
    gGraphicsThread->FUN_004ffd92();
    gGraphicsThread->FUN_004ffe0b();
    FUN_0065f9ec(mActions, mActionLock);
    FUN_0065f9ec(mUndo, mUndoLock);
    FUN_0065f9ec(mRedo, mRedoLock);
    EEWorld::DAT_00918300.mLock->WriteLock();
    gDataPreLoadingThread->FUN_004cef0f();
    EEWorld::DAT_00918300.FUN_0053b7ab();
    DAT_00917588.FUN_00525793();
    gPhysicsThread->FUN_005476a8();
    EEWorld::DAT_00918300.mUnknownb97 = false;
    EEWorld::DAT_00918300.mLock->WriteUnlock();
    if (changesResolution)
        FUN_0065f314(1024, 768, true, false);
    if (form != NULL) {
        while (gUIManager->GetCurrentForm() != gUIManager->GetUnknown12c())
            gUIManager->Pop();
        // the form after a game stays away when there is nothing to show
        if (form == gUIManager->GetFormByID(0x19) && EEWorld::DAT_00918300.mUnknownd8.mUnknown0.size() == 1)
            gUIManager->Pop();
        else
            gUIManager->SwapForm(form);
    } else
        gUIManager->Pop();
    gUIManager->mUnknown13d = false;
}

void EEUserInterface::FUN_0065fb7c()
{
    bool isCanceled = false;

    if (DAT_0091984c != NULL && DAT_0091984c->IsClient())
        isCanceled = ((EEClient *)DAT_0091984c)->mUnknownfa;
    FUN_00660819();
    gPhysicsThread->mThread->Post(kPhysicsStop, NULL, NULL, true);
    while (gPhysicsThread->mIsRunning)
        Sleep(1);
    FUN_00535c52();
    if (DAT_0091984c != NULL) {
        delete DAT_0091984c;
        DAT_0091984c = new EEClient;
        ((EEClient *)DAT_0091984c)->StartThreads();
    }
    if (isCanceled) {
        bool isInLobby = false;
        if (FUN_0067e7c6()) {
            FUN_0067e7d2();
            isInLobby = true;
        }
        FUN_0065fa2f(NULL, true);
        EEABootClientFromCanceledGame *action = new EEABootClientFromCanceledGame(isInLobby ? 0 : 10011, true);
        gUserInterfaceThread->FUN_0066192f(action);
        action->Dereference();
    } else
        FUN_0065fa2f(gUIManager->GetFormByID(0x19), true);
    FUN_006622b2();
}

void EEUserInterface::FUN_0065fc9c()
{
    FUN_00660819();
    FUN_00535c52();
    gPhysicsThread->mThread->Post(kPhysicsStop, NULL, NULL, true);
    while (gPhysicsThread->mIsRunning)
        Sleep(1);
    if (DAT_0091984c != NULL) {
        delete DAT_0091984c;
        DAT_0091984c = new EEClient;
        ((EEClient *)DAT_0091984c)->StartThreads();
    }
    FUN_0065fa2f(NULL, true);
    FUN_006622b2();
}

void EEUserInterface::FUN_0065fd21(bool isTested)
{
    S32 result = keseOK;
    UWideString text;
    UWideString unused;
    UString name;

    FUN_00660819();
    gUIManager->FUN_0065b9f5();
    FUN_0065f314(800, 600, false, true);
    EEWorld::DAT_00918300.mLock->WriteLock();
    EEWorld::DAT_00918300.mUnknownb97 = false;
    if (isTested == true) {
        gPhysicsThread->FUN_00545cee();
        gPhysicsThread->FUN_0054650e();
        name = UString("ScenDefault") + DAT_00919718;
        result = FUN_00540a15(name, 1, true, UString("data\\") + UString("Scenarios\\"), false);
    } else
        gSoundManager->StopAllOneShotSounds();
    if (gUIManager->GetCurrentForm() != gUIManager->GetUnknown12c())
        gUIManager->Pop();
    gUIManager->SwapForm(gUIManager->mUnknown130);
    if (result != keseOK) {
        gResource->GetString(10047, text);
        gUIManager->FUN_0065c6a9(text, 1, 0, NULL, true);
    }
    DAT_009428a8->FUN_005150f2();
    DAT_009428a8->FUN_00515611();
    EEWorld::DAT_00918300.mLock->WriteUnlock();
    dynamic_cast<EEServer *>(DAT_0091984c)->PauseGame();
    gMusicManager->FUN_0052721c();
    DAT_009174e0.FUN_0051aef8();
    DAT_009174e0.FUN_0051a9f0();
    FUN_005c2bfa();
    if (gGraphicsThread->IsPaused())
        FUN_006622b2();
}

U32 EEUserInterface::FUN_0065ff35(std::deque<EEAction *> &queue, TSCriticalSection *lock)
{
    lock->Enter();
    U32 size = queue.size();
    lock->Leave();
    return size;
}

S32 EEUserInterface::FUN_0065ff57()
{
    DAT_00943304 = new EEROUserInterface(gUIManager);
    gGraphicsThread->FUN_00510479(DAT_00943304);
    return keseOK;
}

void EEUserInterface::FUN_0065ff88(FSFile *file)
{
    EEPSaveGameHeader header;
    UWideString text;

    header.mMajor = EEPSaveGameHeader::DAT_0082c90c;
    header.mMinor = EEPSaveGameHeader::DAT_0082c910;
    if (header.FUN_0053f60a(file) == keseOK) {
        FUN_00660819();
        gPhysicsThread->mThread->Post(kPhysicsStop, NULL, NULL, true);
        while (gPhysicsThread->mIsRunning)
            Sleep(1);
        delete DAT_0091984c;
        DAT_0091984c = new EEServer(UWideString("EEName"), DAT_00918ea8.GetNetworkAdapter(), 0, 0, true, true);
        ((EEServer *)DAT_0091984c)->StartThreads();
        gUIManager->mUnknown13d = false;
        DAT_00917588.FUN_00525793();
        FUN_00535c1f();
        gUIManager->SwapForm(gUIManager->GetFormByID(0x17));
        ((EEServer *)DAT_0091984c)->AllowNewPlayers(false);
        ((EEServer *)DAT_0091984c)->mNumStartLoadingResponses = 0;
        ((EEServer *)DAT_0091984c)->mLoadingState = 1;
        ((EEServer *)DAT_0091984c)->SetGameState(2);
        DAT_0091984c->SetNumHumanPlayers(1);
        DAT_0091984c->SetIsMultiplayerSession(false);
        EEWorld::DAT_00918300.mUnknown51c.mLock->WriteLock();
        EEWorld::DAT_00918300.mUnknown51c.FUN_00524ed6();
        // 1 a scenario, 2 a saved game
        U32 length = file->GetFile().GetLength();
        EEWorld::DAT_00918300.mUnknown51c.mGameType = file->GetFile().Find(DAT_00919718) < length ? 1 : 2;
        EEWorld::DAT_00918300.mUnknown51c.SetMapType(file->GetFile());
        EEWorld::DAT_00918300.mUnknown51c.mLock->WriteUnlock();
        gDataPreLoadingThread->FUN_004cee7a(true, true);
        FUN_006622b2();
    } else {
        gResource->GetString(7153, text);
        gUIManager->FUN_0065c6a9(text, 1, 0, NULL, true);
    }
    delete file;
}

void EEUserInterface::FUN_006601d9()
{
    FUN_00660819();
    FUN_0065f314(800, 600, true, true);
    gUIManager->Push(gUIManager->GetFormByID(0x17));
    EEWorld::DAT_00918300.mLock->WriteLock();
    EEWorld::DAT_00918300.mUnknownb97 = false;
    EEWorld::DAT_00918300.mLock->WriteUnlock();
    gDataPreLoadingThread->FUN_004cee7a(false, false);
    FUN_006622b2();
}

void EEUserInterface::FUN_00660248()
{
    gUIManager->LockUIForCopyData();
    UIForm *form = gUIManager->GetFormByID(0x1e);
    if (gUIManager->IsFormVisible(form)) {
        UIEvent *event = new EEUIEWNSSOpenScreen;
        gUIManager->GetFormByID(0x26)->SetFormOpenEvent(event);
        event->Dereference();
        if (((UICheckBox *)form->GetControl(0x1c))->GetIsChecked() == true)
            DAT_00918ea8.SetWonNetPassword(UString(((UIEditBox *)form->GetControl(0x16))->GetText(0)));
        else
            DAT_00918ea8.SetWonNetPassword(UString(""));
        DAT_00918ea8.FUN_0052aa81();
        DAT_008cf538 = UString(((UIEditBox *)form->GetControl(0x16))->GetText(0));
        gUIManager->PopTo(gUIManager->GetFormByID(0x1e));
        gUIManager->Push(gUIManager->GetFormByID(0x26));
    }
    gUIManager->UnlockUIForCopyData();
}

S32 EEUserInterface::FUN_006603c4(const UString &)
{
    std::vector<EEInterfaceMessage> messages;
    UWideString text;
    static U32 DAT_009432fc = TMGetTime();
    EEInterfaceMessage message;
    S32 result;

    gISMouse->Resume();
    gISKeyboard->Resume();
    TSThread::SetThreadName(GetCurrentThreadId(), DAT_00913a58);
    // the locale is what the strings' file says; nothing uses it
    gResource->GetString(6, text);
    setlocale(LC_ALL, text);
    setlocale(LC_NUMERIC, "English");
    setlocale(LC_ALL, NULL);
    if (FUN_0065ff57() == keseOK) {
        GESurface *surface = DAT_00919794->GetPrimarySurface(DAT_00918ea8.mValues.mScreenID);
        gMousePointerThread->mThread->Post(kMousePointerSetSurface, surface, NULL, true);
        gMousePointerThread->mThread->Post(kMousePointerShow, NULL, NULL, true);
        gGraphicsThread->FUN_005104c8(false);
        gGraphicsThread->FUN_005104e3();
        UMSetFloatingPointPrecision(kDoublePrecision);
        while (!mIsQuitting) {
            mThread->LockMessageQueue();
            for (;;) {
                result = mThread->Receive(message.mMessage, message.mFirst, message.mSecond);
                if (UMGetFloatingPointPrecision() != kDoublePrecision)
                    UMSetFloatingPointPrecision(kDoublePrecision);
                if (UMGetFloatingPointRoundingMode() != 0)
                    UMSetFloatingPointRoundingMode(0);
                if (result != keseOK)
                    break;
                messages.push_back(message);
                Sleep(1);
            }
            mThread->UnlockMessageQueue();
            for (U32 i = 0; i < messages.size(); i++)
                FUN_00660c45(messages[i].mMessage, messages[i].mFirst, messages[i].mSecond);
            messages.clear();
            if (UMGetFloatingPointPrecision() != kDoublePrecision)
                UMSetFloatingPointPrecision(kDoublePrecision);
            if (UMGetFloatingPointRoundingMode() != 0)
                UMSetFloatingPointRoundingMode(0);
            if (mReadsInput && !mIsQuitting)
                FUN_00661889();
            U32 time;
            if (!DAT_0091986c)
                time = TMGetTime();
            else {
                time = TMGetTime();
                EEWorld::DAT_00918300.GetCamera().FUN_0051ee75((time - DAT_009432fc) * 0.001f);
            }
            DAT_009432fc = time;
#ifdef PORT
            FollowWindow();
#endif
            Sleep(1);
        }
    }
    SPEND(4, EEWorld::DAT_00918300.mUnknown9c0.size());
    return keseOK;
}

void EEUserInterface::FUN_0066062b(Class_0052198c *civilization, bool unknown, bool isOwn)
{
    UWideString musicFileName(gUIManager->GetFormByID(7)->GetMusicFileName());
    UIForm *form = gUIManager->GetFormByID(0x23);

    FUN_00660819();
    gUIManager->LockUIForCopyData();
    EEWorld::DAT_00918300.mLock->WriteLock();
    if (unknown || isOwn)
        gUIManager->GetFormByID(7)->SetMusicFileName(UWideString(""));
    if (isOwn) {
        if (EEWorld::DAT_00918300.mOptions.FUN_00524ebb() && !EEWorld::DAT_00918300.mOptions.mAllowCustomCivs
            && !EEWorld::DAT_00918300.GetOwnPlayer()->mUnknownb46) {
            FUN_00667a8a(false);
            EEWorld::DAT_00918300.GetOwnPlayer()->mUnknownb46 = true;
            EEWorld::DAT_00918300.GetOwnPlayer()->mUnknownb45 = true;
            UIEvent *openEvent = new EEUIEPDCSFormOpen;
            form->SetFormOpenEvent(openEvent);
            openEvent->Dereference();
            UIEvent *closeEvent = new EEUIEPDCSFormClose;
            form->SetFormCloseEvent(closeEvent);
            closeEvent->Dereference();
            gUIManager->Push(form);
        } else
            FUN_00668d2d();
    } else
        FUN_00668d7b(civilization, unknown);
    gUIManager->GetFormByID(7)->SetMusicFileName(musicFileName);
    EEWorld::DAT_00918300.mLock->WriteUnlock();
    gUIManager->UnlockUIForCopyData();
    FUN_006622b2();
}

void EEUserInterface::FUN_00660819()
{
    gGraphicsThread->FUN_005103fe();
    while (!gGraphicsThread->IsPaused())
        Sleep(1);
}

EEAction *EEUserInterface::FUN_00660844(std::deque<EEAction *> &queue, TSCriticalSection *lock)
{
    lock->Enter();
    EEAction *action = queue.back();
    lock->Leave();
    return action;
}

EEAction *EEUserInterface::FUN_0066086a(std::deque<EEAction *> &queue, TSCriticalSection *lock)
{
    lock->Enter();
    EEAction *action = queue.front();
    queue.pop_front();
    lock->Leave();
    return action;
}

EEAction *EEUserInterface::FUN_006608a8(std::deque<EEAction *> &queue, TSCriticalSection *lock)
{
    lock->Enter();
    EEAction *action = queue.back();
    queue.pop_back();
    lock->Leave();
    return action;
}

void EEUserInterface::FUN_006608d7()
{
    if (FUN_0065ff35(mActions, mActionLock) > 0) {
        gUIManager->LockUIForCopyData();
        EEWorld::DAT_00918300.mLock->WriteLock();

        EEAction *last;
        if (FUN_0065ff35(mUndo, mUndoLock) == 0)
            last = NULL;
        else
            last = FUN_00660844(mUndo, mUndoLock);
        while (FUN_0065ff35(mActions, mActionLock) > 0) {
            EEAction *action = FUN_0066086a(mActions, mActionLock);
            action->FUN_0040164c();
            if (!action->mField_8)
                action->Dereference();
            else {
                while (FUN_0065ff35(mRedo, mRedoLock) != 0)
                    FUN_0066086a(mRedo, mRedoLock)->Dereference();
                if (action == last)
                    action->Dereference();
                else {
                    FUN_0066190a(mUndo, mUndoLock, action);
                    if (FUN_0065ff35(mUndo, mUndoLock) > kUndoCount)
                        FUN_0066086a(mUndo, mUndoLock)->Dereference();
                }
            }
        }
        EEWorld::DAT_00918300.mLock->WriteUnlock();
        gUIManager->UnlockUIForCopyData();
    }
}

void EEUserInterface::FUN_006609f6(HWND window)
{
    if (DAT_00918ea8.mValues.mUseCandidateWindow == true) {
        HIMC context = ImmGetContext(window);
        if (context != NULL) {
            S32 size = ImmGetCandidateList(context, 0, NULL, 0);
            if (size >= DAT_00943320) {
                delete DAT_00943324;
                DAT_00943320 = (size / 256 + 1) * 256;
                DAT_00943324 = new char[DAT_00943320];
            }
            ImmGetCandidateList(context, 0, (CANDIDATELIST *)DAT_00943324, DAT_00943320);
            gUIManager->ChangeIMECandidateWindow(*(UIIMECandidateList *)DAT_00943324);
            ImmReleaseContext(window, context);
        }
    }
}

void EEUserInterface::FUN_00660a89(HWND window)
{
    UWideString text;

    HIMC context = ImmGetContext(window);
    if (context != NULL) {
        S32 cursor = ImmGetCompositionString(context, GCS_CURSORPOS, NULL, 0);
        S32 size = ImmGetCompositionString(context, GCS_COMPSTR, NULL, 0);
        if (size >= DAT_00943320) {
            delete DAT_00943324;
            DAT_00943320 = (size / 256 + 1) * 256;
            DAT_00943324 = new char[DAT_00943320];
        }
        size = ImmGetCompositionString(context, GCS_COMPSTR, DAT_00943324, DAT_00943320);
        DAT_00943324[size] = '\0';
        text = DAT_00943324;
        size = ImmGetCompositionString(context, GCS_COMPATTR, DAT_00943324, DAT_00943320);
        DAT_00943324[size] = '\0';
        gUIManager->ChangeIMECompositionString(text, UString(DAT_00943324), cursor);
        ImmReleaseContext(window, context);
    }
}

void EEUserInterface::FUN_00660b90(HWND window)
{
    HIMC context = ImmGetContext(window);
    if (context != NULL) {
        S32 size = ImmGetCompositionString(context, GCS_RESULTSTR, NULL, 0);
        if (size >= DAT_00943320) {
            delete DAT_00943324;
            DAT_00943320 = (size / 256 + 1) * 256;
            DAT_00943324 = new char[DAT_00943320];
        }
        size = ImmGetCompositionString(context, GCS_RESULTSTR, DAT_00943324, DAT_00943320);
        DAT_00943324[size] = '\0';
        {
            UWideString text(DAT_00943324);
            gUIManager->AddIMEResultString(text);
        }
        ImmReleaseContext(window, context);
    }
}

void EEUserInterface::FUN_00660c45(U32 message, void *first, void *second)
{
    switch (message) {
    case kInterfaceStartLoading: {
        FUN_00660819();
        FUN_0065f314(DAT_00918ea8.mValues.mGameWindowWidth, DAT_00918ea8.mValues.mGameWindowHeight, true, true);
        UIForm *form = gUIManager->GetCurrentForm();
        if (form == gUIManager->GetFormByID(0x1a) || form == gUIManager->GetFormByID(0xd)
            || form == gUIManager->GetFormByID(0x13))
            gUIManager->SwapForm(gUIManager->GetFormByID(0x17));
        else
            gUIManager->Push(gUIManager->GetFormByID(0x17));
        EEWorld::DAT_00918300.mLock->WriteLock();
        EEWorld::DAT_00918300.mUnknownb97 = true;
        EEWorld::DAT_00918300.mLock->WriteUnlock();
        gDataPreLoadingThread->FUN_004cee7a(false, false);
        gUIManager->FUN_005248d4();
        FUN_006622b2();
        break;
    }

    case kInterfaceEpoch:
        FUN_0065f3f0();
        break;

    case kInterfaceClearMainForm:
        gUIManager->LockUIForCopyData();
        EEWorld::DAT_00918300.mLock->ReadLock();
        gUIManager->mUnknown12c->FUN_0064df36(true);
        EEWorld::DAT_00918300.mLock->ReadUnlock();
        gUIManager->UnlockUIForCopyData();
        break;

    case kInterfaceSetInput:
        mReadsInput = *(bool *)&first;
        break;

    case kInterfaceQuit:
    case WM_QUIT:
        mIsQuitting = true;
        break;

    case kInterfaceLoadGame:
        FUN_0065ff88((FSFileSpec *)first);
        break;

    case kInterfaceProcessEvent: {
        FUN_00660819();
        EEWorld::DAT_00918300.mLock->ReadLock();
        UIEvent *event = (UIEvent *)first;
        event->ProcessEvent(NULL, (UIEntity *)second);
        event->Dereference();
        EEWorld::DAT_00918300.mLock->ReadUnlock();
        FUN_006622b2();
        break;
    }

    case kInterfaceSwapForm:
        FUN_00660819();
        gUIManager->LockUIForCopyData();
        EEWorld::DAT_00918300.mLock->ReadLock();
        gUIManager->SwapForm((UIForm *)first);
        EEWorld::DAT_00918300.mLock->ReadUnlock();
        gUIManager->UnlockUIForCopyData();
        FUN_006622b2();
        break;

    case kInterfaceQuickSaveLoad:
        if (gGraphicsThread->FUN_005103fe() == keseOK) {
            while (!gGraphicsThread->IsPaused())
                Sleep(1);
            EEAQuickSaveLoad *action = (EEAQuickSaveLoad *)first;
            action->mUnknown28 = true;
            action->mUnknown1c = &DAT_00917588;
            gUserInterfaceThread->FUN_0066192f(action);
            action->Dereference();
        }
        break;

    case kInterfaceLoadText:
        FUN_006629cb((S32)first);
        break;

    case kInterfaceLoadProgress:
        gUIManager->LockUIForCopyData();
        if (gUIManager != NULL) {
            UIForm *form = gUIManager->GetFormByID(0x17);
            if (gUIManager->GetCurrentForm() == form)
                ((UIStatusBar *)gUIManager->GetFormByID(0x17)->GetControl(2))->SetCurrentRangeValue((S32)first);
        }
        gUIManager->UnlockUIForCopyData();
        break;

    case kInterfaceTestScenario:
        FUN_0065f6cd();
        break;

    case kInterfaceScreenshot: {
        bool isWithInterface = (S32)second > 0;
        if (!isWithInterface)
            EERenderObject::FUN_00504e21();
        EEScreenshot *theScreenCaptureStruct = (EEScreenshot *)first;
        VERIFY(0x79e, TSScheduler::CreateEvent(theScreenCaptureStruct->mDone) == keseOK);
        gGraphicsThread->FUN_004ffd79(theScreenCaptureStruct);
        theScreenCaptureStruct->mDone->Wait(INFINITE);
        TSScheduler::DestroyEvent(theScreenCaptureStruct->mDone);
        if (theScreenCaptureStruct->mWidth != -1)
            theScreenCaptureStruct->mSurface->Dereference();
        delete theScreenCaptureStruct;
        if (!isWithInterface)
            EERenderObject::FUN_00504daf();
        gUIManager->RedrawAll();
        break;
    }

    case kInterfaceLeaveForMenu:
        FUN_0065fc9c();
        break;

    case kInterfaceEditor:
        FUN_0065fd21((S32)first > 0);
        break;

    case kInterfaceLeaveGame:
        FUN_0065fb7c();
        break;

    case kInterfaceStartLoadingEditor:
        FUN_006601d9();
        break;

    case kInterfaceStartGame:
        FUN_0065f4c6();
        break;

    case kInterfaceRefillMainForm:
        if (gUIManager->mUnknown12c != NULL)
            gUIManager->mUnknown12c->mUnknown5df = true;
        break;

    case kInterfacePopForm:
        FUN_00660819();
        gUIManager->LockUIForCopyData();
        EEWorld::DAT_00918300.mLock->ReadLock();
        if (first == NULL)
            gUIManager->Pop();
        else
            gUIManager->PopTo((UIForm *)first);
        EEWorld::DAT_00918300.mLock->ReadUnlock();
        gUIManager->UnlockUIForCopyData();
        FUN_006622b2();
        break;

    case kInterfacePushForm:
        FUN_00660819();
        gUIManager->LockUIForCopyData();
        EEWorld::DAT_00918300.mLock->ReadLock();
        gUIManager->Push((UIForm *)first);
        EEWorld::DAT_00918300.mLock->ReadUnlock();
        gUIManager->UnlockUIForCopyData();
        FUN_006622b2();
        break;

    case kInterfaceDeleteForm: {
        FUN_00660819();
        gUIManager->LockUIForCopyData();
        UIForm *form = (UIForm *)first;
        if (!gUIManager->IsFormOnStack(form)) {
            EEFormCallback *callback = (EEFormCallback *)second;
            if (callback->mFunction != NULL) {
                EEWorld::DAT_00918300.mLock->ReadLock();
                callback->mFunction(callback->mArgument);
                EEWorld::DAT_00918300.mLock->ReadUnlock();
            }
            delete form;
            delete callback;
        }
        gUIManager->UnlockUIForCopyData();
        FUN_006622b2();
        break;
    }

    case kInterfaceChat:
        if (gUIManager != NULL && gUIManager->mUnknown12c != NULL) {
            gUIManager->LockUIForCopyData();
            Class_005c2cc2 *line = (Class_005c2cc2 *)first;
            gUIManager->mUnknown12c->FUN_0064e6ea(line->mColor, line->mName, line->mText, line->mTime, line->mKind);
            gUIManager->UnlockUIForCopyData();
            if (line->mKind != 2)
                FUN_005c2b74(line);
            delete line;
        }
        break;

    case kInterfaceMovie: {
        FSFileSpec *movie;
        if (!gGraphicsThread->IsMovieShown()) {
            movie = (FSFileSpec *)first;
            if (gGraphicsThread->FUN_0051042b(*movie, (UReferenceCounter *)second) == keseOK)
                gMouse->mPointer = 6;
            while (!gGraphicsThread->IsMovieShown())
                Sleep(1);
        } else {
            gGraphicsThread->FUN_00510510();
            while (gGraphicsThread->IsMovieShown())
                ;
            Sleep(1);
            movie = (FSFileSpec *)first;
            gUserInterfaceThread->FUN_00661d17(*movie, (UReferenceCounter *)second);
        }
        if (second != NULL)
            ((UReferenceCounter *)second)->Dereference();
        delete movie;
        break;
    }

    case kInterfaceDialog: {
        EESMDialogMessage *message = (EESMDialogMessage *)first;
        if (gUIManager != NULL && gUIManager->mUnknown12c != NULL) {
            gUIManager->LockUIForCopyData();
            gUIManager->mUnknown12c->FUN_0064e711(message);
            gUIManager->UnlockUIForCopyData();
        }
        Class_005c2cc2 *line = new Class_005c2cc2;
        line->mText = message->mText;
        line->mKind = 1;
        FUN_005c2b74(line);
        delete line;
        delete message;
        break;
    }

    case kInterfaceBackToGame:
        FUN_00660819();
        FUN_0065f314(DAT_00918ea8.mValues.mGameWindowWidth, DAT_00918ea8.mValues.mGameWindowHeight, true, true);
        EEWorld::DAT_00918300.mLock->ReadLock();
        gUIManager->Pop();
        EEWorld::DAT_00918300.mLock->ReadUnlock();
        FUN_006622b2();
        break;

    case kInterfaceLeaveLoading:
        FUN_00660819();
        FUN_0065f314(1024, 768, true, false);
        if ((S32)second <= 0)
            gUIManager->Pop();
        else {
            FUN_0067e7d2();
            EEABootClientFromCanceledGame *action = new EEABootClientFromCanceledGame(10011, false);
            gUserInterfaceThread->FUN_0066192f(action);
            action->Dereference();
            ((EEClient *)DAT_0091984c)->Disconnect();
            delete DAT_0091984c;
            DAT_0091984c = new EEClient;
            ((EEClient *)DAT_0091984c)->StartThreads();
        }
        FUN_006622b2();
        break;

    case kInterfaceSelection:
        if (gUIManager != NULL && gUIManager->mUnknown12c != NULL) {
            gUIManager->LockUIForCopyData();
            EEWorld::DAT_00918300.mLock->ReadLock();
            gUIManager->mUnknown12c->FUN_006504c2();
            mIsSelectionPosted = false;
            EEWorld::DAT_00918300.mLock->ReadUnlock();
            gUIManager->UnlockUIForCopyData();
        }
        break;

    case kInterfaceSetRasterizer:
        if (gGraphicsThread->FUN_005103fe() == keseOK) {
            while (!gGraphicsThread->IsPaused())
                Sleep(1);
            FUN_0065f21a((U32)first, (U32)second);
            gGraphicsThread->FUN_005104e3();
            while (gGraphicsThread->IsPaused())
                Sleep(1);
            gUIManager->RedrawAll();
        }
        break;

    case kInterfacePaused:
        if (gUIManager != NULL && gUIManager->mUnknown12c != NULL) {
            gUIManager->LockUIForCopyData();
            if ((U32)first > 0)
                gUIManager->mUnknown12c->FUN_0064f67d();
            else
                gUIManager->mUnknown12c->FUN_0064f70d();
            gUIManager->UnlockUIForCopyData();
        }
        break;

    case kInterfaceCivilization:
        FUN_0066062b((Class_0052198c *)first, *(bool *)&second, false);
        break;

    case kInterfaceMovieEnded:
        gUIManager->RedrawAll();
        gMouse->mPointer = 0;
        if (first != NULL) {
            gUserInterfaceThread->FUN_00661cf8((UIEvent *)first, NULL);
            ((UIEvent *)first)->Dereference();
        }
        break;

    case kInterfaceUnknown432:
        if (gUIManager->mUnknown12c != NULL)
            gUIManager->mUnknown12c->FUN_0064fcfb();
        break;

    case kInterfaceEditorTab:
        if (gUIManager->mUnknown130 != NULL) {
            FUN_00660819();
            EEWorld::DAT_00918300.mLock->WriteLock();
            gUIManager->mUnknown130->FUN_0058f1e4((U32)first, (U32)second);
            EEWorld::DAT_00918300.mLock->WriteUnlock();
            FUN_006622b2();
        }
        break;

    case kInterfaceUnknown426:
        gUIManager->LockUIForCopyData();
        if (gUIManager != NULL && gUIManager->GetUnknown12c() == gUIManager->GetCurrentForm())
            gUIManager->mUnknown12c->FUN_005248d4();
        gUIManager->UnlockUIForCopyData();
        break;

    case kInterfaceRestartGame:
        FUN_006619c9();
        break;

    case kInterfaceSavedGroup:
        if (gUIManager != NULL && gUIManager->mUnknown12c != NULL) {
            gUIManager->LockUIForCopyData();
            EEWorld::DAT_00918300.mLock->ReadLock();
            if (gUIManager->IsFormVisible(gUIManager->mUnknown12c))
                ((EEUIBSavedGroup *)gUIManager->mUnknown12c->GetControl(0xd3 + (U32)first))->FUN_0063f9c6();
            EEWorld::DAT_00918300.mLock->ReadUnlock();
            gUIManager->UnlockUIForCopyData();
        }
        break;

    case kInterfaceSearchLobby:
        FUN_00660248();
        break;

    case kInterfaceLobbyText: {
        UWideString *firstText = (UWideString *)first;
        UWideString *secondText = (UWideString *)second;
        FUN_0065f44e(*firstText, *secondText);
        delete firstText;
        delete secondText;
        break;
    }

    case kInterfaceOwnCivilization:
        FUN_0066062b(NULL, false, true);
        break;

    case kInterfacePlayerOption:
        gUIManager->LockUIForCopyData();
        FUN_005cd07d((U32)first, (U32)second);
        gUIManager->UnlockUIForCopyData();
        break;

    case kInterfaceGameOptions:
        gUIManager->LockUIForCopyData();
        FUN_005ce1ec();
        gUIManager->UnlockUIForCopyData();
        break;

    case kInterfaceXferProgress:
        gUIManager->LockUIForCopyData();
        FUN_005ce384((unsigned char)(U32)first, (unsigned char)(U32)second);
        gUIManager->UnlockUIForCopyData();
        break;

    case kInterfaceUnknown438:
        gUIManager->LockUIForCopyData();
        FUN_005cacb8();
        gUIManager->UnlockUIForCopyData();
        break;

    case kInterfaceLagging:
        FUN_0066218b((unsigned short)first, (U32)second > 0);
        // the original has no break here (docs/BUGS.md)
#ifdef PORT
        break;
#endif

    case kInterfacePlayerProgress:
        gUIManager->LockUIForCopyData();
        if (gUIManager->IsFormVisible(gUIManager->GetFormByID(0x17)))
            ((UIStatusBar *)gUIManager->GetFormByID(0x17)->GetControl(0x14 + (U32)first))
                ->SetCurrentRangeValue((S32)second);
        gUIManager->UnlockUIForCopyData();
        // nor here
#ifdef PORT
        break;
#endif

    case kInterfaceSync:
        mMessageQueueDone->Set();
        break;
    }
}

void EEUserInterface::FUN_00661889()
{
    gISKeyboard->Refresh();
    gMouse->mInputLock->Enter();
    gISMouse->Refresh();
    gMouse->FUN_00510e5d();
    gMouse->mInputLock->Leave();
    EEWorld::DAT_00918300.mLock->ReadLock();
    if (!FUN_0067e7cc())
        gUIManager->UpdateUI(gMouse->mPosition);
    EEWorld::DAT_00918300.mLock->ReadUnlock();
    FUN_006608d7();
}

void EEUserInterface::FUN_0066190a(std::deque<EEAction *> &queue, TSCriticalSection *lock, EEAction *action)
{
    lock->Enter();
    queue.push_back(action);
    lock->Leave();
}

void EEUserInterface::FUN_0066192f(EEAction *action)
{
    action->Reference();
    FUN_0066190a(mActions, mActionLock, action);
}

void EEUserInterface::FUN_00661946()
{
    if (DAT_00918ea8.mValues.mUseCandidateWindow == true) {
        if (gUIManager->GetCandidateWindow() == NULL)
            gUIManager->CreateIMECandidateWindow(gFontArial14);
        gUIManager->OpenIMECandidateWindow();
    }
}

void EEUserInterface::FUN_00661976(HWND)
{
    gUIManager->OpenIMECompositionString();
}

S32 EEUserInterface::FUN_00661984()
{
    S32 result = keseOK;

    if (FUN_0065ff35(mRedo, mRedoLock) != 0) {
        EEAction *action = FUN_006608a8(mRedo, mRedoLock);
        action->FUN_0040164c();
        FUN_0066190a(mUndo, mUndoLock, action);
    } else
        result = 7;
    return result;
}

void EEUserInterface::FUN_006619c9()
{
    FUN_00660819();
    gPhysicsThread->mThread->Post(kPhysicsStop, NULL, NULL, true);
    while (gPhysicsThread->mIsRunning)
        Sleep(1);
    delete DAT_0091984c;
    DAT_0091984c = new EEServer(UWideString("EEName"), DAT_00918ea8.GetNetworkAdapter(), 0, 0, true, true);
    ((EEServer *)DAT_0091984c)->StartThreads();
    FUN_0065fa2f(gUIManager->GetFormByID(0x17), false);
    EEWorld::DAT_00918300.mUnknownb97 = true;
    ((EEServer *)DAT_0091984c)->AllowNewPlayers(false);
    ((EEServer *)DAT_0091984c)->mNumStartLoadingResponses = 0;
    ((EEServer *)DAT_0091984c)->mLoadingState = 1;
    ((EEServer *)DAT_0091984c)->SetGameState(2);
    DAT_0091984c->SetNumHumanPlayers(1);
    DAT_0091984c->SetIsMultiplayerSession(false);
    gDataPreLoadingThread->FUN_004cee7a(true, false);
    FUN_006622b2();
}

void EEUserInterface::FUN_00661aef()
{
    mThread->Post(kInterfaceSearchLobby, NULL, NULL, true);
}

void EEUserInterface::FUN_00661b04(S32 width, bool isWithInterface, bool isOfPostGame)
{
    EEScreenshot *screenshot = new EEScreenshot;
    screenshot->mDone = NULL;
    screenshot->mSurface = NULL;
    screenshot->mIsOfPostGame = isOfPostGame;
    screenshot->mWidth = width;
    mThread->Post(kInterfaceScreenshot, screenshot, (void *)isWithInterface, true);
}

void EEUserInterface::FUN_00661b3f()
{
    mThread->Post(kInterfaceClearMainForm, NULL, NULL, true);
}

void EEUserInterface::FUN_00661b54()
{
    mThread->Post(kInterfaceEpoch, NULL, NULL, true);
}

void EEUserInterface::FUN_00661b69(const EESMDialogMessage &message)
{
    mThread->Post(kInterfaceDialog, new EESMDialogMessage(message), NULL, true);
}

void EEUserInterface::FUN_00661b9e(U32 tab, U32 group)
{
    mThread->Post(kInterfaceEditorTab, (void *)tab, (void *)group, true);
}

void EEUserInterface::FUN_00661bb9()
{
    mThread->Post(kInterfaceTestScenario, NULL, NULL, true);
}

void EEUserInterface::FUN_00661bce(bool unknown)
{
    mThread->Post(kInterfaceBackToGame, (void *)unknown, NULL, true);
}

void EEUserInterface::FUN_00661be9()
{
    mThread->Post(kInterfaceLeaveGame, NULL, NULL, true);
}

void EEUserInterface::FUN_00661bfe(bool isCanceled)
{
    mThread->Post(kInterfaceLeaveLoading, NULL, (void *)isCanceled, true);
}

void EEUserInterface::FUN_00661c19()
{
    mThread->Post(kInterfaceLeaveForMenu, NULL, NULL, true);
}

S32 EEUserInterface::FUN_00661c2e(bool isTested)
{
    return mThread->Post(kInterfaceEditor, (void *)isTested, NULL, true);
}

void EEUserInterface::FUN_00661c49()
{
    mThread->Post(kInterfaceQuit, NULL, NULL, true);
}

void EEUserInterface::FUN_00661c5e(bool isPaused)
{
    mThread->Post(kInterfacePaused, (void *)isPaused, NULL, true);
}

void EEUserInterface::FUN_00661c79()
{
    mThread->Post(kInterfaceUnknown426, NULL, NULL, true);
}

void EEUserInterface::FUN_00661c8e()
{
    if (!gUIManager->mUnknown13c)
        mThread->Post(kInterfaceStartLoading, NULL, NULL, true);
    else
        mThread->Post(kInterfaceStartLoadingEditor, NULL, NULL, true);
}

void EEUserInterface::FUN_00661cb8(const FSFileSpec &file)
{
    mThread->Post(kInterfaceLoadGame, new FSFileSpec(file), NULL, true);
}

S32 EEUserInterface::FUN_00661cf8(UIEvent *event, UIEntity *entity)
{
    event->Reference();
    return mThread->Post(kInterfaceProcessEvent, event, entity, true);
}

void EEUserInterface::FUN_00661d17(const FSFileSpec &movie, UReferenceCounter *control)
{
    FSFileSpec *copy = new FSFileSpec(movie);
    if (control != NULL)
        control->Reference();
    mThread->Post(kInterfaceMovie, copy, control, true);
}

void EEUserInterface::FUN_00661d61(UReferenceCounter *control)
{
    if (control != NULL)
        control->Reference();
    mThread->Post(kInterfaceMovieEnded, control, NULL, true);
}

void EEUserInterface::FUN_00661d82()
{
    mThread->Post(kInterfaceUnknown432, NULL, NULL, true);
}

S32 EEUserInterface::FUN_00661d97(Class_0052198c *civilization, bool unknown)
{
    return mThread->Post(kInterfaceCivilization, civilization, (void *)unknown, true);
}

S32 EEUserInterface::FUN_00661db4(UIForm *form)
{
    return mThread->Post(kInterfacePopForm, form, NULL, true);
}

void EEUserInterface::FUN_00661dcd(UIForm *form)
{
    mThread->Post(kInterfacePushForm, form, NULL, true);
}

void EEUserInterface::FUN_00661de6(EEAQuickSaveLoad *action)
{
    action->Reference();
    mThread->Post(kInterfaceQuickSaveLoad, action, NULL, true);
}

void EEUserInterface::FUN_00661e03(UIForm *form, EEFormCallback *callback)
{
    mThread->Post(kInterfaceDeleteForm, form, callback, true);
}

void EEUserInterface::FUN_00661e1e()
{
    mThread->Post(kInterfaceRestartGame, NULL, NULL, true);
}

void EEUserInterface::FUN_00661e33()
{
    mThread->Post(kInterfaceStartGame, NULL, NULL, true);
}

S32 EEUserInterface::FUN_00661e48()
{
    return mThread->Post(kInterfaceOwnCivilization, NULL, NULL, true);
}

S32 EEUserInterface::FUN_00661e5d(UIForm *form)
{
    return mThread->Post(kInterfaceSwapForm, form, NULL, true);
}

void EEUserInterface::FUN_00661e76(U32 rasterizer, U32 screen)
{
    mThread->Post(kInterfaceSetRasterizer, (void *)rasterizer, (void *)screen, true);
}

S32 EEUserInterface::FUN_00661e91(const GEColor &color, const UWideString &name, const UWideString &text, U32 time,
                                  S32 kind)
{
    Class_005c2cc2 *line = new Class_005c2cc2;
    line->mName = name;
    line->mColor = color;
    line->mText = text;
    line->mTime = time;
    line->mKind = kind;
    return mThread->Post(kInterfaceChat, line, NULL, true);
}

void EEUserInterface::FUN_00661f01(const UWideString &first, const UWideString &second)
{
    UWideString *firstCopy = new UWideString;
    UWideString *secondCopy = new UWideString;
    *firstCopy = first;
    *secondCopy = second;
    mThread->Post(kInterfaceLobbyText, firstCopy, secondCopy, true);
}

S32 EEUserInterface::FUN_00661f79(const UWideString &text, S32)
{
    GEColor color(1.0f, 1.0f, 1.0f);
    UWideString name(" > ");

    return FUN_00661e91(color, name, text, DAT_00917bb0.GetField_10(25) * 3, 2);
}

void EEUserInterface::FUN_00661fd4()
{
    mThread->Post(kInterfaceRefillMainForm, NULL, NULL, true);
}

void EEUserInterface::FUN_00661fe9(U32 player, U32 option)
{
    mThread->Post(kInterfacePlayerOption, (void *)player, (void *)option, true);
}

void EEUserInterface::FUN_00662004()
{
    mThread->Post(kInterfaceGameOptions, NULL, NULL, true);
}

void EEUserInterface::FUN_00662019(unsigned short value, bool isLagging)
{
    mThread->Post(kInterfaceLagging, (void *)value, (void *)(isLagging == true), true);
}

void EEUserInterface::FUN_0066203d(U32 player, U32 percent)
{
    mThread->Post(kInterfacePlayerProgress, (void *)player, (void *)percent, true);
}

void EEUserInterface::FUN_00662058(U32 slot, U32 percent)
{
    mThread->Post(kInterfaceXferProgress, (void *)slot, (void *)percent, true);
}

void EEUserInterface::FUN_00662073()
{
    mThread->Post(kInterfaceUnknown438, NULL, NULL, true);
}

void EEUserInterface::FUN_00662088(U32 number)
{
    mThread->Post(kInterfaceSavedGroup, (void *)number, NULL, true);
}

void EEUserInterface::FUN_006620a1(PASSED share)
{
    if (share < 0.0f)
        share = 0.0f;
    else if (share > 1.0f)
        share = 1.0f;

    U32 percent = (U32)(share * 100.0f);
    // the others hear of every 20
    if (DAT_00943328 / 20 < percent / 20 && DAT_0091984c != NULL && DAT_0091984c->GetNumHumanPlayers() > 1)
        DAT_0091984c->ProcessLocalUserInput(new EEMLoadPercent(mPlayer, percent), 0xff);
    DAT_00943328 = percent;
    mThread->Post(kInterfaceLoadProgress, (void *)percent, NULL, true);
}

void EEUserInterface::FUN_0066214c(S32 string)
{
    mThread->Post(kInterfaceLoadText, (void *)string, NULL, true);
}

void EEUserInterface::FUN_00662165()
{
    if (this != NULL && !mIsSelectionPosted) {
        mThread->Post(kInterfaceSelection, NULL, NULL, true);
        mIsSelectionPosted = true;
    }
}

void EEUserInterface::FUN_0066218b(U32 value, bool isLagging)
{
    UWideString text;

    gUIManager->LockUIForCopyData();
    UIForm *form = gUIManager->GetFormByID(0xb);
    if (gUIManager->GetCurrentForm() == form) {
        if (isLagging) {
            gResource->GetString(30606, text);
            gUserInterfaceThread->FUN_00661f79(text, 0);
        }
    } else {
        form = gUIManager->GetFormByID(0x1a);
        if (gUIManager->GetCurrentForm() == form) {
            UIBlinkingButton *button = (UIBlinkingButton *)gUIManager->GetCurrentForm()->GetControl(0x111);
            if (value == 0)
                button->SetDisplayMode(0);
            else {
                button->SetDisplayMode(1);
                button->SetIsBlinking(true);
            }
        }
    }
    gUIManager->UnlockUIForCopyData();
}

S32 EEUserInterface::FUN_0066226d()
{
    S32 result = keseOK;

    if (FUN_0065ff35(mUndo, mUndoLock) > 0) {
        EEAction *action = FUN_006608a8(mUndo, mUndoLock);
        action->FUN_0056278e();
        FUN_0066190a(mRedo, mRedoLock, action);
    } else
        result = 7;
    return result;
}

void EEUserInterface::FUN_006622b2()
{
    gGraphicsThread->FUN_005104e3();
    while (gGraphicsThread->IsPaused())
        Sleep(1);
}

LRESULT CALLBACK FUN_006622dd(HWND window, UINT message, WPARAM first, LPARAM second)
{
    static float DAT_009432f0 = gSoundManager != NULL ? gSoundManager->GetMasterVolume() : 0.0f;
    static float DAT_009432ec = DAT_00919844 != NULL ? DAT_00919844->GetVolume() : 0.0f;

    // while the lobby's window shows, it gets everything
    if (FUN_0067e7cc() && message != WM_SIZE)
        return DefWindowProc(window, message, first, second);
    switch (message) {
    case WM_ACTIVATE:
        if (LOWORD(first) != WA_INACTIVE) {
            WINDOWPLACEMENT placement;
            memset(&placement, 0, sizeof(placement));
            placement.length = sizeof(placement);
            GetWindowPlacement(window, &placement);
            if (placement.showCmd != SW_SHOWMINIMIZED) {
                if (gISKeyboard != NULL)
                    gISKeyboard->Resume();
                if (gISMouse != NULL)
                    gISMouse->Resume();
                if (DAT_009197a4 != NULL && gMouse != NULL) {
                    gMouse->mPosition = GE2DPoint((KEPT)(DAT_009197a4->GetWidth() / 2),
                                                  (KEPT)(DAT_009197a4->GetHeight() / 2));
                    gMouse->FUN_00510dad();
                }
                if (gMousePointerThread != NULL)
                    gMousePointerThread->mThread->Post(kMousePointerShow, NULL, NULL, true);
            }
        }
        return 0;

    case WM_SIZE:
        if (first == SIZE_MINIMIZED) {
            if (!DAT_0094332c) {
                if (DAT_00919844 != NULL) {
                    DAT_009432ec = DAT_00919844->GetVolume();
                    DAT_00919844->SetVolume(0.0f);
                }
                if (gSoundManager != NULL) {
                    DAT_009432f0 = gSoundManager->GetMasterVolume();
                    gSoundManager->SetMasterVolume(0.0f);
                }
                DAT_0094332c = true;
            }
        } else if (first == SIZE_RESTORED) {
            if (DAT_0094332c == true) {
                if (DAT_00919844 != NULL)
                    DAT_00919844->SetVolume(DAT_009432ec);
                if (gSoundManager != NULL)
                    gSoundManager->SetMasterVolume(DAT_009432f0);
                DAT_0094332c = false;
            }
        }
        return 0;

    case WM_MOVE:
        RedrawWindow(GetDesktopWindow(), NULL, NULL,
                     RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_UPDATENOW | RDW_FRAME);
        return DefWindowProc(window, message, first, second);

    case WM_CREATE: {
        HIMC context = ImmGetContext(window);
        if (context != NULL) {
            ImmSetOpenStatus(context, TRUE);
            ImmReleaseContext(window, context);
        }
        return DefWindowProc(window, message, first, second);
    }

    case WM_DESTROY:
    case WM_CLOSE:
        if (FUN_0067e7c6())
            FUN_0067c58f();
        PostQuitMessage(0);
        return 0;

    case WM_CHAR:
        // not what is typed with Ctrl, but with Ctrl and Alt: AltGr
        if (!DAT_0094332d || DAT_0094332e == true) {
            char character = (char)first;
            if (character != '\t' && character != '\x1b' && character != '\b' && character != '\r')
                gUIManager->UpdateTranslatedKey((char *)&first, (short)second);
        }
        return 0;

    case WM_KEYUP:
        if (DAT_0094332d == true)
            DAT_0094332d = first != VK_CONTROL;
        if (DAT_0094332e == true)
            DAT_0094332e = first != VK_MENU;
        return DefWindowProc(window, message, first, second);

    case WM_KEYDOWN:
        if (!DAT_0094332d)
            DAT_0094332d = first == VK_CONTROL;
        if (!DAT_0094332e)
            DAT_0094332e = first == VK_MENU;
        return DefWindowProc(window, message, first, second);

    case WM_SETCURSOR:
        SetCursor(NULL);
        return 0;

    case WM_ACTIVATEAPP:
        if (first == FALSE) {
            if (gUserInterfaceThread != NULL && !gUserInterfaceThread->mIsQuitting)
                CloseWindow(window);
            if (gISKeyboard != NULL)
                gISKeyboard->Suspend();
            if (gISMouse != NULL)
                gISMouse->Suspend();
            if (DAT_009197a4 != NULL && gMouse != NULL) {
                gMouse->mPosition = GE2DPoint((KEPT)(DAT_009197a4->GetWidth() / 2),
                                              (KEPT)(DAT_009197a4->GetHeight() / 2));
                gMouse->FUN_00510dad();
            }
            if (gMousePointerThread != NULL) {
                gMousePointerThread->mThread->Post(kMousePointerHide, NULL, NULL, true);
                while (gMousePointerThread->mIsShown)
                    Sleep(1);
            }
        } else {
            if (gISKeyboard != NULL)
                gISKeyboard->Resume();
            if (gISMouse != NULL)
                gISMouse->Resume();
            if (DAT_009197a4 != NULL && gMouse != NULL) {
                gMouse->mPosition = GE2DPoint((KEPT)(DAT_009197a4->GetWidth() / 2),
                                              (KEPT)(DAT_009197a4->GetHeight() / 2));
                gMouse->FUN_00510dad();
            }
            if (gMousePointerThread != NULL)
                gMousePointerThread->mThread->Post(kMousePointerShow, NULL, NULL, true);
        }
        return 0;

    case WM_PAINT:
        return 0;

    case WM_ERASEBKGND:
        return 0;

    case WM_IME_STARTCOMPOSITION:
        gUserInterfaceThread->FUN_00661976(window);
        return 0;

    case WM_IME_CONTROL:
        return DefWindowProc(window, message, first, second);

    case WM_IME_NOTIFY:
        switch (first) {
        case IMN_CLOSECANDIDATE:
            gUserInterfaceThread->FUN_0065f6ad();
            return 0;
        case IMN_CHANGECANDIDATE:
            gUserInterfaceThread->FUN_006609f6(window);
            return 0;
        case IMN_OPENSTATUSWINDOW:
            return DefWindowProc(window, message, first, second);
        case IMN_CLOSESTATUSWINDOW:
            return DefWindowProc(window, message, first, second);
        case IMN_OPENCANDIDATE:
            gUIManager->LockUIForCopyData();
            gUserInterfaceThread->FUN_00661946();
            gUserInterfaceThread->FUN_006609f6(window);
            gUIManager->UnlockUIForCopyData();
            return 0;
        case IMN_SETOPENSTATUS:
            return 0;
        case IMN_GUIDELINE:
            return DefWindowProc(window, message, first, second);
        case IMN_SETSENTENCEMODE:
            return DefWindowProc(window, message, first, second);
        case IMN_SETCONVERSIONMODE:
            return DefWindowProc(window, message, first, second);
        default:
            return DefWindowProc(window, message, first, second);
        }

    case WM_IME_SETCONTEXT:
        return DefWindowProc(window, message, first, second);

    case WM_SYSCOMMAND:
        if (first == SC_SCREENSAVE || first == SC_MONITORPOWER)
            return 0;
        return DefWindowProc(window, message, first, second);

    case WM_IME_COMPOSITION:
        if (second & GCS_RESULTSTR)
            gUserInterfaceThread->FUN_00660b90(window);
        else if (second & (GCS_COMPSTR | GCS_CURSORPOS))
            gUserInterfaceThread->FUN_00660a89(window);
        return 0;

    case WM_IME_ENDCOMPOSITION:
        gUserInterfaceThread->FUN_0065f6c2();
        return 0;

    case 0x434:
        if (DAT_00919850 != NULL)
            DAT_00919850->FUN_004ca114();
        return 0;

    case 0x433:
        PostMessage(DAT_009197a4->GetOSRepresentation(), 0x434, 0, 0);
        if (DAT_00919850 != NULL)
            DAT_00919850->FUN_004ca0ff(0);
        return 0;

    case MM_MCINOTIFY:
        SECD::Notify(first, second);
        return 0;

    case WM_IME_CHAR:
        return 0;

    case WM_IME_COMPOSITIONFULL:
        return DefWindowProc(window, message, first, second);

    case WM_IME_SELECT:
        return DefWindowProc(window, message, first, second);

    default:
        return DefWindowProc(window, message, first, second);
    }
}

void EEUserInterface::FUN_006629cb(S32 string)
{
    UWideString text;

    gUIManager->LockUIForCopyData();
    if (gUIManager != NULL) {
        UIForm *form = gUIManager->GetFormByID(0x17);
        if (gUIManager->GetCurrentForm() == form) {
            gResource->GetString(string, text);
            UITextLabel *label = (UITextLabel *)gUIManager->GetFormByID(0x17)->GetControl(3);
            label->SetText(text);
        }
    }
    gUIManager->UnlockUIForCopyData();
}

static bool FUN_0066338a(const UWideString &text, U32 *string);

void FUN_00662f26(const UWideString &text, UWideString &result)
{
    U32 string = 0;

    if (!FUN_0066338a(text, &string) || gResource->GetString(string, result) != 0)
        result = text;
}

// In a campaign the sound and the picture are the campaign's
void FUN_00662f64()
{
    const U32 kFormScenarioIntro = 19;          // (our names)
    const U32 kFormOptions = 28;
    EESMMediaStrings media;
    UIForm *introduction = gUIManager->GetFormByID(kFormScenarioIntro);

    if (DAT_0091984c->IsServer() && DAT_0091984c->GetNumberOfCTsProcessedInPhysics() > 0
        && !DAT_0091984c->GetIsMultiplayerSession() && introduction != NULL) {
        EEUISCIFormManager *manager = EEUISCIFormManager::FUN_005d6904();

        if (EEWorld::DAT_00918300.mScenarioManager != NULL) {
            media = EEWorld::DAT_00918300.mScenarioManager->mMedia;
            if (EEWorld::DAT_00918300.mOptions.mField_380.GetLength() > 0
                && EEWorld::DAT_00918300.mOptions.mField_3fc > 0) {
                media.mUnknown50 = DAT_00913ab8 + media.mUnknown50;
                media.mPicture = DAT_00913ab8 + media.mPicture;
            }
            manager->mMedia = media;
        }
        if (manager->FUN_005d6cc1()) {
            manager->mIsInGame = true;
            manager->mIsLoadedDirectly = false;
            dynamic_cast<EEServer *>(DAT_0091984c)->PauseGame();

            UIForm *options = gUIManager->GetFormByID(kFormOptions);

            if (gUIManager->GetCurrentForm() == options)
                gUserInterfaceThread->FUN_00661e5d(gUIManager->GetFormByID(kFormScenarioIntro));
            else
                gUserInterfaceThread->FUN_00661dcd(gUIManager->GetFormByID(kFormScenarioIntro));
            gUserInterfaceThread->FUN_00661c5e(true);
        }
    }
}

void FUN_00663100(const GE2DPoint &mouse, EEUnit *unit)
{
    GE3DPoint place;
    RTSTile *tile;

    FUN_0066326e(mouse, tile, place, true);
    FUN_00663138(place, unit);
}

void FUN_00663138(const GE3DPoint &place, EEUnit *unit)
{
    const U32 kEffectPlace = 0xd1;              // (our names)
    const U32 kEffectUnit = 0xd3;
    GE3DPoint location = place;
    EEGraphicEffect *effect;
    U32 id;

    if (unit == NULL) {
        effect = EEGraphicEffect::FUN_00404c83(kEffectPlace);
        location.SetZ(EEWorld::DAT_00918300.GetMap()->GetMeshZ(place.GetX(), place.GetY()));
    } else {
        effect = EEGraphicEffect::FUN_00404c83(kEffectUnit);
        if (unit->mLink != NULL)
            unit->mComplexUnit->FUN_00616b0c(location);
        else
            unit->FUN_00616b0c(location);
    }
    EEWorld::DAT_00918300.GetEffects()->FUN_004fb6d4(unit, location, effect, &id, 0);

    EEEffect *made = EEWorld::DAT_00918300.GetEffects()->FUN_004fbe3e(id);
    U32 player = EEWorld::DAT_00918300.GetOwnPlayer()->mPlayerNumber;

    made->mIsSaved = false;
    made->mIsForPlayer = true;
    made->mPlayer = player;
}

bool FUN_006631f5(EEComplexUnit *&unit)
{
    EEGroup *selected = EEWorld::DAT_00918300.GetOwnPlayer()->mPredictedSelection;
    bool result = false;

    if (selected->FUN_0055d82a() != 0) {
        unit = selected->FUN_0055d81b(0);
        result = true;
    }
    return result;
}

bool FUN_0066322b(const GE2DPoint &mouse, RTSTile *&tile, S32 &x, S32 &y, bool waterToo)
{
    tile = EEWorld::DAT_00918300.GetMap()->FUN_00512344(mouse, (U32 &)x, (U32 &)y, waterToo);
    if (tile != NULL)
        return true;
    tile = EEWorld::DAT_00918300.GetMap()->FUN_00511f4d(mouse, x, y);
    return false;
}

bool FUN_0066326e(const GE2DPoint &mouse, RTSTile *&tile, GE3DPoint &location, bool waterToo)
{
    S32 x;
    S32 y;

    tile = EEWorld::DAT_00918300.GetMap()->FUN_0051237d(mouse, location, waterToo);
    if (tile != NULL)
        return true;
    tile = EEWorld::DAT_00918300.GetMap()->FUN_00511f4d(mouse, x, y);
    location.SetX(x + 0.5f);
    location.SetY(y + 0.5f);
    location.SetZ(EEWorld::DAT_00918300.GetMap()->GetMeshZ(location.GetX(), location.GetY()));
    return false;
}

// Without the interface it's as wide as the keys say
void FUN_006632e9()
{
    U32 keys = gISKeyboard->GetModifierState();
    bool isInGame = false;

    if (dynamic_cast<EEUIFMainGame *>(gUIManager->GetCurrentForm()) != NULL
        || dynamic_cast<EEUIFScenarioEditor *>(gUIManager->GetCurrentForm()) != NULL)
        isInGame = true;
    if (keys == kISAlt && isInGame)
        gUserInterfaceThread->FUN_00661b04(4096, false, false);
    else if (keys == kISControl && isInGame)
        gUserInterfaceThread->FUN_00661b04(1024, false, false);
    else if (keys == kISShift && isInGame)
        gUserInterfaceThread->FUN_00661b04(-1, false, false);
    else
        gUserInterfaceThread->FUN_00661b04(-1, true, false);
}

// The text is a number between two "::", of a string of the game's. False if it isn't
static bool FUN_0066338a(const UWideString &text, U32 *string)
{
    std::vector<UWideString> parts;
    UWideString number;
    bool isNumber = false;
    bool hasParts = text.Tokenize("::", parts);

    if (hasParts && parts.size() == 2) {
        number = parts[0];
        if (sscanf(number, "%u", string) == 1)
            isNumber = true;
    }
    return isNumber;
}

void FUN_00663432()
{
    if (DAT_0091984c->IsClient() == true) {
        EEClient *client = (EEClient *)DAT_0091984c;

        if (client->GetConnection() != NULL) {
            if (client->mUnknownf8)
                client->DrawDebugInfo((unsigned char)EEWorld::DAT_00918300.mOwnPlayer, 0, false, true);
            else
                DAT_0091984c->ProcessLocalUserInput(new NEMClientDisconnectionNotification(true), kNESlotAll);
        }
    } else {
        unsigned char state = ((EEServer *)DAT_0091984c)->GetGameState();

        if (state == kGameWaiting || state == kGameRunning || state == kGamePaused) {
            EEAction *action = new EEARemovePlayer(kNESlotServer, false, true);

            gUserInterfaceThread->FUN_0066192f(action);
            action->Dereference();
        }
    }
}
