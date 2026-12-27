#include "EESETSEffect.h"

#include "../lle/GEText.h"
#include "../lle/UIComboBox.h"
#include "../lle/UIEditBox.h"
#include "../lle/UIForm.h"
#include "../lle/UITextLabel.h"
#include "../lle/UResourceFile.h"
#include "Class_00571b93.h"
#include "EEScenarioManager.h"
#include "EESEPlayerScreen.h"
#include "EESETriggerControls.h"
#include "EESETriggerScreen.h"
#include "EESETSComboBoxes.h"
#include "EESMEffect.h"
#include "EESMTrigger.h"
#include "EEUIFScenarioEditor.h"
#include "EEUIManager.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

#define TEXT_COLOR GEColor(254.0f / 255.0f, 247.0f / 255.0f, 32.0f / 255.0f)
#define SCENARIO EEWorld::DAT_00918300.GetScenarioManager()
// a place and what is as large from there (our name)
#define PLACE(at, width) GERectangle(at, GE2DPoint((at).GetX() + (width), (at).GetY() + 20.0f))
#define SCREEN gUIManager->GetScenarioEditor()->FUN_005604ba()

EESETSEffect::EESETSEffect(GEFont *font, UIForm *form, U32 &index)
{
    UWideString text;
    std::vector<UWideString> kinds;
    GE2DPoint location;
    GEText *label;
    UIEvent *event;
    U32 i;

    mControls = new Class_00571b93(font, form, index);

    gResource->GetString(0x7690, text);
    location.SetXY(329.0f, 336.0f);
    mKindLabel = new UITextLabel(text, font, kTriggersEffectKindLabel, GERectangle(location, 200.0f, 20.0f), form, 0, index, 0);
    mKindLabel->SetBgOpacity(0.4f);
    label = mKindLabel->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mKindLabel, kTriggersGroupEffects);
    index++;

    location.SetXY(329.0f, mKindLabel->GetRectangle().GetBottom() + 4.0f);
    kinds.resize(6);
    for (i = 0; i < 6; i++)
        gResource->GetString(0x7289 + i, kinds[i]);
    mKindList = new UIComboBox(kTriggersEffectKind, kComboBoxLabel, kinds, font, GERectangle(location, 200.0f, 20.0f), 400, form,
                               index, 0, 2);
    event = new EESEEChangeEffectType;
    mKindList->SetTriggerEvent(kTriggerSelectionChanged, event);
    event->Dereference();
    mKindList->SetTextBoxBgOpacity(0.4f);
    mKindList->SetListBoxAlwaysDirty(true);
    label = mKindList->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    mKindList->SetListBoxSelectedBgColor(GEColor(0.0f, 0.0f, 1.0f));
    mKindList->SetBgOpacity(1.0f);
    form->AddControl(mKindList, kTriggersGroupEffects);
    index++;

    mKinds[0] = new EESETSETNoEffect;
    mKinds[kEffectObject] = new EESETSETObject;
    mKinds[kEffectPlayer] = new EESETSETPlayer;
    mKinds[kEffectTrigger] = new EESETSETTrigger;
    mKinds[kEffectText] = new EESETSETMedia;
    mKinds[kEffectWorld] = new EESETSETGame;
    mKinds[kEffectComputer] = new EESETSETAI;
    mKind = kEffectObject;
}

EESETSEffect::~EESETSEffect()
{
    delete mControls;
    delete mKindLabel;
    delete mKindList;
    delete mKinds[0];
    delete mKinds[kEffectObject];
    delete mKinds[kEffectPlayer];
    delete mKinds[kEffectTrigger];
    delete mKinds[kEffectText];
    delete mKinds[kEffectWorld];
    delete mKinds[kEffectComputer];
}

void EESETSEffect::FUN_00572e3c()
{
    mKinds[mKind]->FUN_0057e7e2(SCENARIO->FUN_00573183(GetSelection() + 1), mControls);
}

void EESETSEffect::FUN_00572e6a()
{
    EESMEffect *effect = SCENARIO->FUN_00573183(mSelection + 1);
    U32 kind = mKindList->GetSelection() + 1;

    if (kind != mKind) {
        mKinds[mKind]->FUN_0057e86d(mControls);
        mKind = kind;
        mKinds[mKind]->FUN_0057e942(mControls);
        mKinds[mKind]->FUN_0057e8a6(effect, mControls);
    }
}

void EESETSEffect::FUN_0056d787()
{
    SCENARIO->FUN_005a00ed();
}

void EESETSEffect::FUN_0056d87c()
{
    SCENARIO->FUN_005a0ad5(mSelection + 1);
}

void EESETSEffect::FUN_0056d88e()
{
    SCENARIO->FUN_005a3c8d(mSelection + 1);
}

void EESETSEffect::FUN_0056d8a0()
{
    SCENARIO->FUN_005a0da1(mSelection + 1);
    mKinds[mKind]->FUN_0057e86d(mControls);
}

void EESETSEffect::FUN_0056d8d5()
{
    SCENARIO->FUN_005a1393(mSelection + 1);
}

void EESETSEffect::FUN_0056d8e7()
{
    EEUIFScenarioEditor *form = (EEUIFScenarioEditor *)mKindLabel->GetForm();
    U32 playerCount = form->FUN_00589864()->FUN_005660de();
    U32 i;

    for (i = 0; i < 3; i++)
        mControls->mPlayers[i]->mPlayerCount = playerCount;
    mKinds[mKind]->FUN_0057e942(mControls);
    SCREEN->FUN_0056cc80();
    SCREEN->FUN_0056d0fd();
}

void EESETSEffect::FUN_0056d919()
{
    UWideString text;
    EESMEffect *effect = SCENARIO->FUN_00573183(mSelection + 1);
    EESETriggerScreen *screen = SCREEN;

    effect->mName = UWideString(screen->FUN_0056f4af());
    SCREEN->mDescription->GetAllText(text);
    effect->mUnknown28 = text;
    mKinds[mKind]->FUN_0057e83f(effect, mControls);
    effect->mKind = mKind;
    SCENARIO->mObjects.size(), SCENARIO->mObjects.size();
}

void EESETSEffect::FUN_0056da2f(std::vector<UWideString> &names)
{
    SCENARIO->FUN_005a34d6(names);
}

void EESETSEffect::FUN_0056da64()
{
    EESMEffect *effect = SCENARIO->FUN_00573183(mSelection + 1);

    if (effect != NULL) {
        EESETriggerScreen *screen = SCREEN;

        screen->FUN_0057316a();
        screen = SCREEN;
        screen->mName->SetText(effect->mName);
        SCREEN->mDescription->SetText(effect->mUnknown28);
        mKinds[mKind]->FUN_0057e86d(mControls);
        mKind = effect->mKind;
        if (mKind != 0) {
            mKindList->SetCurrentSelection(mKind - 1);
            if (mKind == mKindList->GetSelection() + 1)
                mKinds[mKind]->FUN_0057e942(mControls);
        } else {
            mKinds[0]->FUN_0057e942(mControls);
        }
        if (mKind == 0)
            mKinds[0]->FUN_0057e942(mControls);
        mKinds[mKind]->FUN_0057e8a6(effect, mControls);
    }
    SCENARIO->mObjects.size(), SCENARIO->mObjects.size();
}

void EESETSEffect::FUN_0056da41()
{
    mKindList->SetDisplayMode(kDisplayHidden);
    mKindLabel->SetDisplayMode(kDisplayHidden);
}

void EESETSEffect::FUN_0056dc8d()
{
    mKindList->SetDisplayMode(kDisplayShown);
    mKindLabel->SetDisplayMode(kDisplayShown);
}

void EESETSEffect::FUN_0056dbe0()
{
    SCENARIO->FUN_005a0793();
}

void EESETSEffect::FUN_0056f1b0()
{
    EESMEffect *effect = SCENARIO->FUN_00573183(mSelection + 1);

    if (effect != NULL)
        mKinds[mKind]->FUN_0057ebe1(effect, mControls);
}

void EESETSETNoEffect::FUN_0057e942(Class_00571b93 *controls)
{
    UIForm *form = controls->mLine->GetForm();

    form->GetControlById(kTriggersEffectKindLabel)->SetDisplayMode(kDisplayHidden);
    form->GetControlById(kTriggersEffectKind)->SetDisplayMode(kDisplayHidden);
    form->GetControlById(kTriggersName)->SetDisplayMode(kDisplayHidden);
    form->GetControlById(kTriggersNameLabel)->SetDisplayMode(kDisplayHidden);
    form->GetControlById(kTriggersDuplicate)->SetDisplayMode(kDisplayHidden);
    form->GetControlById(kTriggersDelete)->SetDisplayMode(kDisplayHidden);
}

void EESETSETNoEffect::FUN_0057e86d(Class_00571b93 *controls)
{
    UIForm *form = controls->mLine->GetForm();

    form->GetControlById(kTriggersEffectKindLabel)->SetDisplayMode(kDisplayShown);
    form->GetControlById(kTriggersEffectKind)->SetDisplayMode(kDisplayShown);
    form->GetControlById(kTriggersName)->SetDisplayMode(kDisplayShown);
    form->GetControlById(kTriggersNameLabel)->SetDisplayMode(kDisplayShown);
    form->GetControlById(kTriggersDuplicate)->SetDisplayMode(kDisplayShown);
    form->GetControlById(kTriggersDelete)->SetDisplayMode(kDisplayShown);
}

void EESETSETTrigger::FUN_0057e7e2(EESMEffect *effect, Class_00571b93 *controls)
{
    EESETriggerScreen *screen;

    FUN_0057e83f(effect, controls);
    FUN_0057ebe1(effect, controls);
    screen = SCREEN;
    effect->mName = UWideString(screen->FUN_0056f4af());
}

void EESETSETTrigger::FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls)
{
    if (controls->mReferences[0]->GetSelection() != -1)
        effect->mTrigger = controls->mReferences[0]->GetSelection();
    effect->mTriggerAction = controls->mLists[1]->GetSelection();
}

void EESETSETTrigger::FUN_0057e86d(Class_00571b93 *controls)
{
    controls->mLabels[2]->SetDisplayMode(kDisplayHidden);
    controls->mLabels[0]->SetDisplayMode(kDisplayHidden);
    controls->mReferences[0]->SetDisplayMode(kDisplayHidden);
    controls->mLabels[1]->SetDisplayMode(kDisplayHidden);
    controls->mLists[1]->SetDisplayMode(kDisplayHidden);
}

void EESETSETTrigger::FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls)
{
    UIEvent *event;

    event = controls->mReferences[0]->GetTriggerEvent(kTriggerSelectionChanged);
    if (event != NULL)
        event->Reference();
    controls->mReferences[0]->SetTriggerEvent(kTriggerSelectionChanged, NULL);
    controls->mReferences[0]->SetCurrentSelection(effect->mTrigger);
    if (event != NULL) {
        controls->mReferences[0]->SetTriggerEvent(kTriggerSelectionChanged, event);
        event->Dereference();
    }

    event = controls->mLists[1]->GetTriggerEvent(kTriggerSelectionChanged);
    if (event != NULL)
        event->Reference();
    controls->mLists[1]->SetTriggerEvent(kTriggerSelectionChanged, NULL);
    controls->mLists[1]->SetCurrentSelection(effect->mTriggerAction);
    if (event != NULL) {
        controls->mLists[1]->SetTriggerEvent(kTriggerSelectionChanged, event);
        event->Dereference();
    }
}

void EESETSETTrigger::FUN_0057e942(Class_00571b93 *controls)
{
    std::vector<UWideString> names;
    GERectangle rectangle;
    UWideString text;
    GE2DPoint location;
    UIEvent *event;
    U32 i;

    gResource->GetString(0x76b1, text);
    location.SetXY(4.0f, 448.0f);
    rectangle = PLACE(location, 206.0f);
    controls->mLabels[2]->SetRectangle(rectangle);
    controls->mLabels[2]->SetText(text);
    controls->mLabels[2]->SetDisplayMode(kDisplayShown);

    gResource->GetString(0x765b, text);
    location.SetXY(10.0f, 473.0f);
    rectangle = PLACE(location, 200.0f);
    controls->mLabels[0]->SetRectangle(rectangle);
    controls->mLabels[0]->SetText(text);
    controls->mLabels[0]->SetDisplayMode(kDisplayShown);

    location.SetXY(10.0f, 498.0f);
    controls->mReferences[0]->SetLocation(location);
    controls->mReferences[0]->ChangeWidth(200);
    controls->mReferences[0]->DeleteAllEntries();
    controls->mReferences[0]->mKind = kReferenceTriggers;
    SCENARIO->FUN_005a37da(names);
    for (i = 0; i < names.size(); i++)
        controls->mReferences[0]->AppendLine(names[i]);
    controls->mReferences[0]->SetDisplayMode(kDisplayShown);
    event = new EESEEChangeEffectAction;
    controls->mReferences[0]->SetTriggerEvent(kTriggerSelectionChanged, event);

    gResource->GetString(0x76b0, text);
    location.SetXY(controls->mLabels[0]->GetRectangle().GetRight() + 10.0f, 473.0f);
    rectangle = PLACE(location, 200.0f);
    controls->mLabels[1]->SetRectangle(rectangle);
    controls->mLabels[1]->SetText(text);
    controls->mLabels[1]->SetDisplayMode(kDisplayShown);

    location.SetY(498.0f);
    controls->mLists[1]->SetLocation(location);
    controls->mLists[1]->ChangeWidth(200);
    controls->mLists[1]->DeleteAllEntries();
    for (i = 0x73d2; i <= 0x73d5; i++) {
        gResource->GetString(i, text);
        controls->mLists[1]->AppendLine(text);
    }
    controls->mLists[1]->SetDisplayMode(kDisplayShown);
}

void EESETSETTrigger::FUN_0057ebe1(EESMEffect *effect, Class_00571b93 *controls)
{
    UWideString name;
    UWideString triggerName;
    UWideString action;
    UWideString &effectName = effect->mName;

    name = effectName;
    if (name.GetLength() > 0 && name[0] == '<') {
        U32 place = effect->mTrigger;
        EESMTrigger *trigger = SCENARIO->FUN_0057ed54(place);

        if (trigger != NULL)
            triggerName = trigger->mName;
        else
            gResource->GetString(0x32c9, triggerName);
        gResource->GetString(0x73d2 + controls->mLists[1]->GetSelection(), action);
        {
            UWideString open("<");

            name = open + triggerName + " " + action + ">";
        }
        effectName = name;
        SCREEN->mName->SetText(name);
    }
}
