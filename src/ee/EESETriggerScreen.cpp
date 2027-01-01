#include "EESETriggerScreen.h"

#include "../lle/GEFont.h"
#include "../lle/GEText.h"
#include "../lle/UIButton.h"
#include "../lle/UICheckBox.h"
#include "../lle/UIEditBox.h"
#include "../lle/UIForm.h"
#include "../lle/UILBString.h"
#include "../lle/UIManager.h"
#include "../lle/UIRadioButton.h"
#include "../lle/UITextLabel.h"
#include "../lle/UResourceFile.h"
#include "EEMiniMap.h"
#include "EEScenarioManager.h"
#include "EESEEHideUI.h"
#include "EESETSArea.h"
#include "EESETSCondition.h"
#include "EESETSEffect.h"
#include "EESETSObject.h"
#include "EESETSTrigger.h"
#include "EEUIFScenarioEditor.h"
#include "EEUIManager.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

#define TEXT_COLOR GEColor(254.0f / 255.0f, 247.0f / 255.0f, 32.0f / 255.0f)

bool EESETriggerScreen::DAT_008acb18 = true;

EESETriggerScreen::EESETriggerScreen(U32 &index, UIForm *form, GEFont *font)
{
    UWideString text;
    UIEvent *event;
    GEText *label;
    GE2DPoint location;
    U32 i;

    mRectangle = GERectangle(0.0f, 280.0f, 799.0f, 438.0f);

    location.SetXY(4.0f, 312.0f);
    mList = new UILBString(kTriggersList, std::vector<UWideString>(), gFontArial10, false,
                           GERectangle(location, 300.0f, 105.0f), form, index, 3);
    event = new EESEESelectEntry;
    mList->SetTriggerEvent(kTriggerSelectionChanged, event);
    event->Dereference();
    mList->SetBgOpacity(0.4f);
    mList->SetScrollBarBgOpacity(0.4f);
    label = mList->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    mList->GetSelectedBackground()->SetColor(GEColor(0.0f, 0.0f, 1.0f));
    form->AddControl(mList, kTriggersGroup);
    index++;

    for (i = 0; i < kTriggersTabCount; i++) {
        gResource->GetString(0x765b + i, text);
        location.SetXY(i * 60.0f + 4.0f, 290.0f);
        mTabButtons[i] = new UIRadioButton(kTriggersTabFirst + i, text, gFontArial10,
                                           GERectangle(location, 58.0f, 20.0f), form, index, 2, true, i == 0, false);
        mTabButtons[i]->SetUpCheckedBitmap(NULL);
        mTabButtons[i]->SetDownCheckedBitmap(NULL);
        mTabButtons[i]->SetDownUncheckedBitmap(NULL);
        mTabButtons[i]->SetUpUncheckedBitmap(NULL);
        mTabButtons[i]->GetTextLabel()->SetRectangle(GERectangle(location.GetX() + 2.0f, 292.0f, location.GetX() + 54.0f, 306.0f));
        mTabButtons[i]->SetBgOpacity(0.4f);
        event = new EESEEShowTab;
        mTabButtons[i]->SetTriggerEvent(kTriggerChecked, event);
        event->Dereference();
        label = mTabButtons[i]->GetTextLabel()->GetGEText();
        label->SetFgColor(TEXT_COLOR);
        label->SetIsTransparent(true);
        form->AddControl(mTabButtons[i], kTriggersGroup);
        index++;
    }

    gResource->GetString(0x7660, text);
    location.SetXY(4.0f, 418.0f);
    mNew = new UIButton(kTriggersNew, NULL, NULL, NULL, GERectangle(location, 90.0f, 20.0f), form, index, 2);
    event = new EESEENewEntry;
    mNew->SetTriggerEvent(kTriggerButtonUp, event);
    event->Dereference();
    mNew->SetBgOpacity(0.4f);
    mNew->SetText(text, font);
    label = mNew->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mNew, kTriggersGroup);
    index++;

    gResource->GetString(0x7661, text);
    location.SetXY(104.0f, 418.0f);
    mDuplicate = new UIButton(kTriggersDuplicate, NULL, NULL, NULL, GERectangle(location, 90.0f, 20.0f), form, index, 2);
    event = new EESEEDuplicateEntry;
    mDuplicate->SetTriggerEvent(kTriggerButtonUp, event);
    event->Dereference();
    mDuplicate->SetBgOpacity(0.4f);
    mDuplicate->SetText(text, font);
    label = mDuplicate->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mDuplicate, kTriggersGroup);
    index++;

    gResource->GetString(0x7662, text);
    location.SetXY(204.0f, 418.0f);
    mDelete = new UIButton(kTriggersDelete, NULL, NULL, NULL, GERectangle(location, 90.0f, 20.0f), form, index, 2);
    event = new EESEEDeleteEntry;
    mDelete->SetTriggerEvent(kTriggerButtonUp, event);
    event->Dereference();
    mDelete->SetBgOpacity(0.4f);
    mDelete->SetText(text, font);
    label = mDelete->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mDelete, kTriggersGroup);
    index++;

    location.SetXY(305.0f, 312.0f);
    mSort = new UIButton(kTriggersSort, form->GetManager()->GetAlphaSortUpBitmap(), NULL, form->GetManager()->GetAlphaSortDownBitmap(),
                         GERectangle(location, form->GetManager()->GetAlphaSortUpBitmap()->GetWidth(),
                                     form->GetManager()->GetAlphaSortUpBitmap()->GetHeight()), form, index, 0);
    event = new EESEEAlphaSort;
    mSort->SetTriggerEvent(kTriggerButtonUp, event);
    event->Dereference();
    form->AddControl(mSort, kTriggersGroup);
    index++;

    location.SetXY(305.0f, mSort->GetRectangle().GetBottom() + 1.0f);
    mUp = new UIButton(kTriggersUp, form->GetManager()->GetSBBitmapUpNormal(), NULL, form->GetManager()->GetSBBitmapUpPressed(),
                         GERectangle(location, form->GetManager()->GetSBBitmapUpNormal()->GetWidth(),
                                     form->GetManager()->GetSBBitmapUpNormal()->GetHeight()), form, index, 0);
    event = new EESEEIncPriority;
    mUp->SetTriggerEvent(kTriggerButtonUp, event);
    event->Dereference();
    form->AddControl(mUp, kTriggersGroup);
    index++;

    location.SetXY(305.0f, mUp->GetRectangle().GetBottom() + 1.0f);
    mDown = new UIButton(kTriggersDown, form->GetManager()->GetSBBitmapDownNormal(), NULL, form->GetManager()->GetSBBitmapDownPressed(),
                         GERectangle(location, form->GetManager()->GetSBBitmapDownNormal()->GetWidth(),
                                     form->GetManager()->GetSBBitmapDownNormal()->GetHeight()), form, index, 0);
    event = new EESEEDecPriority;
    mDown->SetTriggerEvent(kTriggerButtonUp, event);
    event->Dereference();
    form->AddControl(mDown, kTriggersGroup);
    index++;

    location.SetXY(305.0f, mDown->GetRectangle().GetBottom() + 1.0f);
    mShowIDs = new EESETSShowIDsCheckBox(kTriggersShowIDs, "", gFontArial10, location, form->GetManager()->GetCheckOn()->GetWidth(), form->GetManager()->GetCheckOn()->GetHeight(), form, index, 0, false);
    event = new EESEEShowDebugIDs;
    mShowIDs->SetTriggerEvent(kTriggerButtonUp, event);
    event->Dereference();
    form->AddControl(mShowIDs, kTriggersGroup);
    index++;

    gResource->GetString(0x7663, text);
    location.SetXY(329.0f, 290.0f);
    mNameLabel = new UITextLabel(text, font, kTriggersNameLabel, GERectangle(location, 250.0f, (KEPT)font->GetHeight()),
                                 form, 0, index, 0);
    mNameLabel->SetBgOpacity(0.4f);
    label = mNameLabel->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mNameLabel, kTriggersGroup);
    index++;

    location.SetXY(329.0f, 312.0f);
    mName = new UIEditBox(kTriggersName, gFontArial10, 28, false, GERectangle(location, 250.0f, (KEPT)gFontArial10->GetHeight() + 6.0f),
                          form, index, 2, false, false);
    mName->SetBgOpacity(0.4f);
    label = mName->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    event = new EESEESelectName;
    mName->SetTriggerEvent(kTriggerEnter, event);
    event->Dereference();
    form->AddControl(mName, kTriggersGroup);
    index++;

    gResource->GetString(0x76a8, text);
    location.SetXY(589.0f, 290.0f);
    mDescriptionLabel = new UITextLabel(text, font, kTriggersDescriptionLabel, GERectangle(location, 220.0f, (KEPT)font->GetHeight()),
                                        form, 0, index, 0);
    mDescriptionLabel->SetBgOpacity(0.4f);
    label = mDescriptionLabel->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    mDescriptionLabel->SetDisplayMode(kDisplayHidden);
    form->AddControl(mDescriptionLabel, kTriggersGroup);
    index++;

    location.SetXY(589.0f, mDescriptionLabel->GetRectangle().GetBottom() + 5.0f);
    mDescription = new UIEditBox(kTriggersDescription, gFontArial10, 6, false, GERectangle(location, 220.0f, 98.0f),
                                 form, index, 2, true, false);
    mDescription->SetBgOpacity(0.4f);
    label = mDescription->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    mDescription->SetDisplayMode(kDisplayHidden);
    form->AddControl(mDescription, kTriggersGroup);
    index++;

    for (i = 0; i < kTriggersTabCount; i++)
        mTabs[i] = FUN_0056c88c(i, font, form, index);
    FUN_0056cdea();
    mTab = kTriggersTabTriggers;
    mGroup = kTriggersGroupTriggers;
}

EESETriggerScreen::~EESETriggerScreen()
{
    U32 i;

    delete mList;
    for (i = 0; i < kTriggersTabCount; i++)
        delete mTabButtons[i];
    for (i = 0; i < kTriggersTabCount; i++)
        delete mTabs[i];
    delete mName;
    delete mNameLabel;
    delete mNew;
    delete mDuplicate;
    delete mDelete;
    delete mUp;
    delete mDown;
    delete mSort;
    delete mShowIDs;
}

void EESETriggerScreen::FUN_0056c6fe()
{
    U32 line;

    if (mList->GetCurrentSelection(line) == 0) {
        FUN_0056cc40();
        mTabs[mTab]->FUN_0056d787();
        mTabs[mTab]->mSelection = 0;
        FUN_0056d046();
        mList->ChangeSelectionIndex(0, false, true);
        FUN_0056cca4();
    }
}

void EESETriggerScreen::FUN_0056c754()
{
    U32 line;

    if (mList->GetCurrentSelection(line) == 0) {
        FUN_0056cc40();
        mTabs[mTab]->mSelection = line;
        FUN_0056d046();
        mList->ChangeSelectionIndex(line, false, false);
        FUN_0056cca4();
    } else if (mList->GetLineCount() > 0) {
        line = mList->GetLineCount() - 1;
        FUN_0056cc40();
        mTabs[mTab]->mSelection = line;
        FUN_0056d046();
        mList->ChangeSelectionIndex(line, false, false);
        FUN_0056cca4();
    } else {
        mTabs[mTab]->mSelection = 0;
        mTabs[mTab]->mHasSelection = false;
    }
}

void EESETriggerScreen::FUN_0058bd25()
{
    GERectangle world(0.0f, 0.0f, 800.0f, 438.0f);
    EEUIFScenarioEditor *form = (EEUIFScenarioEditor *)mNew->GetForm();

    form->GetControlById(0x12)->SetDisplayMode(kDisplayHidden);
    form->FUN_0058f883(world, false);
    DAT_009128ca = false;
    DAT_009128cb = false;
    DAT_009128cc = false;
    if (DAT_009428a8 != NULL)
        DAT_009428a8->FUN_00514160();
    gUIManager->RedrawAll();
    gUIManager->GetCurrentForm()->SetAllControlsDirty();
    FUN_0056cdea();
    FUN_0056cc40();
    mTabs[mTab]->FUN_0056d8c4();
}

void EESETriggerScreen::FUN_0058b9f4()
{
    mTabs[mTab]->FUN_0056d792();
}

EESETSBaseObject *EESETriggerScreen::FUN_0056c88c(U32 tab, GEFont *font, UIForm *form, U32 &index)
{
    EESETSBaseObject *made = NULL;

    switch (tab) {
    case kTriggersTabTriggers:
        made = new EESETSTrigger(font, form, index);
        break;
    case kTriggersTabConditions:
        made = new EESETSCondition(font, form, index);
        break;
    case kTriggersTabEffects:
        made = new EESETSEffect(font, form, index);
        break;
    case kTriggersTabObjects:
        made = new EESETSObject(font, form, index);
        break;
    case kTriggersTabAreas:
        made = new EESETSArea(font, form, index);
        break;
    }
    return made;
}

void EESETriggerScreen::FUN_0056c955()
{
    U32 line;

    if (mList->GetCurrentSelection(line) == 0 && line < mList->GetLineCount() - 1) {
        FUN_0056cc40();
        mTabs[mTab]->FUN_0056d87c();
        mTabs[mTab]->mSelection = line + 1;
        FUN_0056d046();
        mList->ChangeSelectionIndex(line + 1, false, true);
        FUN_0056cca4();
    }
}

void EESETriggerScreen::FUN_0056c9c2()
{
    U32 line;

    if (mList->GetCurrentSelection(line) == 0) {
        mTabs[mTab]->FUN_0056d8a0();
        FUN_0056d046();
        mTabs[mTab]->mHasSelection = false;
        if (line < mList->GetLineCount())
            mList->ChangeSelectionIndex(line, false, true);
        else
            mList->ChangeSelectionIndex(mList->GetLineCount() - 1, false, true);
        FUN_0056cca4();
    }
}

void EESETriggerScreen::FUN_0058be5d(const GERectangle &rectangle)
{
    GERectangle both;
    EEUIFScenarioEditor *form = gUIManager->GetScenarioEditor();

    if (!form->mUnknown2b6 && rectangle.And(mRectangle, both))
        form->UIForm::DrawBackground(form->mBackground, both, GERectangle(0.0f, 0.0f, 256.0f, 256.0f), mRectangle);
}

void EESETriggerScreen::FUN_0056cab8()
{
    U32 line;

    if (mList->GetCurrentSelection(line) == 0) {
        FUN_0056cc40();
        mTabs[mTab]->FUN_0056d8d5();
        FUN_0056d046();
        mList->ChangeSelectionIndex(mList->GetLineCount() - 1, false, true);
        FUN_0056cca4();
    }
}

void EESETriggerScreen::FUN_0056cb0e(U32 id)
{
    UIForm *form = mNew->GetForm();

    FUN_0056cc40();
    form->GetEntityGroup(mGroup)->Disable();
    mTabs[mTab]->FUN_0056d8c4();
    FUN_0056cc80();
    switch (id) {
    case kTriggersTabFirst + kTriggersTabTriggers:
        mGroup = kTriggersGroupTriggers;
        mTab = kTriggersTabTriggers;
        break;
    case kTriggersTabFirst + kTriggersTabConditions:
        mGroup = kTriggersGroupConditions;
        mTab = kTriggersTabConditions;
        break;
    case kTriggersTabFirst + kTriggersTabEffects:
        mGroup = kTriggersGroupEffects;
        mTab = kTriggersTabEffects;
        break;
    case kTriggersTabFirst + kTriggersTabObjects:
        mGroup = kTriggersGroupObjects;
        mTab = kTriggersTabObjects;
        break;
    case kTriggersTabFirst + kTriggersTabAreas:
        mGroup = kTriggersGroupAreas;
        mTab = kTriggersTabAreas;
        break;
    }
    FUN_0056d046();
    if (mTabs[mTab]->mHasSelection && mList->GetLineCount() > mTabs[mTab]->GetSelection()) {
        mList->ChangeSelectionIndex(mTabs[mTab]->mSelection, false, true);
    } else if (mList->GetLineCount() > 0) {
        mTabs[mTab]->mSelection = mList->GetLineCount() - 1;
        mList->ChangeSelectionIndex(mTabs[mTab]->mSelection, false, true);
    } else {
        mTabs[mTab]->mHasSelection = false;
        mTabs[mTab]->mSelection = 0;
    }
    mTabs[mTab]->FUN_0056d8e7();
    FUN_0056cca4();
    gUIManager->RedrawAll();
}

void EESETriggerScreen::FUN_0056cc40()
{
    DAT_008acb18 = true;
    if (mTabs[mTab]->mHasSelection)
        mTabs[mTab]->FUN_0056d919();
}

void EESETriggerScreen::FUN_0056cc5a()
{
    mName->GetForm()->GetEntityGroup(kTriggersGroup)->Disable();
    mTabs[mTab]->FUN_0056da41();
}

void EESETriggerScreen::FUN_0056cc80()
{
    mDescription->SetDisplayMode(kDisplayHidden);
    mDescriptionLabel->SetDisplayMode(kDisplayHidden);
}

void EESETriggerScreen::FUN_0056cc99()
{
    mSort->SetDisplayMode(kDisplayHidden);
}

void EESETriggerScreen::FUN_0056cca4()
{
    U32 line;

    DAT_008acb18 = false;
    mShowIDs->SetChecked(EEWorld::DAT_00918300.GetScenarioManager()->mShowsIDs);
    if (mList->GetCurrentSelection(line) == 0) {
        mTabs[mTab]->mSelection = line;
        mTabs[mTab]->mHasSelection = true;
        mName->GetForm()->GetEntityGroup(mGroup)->Enable();
        mName->SetDisplayMode(kDisplayShown);
        mNameLabel->SetDisplayMode(kDisplayShown);
        mDelete->SetDisplayMode(kDisplayShown);
        mDuplicate->SetDisplayMode(kDisplayShown);
        mTabs[mTab]->FUN_0056da64();
    } else {
        mTabs[mTab]->mHasSelection = false;
        mName->GetForm()->GetEntityGroup(mGroup)->Disable();
        mName->SetDisplayMode(kDisplayHidden);
        mNameLabel->SetDisplayMode(kDisplayHidden);
        mDelete->SetDisplayMode(kDisplayHidden);
        mDuplicate->SetDisplayMode(kDisplayHidden);
        FUN_0056cc80();
    }
}

void EESETriggerScreen::FUN_0056cd87()
{
    U32 line;

    if (mList->GetCurrentSelection(line) == 0 && line > 0) {
        FUN_0056cc40();
        mTabs[mTab]->FUN_0056d88e();
        mTabs[mTab]->mSelection = line - 1;
        FUN_0056d046();
        mList->ChangeSelectionIndex(line - 1, false, true);
        FUN_0056cca4();
    }
}

void EESETriggerScreen::FUN_0056cdea()
{
    UIForm *form = mNew->GetForm();

    form->GetEntityGroup(kTriggersGroupTriggers)->Disable();
    form->GetEntityGroup(kTriggersGroupObjects)->Disable();
    form->GetEntityGroup(kTriggersGroupAreas)->Disable();
    form->GetEntityGroup(kTriggersGroupConditions)->Disable();
    form->GetEntityGroup(kTriggersGroupEffects)->Disable();
}

void EESETriggerScreen::FUN_005662ca()
{
    FUN_0056cca4();
}

void EESETriggerScreen::FUN_0056ce37()
{
    FUN_0056cc40();
    mTabs[mTab]->FUN_0056dbe0();
    FUN_0056d046();
    mList->ChangeSelectionIndex(mList->GetLineCount() - 1, false, true);
    FUN_0056cca4();
}

void EESETriggerScreen::FUN_0058bf37()
{
    GERectangle world(0.0f, 0.0f, 800.0f, 279.0f);
    GERectangle whole(0.0f, 0.0f, 800.0f, 438.0f);
    EEUIFScenarioEditor *form = (EEUIFScenarioEditor *)mNew->GetForm();

    FUN_005351e8(world);
    form->GetControlById(0x12)->SetDisplayMode(kDisplayShown);
    ((EESEEHideUI *)form->GetControlById(0x12)->GetTriggerEvent(kTriggerChecked))->FUN_0056d361(whole, world);
    form->FUN_0058f883(world, false);
    ((UICheckBox *)form->GetControlById(0x12))->SetChecked(true);
    form->GetEntityGroupById(kTriggersGroup)->Enable();
    DAT_009128ca = false;
    DAT_009128cb = false;
    DAT_009128cc = false;
    if (DAT_009428a8 != NULL)
        DAT_009428a8->FUN_00514160();
    gUIManager->RedrawAll();
    gUIManager->GetCurrentForm()->SetAllControlsDirty();
    form->GetEntityGroup(mGroup)->Enable();
    FUN_0056d046();
    if (mTabs[mTab]->mHasSelection) {
        if (mTabs[mTab]->GetSelection() < mList->GetLineCount())
            mList->ChangeSelectionIndex(mTabs[mTab]->mSelection, false, true);
        else
            mTabs[mTab]->mHasSelection = false;
    }
    mTabs[mTab]->FUN_0056d8e7();
}

void EESETriggerScreen::FUN_0056cfd5()
{
    UWideString text;
    U32 line;

    if (mList->GetCurrentSelection(line) == 0) {
        FUN_0056cc40();
        FUN_0056cca4();
        FUN_0056d046();
        mList->ChangeSelectionIndex(line, false, false);
        mName->GetAllText(text);
        mName->SetCaretLocation(text.GetLength(), 0);
    }
}

void EESETriggerScreen::FUN_0056d046()
{
    std::vector<UWideString> names;

    mList->DeleteAllEntries();
    mTabs[mTab]->mHasSelection = false;
    mTabs[mTab]->FUN_0056da2f(names);
    mList->AppendStringArray(names);
    if (mList->GetLineCount() > 0) {
        mList->GetForm()->GetEntityGroup(mGroup)->Enable();
        mTabs[mTab]->mHasSelection = true;
    } else {
        mList->GetForm()->GetEntityGroup(mGroup)->Disable();
    }
}

#ifdef PORT
void EESETriggerScreen::ShowAnew(bool isOpen)
{
    for (U32 i = 0; i < kTriggersTabCount; i++)
        mTabs[i]->mSelection = 0;
    FUN_0056d046();
    if (mList->GetLineCount() > 0)
        mList->ChangeSelectionIndex(0, false, true);
    if (isOpen)
        FUN_0056cca4();
    else
        FUN_0056cdea();
    gUIManager->RedrawAll();
}
#endif

void EESETriggerScreen::FUN_0056d0d7()
{
    mName->GetForm()->GetEntityGroup(kTriggersGroup)->Enable();
    mTabs[mTab]->FUN_0056dc8d();
}

void EESETriggerScreen::FUN_0056d0fd()
{
    mSort->SetDisplayMode(kDisplayShown);
}

void EESETriggerScreen::FUN_0056643d()
{
    FUN_0056cc40();
}

void EESETriggerScreen::FUN_0058c780()
{
    if (mTabs[mTab]->mHasSelection)
        mTabs[mTab]->FUN_0056278e();
}

void EESETriggerScreen::FUN_0058c4f1(const GE2DPoint &mouse)
{
    if (mTabs[mTab]->mHasSelection)
        mTabs[mTab]->FUN_0056dccf(mouse);
}

void EESETriggerScreen::FUN_0056d139()
{
    if (mTabs[mTab]->mHasSelection)
        mTabs[mTab]->FUN_0056f1b0();
}

void EESETriggerScreen::FUN_0057316a()
{
    mDescription->SetDisplayMode(kDisplayShown);
    mDescriptionLabel->SetDisplayMode(kDisplayShown);
}
