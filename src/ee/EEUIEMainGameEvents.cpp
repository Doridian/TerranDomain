// EEUIEMainGameEvents: what the hot keys and the buttons of a game do. "UI Events\EEUIEMainGameEvents.cpp".
#include "EEUIEMainGameEvents.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FileSystem.h"
#include "../lle/FSFileSpec.h"
#include "../lle/NEProtocol.h"
#include "../lle/NESynchronousCommunications.h"
#include "../lle/NESynchronousServer.h"
#include "../lle/TMTimer.h"
#include "../lle/TSLocks.h"
#include "../lle/TSThread.h"
#include "../lle/UIBackground.h"
#include "../lle/UIButton.h"
#include "../lle/UIEntityGroup.h"
#include "../lle/UResourceFile.h"
#include "../lle/UWideString.h"
#include "Class_0052aa81.h"
#include "EEAUserPauseGame.h"
#include "EEComplexUnit.h"
#include "EEMessages.h"
#include "EEMouse.h"
#include "EEPhysics.h"
#include "EEPlayer.h"
#include "EESelectedGroup.h"
#include "EEUIEMGPauseGame.h"
#include "EEUIEvents.h"
#include "EEUIFMGMainGroup.h"
#include "EEUIFMGStatusButton.h"
#include "EEUIFMainGame.h"
#include "EEUIManager.h"
#include "EEUnitClass.h"
#include "EEUserInterface.h"
#include "EEWorld.h"
#include "EEWorldTable.h"
#include "EmpireEarth.h"
#include "SavedGames.h"
#include "UnitFunctions.h"

// The form's controls, the forms, and the texts (our names)
const U32 kOrderButtons = 78;                   // nine
const U32 kOrderButtonCount = 9;
const U32 kCancelButton = 244;
const U32 kBehaviorGroup = 9;
const U32 kBehaviorBackground = 0x97;
const U32 kStatisticsGroup = 2;
const U32 kFormChat = 18;
const U32 kFormDiplomacy = 27;
const U32 kFormOptions = 28;
const U32 kFormPreviousMessages = 29;
const U32 kTimedTemple = 66;                    // the class whose orders wait for a time
const U32 kStatisticHotKeys = 20;
const S32 kStringPerspective = 0x21a7;          // three, by the camera's mode
const S32 kStringHiddenUnits = 0x21aa;          // three
const S32 kStringNoSavedGame = 0x2723;
const S32 kStringNoLoading = 0x77c8;            // in a game with others
const S32 kStringNotHost = 0x77c9;
const U32 kSaveTimeout = 15000;                 // milliseconds
const U32 kSaveFlags = 12;
const unsigned char kNoSlot = 0xfe;
const U32 kGameSpeedLimits = 43;                // rows of the world's table
const U32 kGameSpeedStep = 44;
enum { kHiddenUnitsNever = 0, kHiddenUnitsShown = 1, kHiddenUnitsOther = 2 };

#define MAIN_FORM ((EEUIFMainGame *)form)

S32 EEUIEMGCancelUIMode::ProcessEvent(UIForm *form, UIEntity *)
{
    if (MAIN_FORM->mUnknown5c0 != kModeGate) {
        if (EEWorld::DAT_00918300.FUN_004dd727() > 0) {
            EEWorld::DAT_00918300.mUnknownb18->Enter();
            EEWorld::DAT_00918300.FUN_0052e1ad();
            EEWorld::DAT_00918300.mUnknownb18->Leave();
        }
    } else
        MAIN_FORM->mGate.FUN_0063fb40();
    MAIN_FORM->FUN_0064fc01(kModeUsual);
    gMouse->mPointer = kPointerUsual;
    MAIN_FORM->mUnknown5de = false;
    form->GetControl(kCancelButton)->SetDisplayMode(kDisplayHidden);
    if (gUIManager->mUnknown12c != NULL)
        gUIManager->mUnknown12c->mUnknown5df = true;
    return 0;
}

S32 EEUIEMGDumpLoadedMedia::ProcessEvent(UIForm *, UIEntity *)
{
    FSFileSpec file;
    S32 result;

    file.SetVolume(gStartupVolume);
    file.SetDirectory(gStartupDirectory);
    file.SetFile("Media Dump.txt");
    if (mUnknownc)
        file.Delete();
    file.Create();
    result = file.FOpen("a+");
    if (result == keseOK) {
        gUserInterfaceThread->FUN_00661f79("Dumped Media Information.", 0);
        EEWorld::DAT_00918300.FUN_0052e203(file, mUnknownd);
        file.Close();
    }
    return result;
}

S32 EEUIEMGEndScenarioDialog::ProcessEvent(UIForm *, UIEntity *)
{
    return gPhysicsThread->FUN_0054768f();
}

S32 EEUIEMGDisplayStatistics::ProcessEvent(UIForm *form, UIEntity *)
{
    MAIN_FORM->mUnknown5cc = 1;
    MAIN_FORM->FUN_0064e9ad(kStatisticsGroup);
    MAIN_FORM->FUN_005248d4();
    return 0;
}

S32 EEUIEMGDisplayCivBuilder::ProcessEvent(UIForm *, UIEntity *)
{
    return gUserInterfaceThread->FUN_00661e48();
}

S32 EEUIEMGDisplayChat::ProcessEvent(UIForm *, UIEntity *)
{
    if (EEWorld::DAT_00918300.GetOwnPlayer() != NULL)
        gUserInterfaceThread->FUN_00661dcd(gUIManager->GetFormByID(kFormChat));
    return 0;
}

S32 EEUIEMGDisplayDiplomacy::ProcessEvent(UIForm *, UIEntity *)
{
    if (EEWorld::DAT_00918300.GetOwnPlayer() != NULL)
        gUserInterfaceThread->FUN_00661dcd(gUIManager->GetFormByID(kFormDiplomacy));
    return 0;
}

S32 EEUIEMGDisplayOptions::ProcessEvent(UIForm *form, UIEntity *)
{
    UIEvent *event = new EEUIEMGOEOpenOptionsScreen;

    form->GetManager()->GetFormByID(kFormOptions)->SetFormOpenEvent(event);
    event->Dereference();
    gUserInterfaceThread->FUN_00661dcd(form->GetManager()->GetFormByID(kFormOptions));
    return 0;
}

S32 EEUIEMGOEGameBriefing::ProcessEvent(UIForm *, UIEntity *)
{
    FUN_00662f64();
    return 0;
}

S32 EEUIEMGDisplayScenarioIntro::ProcessEvent(UIForm *, UIEntity *)
{
    FUN_00662f64();
    return 0;
}

S32 EEUIEMGEnterShiftMode::ProcessEvent(UIForm *, UIEntity *)
{
    DAT_0091984c->ProcessLocalUserInput(new EEMEnterShiftMode(gPhysicsThread->mTime), kNESlotAll);
    return 0;
}

S32 EEUIEMGExitShiftMode::ProcessEvent(UIForm *, UIEntity *)
{
    DAT_0091984c->ProcessLocalUserInput(new EEMExitShiftMode(gPhysicsThread->mTime), kNESlotAll);
    return 0;
}

S32 EEUIEMGFlareMode::ProcessEvent(UIForm *form, UIEntity *)
{
    MAIN_FORM->FUN_0064fc01(kModeFlare);
    form->GetControl(kCancelButton)->SetDisplayMode(kDisplayShown);
    if (gUIManager->mUnknown12c != NULL)
        gUIManager->mUnknown12c->mUnknown5df = true;
    return 0;
}

// The temples with a time among the selected units
S32 EEUIEMGIncrementRallyTimer::ProcessEvent(UIForm *, UIEntity *)
{
    EESelectedGroup *selection = EEWorld::DAT_00918300.GetOwnPlayer()->mPredictedSelection;

    for (U32 i = 0; i < selection->FUN_0055d82a(); i++) {
        EEComplexUnit *unit = selection->FUN_0055d81b(i);

        if (unit != NULL && unit->GetClass()->GetIndex() == kTimedTemple) {
            DAT_0091984c->ProcessLocalUserInput(new EEMIncrementRallyTimer(mKind), kNESlotAll);
            break;
        }
    }
    return 0;
}

S32 EEUIEMGHotKeyStatusButton::ProcessEvent(UIForm *, UIEntity *)
{
    if (mButton != NULL) {
        if (mIsDown) {
            mButton->FUN_00658032();
            EEWorld::DAT_00918300.GetOwnPlayer()->mStatistics.FUN_0055dbcf(kStatisticHotKeys, 1);
        } else
            mButton->FUN_0065803a();
    }
    return 0;
}

// Only in a game alone, and only if the editor's data are loaded or the main form's mUnknown5d4 is set
S32 EEUIEMGEnterScenarioEditor::ProcessEvent(UIForm *, UIEntity *)
{
    NEProtocol *protocol = NULL;
    S32 result = keseOK;

    if (DAT_0091984c->IsServer() && DAT_0091984c->GetNumberOfCTsProcessedInPhysics() > 0
        && !DAT_0091984c->GetIsMultiplayerSession()
        && (gUIManager->mUnknown13c || gUIManager->mUnknown12c->mUnknown5d4 > 0)) {
        EEWorld::DAT_00918300.mUnknownb18->Enter();
        EEWorld::DAT_00918300.FUN_0052e1ad();
        EEWorld::DAT_00918300.mUnknownb18->Leave();
        NEProtocol::GetProtocol(0, protocol);
        EEWorld::DAT_00918300.FUN_0053153e(kNoSlot, EEWorld::DAT_00918300.GetOwnPlayer()->GetUnknown464(), 1,
                                           protocol->GetLocalAddress(DAT_00918ea8.mValues.mNetworkAdapter), 0);
        gPhysicsThread->mThread->Post(kPhysicsStop, NULL, NULL, true);
        result = gUserInterfaceThread->FUN_00661c2e(gUIManager->GetUnknown13c());
        gUserInterfaceThread->FUN_00661c5e(true);
    }
    return result;
}

// The host's: others only read that they can't
S32 EEUIEMGInGameLoadAndSave::ProcessEvent(UIForm *, UIEntity *)
{
    UWideString name;
    UWideString text;
    TMTime time;

    if (DAT_0091984c->IsServer() && DAT_0091984c->GetNumberOfCTsProcessedInPhysics() > 0) {
        NESynchronousServer *server = dynamic_cast<NESynchronousServer *>(DAT_0091984c);

        if (mKind == 0) {
            TMGetTimeOfDay(time);
            sprintf(name, "%s %4d.%02d.%02d - %02dh.%02dm.%02ds%s", "QuickSave", time.mYear, time.mMonth + 1, time.mDay,
                    time.mHour, time.mMinute, time.mSecond, (const char *)DAT_00919728);
            DAT_00918ea8.mValues.mLastQuickSave = name;
            DAT_00918ea8.FUN_0052aa81();
            server->SendToAllAndWait(new EEMLoadOrSaveGame(name, TMGetTime(), false, true,
                                                           DAT_0091984c->GetNumberOfCTsProcessedInPhysics(), false),
                                     kSaveTimeout, kSaveFlags);
        } else {
            if (mKind == 1)
                name = DAT_00918ea8.mValues.mLastQuickSave;
            else
                name = DAT_00918ea8.mValues.mLastAutoSave;
            if (!DAT_0091984c->GetIsMultiplayerSession()) {
                FSFileSpec *file = new FSFileSpec;

                S32 result = FUN_005408fc((const char *)name, "Saved Games\\", file);

                if (result == keseOK) {
                    file->SetFile((const char *)name);
                    gUserInterfaceThread->FUN_00661cb8(*file);
                } else {
                    gResource->GetString(kStringNoSavedGame, text);
                    gUIManager->FUN_0065c6a9(text, 1, 0, NULL, true);
                }
                delete file;
            } else {
                gResource->GetString(kStringNoLoading, text);
                gUserInterfaceThread->FUN_00661f79(text, 0);
            }
        }
    } else if (DAT_0091984c->IsClient() && DAT_0091984c->GetNumberOfCTsProcessedInPhysics() > 0) {
        gResource->GetString(kStringNotHost, text);
        gUserInterfaceThread->FUN_00661f79(text, 0);
    }
    return 0;
}

S32 EEUIEMGPauseGame::ProcessEvent(UIForm *, UIEntity *)
{
    if (DAT_0091984c->GetNumberOfCTsProcessedInPhysics() > 0 && DAT_0091984c->IsServer()) {
        EEAUserPauseGame *action = new EEAUserPauseGame;

        gUserInterfaceThread->FUN_0066192f(action);
        action->Dereference();
    }
    return 0;
}

S32 EEUIEMGCancelUpdateState::ProcessEvent(UIForm *form, UIEntity *)
{
    if (MAIN_FORM->mUnknown5c0 != kModeUsual) {
        EEWorld::DAT_00918300.mUnknownb18->Enter();
        EEWorld::DAT_00918300.FUN_0052e1ad();
        EEWorld::DAT_00918300.mUnknownb18->Leave();
        MAIN_FORM->FUN_0064fc01(kModeUsual);
        gMouse->mPointer = kPointerUsual;
        MAIN_FORM->mUnknown5de = false;
    } else
        gPhysicsThread->FUN_0054768f();
    return 0;
}

S32 EEUIEMGToggleGameClock::ProcessEvent(UIForm *form, UIEntity *)
{
    switch (MAIN_FORM->mUnknown5d8) {
    default:
        MAIN_FORM->mUnknown5d8 = 1;
        break;
    case 2:
        MAIN_FORM->mUnknown5d8 = 0;
        break;
    case 1:
        MAIN_FORM->mUnknown5d8 = 2;
        break;
    }
    return 0;
}

S32 EEUIEMGKillUnits::ProcessEvent(UIForm *, UIEntity *)
{
    return DAT_0091984c->ProcessLocalUserInput(new EEMKillUnit(mUnknownc), kNESlotAll);
}

static inline U32 OwnPlayerNumber()             // (our name)
{
    U32 player = EEWorld::DAT_00918300.mOwnPlayer;
    return player;
}

// Only in a game alone. mPlayer isn't used: the message has the player's own number
S32 EEUIEMGAttackPlayer::ProcessEvent(UIForm *, UIEntity *)
{
    S32 result = 0;

    if (!DAT_0091984c->GetIsMultiplayerSession())
        result = DAT_0091984c->ProcessLocalUserInput(
            new EEMAttackPlayers(OwnPlayerNumber(), mUnknown10), kNESlotAll);
    return result;
}

S32 EEUIEMGToggleShowHiddenUnits::ProcessEvent(UIForm *, UIEntity *)
{
    UWideString text;

    if (DAT_00918ea8.mValues.mUnknown59c == kHiddenUnitsNever) {
        DAT_00918ea8.mValues.mUnknown59c = kHiddenUnitsShown;
        gResource->GetString(kStringHiddenUnits, text);
        for (RTSUnit *unit = EEWorld::DAT_00918300.RTSWorld::mUnits.mFirst; unit != NULL; unit = unit->mLink->mNext) {
            EEComplexUnit *complexUnit = ((EEUnit *)unit)->GetComplexUnit();

            if (complexUnit != NULL && complexUnit->mUnknown346)
                complexUnit->mUnknown44_4 = 1;
        }
    } else if (DAT_00918ea8.mValues.mUnknown59c == kHiddenUnitsShown) {
        DAT_00918ea8.mValues.mUnknown59c = kHiddenUnitsOther;
        gResource->GetString(kStringHiddenUnits + 1, text);
    } else {
        DAT_00918ea8.mValues.mUnknown59c = kHiddenUnitsNever;
        gResource->GetString(kStringHiddenUnits + 2, text);
    }
    gUserInterfaceThread->FUN_00661f79(text, 0);
    return 0;
}

S32 EEUIEMGFollowUnit::ProcessEvent(UIForm *, UIEntity *)
{
    EEWorld::DAT_00918300.mCamera.FUN_0051f23f(
        EEWorld::DAT_00918300.GetUnit(FUN_006332f2(EEWorld::DAT_00918300.GetOwnPlayer())), mUnknownc, 1.0f, 0.0f, 0.0f);
    if (!mUnknownc)
        EEWorld::DAT_00918300.mCamera.FUN_0051ee1d();
    return 0;
}

S32 EEUIEMGTogglePerspective::ProcessEvent(UIForm *, UIEntity *)
{
    UWideString text;

    if (EEWorld::DAT_00918300.mCamera.GetMode() == 0) {
        EEWorld::DAT_00918300.mCamera.FUN_0051ee01(1);
        gResource->GetString(kStringPerspective + 1, text);
    } else if (EEWorld::DAT_00918300.mCamera.GetMode() == 1) {
        EEWorld::DAT_00918300.mCamera.FUN_0051ee01(2);
        gResource->GetString(kStringPerspective + 2, text);
    } else {
        EEWorld::DAT_00918300.mCamera.FUN_0051ee01(0);
        gResource->GetString(kStringPerspective, text);
    }
    DAT_00918ea8.mValues.mZoomStyle = EEWorld::DAT_00918300.mCamera.GetMode();
    gUserInterfaceThread->FUN_00661f79(text, 0);
    return 0;
}

// A step of the world's table, as far as its rows allow; the message is also sent if there's none
S32 EEUIEMGChangeGameSpeed::ProcessEvent(UIForm *, UIEntity *)
{
    float change = 0.0f;

    if (!EEWorld::DAT_00918300.mOptions.mLockSpeed) {
        if (mIsFaster) {
            if ((float)(EEWorld::DAT_00918300.GetGameSpeed() + DAT_00917bb0.GetField_0(kGameSpeedStep))
                <= DAT_00917bb0.GetField_4(kGameSpeedLimits))
                change = DAT_00917bb0.GetField_0(kGameSpeedStep);
        } else {
            if (EEWorld::DAT_00918300.GetGameSpeed() - DAT_00917bb0.GetField_0(kGameSpeedStep)
                >= DAT_00917bb0.GetField_0(kGameSpeedLimits))
                change = -DAT_00917bb0.GetField_0(kGameSpeedStep);
        }
        DAT_0091984c->ProcessLocalUserInput(new EEMGameSpeed(EEWorld::DAT_00918300.GetGameSpeed() + change), kNESlotAll);
    }
    return 0;
}

#define CONTROL(id) ((UIButton *)gUIManager->mUnknown12c->GetControl(id))
#define SAME_LOOK(button, control)                                                                                    \
    (button)->SetNormalBitmap(CONTROL(control)->GetNormalBitmap());                                                   \
    (button)->SetPressedBitmap(CONTROL(control)->GetPressedBitmap())

// The row of behaviours goes, and the button that opened it looks like the one that was chosen
S32 EEUIEMGUnitBehavior::ProcessEvent(UIForm *, UIEntity *)
{
    EEUIFMGMainGroup *group = (EEUIFMGMainGroup *)gUIManager->mUnknown12c->mGroups[0];
    NEMessage *message = new EEMSetUnitBehavior(mBehavior);
    EEUnit *unit = group->FUN_006518bb();
    EEComplexUnit *complexUnit = unit != NULL ? unit->GetComplexUnit() : NULL;
    EEUnitClass *unitClass = unit != NULL ? unit->GetClass() : NULL;

    DAT_0091984c->ProcessLocalUserInput(message, kNESlotAll);
    gUIManager->mUnknown12c->GetEntityGroup(kBehaviorGroup)->Disable();
    gUIManager->mUnknown12c->GetBackgroundByID(kBehaviorBackground)->SetVisibility(false);
    if (complexUnit != NULL && unitClass != NULL) {
        for (U32 i = 0; i < kOrderButtonCount; i++) {
            if ((U32)unitClass->mField_16c[i] >= 2 && (U32)unitClass->mField_16c[i] < kNumOrders
                && unitClass->mField_16c[i] == kOrderBehavior) {
                UIButton *button = CONTROL(kOrderButtons + i);

                if (mBehavior == 0) {
                    SAME_LOOK(button, 232);
                } else if (mBehavior == 1) {
                    SAME_LOOK(button, 228);
                } else if (mBehavior == 2) {
                    SAME_LOOK(button, 233);
                } else if (mBehavior == 5) {
                    SAME_LOOK(button, 229);
                } else
                    ESVerify("C:\\sssi development\\Empire Earth\\UI Events\\EEUIEMainGameEvents.cpp", 1994, "false");
                break;
            }
        }
    }
    return 0;
}

S32 EEUIEMGShowPreviousMessages::ProcessEvent(UIForm *, UIEntity *)
{
    gUserInterfaceThread->FUN_00661dcd(gUIManager->GetFormByID(kFormPreviousMessages));
    return 0;
}
