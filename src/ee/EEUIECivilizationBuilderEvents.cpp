// The events of the form in which a player puts his civilization together, and of those for its name and its files
// (EEUIECB*). The original has them in "UI Events\", but the file's name isn't known
#include "../lle/ErrorSystem.h"
#include "../lle/UIFileListBox.h"
#include "../lle/UIForm.h"
#include "../lle/UString.h"
#include "CivilizationBuilder.h"
#include "EECBEditableCivilization.h"
#include "EEServer.h"
#include "EEUIEvents.h"
#include "EmpireEarth.h"

bool DAT_008b8fe8 = true;

S32 EEUIECBShowChangeNameDialog::ProcessEvent(UIForm *, UIEntity *)
{
    return FUN_0066749a();
}

S32 EEUIECBAcceptChangeName::ProcessEvent(UIForm *, UIEntity *)
{
    UWideString name;
    S32 result = FUN_00666f43(name);

    if (result == keseOK) {
        FUN_00667cfb(name);
        result = FUN_00666d90();
        if (result == keseOK) {
            if (DAT_008b8fe8)
                result = FUN_00667d16(true);
            else {
                result = FUN_0066743e();
                DAT_008b8fe8 = true;
            }
        }
    }
    return result;
}

S32 EEUIECBShowLoadCivDialog::ProcessEvent(UIForm *, UIEntity *)
{
    return FUN_00668cb2();
}

S32 EEUIECBAcceptLoadCivilization::ProcessEvent(UIForm *, UIEntity *)
{
    S32 result;
    U32 index;
    UString name;
    UIFileListBox *files = FUN_00667691();

    if (files != NULL) {
        result = files->GetCurrentSelection(index);
        if (result == keseOK) {
            name = files->GetDataArray()[index];
            result = FUN_0066838a(name);
            if (result == keseOK) {
                result = FUN_006671d9(DAT_00943518->FUN_0066543a());
                if (result == keseOK)
                    result = FUN_006670da();
            }
        }
    } else
        result = kErrorNotFound;
    return result;
}

S32 EEUIECBShowSaveCivDialog::ProcessEvent(UIForm *, UIEntity *)
{
    return FUN_00668d28();
}

S32 EEUIECBCancelChangeName::ProcessEvent(UIForm *, UIEntity *)
{
    return FUN_006670da();
}

S32 EEUIECBCancelSaveCivDialog::ProcessEvent(UIForm *, UIEntity *)
{
    return FUN_006670da();
}

S32 EEUIECBCancelLoadCivDialog::ProcessEvent(UIForm *, UIEntity *)
{
    return FUN_006670da();
}

S32 EEUIECBAcceptSaveCivilization::ProcessEvent(UIForm *, UIEntity *)
{
    S32 result;
    UWideString name;

    if (DAT_00943518->FUN_0066542a()) {
        result = FUN_00666fbb(name);
        if (result == keseOK) {
            FUN_00667cfb(name);
            result = FUN_006671d9(name);
            DAT_008b8fe8 = false;
            if (result == keseOK)
                result = FUN_0066743e();
        }
    } else
        result = FUN_0066743e();
    return result;
}

S32 EEUIECBSaveNameSelected::ProcessEvent(UIForm *, UIEntity *)
{
    return FUN_006679ca();
}

S32 EEUIECBPurchasedUpgradeSelected::ProcessEvent(UIForm *form, UIEntity *)
{
    S32 result = 0;

    if (FUN_00667cf0())
        result = FUN_0066791d(form);
    return result;
}

S32 EEUIECBPotentialUpgradeSelected::ProcessEvent(UIForm *form, UIEntity *)
{
    return FUN_0066792e(form);
}

S32 EEUIECBUpgradePurchaseAttempt::ProcessEvent(UIForm *, UIEntity *)
{
    S32 result = 0;

    if (!DAT_0094351e)
        result = FUN_00668ddc(0);
    return result;
}

S32 EEUIECBUpgradeReturned::ProcessEvent(UIForm *, UIEntity *)
{
    S32 result = 0;

    if (!DAT_0094351e)
        result = FUN_00668e9e();
    return result;
}

S32 EEUIECBCancelChanges::ProcessEvent(UIForm *, UIEntity *)
{
    return FUN_00667d16(false);
}

S32 EEUIECBAcceptChanges::ProcessEvent(UIForm *form, UIEntity *)
{
    S32 result = 0;
    bool canChange = FUN_00667cf0();

    if (DAT_0091984c->GetIsMultiplayerSession() && canChange && DAT_00943518->FUN_004a7482() > 0)
        result = FUN_0066903a(form);
    else
        FUN_0066908d(0);
    return result;
}

S32 EEUIECBDisplayDeleteCivDialog::ProcessEvent(UIForm *form, UIEntity *entity)
{
    S32 result = 0;
    U32 index;
    UIFileListBox *files;

    if (form->GetFormID() == kFormLoadCivilization)
        files = FUN_00667691();
    else
        files = (UIFileListBox *)form->GetControlById(kSaveCivilizationFiles);
    if (files != NULL && files->GetCurrentSelection(index) == keseOK)
        result = FUN_00668f57(form, entity);
    return result;
}
