// EEUIEFormationChange: the selected units get another formation. "UI Events\EEUIEFormationChange.cpp".
#include "../lle/ErrorSystem.h"
#include "../lle/UIBackground.h"
#include "../lle/UIButton.h"
#include "../lle/UIEntityGroup.h"
#include "EEClient.h"
#include "EEFormation.h"
#include "EEMessages.h"
#include "EEPlayer.h"
#include "EESelectedGroup.h"
#include "EEUIEMainGameEvents.h"
#include "EEUIFMGMainGroup.h"
#include "EEUIFMGStatusButton.h"
#include "EEUIFMainGame.h"
#include "EEUIManager.h"
#include "EEUnit.h"
#include "EEUnitClass.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

// The form's controls (our names)
const U32 kOrderButtons = 78;                   // nine
const U32 kOrderButtonCount = 9;
const U32 kFormationButtons = 236;              // one for each formation: the order's button looks like it
const U32 kFormationGroup = 8;
const U32 kFormationBackground = 0x98;

#define CONTROL(id) ((UIButton *)gUIManager->mUnknown12c->GetControl(id))
#define SAME_LOOK(button, control)                                                                                    \
    (button)->SetNormalBitmap(CONTROL(control)->GetNormalBitmap());                                                   \
    (button)->SetPressedBitmap(CONTROL(control)->GetPressedBitmap())

// The row of formations goes, and the button that opened it looks like the one that was chosen. The player's own copy
// of the selection has the formation at once, the others get it by the message
S32 EEUIEFormationChange::ProcessEvent(UIForm *, UIEntity *)
{
    EEUIFMGMainGroup *group = (EEUIFMGMainGroup *)gUIManager->mUnknown12c->mGroups[0];
    EEUnit *unit = group->FUN_006518bb();
    EEComplexUnit *complexUnit = unit != NULL ? unit->GetComplexUnit() : NULL;
    EEUnitClass *unitClass = unit != NULL ? unit->GetClass() : NULL;
    EEFormation *formation = EEFormation::FUN_004d7cfc((EEFormationKind)mFormation);

    DAT_0091984c->ProcessLocalUserInput(new EEMChangeFormation(mFormation, true), kNESlotAll);
    gUIManager->mUnknown12c->GetEntityGroup(kFormationGroup)->Disable();
    gUIManager->mUnknown12c->GetBackgroundByID(kFormationBackground)->SetVisibility(false);
    formation->mUnknown5c = true;
    EEWorld::DAT_00918300.GetOwnPlayer()->mPredictedSelection->FUN_005f707b(formation);
    formation->Dereference();
    if (complexUnit != NULL && unitClass != NULL) {
        for (U32 i = 0; i < kOrderButtonCount; i++) {
            if ((U32)unitClass->mField_16c[i] >= 2 && (U32)unitClass->mField_16c[i] < kNumOrders
                && unitClass->mField_16c[i] == kOrderFormation) {
                UIButton *button = CONTROL(kOrderButtons + i);

                if (mFormation == kFormationShortLine) {
                    SAME_LOOK(button, kFormationButtons);
                } else if (mFormation == kFormationLongLine) {
                    SAME_LOOK(button, kFormationButtons + 1);
                } else if (mFormation == kFormationLooseLine) {
                    SAME_LOOK(button, kFormationButtons + 2);
                } else if (mFormation == kFormationStaggeredLine) {
                    SAME_LOOK(button, kFormationButtons + 3);
                } else if (mFormation == kFormationDeepWedge) {
                    SAME_LOOK(button, kFormationButtons + 4);
                } else if (mFormation == kFormationShallowWedge) {
                    SAME_LOOK(button, kFormationButtons + 5);
                } else if (mFormation == kFormationInwardCircle) {
                    SAME_LOOK(button, kFormationButtons + 6);
                } else if (mFormation == kFormationOutwardCircle) {
                    SAME_LOOK(button, kFormationButtons + 7);
                } else
                    ESVerify("C:\\sssi development\\Empire Earth\\UI Events\\EEUIEFormationChange.cpp", 115, "false");
                break;
            }
        }
    }
    return 0;
}
