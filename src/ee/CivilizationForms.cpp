// What the forms of the civilization builder show, and what is read from them
#include "CivilizationBuilder.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FSFileSpec.h"
#include "../lle/FSPath.h"
#include "../lle/FileSystem.h"
#include "../lle/SESoundManager.h"
#include "../lle/UIBlinkingButton.h"
#include "../lle/UIEditBox.h"
#include "../lle/UIFileListBox.h"
#include "../lle/UIForm.h"
#include "../lle/UITextLabel.h"
#include "../lle/UResourceFile.h"
#include "../lle/UString.h"
#include "../lle/UWideString.h"
#include "EECBUIListBox.h"
#include "EEUIEPDCSFormClose.h"
#include "EEUIEPDCSFormOpen.h"
#include "EEUIFMainGame.h"
#include "EEUIManager.h"
#include "EEUserInterface.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

const U32 kFormMainGame = 11;
const S32 kStringNewName = 0x1b98;

static UString DAT_00943460;                    // the name of the file that was saved last
static U32 DAT_00943470;                        // 0

// defined at the end
extern UString DAT_00943430;
extern UString DAT_00943450;
extern UString DAT_00943440;

S32 FUN_00666d90()
{
    UWideString name;
    S32 result = kErrorNotFound;
    UIForm *form = gUIManager->GetFormByID(kFormCivilizationName);

    if (form != NULL) {
        UIControl *control = form->GetControlById(kCivilizationNameEdit);
        UIEditBox *edit = dynamic_cast<UIEditBox *>(control);

        if (edit != NULL) {
            name = edit->GetLine(0);
            if (!(name == "")) {
                result = FUN_006671d9(name);
                if (result == keseOK)
                    result = FUN_006670da();
            }
        }
    }
    return result;
}

bool FUN_00666e29(UIForm *form, UIFileListBox *&files)
{
    bool isFound = false;
    UIControl *control = NULL;
    UIForm *load = gUIManager->GetFormByID(kFormLoadCivilization);

    if (load == form)
        control = load->GetControlById(kLoadCivilizationFiles);
    else {
        UIForm *save = gUIManager->GetFormByID(kFormSaveCivilization);

        if (save == form)
            control = save->GetControlById(kSaveCivilizationFiles);
    }
    if (control != NULL) {
        UIFileListBox *list = dynamic_cast<UIFileListBox *>(control);

        if (list != NULL) {
            files = list;
            isFound = true;
        }
    }
    return isFound;
}

UIBlinkingButton *FUN_00666e91()
{
    UIBlinkingButton *button = NULL;
    UIForm *form = gUIManager->GetFormByID(kFormMainGame);

    if (form != NULL) {
        UIControl *control = form->GetControl(5);

        if (control != NULL)
            button = dynamic_cast<UIBlinkingButton *>(control);
    }
    return button;
}

S32 FUN_00666ece(UWideString &name)
{
    UWideString text;
    UIForm *form = gUIManager->GetFormByID(kFormBuilder);
    S32 result = kErrorNotFound;
    UIControl *control = form->GetControlById(kBuilderName);
    UITextLabel *label = dynamic_cast<UITextLabel *>(control);

    if (label != NULL) {
        text = label->GetText(0);
        name = text;
        result = keseOK;
    }
    return result;
}

S32 FUN_00666f43(UWideString &name)
{
    UWideString text;
    S32 result = kErrorNotFound;
    UIForm *form = gUIManager->GetFormByID(kFormCivilizationName);
    UIControl *control = form->GetControlById(kCivilizationNameEdit);
    UIEditBox *edit = dynamic_cast<UIEditBox *>(control);

    if (edit != NULL) {
        text = edit->GetLine(0);
        name = text;
        result = keseOK;
    }
    return result;
}

S32 FUN_00666fbb(UWideString &name)
{
    UWideString text;
    UIForm *form = gUIManager->GetFormByID(kFormSaveCivilization);
    S32 result = kErrorNotFound;
    UIControl *control = form->GetControlById(kSaveCivilizationName);
    UIEditBox *edit = dynamic_cast<UIEditBox *>(control);

    if (edit != NULL) {
        text = edit->GetLine(0);
        name = text;
        result = keseOK;
    }
    return result;
}

bool FUN_00667033(bool isAvailable, unsigned short &bonus, U32 &firstCost, U32 &costIncrease)
{
    UIForm *form = gUIManager->GetFormByID(kFormBuilder);
    bool isFound = false;
    EECBUIListBox *list;

    if (isAvailable)
        list = FUN_00667661(form, kBuilderAvailable);
    else
        list = FUN_00667661(form, kBuilderBought);
    if (list != NULL && list->FUN_006667c8(bonus, firstCost, costIncrease) == keseOK)
        isFound = true;
    return isFound;
}

S32 FUN_00667082()
{
    UIForm *form = gUIManager->GetFormByID(kFormBuilder);

    if (form != NULL) {
        form->GetControlById(kBuilderPointsLeftLabel)->SetDisplayMode(kDisplayHidden);
        form->GetControlById(kBuilderPointsLeft)->SetDisplayMode(kDisplayHidden);
        form->GetControlById(kBuilderAccept)->SetDisplayMode(kDisplayHidden);
    }
    return kErrorNotFound;
}

S32 FUN_006670da()
{
    return gUserInterfaceThread->FUN_00661db4(NULL);
}

S32 FUN_006670e8(const std::vector<unsigned short> &bought)
{
    S32 result = kErrorNotFound;
    UIForm *form = gUIManager->GetFormByID(kFormBuilder);

    if (form != NULL) {
        UIControl *control = form->GetControlById(kBuilderBought);
        EECBUIListBox *list = dynamic_cast<EECBUIListBox *>(control);

        list->FUN_006669f8(bought);
        list->mCanSelect = !DAT_0094351e;
        control = form->GetControlById(kBuilderAvailable);
        list = dynamic_cast<EECBUIListBox *>(control);
        list->FUN_0066696d(bought);
        list->mCanSelect = !DAT_0094351e;
        result = keseOK;
    }
    return result;
}

S32 FUN_00667196()
{
    return gUIManager->Push(gUIManager->GetFormByID(kFormBuilder));
}

S32 FUN_006671b2(U32 formID)
{
    UIForm *form = gUIManager->GetFormByID(formID);
    S32 result = kErrorNotFound;

    if (form != NULL)
        result = gUIManager->Push(form);
    return result;
}

S32 FUN_006671d9(const UWideString &name)
{
    UWideString text(name);
    UIForm *form = gUIManager->GetFormByID(kFormBuilder);
    S32 result = kErrorNotFound;
    UIControl *control = form->GetControlById(kBuilderName);
    UITextLabel *label = dynamic_cast<UITextLabel *>(control);

    if (label != NULL) {
        label->SetText(text);
        result = keseOK;
    }
    return result;
}

S32 FUN_00667243(S32 left, S32 all)
{
    UIForm *form = gUIManager->GetFormByID(kFormBuilder);
    S32 result = kErrorNotFound;

    if (form != NULL) {
        UIControl *control = form->GetControlById(kBuilderPointsSpent);
        UITextLabel *label = dynamic_cast<UITextLabel *>(control);

        if (label != NULL) {
            label->SetText(all - left);
            control = form->GetControlById(kBuilderPointsLeft);
            label = dynamic_cast<UITextLabel *>(control);
            if (label != NULL) {
                if (left < 0)
                    label->SetText(0);
                else
                    label->SetText(left);
                result = keseOK;
            }
        }
    }
    return result;
}

S32 FUN_006672e0(UIFileListBox *files)
{
    FSPath *path = new FSPath;
    UString name;
    UWideString text;
    FSFileSpec directory;

    directory.SetVolume(gStartupVolume);
    name = DAT_00943440 + "\\" + DAT_009434c0 + "\\" + DAT_00943450 + "\\";
    directory.SetDirectory(gStartupDirectory + name);
    path->AddDirectory(directory, true);
    files->SetSearchPaths(path);
    files->AddValidExtension(DAT_00943430);
    files->CreateEntries(kFilesSorted);
    path->Dereference();
    return keseOK;
}

S32 FUN_0066743e()
{
    UWideString name;
    S32 result = FUN_00666fbb(name);

    if (result == keseOK) {
        result = FUN_00667ef7(UString(name), false);
        DAT_00943460 = name;
    }
    return result;
}

S32 FUN_0066749a()
{
    UWideString name;
    S32 result = FUN_006671b2(kFormCivilizationName);

    if (result == keseOK) {
        result = FUN_00666ece(name);

        UIForm *form = gUIManager->GetFormByID(kFormCivilizationName);
        UIControl *control = form->GetControlById(kCivilizationNameEdit);
        UIEditBox *edit = dynamic_cast<UIEditBox *>(control);

        if (name.GetLength() == 0)
            gResource->GetString(kStringNewName, name);
        edit->SetText(name);
        edit->SelectText();
        form->SetTabStop(edit->GetIndex());
    }
    return result;
}

S32 FUN_0066754b()
{
    return FUN_0066755a(kFormLoadCivilization, kLoadCivilizationFiles);
}

S32 FUN_0066755a(U32 formID, U32 filesID)
{
    UWideString text;
    S32 result = FUN_006671b2(formID);

    if (result == keseOK) {
        UIForm *form = gUIManager->GetFormByID(formID);
        UIControl *control = form->GetControlById(filesID);

        result = FUN_006672e0(dynamic_cast<UIFileListBox *>(control));
    }
    return result;
}

S32 FUN_006675be()
{
    UWideString name;
    S32 result = FUN_0066755a(kFormSaveCivilization, kSaveCivilizationFiles);

    if (result == keseOK) {
        if (DAT_00943460 != "")
            name = DAT_00943460;
        else
            result = FUN_00666ece(name);

        UIForm *form = gUIManager->GetFormByID(kFormSaveCivilization);
        UIControl *control = form->GetControlById(kSaveCivilizationName);
        UIEditBox *edit = dynamic_cast<UIEditBox *>(control);

        edit->SetText(name);
    }
    return result;
}

EECBUIListBox *FUN_00667661(UIForm *form, U32 id)
{
    EECBUIListBox *list = NULL;
    UIControl *control = form->GetControlById(id);

    if (control != NULL)
        list = dynamic_cast<EECBUIListBox *>(control);
    return list;
}

UIFileListBox *FUN_00667691()
{
    UIForm *form = gUIManager->GetFormByID(kFormLoadCivilization);
    UIControl *control = form->GetControlById(kLoadCivilizationFiles);

    return dynamic_cast<UIFileListBox *>(control);
}

bool FUN_006676c4(UIForm *form, bool isBought, unsigned short bonus)
{
    UWideString line;
    UWideString name;
    bool isMoved = false;
    U32 fromID;
    U32 toID;
    U32 index;

    if (isBought) {
        fromID = kBuilderAvailable;
        toID = kBuilderBought;
    } else {
        fromID = kBuilderBought;
        toID = kBuilderAvailable;
    }

    EECBUIListBox *from = FUN_00667661(form, fromID);
    EECBUIListBox *to = FUN_00667661(form, toID);

    if (from != NULL && to != NULL && from != to) {
        S32 result;

        if (bonus == 0)
            result = from->GetCurrentSelection(index);
        else
            result = from->FUN_0066638c(bonus, index);
        if (result == keseOK) {
            line = from->GetLine(index);
            if (EECBUIListBox::FUN_00666379(line, name)) {
                from->DeleteLine(index);
                from->FUN_00666bb5();
                to->FUN_00665b2f(line);
            }
        }
        if (isBought)
            from->FUN_00666288(isBought);
        else {
            from->FUN_00666288(false);
            to->FUN_00666288(true);
        }
        isMoved = true;
    }
    return isMoved;
}

S32 FUN_006677da()
{
    UIForm *builder = gUIManager->GetFormByID(kFormBuilder);
    UIForm *predefined = gUIManager->GetFormByID(kFormPredefinedCivilizations);
    S32 result = keseOK;

    if (gUIManager->GetCurrentForm() != builder && gUIManager->GetCurrentForm() != predefined) {
        if (!EEWorld::DAT_00918300.mOptions.mAllowCustomCivs) {
            if (!EEWorld::DAT_00918300.GetOwnPlayer()->mUnknownb46) {
                FUN_00667a8a(false);
                EEWorld::DAT_00918300.GetOwnPlayer()->mUnknownb46 = true;
                EEWorld::DAT_00918300.GetOwnPlayer()->mUnknownb45 = true;

                UIEvent *openEvent = new EEUIEPDCSFormOpen;

                predefined->SetFormOpenEvent(openEvent);
                openEvent->Dereference();

                UIEvent *closeEvent = new EEUIEPDCSFormClose;

                predefined->SetFormCloseEvent(closeEvent);
                closeEvent->Dereference();
                gUIManager->Push(predefined);
            }
        } else
            result = FUN_00668d2d();
    }
    return result;
}

S32 FUN_006678f9(UIForm *form, U32 id)
{
    EECBUIListBox *list = FUN_00667661(form, id);

    if (list != NULL) {
        list->FUN_00666bb5();
        return keseOK;
    }
    return kErrorNotFound;
}

S32 FUN_0066791d(UIForm *form)
{
    return FUN_006678f9(form, kBuilderAvailable);
}

S32 FUN_0066792e(UIForm *form)
{
    return FUN_006678f9(form, kBuilderBought);
}

bool FUN_0066793f()
{
    std::vector<UWideString> lines;
    unsigned short bonus = 0;
    UIForm *form = gUIManager->GetFormByID(kFormBuilder);

    lines = FUN_00667661(form, kBuilderBought)->GetDataArray();
    for (std::vector<UWideString>::iterator line = lines.begin(); line != lines.end(); ++line) {
        if (EECBUIListBox::FUN_00666761(*line) && EECBUIListBox::FUN_00666949(*line, bonus))
            FUN_006676c4(form, false, bonus);
    }
    return true;
}

S32 FUN_006679ca()
{
    UWideString name;
    U32 index = 0;
    S32 result = kErrorNotFound;
    UIForm *form = gUIManager->GetFormByID(kFormSaveCivilization);
    UIControl *control = form->GetControlById(kSaveCivilizationFiles);
    UIFileListBox *files = dynamic_cast<UIFileListBox *>(control);

    if (files != NULL) {
        result = files->GetCurrentSelection(index);
        if (result == keseOK) {
            name = files->GetDataArray()[index];
            control = form->GetControlById(kSaveCivilizationName);

            UIEditBox *edit = dynamic_cast<UIEditBox *>(control);

            edit->SetText(name);
        }
    }
    return result;
}

S32 FUN_00667a8a(bool isBlinking)
{
    gUIManager->mUnknown12c->mUnknown5e3 = isBlinking;

    UIBlinkingButton *button = FUN_00666e91();

    if (button != NULL) {
        button->SetIsBlinking(isBlinking);
        DAT_00943470 = 0;
        button = (UIBlinkingButton *)gUIManager->mUnknown12c->GetControl(234);
        if (button != NULL) {
            if (isBlinking)
                button->SetDisplayMode(kDisplayShown);
            else
                button->SetDisplayMode(kDisplayHidden);
            button->SetIsBlinking(isBlinking);
        }
    }
    return keseOK;
}

S32 FUN_00667af4(unsigned short bonus)
{
    UIForm *form = gUIManager->GetFormByID(kFormBuilder);
    S32 result = kErrorNotSupported;

    if (FUN_006676c4(form, true, bonus)) {
        result = keseOK;
        gSoundManager->Play(DAT_0094349c, 1.0f, 0.0f, 1.0f, false, NULL);
    }
    return result;
}

S32 FUN_00667b45(unsigned short bonus)
{
    UIForm *form = gUIManager->GetFormByID(kFormBuilder);
    S32 result = kErrorNotSupported;

    if (FUN_006676c4(form, false, bonus)) {
        gSoundManager->Play(DAT_0094349c, 1.0f, 0.0f, 1.0f, false, NULL);
        result = keseOK;
    }
    return result;
}

UString DAT_00943430(".civ");
UString DAT_00943450("Civilizations");
UString DAT_00943440("Users");
