// The events of the forms that save and load games and scenarios: in a game and in the scenario editor (EEUIESLE*,
// EEUIESL*), from the menu for a single player (EEUIESPLE*, EEUIESPL*), and the list of scenarios (EEUIESCLE*,
// EEUIESCL*). The original has them in "UI Events\", but the files' names aren't known.
#include "../common/Spend.h"
#include "../lle/ErrorSystem.h"
#include "../lle/FSFileSpec.h"
#include "../lle/FSPath.h"
#include "../lle/FileSystem.h"
#include "../lle/NESynchronousServer.h"
#include "../lle/TMTimer.h"
#include "../lle/TSLocks.h"
#include "../lle/UIEditBox.h"
#include "../lle/UIFileListBox.h"
#include "../lle/UIForm.h"
#include "../lle/UResourceFile.h"
#include "Class_0052aa81.h"
#include "EEASaveGame.h"
#include "EEGameOptions.h"
#include "EEGameState.h"
#include "EEMessages.h"
#include "EEPSaveGameHeader.h"
#include "EEServer.h"
#include "EEUIESLLoadScreen.h"
#include "EEUIESLSaveScreen.h"
#include "EEUIEvents.h"
#include "EEUIManager.h"
#include "EEUISCIFormManager.h"
#include "EEUserInterface.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "SavedGames.h"

// The forms, their controls, and the texts (our names)
const U32 kFormSave = 3;
const U32 kFormLoad = 4;
const U32 kFormLoadGame = 13;
const U32 kFormScenarioIntro = 19;
const U32 kFormLoadScenario = 20;
const U32 kFormOptions = 28;
const U32 kFileList = 4;                        // of the forms 3, 4 and 13
const U32 kFileName = 5;                        // of form 3
const U32 kScenarioList = 3;                    // of form 20
const S32 kStringBadFile = 0x1bf1;
const S32 kStringDelete = 0x271d;
const S32 kStringNoName = 0x271f;
const S32 kStringOverwrite = 0x2743;
const U32 kExtensionLength = 5;                 // of ".xxxx"

static bool DAT_0094138c;                       // it was told to save already: another press does nothing

UIForm *DAT_00941394;

// --- in a game and in the scenario editor ----------------------------------------------

S32 EEUIESLEActivateForm::ProcessEvent(UIForm *, UIEntity *)
{
    DAT_0094138c = false;
    return 0;
}

static void FUN_005d5f2c(UPTR event)
{
    ((UIFileListBox *)((EEUIESLEDeleteFile *)event)->mList)->DeleteSelectedFile();
}

S32 EEUIESLEDeleteFile::ProcessEvent(UIForm *, UIEntity *)
{
    UWideString text;

    gResource->GetString(kStringDelete, text);
    gUIManager->FUN_0065c6e5(text, 1, (UPTR)this, FUN_005d5f2c, NULL);
    return 0;
}

S32 EEUIESLELoadFile::ProcessEvent(UIForm *form, UIEntity *)
{
    UString name;
    UString fileName;
    FSFileSpec *file = NULL;
    UIFileListBox *list = (UIFileListBox *)form->GetControl(kFileList);
    U32 index;

    if (list->GetCurrentSelection(index) == keseOK) {
        name = list->GetData(index);
        fileName = name + mExtension;
        if (FUN_005408fc(fileName, mDirectory, file) == keseOK) {
            gUserInterfaceThread->FUN_00661cb8(*file);
            delete file;
            if (!EEWorld::DAT_00918300.mUnknownb97 && gUIManager->mUnknown13c == true)
                DAT_00918ea8.mValues.mLastScenarioFile = name;
            else
                DAT_00918ea8.mValues.mLastGameFile = name;
        }
    }
    return 0;
}

static void FUN_005d6083(UPTR action)
{
    gUserInterfaceThread->FUN_0066192f((EEAction *)action);
    ((EEAction *)action)->Dereference();
    DAT_0094138c = true;
}

static void FUN_005d60a4(UPTR object)
{
    ((UReferenceCounter *)object)->Dereference();
}

static void FUN_005d60ae(UPTR message)
{
    ((NESynchronousServer *)DAT_0091984c)->SendToAllAndWait((NEMessage *)message, 15000, 12);
    DAT_0094138c = true;
}

// A game is saved by all who play it, a scenario by this machine alone
S32 EEUIESLESaveFile::ProcessEvent(UIForm *form, UIEntity *)
{
    UWideString text;
    FSFileSpec file;
    UString fileName;
    UString name;

    if (!DAT_0094138c) {
        name = ((UIEditBox *)form->GetControl(kFileName))->GetLine(0);
        if (name.GetLength() > 0) {
            if (gUIManager->mUnknown13c != true && EEWorld::DAT_00918300.mUnknownb97) {
                DAT_00918ea8.mValues.mLastGameFile = name;
                if (DAT_0091984c->IsServer() && DAT_0091984c->GetNumberOfCTsProcessedInPhysics() > 0) {
                    fileName = mDirectory + name + mExtension;

                    NEMessage *message = new EEMLoadOrSaveGame(UWideString(fileName), TMGetTime(), false, false,
                                                              DAT_0091984c->GetNumberOfCTsProcessedInPhysics(), false);

                    file.SetFile(name + mExtension);
                    file.SetDirectory(gStartupDirectory + "data\\" + "Saved Games\\");
                    if (file.Open(1) == keseOK) {
                        file.Close();
                        gResource->GetString(kStringOverwrite, text);
                        gUIManager->FUN_0065c6e5(text, 1, (UPTR)message, FUN_005d60ae, FUN_005d60a4);
                    } else
                        FUN_005d60ae((UPTR)message);
                }
            } else {
                fileName = name + mExtension;
                DAT_00918ea8.mValues.mLastScenarioFile = name;

                EEAction *action = new EEASaveGame(fileName, true, mDirectory);

                file.SetFile(fileName);
                file.SetDirectory(gStartupDirectory + mDirectory);
                if (file.Open(1) == keseOK) {
                    file.Close();
                    gResource->GetString(kStringOverwrite, text);
                    gUIManager->FUN_0065c6e5(text, 1, (UPTR)action, FUN_005d6083, FUN_005d60a4);
                } else
                    FUN_005d6083((UPTR)action);
            }
        } else {
            gResource->GetString(kStringNoName, text);
            gUIManager->FUN_0065c6a9(text, 1, 0, NULL, true);
        }
    }
    SPEND(8, EEWorld::DAT_00918300.mUnknown9c0.size());
    return 0;
}

S32 EEUIESLLoadScreen::ProcessEvent(UIForm *, UIEntity *)
{
    FSFileSpec directory;
    FSPath *path = new FSPath;
    UWideString last;
    UString volume(gStartupVolume);
    UString startDirectory(gStartupDirectory);
    UIForm *form = gUIManager->GetFormByID(kFormLoad);
    U32 index = 0;

    if (!DAT_0091984c->GetIsMultiplayerSession()) {
        if (!DAT_0091986c && gUIManager->GetCurrentForm() == gUIManager->GetFormByID(kFormOptions))
            gUIManager->Pop();
        gUIManager->SwapForm(form);

        EEServer *server = dynamic_cast<EEServer *>(DAT_0091984c);

        if (server != NULL && !server->GetIsGamePaused()) {
            server->PauseGame();
            gUserInterfaceThread->FUN_00661c5e(true);
        }

        UIFileListBox *list = (UIFileListBox *)form->GetControl(kFileList);

        list->AddValidExtension(mExtension);
        directory.SetVolume(gStartupVolume);
        directory.SetDirectory(gStartupDirectory + mDirectory);
        path->AddDirectory(directory, true);
        list->SetSearchPaths(path);
        list->CreateEntries(1);
        last = gUIManager->mUnknown13c ? DAT_00918ea8.mValues.mLastScenarioFile : DAT_00918ea8.mValues.mLastGameFile;
        if (list->FindString(last, index) == true) {
            list->ChangeSelectionIndex(index, true, false);
            list->SetStartingDisplayLine(index);
        }
    }
    path->Dereference();
    return 0;
}

S32 EEUIESLSaveScreen::ProcessEvent(UIForm *, UIEntity *)
{
    UWideString last;
    FSFileSpec directory;
    FSPath *path = new FSPath;
    UIForm *form = gUIManager->GetFormByID(kFormSave);
    U32 index = 0;

    if (!DAT_0091986c && gUIManager->GetCurrentForm() == gUIManager->GetFormByID(kFormOptions))
        gUIManager->SwapForm(form);
    else
        gUIManager->Push(form);

    EEServer *server = dynamic_cast<EEServer *>(DAT_0091984c);

    if (!server->GetIsGamePaused()) {
        server->PauseGame();
        gUserInterfaceThread->FUN_00661c5e(true);
    }

    UIFileListBox *list = (UIFileListBox *)form->GetControl(kFileList);

    list->AddValidExtension(mExtension);
    directory.SetVolume(gStartupVolume);
    directory.SetDirectory(gStartupDirectory + mDirectory);
    path->AddDirectory(directory, true);
    list->SetSearchPaths(path);
    list->CreateEntries(1);
    last = gUIManager->mUnknown13c ? DAT_00918ea8.mValues.mLastScenarioFile : DAT_00918ea8.mValues.mLastGameFile;
    if (list->FindString(last, index) == true) {
        list->ChangeSelectionIndex(index, true, false);
        list->SetStartingDisplayLine(index);
    }
    DAT_0094138c = false;
    path->Dereference();
    return 0;
}

S32 EEUIESLDisplayNewFile::ProcessEvent(UIForm *, UIEntity *)
{
    UIForm *form = gUIManager->GetFormByID(kFormSave);
    UIFileListBox *list = (UIFileListBox *)form->GetControl(kFileList);
    UIEditBox *name = (UIEditBox *)form->GetControl(kFileName);
    U32 index;

    if (list->GetCurrentSelection(index) == keseOK)
        name->SetText(list->GetData(index));
    return 0;
}

// --- the list of scenarios -------------------------------------------------------------

S32 EEUIESCLLoadScreen::ProcessEvent(UIForm *, UIEntity *)
{
    FSFileSpec directory;
    FSPath *path = new FSPath;
    UWideString last;
    UString volume(gStartupVolume);
    UString startDirectory(gStartupDirectory);
    UIForm *form = gUIManager->GetFormByID(kFormLoadScenario);
    U32 index = 0;
    UIFileListBox *list = (UIFileListBox *)form->GetControl(kScenarioList);

    if (list != NULL) {
        list->AddValidExtension(mExtension);
        directory.SetVolume(gStartupVolume);
        directory.SetDirectory(gStartupDirectory + mDirectory);
        path->AddDirectory(directory, true);
        list->SetSearchPaths(path);
        list->CreateEntries(1);
        last = DAT_00918ea8.mValues.mLastScenarioFile;
        if (list->FindString(last, index) == true) {
            list->ChangeSelectionIndex(index, true, false);
            list->SetStartingDisplayLine(index);
        }
    }
    path->Dereference();
    return 0;
}

// The scenario's introduction comes first
S32 EEUIESCLELoadFile::ProcessEvent(UIForm *form, UIEntity *)
{
    EEPSaveGameHeader header;
    UWideString text;
    UWideString unused;
    UString name;
    UString fileName;
    FSFileSpec *file = NULL;
    UIFileListBox *list = (UIFileListBox *)form->GetControl(kScenarioList);
    UIForm *introduction = form->GetManager()->GetFormByID(kFormScenarioIntro);
    U32 index;

    if (list->GetCurrentSelection(index) == keseOK) {
        name = list->GetData(index);
        fileName = name + mExtension;
        if (FUN_005408fc(fileName, mDirectory, file) == keseOK) {
            header.mMajor = EEPSaveGameHeader::DAT_0082c90c;
            header.mMinor = EEPSaveGameHeader::DAT_0082c910;
            if (header.FUN_0053f60a(file) == keseOK) {
                EEUISCIFormManager *manager = EEUISCIFormManager::FUN_005d6904();

                manager->mMedia = header.mMedia;
                manager->FUN_005c22a0(file);
                manager->mIsCampaign = false;
                DAT_00918ea8.mValues.mLastScenarioFile = file->GetFile().GetIndexedSubstring(0, file->GetFile().GetLength() - kExtensionLength);
                gUserInterfaceThread->FUN_00661e5d(introduction);
            } else {
                gResource->GetString(kStringBadFile, text);
                gUIManager->FUN_0065c6a9(text, 1, 0, NULL, true);
                delete file;
            }
        } else {
            gResource->GetString(kStringBadFile, text);
            gUIManager->FUN_0065c6a9(text, 1, 0, NULL, true);
        }
    }
    SPEND(8, EEWorld::DAT_00918300.mUnknown9c0.size());
    return 0;
}

S32 EEUIESCLECancel::ProcessEvent(UIForm *, UIEntity *)
{
#ifdef PORT
    EEUISCIFormManager::FUN_005d6904()->mIsLoadedDirectly = false;      // the list from a game's menu sets it
#endif
    if (DAT_00941394 != NULL)
        gUserInterfaceThread->FUN_00661e5d(DAT_00941394);
    else
        gUIManager->Pop();
    return 0;
}

S32 EEUIESCLEOpen::ProcessEvent(UIForm *, UIEntity *)
{
    UString extension;
    UString directory;

    extension = DAT_00919718;
    directory = UString("data\\") + UString("Scenarios\\");

    UIEvent *event = new EEUIESCLLoadScreen(extension, directory);

    gUserInterfaceThread->FUN_00661cf8(event, NULL);
    event->Dereference();
    return 0;
}

// --- the saved games, from the menu for a single player --------------------------------

S32 EEUIESPLLoadScreen::ProcessEvent(UIForm *, UIEntity *)
{
    FSFileSpec directory;
    FSPath *path = new FSPath;
    UWideString last;
    UString volume(gStartupVolume);
    UString startDirectory(gStartupDirectory);
    UIForm *form = gUIManager->GetFormByID(kFormLoadGame);
    U32 index = 0;
    UIFileListBox *list = (UIFileListBox *)form->GetControl(kFileList);

    if (list != NULL) {
        list->AddValidExtension(mExtension);
        directory.SetVolume(gStartupVolume);
        directory.SetDirectory(gStartupDirectory + mDirectory);
        path->AddDirectory(directory, true);
        list->SetSearchPaths(path);
        list->CreateEntries(1);
        last = gUIManager->mUnknown13c ? DAT_00918ea8.mValues.mLastScenarioFile : DAT_00918ea8.mValues.mLastGameFile;
        if (list->FindString(last, index) == true) {
            list->ChangeSelectionIndex(index, true, false);
            list->SetStartingDisplayLine(index);
        }
    }
    path->Dereference();
    return 0;
}

S32 EEUIESPLELoadFile::ProcessEvent(UIForm *form, UIEntity *)
{
    UWideString error;
    UString name;
    UString fileName;
    FSFileSpec *file = NULL;
    UIFileListBox *list = (UIFileListBox *)form->GetControl(kFileList);
    U32 index;

    if (list->GetCurrentSelection(index) == keseOK) {
        name = list->GetData(index);
        fileName = name + mExtension;
        SPEND(4, EEWorld::DAT_00918300.mUnknown9c0.size());
        if (FUN_005408fc(fileName, mDirectory, file) == keseOK && file->Open(1) == keseOK) {
            if (FUN_0054139e(file, error)) {
                EEWorld::DAT_00918300.mUnknown51c.mLock->WriteLock();
                EEWorld::DAT_00918300.mUnknown51c.FUN_00524ed6();
                EEWorld::DAT_00918300.mUnknown51c.mGameType = 2;
                EEWorld::DAT_00918300.mUnknown51c.SetMapType(file->GetFile());
                EEWorld::DAT_00918300.mUnknown51c.mLock->WriteUnlock();
                DAT_00918ea8.mValues.mLastGameFile = file->GetFile().GetIndexedSubstring(0, file->GetFile().GetLength() - kExtensionLength);
                SPEND(4, EEWorld::DAT_00918300.mUnknown9c0.size());
                delete file;
                DAT_00917588.mOptions.mField_408 = false;
                delete DAT_0091984c;
                DAT_0091984c = new EEServer(UWideString("EEName"), DAT_00918ea8.GetNetworkAdapter(), 0, 0, true, true);
                ((EEServer *)DAT_0091984c)->StartThreads();
                ((EEServer *)DAT_0091984c)->mNumStartLoadingResponses = 0;
                DAT_00917588.mOptions.mGameType = 2;
                ((EEServer *)DAT_0091984c)->StopPing();
                ((EEServer *)DAT_0091984c)->mLoadingState = 1;
                DAT_0091984c->ProcessLocalUserInput(new EEMStartLoading(1, TMGetTime()), kNESlotAll);
                SPEND(2, EEWorld::DAT_00918300.mUnknown9c0.size());
            } else
                gUIManager->FUN_0065c6a9(error, 1, 0, NULL, true);
        }
#ifdef PORT
        else {
            gResource->GetString(0x1bf0, error);
            gUIManager->FUN_0065c6a9(error, 1, 0, NULL, true);
        }
#endif
    }
    return 0;
}

S32 EEUIESPLECancel::ProcessEvent(UIForm *form, UIEntity *)
{
    form->GetManager()->Pop();
    return 0;
}

S32 EEUIESPLEOpen::ProcessEvent(UIForm *, UIEntity *)
{
    UString extension;
    UString directory;

    extension = DAT_00919728;
    directory = UString("data\\") + UString("Saved Games\\");

    UIEvent *event = new EEUIESPLLoadScreen(extension, directory);

    gUserInterfaceThread->FUN_00661cf8(event, NULL);
    event->Dereference();
    return 0;
}

S32 EEUIESLECancelSave::ProcessEvent(UIForm *, UIEntity *)
{
    gUserInterfaceThread->FUN_00661db4(NULL);
    return 0;
}
