#include "EESETSTrigger.h"

#include "../lle/GEFont.h"
#include "../lle/GEText.h"
#include "../lle/UIButton.h"
#include "../lle/UICheckBox.h"
#include "../lle/UIEditBox.h"
#include "../lle/UIForm.h"
#include "../lle/UIManager.h"
#include "../lle/UITextLabel.h"
#include "../lle/UResourceFile.h"
#include "EEScenarioManager.h"
#include "EESETriggerControls.h"
#include "EESETriggerScreen.h"
#include "EESETSComboBoxes.h"
#include "EESMTrigger.h"
#include "EEUIFScenarioEditor.h"
#include "EEUIManager.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

#include <stdio.h>

#define TEXT_COLOR GEColor(254.0f / 255.0f, 247.0f / 255.0f, 32.0f / 255.0f)
#define SCENARIO EEWorld::DAT_00918300.GetScenarioManager()

// The compiler inlines so much in a function, and no more: the original has something that is gone
// but counts (docs/GAMECODE.md): the unused sizes below
#define SPEND4(items) (items).size(), (items).size(), (items).size(), (items).size()

// The controls are made one after the other in the same way (our names)
#define COLOR_TEXT(text)                                                                                              \
    label = text;                                                                                                     \
    label->SetFgColor(TEXT_COLOR);                                                                                    \
    label->SetIsTransparent(true)
#define ADD_CONTROL(control)                                                                                          \
    form->AddControl(control, kTriggersGroupTriggers);                                                                \
    index++
#define NEW_LABEL(label, id, width)                                                                                   \
    label = new UITextLabel(text, font, id, GERectangle(location, width, 20.0f), form, 0, index, 0);                  \
    label->SetBgOpacity(0.4f)
#define NEW_CHECK(check, id, width)                                                                                   \
    check = new UICheckBox(id, text, font, GERectangle(location, width, 20.0f), form, index, 0, false)
#define NEW_REFERENCE(list, kind, id)                                                                                 \
    list = new EESETSTriggerUIComboBox(kind, id, kComboBoxLabel, std::vector<UWideString>(), gFontArial10, location,  \
                                       200.0f, 400, form, index, 0, 2);                                               \
    COLOR_LIST(list)
#define NEW_LIST(list, id)                                                                                            \
    list = new UIComboBox(id, kComboBoxLabel, std::vector<UWideString>(), gFontArial10,                               \
                          GERectangle(location, 55.0f, 20.0f), 400, form, index, 0, 2);                               \
    COLOR_LIST(list);                                                                                                 \
    ADD_CONTROL(list);                                                                                                \
    gResource->GetString(0x76b6, text);                                                                               \
    list->AppendLine(text);                                                                                           \
    gResource->GetString(0x76b7, text);                                                                               \
    list->AppendLine(text)
#define COLOR_LIST(list)                                                                                              \
    list->SetTextBoxBgOpacity(0.4f);                                                                                  \
    list->SetListBoxAlwaysDirty(true);                                                                                \
    COLOR_TEXT(list->GetGEText());                                                                                    \
    list->SetListBoxSelectedBgColor(GEColor(0.0f, 0.0f, 1.0f));                                                       \
    list->SetBgOpacity(1.0f)
#define NEW_NUMBER(number, id, characters, width)                                                                     \
    number = new UIEditBox(id, font, characters, true, GERectangle(location, width, 20.0f), form, index, 2, false, false); \
    number->SetBgOpacity(0.4f);                                                                                       \
    COLOR_TEXT(number->GetGEText());                                                                                  \
    ADD_CONTROL(number)
#define NEW_REMOVE(button, id)                                                                                        \
    button = new UIButton(id, NULL, NULL, NULL, GERectangle(location, 115.0f, 20.0f), form, index, 2);                \
    button->SetBgOpacity(0.4f);                                                                                       \
    button->SetText(text, font);                                                                                      \
    event = new EESEETriggerRemove;                                                                                   \
    button->SetTriggerEvent(kTriggerButtonUp, event);                                                                 \
    event->Dereference();                                                                                             \
    COLOR_TEXT(button->GetGEText());                                                                                  \
    ADD_CONTROL(button)
#define NEW_ARROW(button, id, normal, pressed)                                                                        \
    button = new UIButton(id, form->GetManager()->normal, NULL, form->GetManager()->pressed,                          \
                          GERectangle(location, 20.0f, 20.0f), form, index, 0);                                       \
    event = new EESEETriggerChangeIndex;                                                                              \
    button->SetTriggerEvent(kTriggerButtonUp, event);                                                                 \
    event->Dereference();                                                                                             \
    ADD_CONTROL(button)

EESETSTrigger::EESETSTrigger(GEFont *font, UIForm *form, U32 &index)
{
    UWideString text;
    GE2DPoint location;
    GEText *label;
    UIEvent *event;

    location.SetXY(3.0f, 496.0f);
    gResource->GetString(0x76b2, text);
    NEW_LABEL(mIfLabel, kTriggersIfLabel, 40.0f);
    COLOR_TEXT(mIfLabel->GetGEText());
    ADD_CONTROL(mIfLabel);

    location.SetXY(3.0f, 543.0f);
    gResource->GetString(0x76b3, text);
    NEW_LABEL(mThenLabel, kTriggersThenLabel, 40.0f);
    COLOR_TEXT(mThenLabel->GetGEText());
    ADD_CONTROL(mThenLabel);

    location.SetXY(0.0f, 448.0f);
    gResource->GetString(0x76b8, text);
    NEW_LABEL(mStatementLabel, kTriggersStatementLabel, 150.0f);
    COLOR_TEXT(mStatementLabel->GetGEText());
    ADD_CONTROL(mStatementLabel);

    location.SetXY(45.0f, 521.0f);
    gResource->GetString(0x76b5, text);
    NEW_LABEL(mDelayLabels[0], kTriggersDelayLabelFirst, 45.0f);
    COLOR_TEXT(mDelayLabels[0]->GetGEText());
    ADD_CONTROL(mDelayLabels[0]);

    location.SetXY(353.0f, 521.0f);
    gResource->GetString(0x76b5, text);
    NEW_LABEL(mDelayLabels[1], kTriggersDelayLabelFirst + 1, 45.0f);
    COLOR_TEXT(mDelayLabels[1]->GetGEText());
    ADD_CONTROL(mDelayLabels[1]);

    location.SetXY(45.0f, 473.0f);
    gResource->GetString(0x76b4, text);
    NEW_LABEL(mNotLabels[0], kTriggersNotLabelFirst, 45.0f);
    mNotLabels[0]->SetAlignment(1);
    COLOR_TEXT(mNotLabels[0]->GetGEText());
    ADD_CONTROL(mNotLabels[0]);

    location.SetXY(353.0f, 473.0f);
    gResource->GetString(0x76b4, text);
    NEW_LABEL(mNotLabels[1], kTriggersNotLabelFirst + 1, 45.0f);
    mNotLabels[1]->SetAlignment(1);
    COLOR_TEXT(mNotLabels[1]->GetGEText());
    ADD_CONTROL(mNotLabels[1]);

    location.SetXY(411.0f, 389.0f);
    gResource->GetString(0x76ab, text);
    NEW_LABEL(mHoldLabel, kTriggersHoldLabel, 100.0f);
    COLOR_TEXT(mHoldLabel->GetGEText());
    ADD_CONTROL(mHoldLabel);

    location.SetXY(103.0f, 473.0f);
    NEW_LABEL(mConditionPlaces[0], kTriggersConditionPlaceFirst, 200.0f);
    mConditionPlaces[0]->SetAlignment(1);
    COLOR_TEXT(mConditionPlaces[0]->GetGEText());
    ADD_CONTROL(mConditionPlaces[0]);

    location.SetXY(411.0f, 473.0f);
    NEW_LABEL(mConditionPlaces[1], kTriggersConditionPlaceFirst + 1, 200.0f);
    mConditionPlaces[1]->SetAlignment(1);
    COLOR_TEXT(mConditionPlaces[1]->GetGEText());
    ADD_CONTROL(mConditionPlaces[1]);

    location.SetXY(103.0f, 521.0f);
    NEW_LABEL(mEffectPlaces[0], kTriggersEffectPlaceFirst, 200.0f);
    mEffectPlaces[0]->SetAlignment(1);
    COLOR_TEXT(mEffectPlaces[0]->GetGEText());
    ADD_CONTROL(mEffectPlaces[0]);

    location.SetXY(411.0f, 521.0f);
    NEW_LABEL(mEffectPlaces[1], kTriggersEffectPlaceFirst + 1, 200.0f);
    mEffectPlaces[1]->SetAlignment(1);
    COLOR_TEXT(mEffectPlaces[1]->GetGEText());
    ADD_CONTROL(mEffectPlaces[1]);

    text = "";
    location.SetXY(56.0f, 496.0f);
    NEW_CHECK(mNegations[0], kTriggersNotFirst, 22.0f);
    ADD_CONTROL(mNegations[0]);

    text = "";
    location.SetXY(364.0f, 496.0f);
    NEW_CHECK(mNegations[1], kTriggersNotFirst + 1, 22.0f);
    ADD_CONTROL(mNegations[1]);

    location.SetXY(92.0f, 496.0f);
    NEW_REFERENCE(mConditions[0], kReferenceConditions, kTriggersConditionFirst);
    ADD_CONTROL(mConditions[0]);

    location.SetXY(400.0f, 496.0f);
    NEW_REFERENCE(mConditions[1], kReferenceConditions, kTriggersConditionFirst + 1);
    ADD_CONTROL(mConditions[1]);

    location.SetXY(294.0f, 496.0f);
    NEW_LIST(mConditionConnectives[0], kTriggersConditionConnectiveFirst);

    location.SetXY(602.0f, 496.0f);
    NEW_LIST(mConditionConnectives[1], kTriggersConditionConnectiveFirst + 1);

    location.SetXY(45.0f, 543.0f);
    NEW_NUMBER(mDelays[0], kTriggersDelayFirst, 4, 45.0f);

    location.SetXY(353.0f, 543.0f);
    NEW_NUMBER(mDelays[1], kTriggersDelayFirst + 1, 4, 45.0f);

    location.SetXY(92.0f, 543.0f);
    NEW_REFERENCE(mEffects[0], kReferenceEffects, kTriggersEffectFirst);
    ADD_CONTROL(mEffects[0]);

    location.SetXY(400.0f, 543.0f);
    NEW_REFERENCE(mEffects[1], kReferenceEffects, kTriggersEffectFirst + 1);
    ADD_CONTROL(mEffects[1]);

    location.SetXY(294.0f, 543.0f);
    NEW_LIST(mEffectConnectives[0], kTriggersEffectConnectiveFirst);

    location.SetXY(602.0f, 543.0f);
    NEW_LIST(mEffectConnectives[1], kTriggersEffectConnectiveFirst + 1);

    location.SetXY(180.0f, 448.0f);
    gResource->GetString(0x503b, text);
    NEW_REMOVE(mRemoveConditions[0], kTriggersRemoveConditionFirst);

    location.SetXY(mRemoveConditions[0]->GetRectangle().GetRight() + 2.0f, 448.0f);
    gResource->GetString(0x503b, text);
    NEW_REMOVE(mRemoveConditions[1], kTriggersRemoveConditionFirst + 1);

    location.SetXY(mRemoveConditions[1]->GetRectangle().GetRight() + 2.0f, 448.0f);
    gResource->GetString(0x503b, text);
    NEW_REMOVE(mRemoveEffects[0], kTriggersRemoveEffectFirst);

    location.SetXY(mRemoveEffects[0]->GetRectangle().GetRight() + 2.0f, 448.0f);
    text = UWideString("--------------");
    NEW_REMOVE(mRemoveEffects[1], kTriggersRemoveEffectFirst + 1);

    location.SetXY(3.0f, 473.0f);
    NEW_ARROW(mConditionsUp, kTriggersFirstConditionsUp, GetSBBitmapLeftNormal(), GetSBBitmapLeftPressed());

    location.SetXY(mConditionConnectives[1]->GetRectangle().GetRight() - 20.0f, 473.0f);
    NEW_ARROW(mConditionsDown, kTriggersFirstConditionsDown, GetSBBitmapRightNormal(), GetSBBitmapRightPressed());

    location.SetXY(3.0f, 521.0f);
    NEW_ARROW(mEffectsUp, kTriggersFirstEffectsUp, GetSBBitmapLeftNormal(), GetSBBitmapLeftPressed());

    location.SetXY(mConditionConnectives[1]->GetRectangle().GetRight() - 20.0f, 521.0f);
    NEW_ARROW(mEffectsDown, kTriggersFirstEffectsDown, GetSBBitmapRightNormal(), GetSBBitmapRightPressed());

    gResource->GetString(0x76b9, text);
    location.SetXY(329.0f, 342.0f);
    NEW_CHECK(mIsEnabled, kTriggersIsEnabled, 250.0f);
    mIsEnabled->SetBgOpacity(0.4f);
    COLOR_TEXT(mIsEnabled->GetTextLabel()->GetGEText());
    ADD_CONTROL(mIsEnabled);

    gResource->GetString(0x76ba, text);
    location.SetXY(329.0f, 367.0f);
    NEW_CHECK(mHolds, kTriggersHolds, 250.0f);
    mHolds->SetBgOpacity(0.4f);
    event = new EESEETriggerConditionTimer;
    mHolds->SetTriggerEvent(kTriggerChecked, event);
    mHolds->SetTriggerEvent(kTriggerUnchecked, event);
    event->Dereference();
    COLOR_TEXT(mHolds->GetTextLabel()->GetGEText());
    ADD_CONTROL(mHolds);

    location.SetXY(349.0f, 389.0f);
    NEW_NUMBER(mHoldSeconds, kTriggersHoldSeconds, 5, 60.0f);

    gResource->GetString(0x76bb, text);
    location.SetXY(329.0f, 418.0f);
    NEW_CHECK(mRepeats, kTriggersRepeats, 250.0f);
    mRepeats->SetBgOpacity(0.4f);
    COLOR_TEXT(mRepeats->GetTextLabel()->GetGEText());
    ADD_CONTROL(mRepeats);

    gResource->GetString(0x7bd5, text);
    location.SetXY(mRepeats->GetRectangle().GetRight() + 5.0f, 418.0f);
    NEW_CHECK(mInCinematic, kTriggersInCinematic, 250.0f);
    mInCinematic->SetBgOpacity(0.4f);
    COLOR_TEXT(mInCinematic->GetTextLabel()->GetGEText());
    ADD_CONTROL(mInCinematic);

    mConnectiveEvent = new EESEETriggerOperator;
    mFirstCondition = 0;
    mFirstEffect = 0;
    SPEND4(SCENARIO->mObjects), SPEND4(SCENARIO->mObjects), SCENARIO->mObjects.size(), SCENARIO->mObjects.size();
}

EESETSTrigger::~EESETSTrigger()
{
    delete mIfLabel;
    delete mThenLabel;
    delete mStatementLabel;
    delete mDelayLabels[0];
    delete mDelayLabels[1];
    delete mNotLabels[0];
    delete mNotLabels[1];
    delete mHoldLabel;
    delete mNegations[0];
    delete mNegations[1];
    delete mConditions[0];
    delete mConditions[1];
    delete mConditionConnectives[0];
    delete mConditionConnectives[1];
    delete mDelays[0];
    delete mDelays[1];
    delete mEffects[0];
    delete mEffects[1];
    delete mEffectConnectives[0];
    delete mEffectConnectives[1];
    delete mRemoveConditions[0];
    delete mRemoveConditions[1];
    delete mRemoveEffects[0];
    delete mRemoveEffects[1];
    delete mConditionsUp;
    delete mConditionsDown;
    delete mEffectsUp;
    delete mEffectsDown;
    delete mConditionPlaces[0];
    delete mConditionPlaces[1];
    delete mEffectPlaces[0];
    delete mEffectPlaces[1];
    delete mHoldSeconds;
    delete mRepeats;
    delete mIsEnabled;
    delete mHolds;
    delete mInCinematic;
    mConnectiveEvent->Dereference();
}

void EESETSTrigger::FUN_0056d787()
{
    SCENARIO->FUN_005a046b();
}

void EESETSTrigger::FUN_0056d87c()
{
    SCENARIO->FUN_005a0c5d(mSelection);
}

void EESETSTrigger::FUN_0056d88e()
{
    SCENARIO->FUN_005a3dc7(mSelection);
}

void EESETSTrigger::FUN_0056d8a0()
{
    mFirstCondition = 0;
    mFirstEffect = 0;
    SCENARIO->FUN_005a0ed9(mSelection);
}

void EESETSTrigger::FUN_00585fe4(bool isHidden)
{
    U32 mode = isHidden == true ? kDisplayHidden : kDisplayShown;

    mNotLabels[1]->SetDisplayMode(mode);
    mNegations[1]->SetDisplayMode(mode);
    mConditions[1]->SetDisplayMode(mode);
    mConditionConnectives[1]->SetDisplayMode(mode);
    mRemoveConditions[1]->SetDisplayMode(mode);
    mConditionPlaces[1]->SetDisplayMode(mode);
}

void EESETSTrigger::FUN_0058602f(bool isHidden)
{
    U32 mode = isHidden == true ? kDisplayHidden : kDisplayShown;

    mDelayLabels[1]->SetDisplayMode(mode);
    mDelays[1]->SetDisplayMode(mode);
    mEffects[1]->SetDisplayMode(mode);
    mEffectConnectives[1]->SetDisplayMode(mode);
    mRemoveEffects[1]->SetDisplayMode(mode);
    mEffectPlaces[1]->SetDisplayMode(mode);
}

void EESETSTrigger::FUN_0056d8d5()
{
    mFirstCondition = 0;
    mFirstEffect = 0;
    SCENARIO->FUN_005a1764(mSelection);
}

void EESETSTrigger::FUN_0056d8e7()
{
    std::vector<UWideString> names;
    U32 i;

    mConditions[0]->DeleteAllEntries();
    mConditions[1]->DeleteAllEntries();
    mEffects[0]->DeleteAllEntries();
    mEffects[1]->DeleteAllEntries();

    SCENARIO->FUN_005a3246(names);
    for (i = 0; i < names.size(); i++) {
        mConditions[0]->AppendLine(names[i]);
        mConditions[1]->AppendLine(names[i]);
    }
    names.clear();
    SCENARIO->FUN_005a3599(names);
    for (i = 0; i < names.size(); i++) {
        mEffects[0]->AppendLine(names[i]);
        mEffects[1]->AppendLine(names[i]);
    }
    gUIManager->GetScenarioEditor()->FUN_005604ba()->FUN_0056cc80();
    gUIManager->GetScenarioEditor()->FUN_005604ba()->FUN_0056cc99();
}

void EESETSTrigger::FUN_0056d919()
{
    UWideString text;
    EESMTrigger *trigger = SCENARIO->FUN_0057ed54(GetSelection());

    if (trigger != NULL) {
        EESETriggerScreen *screen = gUIManager->GetScenarioEditor()->FUN_005604ba();
        U32 selection;

        trigger->mName = UWideString(screen->mName->GetText(0));
        screen = gUIManager->GetScenarioEditor()->FUN_005604ba();
        screen->mDescription->GetAllText(text);
        trigger->mUnknown18 = text;
        trigger->mIsEnabled = mIsEnabled->GetIsChecked();
        if (mHolds->GetIsChecked())
            trigger->mHoldSeconds = mHoldSeconds->GetTextAsInt(0);
        else
            trigger->mHoldSeconds = 0;
        trigger->mRepeats = mRepeats->GetIsChecked();
        trigger->mUnknown5b = mInCinematic->GetIsChecked();

        selection = mConditions[0]->GetSelection();
        if (selection != -1 && trigger->FUN_005b9609(mFirstCondition) != NULL)
            trigger->FUN_005b9b98(mFirstCondition, mNegations[0]->GetIsChecked(), selection);
        if (mFirstCondition < trigger->FUN_004a65a9() - 1) {
            selection = mConditions[1]->GetSelection();
            if (selection != -1 && trigger->FUN_005b9609(mFirstCondition + 1) != NULL)
                trigger->FUN_005b9b98(mFirstCondition + 1, mNegations[1]->GetIsChecked(), selection);
            mConditionConnectives[1]->SetTriggerEvent(kTriggerSelectionChanged, NULL);
        }
        selection = mEffects[0]->GetSelection();
        if (selection != -1 && trigger->FUN_005b962d(mFirstEffect) != NULL) {
            U32 delay = mDelays[0]->GetTextAsInt(0);

            trigger->FUN_005b9c96(mFirstEffect, delay, selection);
        }
        if (mFirstEffect < trigger->FUN_00586bc9() - 1) {
            selection = mEffects[1]->GetSelection();
            if (selection != -1 && trigger->FUN_005b962d(mFirstEffect + 1) != NULL) {
                U32 delay = mDelays[1]->GetTextAsInt(0);

                trigger->FUN_005b9c96(mFirstEffect + 1, delay, selection);
            }
            mEffectConnectives[1]->SetTriggerEvent(kTriggerSelectionChanged, NULL);
        }
        mConditionConnectives[0]->SetTriggerEvent(kTriggerSelectionChanged, NULL);
        mEffectConnectives[0]->SetTriggerEvent(kTriggerSelectionChanged, NULL);
    }
}

void EESETSTrigger::FUN_00586437(U32 id)
{
    EESMTrigger *trigger = SCENARIO->FUN_0057ed54(GetSelection());

    FUN_0056d919();
    switch (id) {
    case kTriggersConditionConnectiveFirst:
        trigger->FUN_005b9bbe(mFirstCondition, mConditionConnectives[0]->GetSelection() + 1);
        break;
    case kTriggersConditionConnectiveFirst + 1:
        trigger->FUN_005b9bbe(mFirstCondition + 1, mConditionConnectives[1]->GetSelection() + 1);
        mFirstCondition++;
        break;
    case kTriggersEffectConnectiveFirst:
        trigger->FUN_005b9cbc(mFirstEffect, mEffectConnectives[0]->GetSelection() + 1);
        break;
    case kTriggersEffectConnectiveFirst + 1:
        trigger->FUN_005b9cbc(mFirstEffect + 1, mEffectConnectives[1]->GetSelection() + 1);
        mFirstEffect++;
        break;
    }
    FUN_0056da64();
}

void EESETSTrigger::FUN_0056da2f(std::vector<UWideString> &names)
{
    SCENARIO->FUN_005a37da(names);
}

void EESETSTrigger::FUN_0056da41()
{
    mHolds->SetDisplayMode(kDisplayHidden);
    mRepeats->SetDisplayMode(kDisplayHidden);
    mHoldSeconds->SetDisplayMode(kDisplayHidden);
    mIsEnabled->SetDisplayMode(kDisplayHidden);
    mHoldLabel->SetDisplayMode(kDisplayHidden);
    mInCinematic->SetDisplayMode(kDisplayHidden);
}

void EESETSTrigger::FUN_0056da64()
{
    UWideString word;
    UWideString text;
    EESMTrigger *trigger;

    mConditionConnectives[0]->SetTriggerEvent(kTriggerSelectionChanged, NULL);
    mEffectConnectives[0]->SetTriggerEvent(kTriggerSelectionChanged, NULL);
    mConditionConnectives[1]->SetTriggerEvent(kTriggerSelectionChanged, NULL);
    mEffectConnectives[1]->SetTriggerEvent(kTriggerSelectionChanged, NULL);
    trigger = SCENARIO->FUN_0057ed54(GetSelection());
    if (trigger != NULL) {
        EESETriggerScreen *screen = gUIManager->GetScenarioEditor()->FUN_005604ba();
        EESMTConditionWrapper *condition;
        EESMTEffectWrapper *effect;
        bool isLast;
        U32 hasMore;

        screen->FUN_0057316a();
        screen = gUIManager->GetScenarioEditor()->FUN_005604ba();
        screen->mName->SetText(trigger->mName);
        screen = gUIManager->GetScenarioEditor()->FUN_005604ba();
        screen->mDescription->SetText(trigger->mUnknown18);
        mIsEnabled->SetChecked(trigger->mIsEnabled);
        mHoldSeconds->SetText(trigger->mHoldSeconds);
        mHolds->SetChecked(trigger->mHoldSeconds > 0);
        mRepeats->SetChecked(trigger->mRepeats);
        mInCinematic->SetChecked(trigger->mUnknown5b);

        if (mFirstCondition >= trigger->FUN_004a65a9() - 1)
            mFirstCondition = 0;
        if (mFirstEffect >= trigger->FUN_00586bc9() - 1)
            mFirstEffect = 0;

        isLast = trigger->FUN_004a65a9() == 1;
        FUN_00585fe4(isLast);
        if (!isLast) {
            condition = trigger->FUN_005b9609(mFirstCondition + 1);
            mNegations[1]->SetChecked(condition->mIsNegated);
            mConditions[1]->SetCurrentSelection(condition->mCondition);
            FUN_00586adf(mConditionConnectives[1], condition->mConnective);
        }
        isLast = trigger->FUN_00586bc9() == 1;
        FUN_0058602f(isLast);
        if (!isLast) {
            effect = trigger->FUN_005b962d(mFirstEffect + 1);
            mDelays[1]->SetText(effect->mDelay);
            mEffects[1]->SetCurrentSelection(effect->mEffect);
            FUN_00586adf(mEffectConnectives[1], effect->mConnective);
        }
        mConditionsUp->SetDisplayMode(mFirstCondition != 0);
        mEffectsUp->SetDisplayMode(mFirstEffect != 0);
        hasMore = (S32)mFirstCondition < (S32)trigger->FUN_004a65a9() - 2;
        mConditionsDown->SetDisplayMode(hasMore);
        hasMore = (S32)mFirstEffect < (S32)trigger->FUN_00586bc9() - 2;
        mEffectsDown->SetDisplayMode(hasMore);

        condition = trigger->FUN_005b9609(mFirstCondition);
        mNegations[0]->SetChecked(condition->mIsNegated);
        mConditions[0]->SetCurrentSelection(condition->mCondition);
        FUN_00586adf(mConditionConnectives[0], condition->mConnective);
        effect = trigger->FUN_005b962d(mFirstEffect);
        mDelays[0]->SetText(effect->mDelay);
        mEffects[0]->SetCurrentSelection(effect->mEffect);
        FUN_00586adf(mEffectConnectives[0], effect->mConnective);

        gResource->GetString(0x765c, word);
        sprintf(text, "%s %d", (const char *)word, mFirstCondition);
        mConditionPlaces[0]->SetText(text);
        sprintf(text, "%s %d", (const char *)word, mFirstCondition + 1);
        mConditionPlaces[1]->SetText(text);
        gResource->GetString(0x765d, word);
        sprintf(text, "%s %d", (const char *)word, mFirstEffect);
        mEffectPlaces[0]->SetText(text);
        sprintf(text, "%s %d", (const char *)word, mFirstEffect + 1);
        mEffectPlaces[1]->SetText(text);

        gResource->GetString(0x76be, word);
        if (mFirstCondition == 0 && trigger->FUN_004a65a9() == 1) {
            mRemoveConditions[0]->SetDisplayMode(kDisplayHidden);
        } else {
            sprintf(text, "%s %s", (const char *)word, (const char *)mConditionPlaces[0]->GetText(0));
            mRemoveConditions[0]->SetText(text, gFontArial12);
            mRemoveConditions[0]->SetDisplayMode(kDisplayShown);
        }
        if (mFirstEffect == 0 && trigger->FUN_00586bc9() == 1) {
            mRemoveEffects[0]->SetDisplayMode(kDisplayHidden);
        } else {
            sprintf(text, "%s %s", (const char *)word, (const char *)mEffectPlaces[0]->GetText(0));
            mRemoveEffects[0]->SetText(text, gFontArial12);
            mRemoveEffects[0]->SetDisplayMode(kDisplayShown);
        }
        sprintf(text, "%s %s", (const char *)word, (const char *)mConditionPlaces[1]->GetText(0));
        mRemoveConditions[1]->SetText(text, gFontArial12);
        sprintf(text, "%s %s", (const char *)word, (const char *)mEffectPlaces[1]->GetText(0));
        mRemoveEffects[1]->SetText(text, gFontArial12);
    }
}

void EESETSTrigger::FUN_0056dbe0()
{
    mFirstCondition = 0;
    mFirstEffect = 0;
    SCENARIO->FUN_005a095c();
}

void EESETSTrigger::FUN_00586a33(U32 id)
{
    EESMTrigger *trigger = SCENARIO->FUN_0057ed54(GetSelection());

    FUN_0056d919();
    switch (id) {
    case kTriggersRemoveConditionFirst:
        trigger->FUN_005b92c2(mFirstCondition);
        if (mFirstCondition + 1 == trigger->FUN_004a65a9() && mFirstCondition > 0)
            mFirstCondition--;
        break;
    case kTriggersRemoveConditionFirst + 1:
        trigger->FUN_005b92c2(mFirstCondition + 1);
        if (mFirstCondition + 1 == trigger->FUN_004a65a9() && mFirstCondition > 0)
            mFirstCondition--;
        break;
    case kTriggersRemoveEffectFirst:
        trigger->FUN_005b9339(mFirstEffect);
        if (mFirstEffect + 1 == trigger->FUN_00586bc9() && mFirstEffect > 0)
            mFirstEffect--;
        break;
    case kTriggersRemoveEffectFirst + 1:
        trigger->FUN_005b9339(mFirstEffect + 1);
        if (mFirstEffect + 1 == trigger->FUN_00586bc9() && mFirstEffect > 0)
            mFirstEffect--;
        break;
    }
    FUN_0056da64();
}

void EESETSTrigger::FUN_00586adf(UIComboBox *list, U32 connective)
{
    UWideString text;

    switch (connective) {
    case 0:
        gResource->GetString(0x76bd, text);
        ((UITextLabel *)list->GetTextLabel())->SetText(text);
        list->SetCurrentSelection(-1);
        break;
    case 1:
        list->SetCurrentSelection(0);
        break;
    case 2:
        list->SetCurrentSelection(1);
        break;
    }
    list->SetTriggerEvent(kTriggerSelectionChanged, mConnectiveEvent);
}

void EESETSTrigger::FUN_0056dc8d()
{
    if (mHolds->GetIsChecked() == true) {
        mHoldSeconds->SetDisplayMode(kDisplayShown);
        mHoldLabel->SetDisplayMode(kDisplayShown);
    } else {
        mHoldSeconds->SetDisplayMode(kDisplayHidden);
        mHoldLabel->SetDisplayMode(kDisplayHidden);
    }
    mHolds->SetDisplayMode(kDisplayShown);
    mRepeats->SetDisplayMode(kDisplayShown);
    mIsEnabled->SetDisplayMode(kDisplayShown);
    mInCinematic->SetDisplayMode(kDisplayShown);
}
