// EEUIEMainGameEvents: what the hot keys and the buttons of a game do. "UI Events\EEUIEMainGameEvents.cpp".
#include "EEUIEMainGameEvents.h"

#include "../lle/ErrorSystem.h"
#include "../lle/NESynchronousCommunications.h"
#include "../lle/TSLocks.h"
#include "../lle/UIBackground.h"
#include "../lle/UIButton.h"
#include "../lle/UIEntityGroup.h"
#include "../lle/UResourceFile.h"
#include "../lle/UWideString.h"
#include "EEAUserPauseGame.h"
#include "EEComplexUnit.h"
#include "EEMessages.h"
#include "EEMouse.h"
#include "EEPhysics.h"
#include "EEPlayer.h"
#include "EESelectedGroup.h"
#include "EEUIEMGPauseGame.h"
#include "EEUIFMGMainGroup.h"
#include "EEUIFMGStatusButton.h"
#include "EEUIFMainGame.h"
#include "EEUIManager.h"
#include "EEUnitClass.h"
#include "EEUserInterface.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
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
const U32 kFormPreviousMessages = 29;
const U32 kTimedTemple = 66;                    // the class whose orders wait for a time
const U32 kStatisticHotKeys = 20;
const S32 kStringPerspective = 0x21a7;          // three, by the camera's mode
const S32 kStringHiddenUnits = 0x21aa;          // three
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

    if (DAT_00919448 == kHiddenUnitsNever) {
        DAT_00919448 = kHiddenUnitsShown;
        gResource->GetString(kStringHiddenUnits, text);
        for (RTSUnit *unit = EEWorld::DAT_00918300.RTSWorld::mUnits.mFirst; unit != NULL; unit = unit->mLink->mNext) {
            EEComplexUnit *complexUnit = ((EEUnit *)unit)->GetComplexUnit();

            if (complexUnit != NULL && complexUnit->mUnknown346)
                complexUnit->mUnknown44_4 = 1;
        }
    } else if (DAT_00919448 == kHiddenUnitsShown) {
        DAT_00919448 = kHiddenUnitsOther;
        gResource->GetString(kStringHiddenUnits + 1, text);
    } else {
        DAT_00919448 = kHiddenUnitsNever;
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
    DAT_009193c4 = EEWorld::DAT_00918300.mCamera.GetMode();
    gUserInterfaceThread->FUN_00661f79(text, 0);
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
