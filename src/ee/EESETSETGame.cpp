#include "EESETSEffectTypes.h"

#include "EECalamityClass.h"
#include "EECalamityManager.h"
#include "EEGraphicEffect.h"
#include "EESETSEffectMacros.h"

#include <algorithm>
#include <stdio.h>

EESETSETGame::EESETSETGame()
{
    mActions[0] = new EESETSETGameDayNight;
    mActions[1] = new EESETSETGameCycleTime;
    mActions[2] = new EESETSETGameCalamity;
    mActions[3] = new EESETSETGameGraphicEffect;
    mActions[4] = new EESETSETGameStartCinematic;
    mActions[5] = new EESETSETGameEndCinematic;
    mActions[6] = new EESETSETGameAmbientWeather;
    mAction = 0;
    mEvent = new EESEEChangeEffectAction;
}

EESETSETGame::~EESETSETGame()
{
    delete mActions[0];
    delete mActions[1];
    delete mActions[2];
    delete mActions[3];
    delete mActions[4];
    delete mActions[5];
    delete mActions[6];
    mEvent->Dereference();
}

EFFECT_ACTION_CHOSEN(EESETSETGame)

void EESETSETGame::FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls)
{
    WRITE_ACTION(mWorldAction);
    WRITE_REST;
}

void EESETSETGame::FUN_0057e86d(Class_00571b93 *controls)
{
    HIDE(controls->mLabels[0]);
    HIDE(controls->mLabels[1]);
    HIDE(controls->mActions[0]);
    mActions[mAction]->FUN_0057e86d(controls);
}

void EESETSETGame::FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls)
{
    SHOW_ACTION(mWorldAction);
    controls->mActions[0]->SetTriggerEvent(kTriggerSelectionChanged, mEvent);
    mActions[mAction]->FUN_0057e942(controls);
    mActions[mAction]->FUN_0057e8a6(effect, controls);
}

void EESETSETGame::FUN_0057e942(Class_00571b93 *controls)
{
    GERectangle rectangle;
    UWideString text;
    GE2DPoint location;
    U32 i;

    gResource->GetString(0x76ac, text);
    location.SetXY(4.0f, 448.0f);
    PUT_LABEL(controls->mLabels[0], 206.0f);

    gResource->GetString(0x7692, text);
    location.SetXY(10.0f, 473.0f);
    PUT_LABEL(controls->mLabels[1], 200.0f);

    location.SetXY(10.0f, 498.0f);
    PUT_LIST(controls->mActions[0], 200);
    FILL_LIST(controls->mActions[0], 0x7387, 0x738d);
    SHOW(controls->mActions[0]);
}

EFFECT_NAME(EESETSETGame, 0x7387)

void EESETSETGameAmbientWeather::FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls)
{
    effect->mUnknown188 = controls->mChecks[0]->GetIsChecked();
}

void EESETSETGameAmbientWeather::FUN_0057e86d(Class_00571b93 *controls)
{
    HIDE(controls->mChecks[0]);
}

void EESETSETGameAmbientWeather::FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls)
{
    controls->mChecks[0]->SetChecked(effect->mUnknown188);
}

void EESETSETGameAmbientWeather::FUN_0057e942(Class_00571b93 *controls)
{
    UWideString text;
    GE2DPoint location;
    GEText *label;

    gResource->GetString(0x79ff, text);
    location.SetXY(220.0f, 498.0f);
    controls->mChecks[0]->SetText(text, gFontArial14);
    controls->mChecks[0]->SetLocation(location);
    controls->mChecks[0]->ChangeWidth(200);
    COLOR_BUTTON(controls->mChecks[0]);
    SHOW(controls->mChecks[0]);
}

// the list has the areas or the objects, and the label says which (our name)
static void FUN_00574d95(bool isArea, UITextLabel *label, UIComboBox *list)
{
    std::vector<UWideString> names;
    UWideString text;
    U32 i;

    if (isArea) {
        gResource->GetString(0x765f, text);
        SCENARIO->FUN_005a3187(names);
    } else {
        gResource->GetString(0x765e, text);
        SCENARIO->FUN_005a371b(names);
    }
    label->SetText(text);
    list->DeleteAllEntries();
    FILL_LIST_NAMES(list);
}

S32 EESEEGCPlace::ProcessEvent(UIForm *form, UIEntity *entity)
{
    UITextLabel *label = (UITextLabel *)form->GetControlById(kTriggersEffectLabelFirst + 3);
    UIComboBox *list = (UIComboBox *)form->GetControlById(kTriggersEffectActionFirst + 2);

    FUN_00574d95(((UIControl *)entity)->GetID() == kTriggersEffectRadioFirst, label, list);
    list->SetCurrentSelection(0);
    return 0;
}

#define WRITE_PLACE(values)                                                                                           \
    if (controls->mActions[1]->GetSelection() != -1)                                                                  \
        effect->mUnknown128 = values[controls->mActions[1]->GetSelection()];                                          \
    effect->mUnknown192 = controls->mRadios[0]->GetIsChecked();                                                       \
    if (controls->mActions[2]->GetSelection() != -1) {                                                                \
        if (effect->mUnknown192)                                                                                      \
            effect->mArea12c = controls->mActions[2]->GetSelection();                                                 \
        else                                                                                                          \
            effect->mObject130 = controls->mActions[2]->GetSelection();                                               \
    }                                                                                                                 \
    controls->mRadios[0]->SetTriggerEvent(kTriggerChecked, NULL);                                                     \
    controls->mRadios[1]->SetTriggerEvent(kTriggerChecked, NULL)
#define HIDE_PLACE                                                                                                    \
    HIDE(controls->mLabels[2]);                                                                                       \
    HIDE(controls->mActions[1]);                                                                                      \
    HIDE(controls->mRadios[0]);                                                                                       \
    HIDE(controls->mRadios[1]);                                                                                       \
    HIDE(controls->mLabels[3]);                                                                                       \
    HIDE(controls->mActions[2]);                                                                                      \
    controls->mRadios[0]->SetTriggerEvent(kTriggerChecked, NULL);                                                     \
    controls->mRadios[1]->SetTriggerEvent(kTriggerChecked, NULL)
#define PUT_PLACE                                                                                                     \
    controls->mActions[1]->ChangeWidth(200);                                                                          \
    controls->mActions[1]->SetLocation(location);                                                                     \
    SHOW(controls->mActions[1]);                                                                                      \
                                                                                                                      \
    location.SetX(controls->mLabels[2]->GetRectangle().GetRight() + 10.0f);                                           \
    location.SetY(448.0f);                                                                                            \
    gResource->GetString(0x76ae, text);                                                                               \
    PUT_RADIO(controls->mRadios[0]);                                                                                  \
    location.SetY(controls->mRadios[0]->GetRectangle().GetBottom() + 1.0f);                                           \
    gResource->GetString(0x76af, text);                                                                               \
    PUT_RADIO(controls->mRadios[1]);                                                                                  \
                                                                                                                      \
    location.SetY(498.0f);                                                                                            \
    rectangle = PLACE(location, 200.0f);                                                                              \
    controls->mLabels[3]->SetRectangle(rectangle);                                                                    \
    controls->mLabels[3]->SetText(UWideString(""));                                                                   \
    SHOW(controls->mLabels[3]);                                                                                       \
    location.SetY(controls->mLabels[3]->GetRectangle().GetBottom() + 3.0f);                                           \
    controls->mActions[2]->DeleteAllEntries();                                                                        \
    controls->mActions[2]->ChangeWidth(200);                                                                          \
    controls->mActions[2]->SetLocation(location);                                                                     \
    SHOW(controls->mActions[2])

void EESETSETGameCalamity::FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls)
{
    WRITE_PLACE(mCalamities);
}

void EESETSETGameCalamity::FUN_0057e86d(Class_00571b93 *controls)
{
    HIDE_PLACE;
}

void EESETSETGameCalamity::FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls)
{
    UIEvent *event;

    controls->mRadios[0]->SetTriggerEvent(kTriggerChecked, NULL);
    controls->mRadios[1]->SetTriggerEvent(kTriggerChecked, NULL);
    CHOOSE_VALUE(controls->mActions[1], mCalamities, (S32)effect->mUnknown128);
    if (effect->mUnknown192) {
        controls->mRadios[0]->Check();
        FUN_00574d95(effect->mUnknown192, controls->mLabels[3], controls->mActions[2]);
        controls->mActions[2]->SetCurrentSelection(effect->mArea12c);
    } else {
        FUN_00574d95(false, controls->mLabels[3], controls->mActions[2]);
        controls->mRadios[1]->Check();
        controls->mActions[2]->SetCurrentSelection(effect->mObject130);
    }
    event = new EESEEGCPlace;
    controls->mRadios[0]->SetTriggerEvent(kTriggerChecked, event);
    controls->mRadios[1]->SetTriggerEvent(kTriggerChecked, event);
    event->Dereference();
}

void EESETSETGameCalamity::FUN_0057e942(Class_00571b93 *controls)
{
    GERectangle rectangle;
    UWideString text;
    GE2DPoint location;
    GEText *label;
    U32 i;

    gResource->GetString(0x76ad, text);
    location.SetXY(220.0f, 473.0f);
    PUT_LABEL(controls->mLabels[2], 200.0f);

    location.SetY(498.0f);
    controls->mActions[1]->DeleteAllEntries();
    for (i = 0; i <= EECalamityManager::Instance()->FUN_00575324(); i++) {
        EECalamityClass *calamity = EECalamityManager::Instance()->FUN_004a900e(i);

        if (calamity != NULL) {
            mCalamities.push_back(calamity->GetIndex());
            gResource->GetString(calamity->GetNameString(), text);
            controls->mActions[1]->AppendLine(text);
        }
    }
    PUT_PLACE;
}

void EESETSETGameCycleTime::FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls)
{
    effect->mUnknown138 = atoi(controls->mNumbers[0]->GetLine(0));
}

void EESETSETGameCycleTime::FUN_0057e86d(Class_00571b93 *controls)
{
    controls->mLabels[2]->SetAlignment(0);
    HIDE(controls->mLabels[2]);
    HIDE(controls->mNumbers[0]);
    HIDE(controls->mLabels[3]);
}

void EESETSETGameCycleTime::FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls)
{
    controls->mNumbers[0]->SetText(effect->mUnknown138);
}

void EESETSETGameCycleTime::FUN_0057e942(Class_00571b93 *controls)
{
    GERectangle rectangle;
    UWideString text;
    GE2DPoint location;

    gResource->GetString(0x76aa, text);
    location.SetXY(220.0f, 473.0f);
    rectangle = PLACE(location, 200.0f);
    controls->mLabels[2]->SetRectangle(rectangle);
    controls->mLabels[2]->SetText(text);
    controls->mLabels[2]->SetAlignment(1);
    SHOW(controls->mLabels[2]);

    location.SetX(controls->mLabels[2]->GetRectangle().GetLeft() + 50.0f);
    location.SetY(controls->mLabels[2]->GetRectangle().GetBottom() + 3.0f);
    controls->mNumbers[0]->SetText(0);
    controls->mNumbers[0]->SetLocation(location);
    SHOW(controls->mNumbers[0]);

    gResource->GetString(0x76ab, text);
    location.SetX(controls->mNumbers[0]->GetRectangle().GetRight() + 1.0f);
    PUT_LABEL(controls->mLabels[3], 90.0f);
}

void EESETSETGameDayNight::FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls)
{
    effect->mUnknown134 = controls->mSliders[0]->GetCurrentRangeValue();
}

#define HIDE_TIME                                                                                                     \
    controls->mLabels[2]->SetAlignment(0);                                                                            \
    HIDE(controls->mLabels[2]);                                                                                       \
    HIDE(controls->mSliders[0]);                                                                                      \
    controls->mSliders[0]->SetTriggerEvent(kTriggerRangeChanged, NULL);                                               \
    controls->mLabels[3]->SetAlignment(0);                                                                            \
    HIDE(controls->mLabels[3])
#define PUT_TIME(string, last, format, modifier, offset, width)                                                       \
    gResource->GetString(string, text);                                                                               \
    location.SetXY(220.0f, 473.0f);                                                                                   \
    rectangle = PLACE(location, 100.0f);                                                                              \
    controls->mLabels[2]->SetRectangle(rectangle);                                                                    \
    controls->mLabels[2]->SetText(text);                                                                              \
    controls->mLabels[2]->SetAlignment(1);                                                                            \
    SHOW(controls->mLabels[2]);                                                                                       \
                                                                                                                      \
    location.SetY(controls->mLabels[2]->GetRectangle().GetBottom() + 5.0f);                                           \
    controls->mSliders[0]->SetRange(0, last);                                                                         \
    controls->mSliders[0]->SetLocation(location);                                                                     \
    controls->mSliders[0]->SetPageSize(1);                                                                            \
    SHOW(controls->mSliders[0]);                                                                                      \
    event = new EESEESliderChange(controls->mLabels[3], UWideString(format), modifier, offset);                       \
    controls->mSliders[0]->SetTriggerEvent(kTriggerRangeChanged, event);                                              \
    event->Dereference();                                                                                             \
                                                                                                                      \
    location.SetX(controls->mSliders[0]->GetRectangle().GetLeft() + 40.0f);                                           \
    location.SetY(controls->mSliders[0]->GetRectangle().GetBottom() + 5.0f);                                          \
    rectangle = PLACE(location, width);                                                                               \
    controls->mLabels[3]->SetRectangle(rectangle);                                                                    \
    controls->mLabels[3]->SetText(controls->mSliders[0]->GetCurrentRangeValue());                                     \
    controls->mLabels[3]->SetAlignment(1);                                                                            \
    SHOW(controls->mLabels[3])

void EESETSETGameDayNight::FUN_0057e86d(Class_00571b93 *controls)
{
    HIDE_TIME;
}

void EESETSETGameDayNight::FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls)
{
    if (controls->mSliders[0]->GetCurrentRangeValue() != effect->mUnknown134)
        controls->mSliders[0]->SetCurrentRangeValue(effect->mUnknown134);
}

void EESETSETGameDayNight::FUN_0057e942(Class_00571b93 *controls)
{
    GERectangle rectangle;
    UWideString text;
    GE2DPoint location;
    UIEvent *event;

    PUT_TIME(0x76a9, 23, "%2.0f", 1.0f, 0.0f, 20.0f);
}

S32 EESEEPlace::ProcessEvent(UIForm *form, UIEntity *entity)
{
    UITextLabel *label = (UITextLabel *)form->GetControlById(kTriggersEffectLabelFirst + 3);
    UIComboBox *list = (UIComboBox *)form->GetControlById(kTriggersEffectActionFirst + 2);

    FUN_00574d95(((UIControl *)entity)->GetID() == kTriggersEffectRadioFirst, label, list);
    list->SetCurrentSelection(0);
    return 0;
}

void EESETSETGameGraphicEffect::FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls)
{
    WRITE_PLACE(mEffects);
}

void EESETSETGameGraphicEffect::FUN_0057e86d(Class_00571b93 *controls)
{
    HIDE_PLACE;
}

void EESETSETGameGraphicEffect::FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls)
{
    UIEvent *event;

    event = controls->mActions[1]->GetTriggerEvent(kTriggerSelectionChanged);
    if (event != NULL) {
        event->Reference();
        controls->mActions[1]->SetTriggerEvent(kTriggerSelectionChanged, NULL);
    }
    CHOOSE_VALUE(controls->mActions[1], mEffects, (S32)effect->mUnknown128);
    if (event != NULL) {
        controls->mActions[1]->SetTriggerEvent(kTriggerSelectionChanged, event);
        event->Dereference();
    }

    event = new EESEEPlace;
    controls->mRadios[0]->SetTriggerEvent(kTriggerChecked, event);
    controls->mRadios[1]->SetTriggerEvent(kTriggerChecked, event);
    event->Dereference();
    if (effect->mUnknown192) {
        FUN_00574d95(effect->mUnknown192, controls->mLabels[3], controls->mActions[2]);
        event = controls->mRadios[0]->GetTriggerEvent(kTriggerChecked);
        event->Reference();
        controls->mRadios[0]->SetTriggerEvent(kTriggerChecked, NULL);
        controls->mRadios[0]->Check();
        controls->mRadios[0]->SetTriggerEvent(kTriggerChecked, event);
        event->Dereference();
        controls->mActions[2]->SetCurrentSelection(effect->mArea12c);
    } else {
        FUN_00574d95(false, controls->mLabels[3], controls->mActions[2]);
        event = controls->mRadios[1]->GetTriggerEvent(kTriggerChecked);
        event->Reference();
        controls->mRadios[1]->SetTriggerEvent(kTriggerChecked, NULL);
        controls->mRadios[1]->Check();
        controls->mRadios[1]->SetTriggerEvent(kTriggerChecked, event);
        event->Dereference();
        controls->mActions[2]->SetCurrentSelection(effect->mObject130);
    }
}

void EESETSETGameGraphicEffect::FUN_0057e942(Class_00571b93 *controls)
{
    GERectangle rectangle;
    UWideString text;
    GE2DPoint location;
    GEText *label;
    U32 i;

    gResource->GetString(0x7706, text);
    location.SetXY(220.0f, 473.0f);
    PUT_LABEL(controls->mLabels[2], 200.0f);

    location.SetY(498.0f);
    controls->mActions[1]->DeleteAllEntries();
    for (i = 0; i < EEGraphicEffect::FUN_00575d89(); i++) {
        EEGraphicEffect *effect = EEGraphicEffect::FUN_00404c83(i);

        if (effect != NULL && effect->mField_de == true) {
            mEffects.push_back(effect->GetIndex());
            gResource->GetString(effect->mNameString, text);
            controls->mActions[1]->AppendLine(text);
        }
    }
    PUT_PLACE;
}

void EESETSETGameStartCinematic::FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls)
{
    effect->mUnknown134 = controls->mSliders[0]->GetCurrentRangeValue();
}

void EESETSETGameStartCinematic::FUN_0057e86d(Class_00571b93 *controls)
{
    HIDE_TIME;
}

void EESETSETGameStartCinematic::FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls)
{
    UWideString text;

    sprintf(text, "%#2.1f", (effect->mUnknown134 + 1.0f) * 0.1f);
    controls->mLabels[3]->SetText(text);
    if (controls->mSliders[0]->GetCurrentRangeValue() != effect->mUnknown134)
        controls->mSliders[0]->SetCurrentRangeValue(effect->mUnknown134);
}

void EESETSETGameStartCinematic::FUN_0057e942(Class_00571b93 *controls)
{
    GERectangle rectangle;
    UWideString text;
    GE2DPoint location;
    UIEvent *event;

    PUT_TIME(0x7bd4, 29, "%#2.1f", 0.1f, 0.1f, 40.0f);
}
