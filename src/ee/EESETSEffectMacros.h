// What the files of the effects' tab share: the controls are placed in the same way again and again. All of
// these are our names.
#ifndef EE_EESETSEFFECTMACROS_H
#define EE_EESETSEFFECTMACROS_H

#include "../lle/GEFont.h"
#include "../lle/GEText.h"
#include "../lle/UICheckBox.h"
#include "../lle/UIESliderChange.h"
#include "../lle/UIEditBox.h"
#include "../lle/UIForm.h"
#include "../lle/UILBString.h"
#include "../lle/UIRadioButton.h"
#include "../lle/UISlider.h"
#include "../lle/UITextLabel.h"
#include "../lle/UResourceFile.h"
#include "Class_00571b93.h"
#include "EEScenarioManager.h"
#include "EESETriggerControls.h"
#include "EESETriggerScreen.h"
#include "EESETSComboBoxes.h"
#include "EESMEffect.h"
#include "EEUIFScenarioEditor.h"
#include "EEUIManager.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

#define TEXT_COLOR GEColor(254.0f / 255.0f, 247.0f / 255.0f, 32.0f / 255.0f)
#define SCENARIO EEWorld::DAT_00918300.GetScenarioManager()
#define SCREEN gUIManager->GetScenarioEditor()->FUN_005604ba()
// The compiler inlines so much in a function, and no more: the original has something that is gone
// but counts (docs/GAMECODE.md): the unused sizes at some ends
#define SPEND4(items) (items).size(), (items).size(), (items).size(), (items).size()

#define SHOW(control) control->SetDisplayMode(kDisplayShown)
#define HIDE(control) control->SetDisplayMode(kDisplayHidden)
// a place and what is as large from there
#define PLACE(at, width) GERectangle(at, GE2DPoint((at).GetX() + (width), (at).GetY() + 20.0f))
// text and location have what goes there
#define PUT_LABEL(label, width)                                                                                       \
    rectangle = PLACE(location, width);                                                                               \
    label->SetRectangle(rectangle);                                                                                   \
    label->SetText(text);                                                                                             \
    SHOW(label)
#define PUT_LIST(list, width)                                                                                         \
    list->SetLocation(location);                                                                                      \
    list->ChangeWidth(width);                                                                                         \
    list->DeleteAllEntries()
#define FILL_LIST(list, first, last)                                                                                  \
    for (i = first; i <= last; i++) {                                                                                 \
        gResource->GetString(i, text);                                                                                \
        list->AppendLine(text);                                                                                       \
    }
#define FILL_LIST_NAMES(list)                                                                                         \
    for (i = 0; i < names.size(); i++)                                                                                \
        list->AppendLine(names[i])
#define PUT_PLAYERS(list, shown)                                                                                      \
    list->SetLocation(location);                                                                                      \
    list->SetShown(shown)
#define COLOR_BUTTON(button)                                                                                          \
    label = button->GetTextLabel()->GetGEText();                                                                      \
    label->SetFgColor(TEXT_COLOR);                                                                                    \
    label->SetIsTransparent(true)
#define PUT_RADIO(button)                                                                                             \
    button->SetText(text, gFontArial12);                                                                              \
    COLOR_BUTTON(button);                                                                                             \
    button->SetLocation(location);                                                                                    \
    SHOW(button)
// a list of ours of all areas or all objects
#define PUT_REFERENCES(list, kind, getNames)                                                                          \
    list->DeleteAllEntries();                                                                                         \
    list->mKind = kind;                                                                                               \
    SCENARIO->getNames(names);                                                                                        \
    FILL_LIST_NAMES(list);                                                                                            \
    SHOW(list)
#define HIDE_FORM_CONTROL(control) HIDE(control->GetForm()->GetControlById(8))
#define SHOW_FORM_CONTROL(control) SHOW(control->GetForm()->GetControlById(8))
#define CHOOSE_VALUE(list, values, value)                                                                             \
    if (std::find(values.begin(), values.end(), value) != values.end())                                               \
        list->SetCurrentSelection(std::find(values.begin(), values.end(), value) - values.begin());                   \
    else if (list->GetListBox()->GetLineCount() > 0)                                                                  \
        list->SetCurrentSelection(0)
// something is chosen without the event of that. There are three ways to write it
#define WITHOUT_EVENT(list, choose)                                                                                   \
    event = list->GetTriggerEvent(kTriggerSelectionChanged);                                                          \
    if (event != NULL)                                                                                                \
        event->Reference();                                                                                           \
    list->SetTriggerEvent(kTriggerSelectionChanged, NULL);                                                            \
    choose;                                                                                                           \
    if (event != NULL) {                                                                                              \
        list->SetTriggerEvent(kTriggerSelectionChanged, event);                                                       \
        event->Dereference();                                                                                         \
    }
#define WITHOUT_ITS_EVENT(list, choose)                                                                               \
    event = list->GetTriggerEvent(kTriggerSelectionChanged);                                                          \
    if (event != NULL) {                                                                                              \
        event->Reference();                                                                                           \
        list->SetTriggerEvent(kTriggerSelectionChanged, NULL);                                                        \
    }                                                                                                                 \
    choose;                                                                                                           \
    if (event != NULL) {                                                                                              \
        list->SetTriggerEvent(kTriggerSelectionChanged, event);                                                       \
        event->Dereference();                                                                                         \
    }

// The functions that the kinds with a list of what they can do have alike
#define EFFECT_ACTION_CHOSEN(Kind)                                                                                    \
    void Kind::FUN_0057e7e2(EESMEffect *effect, Class_00571b93 *controls)                                             \
    {                                                                                                                 \
        mActions[mAction]->FUN_0057e86d(controls);                                                                    \
        mAction = controls->mActions[0]->GetSelection();                                                              \
        mActions[mAction]->FUN_0057e942(controls);                                                                    \
        mActions[mAction]->FUN_0057e8a6(effect, controls);                                                            \
        FUN_0057ebe1(effect, controls);                                                                               \
    }
#define WRITE_ACTION(field)                                                                                           \
    if (controls->mActions[0]->GetSelection() != -1) {                                                                \
        effect->field = controls->mActions[0]->GetSelection();                                                        \
        mAction = effect->field;                                                                                      \
    }
#define WRITE_REST                                                                                                    \
    mActions[mAction]->FUN_0057e86d(controls);                                                                        \
    mActions[mAction]->FUN_0057e83f(effect, controls);                                                                \
    controls->mActions[0]->SetTriggerEvent(kTriggerSelectionChanged, NULL)
#define SHOW_ACTION(field)                                                                                            \
    mAction = effect->field;                                                                                          \
    controls->mActions[0]->SetTriggerEvent(kTriggerSelectionChanged, NULL);                                           \
    controls->mActions[0]->SetCurrentSelection(mAction)
#define EFFECT_NAME(Kind, first)                                                                                      \
    void Kind::FUN_0057ebe1(EESMEffect *effect, Class_00571b93 *)                                                     \
    {                                                                                                                 \
        UWideString name;                                                                                             \
        UWideString word;                                                                                             \
        UWideString &effectName = effect->mName;                                                                      \
                                                                                                                      \
        name = effectName;                                                                                            \
        if (name.GetLength() > 0 && name[0] == '<') {                                                                 \
            U32 place;                                                                                                \
                                                                                                                      \
            gResource->GetString(first + mAction, name);                                                              \
            place = name.Find(" ", 0);                                                                                \
            if (place > 0)                                                                                            \
                word.CopyString(name, place);                                                                         \
            else                                                                                                      \
                word = name;                                                                                          \
            {                                                                                                         \
                UWideString open("<");                                                                                \
                                                                                                                      \
                name = open + word + ">";                                                                             \
            }                                                                                                         \
            effectName = name;                                                                                        \
            SCREEN->mName->SetText(name);                                                                             \
        }                                                                                                             \
    }

#endif
