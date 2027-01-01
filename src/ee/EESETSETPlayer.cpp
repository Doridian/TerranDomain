#include "EESETSEffectTypes.h"

#include "../common/Spend.h"
#include "../lle/UIESliderChange.h"
#include "EESETSEffectMacros.h"
#include "EESETSTechNames.h"

#include <algorithm>
#include <stdio.h>
#include <stdlib.h>

bool EESETSETPlayerTechnology::DAT_00919e64 = false;

EESETSETPlayer::EESETSETPlayer()
{
    mActions[0] = new EESETSETPlayerVictory;
    mActions[2] = new EESETSETPlayerVictory;
    mActions[3] = new EESETSETPlayerDiplomacy;
    mActions[4] = new EESETSETPlayerResource;
    mActions[5] = new EESETSETPlayerTechnology;
    mActions[1] = new EESETSETPlayerView;
    mActions[6] = new EESETSETPlayerCivPoint;
    mActions[7] = new EESETSETPCameraFadeIn;
    mActions[8] = new EESETSETPCameraFadeOut;
    mActions[9] = new EESETSETPVisibility;
    mActions[10] = new EESETSETPVisibility;
    mActions[11] = new EESETSETMiniMapFlare;
    mAction = 0;
    mEvent = new EESEEChangeEffectAction;
}

EESETSETPlayer::~EESETSETPlayer()
{
    delete mActions[0];
    delete mActions[2];
    delete mActions[3];
    delete mActions[4];
    delete mActions[5];
    delete mActions[1];
    delete mActions[6];
    delete mActions[7];
    delete mActions[8];
    delete mActions[9];
    delete mActions[10];
    delete mActions[11];
    mEvent->Dereference();
}

EFFECT_ACTION_CHOSEN(EESETSETPlayer)

void EESETSETPlayer::FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls)
{
    WRITE_ACTION(mPlayerAction);
    effect->mPlayers = controls->mPlayers[0]->FUN_00586d28();
    WRITE_REST;
}

void EESETSETPlayer::FUN_0057e86d(Class_00571b93 *controls)
{
    HIDE(controls->mLabels[0]);
    HIDE(controls->mLabels[1]);
    HIDE(controls->mLabels[2]);
    HIDE(controls->mPlayers[0]);
    HIDE(controls->mActions[0]);
    mActions[mAction]->FUN_0057e86d(controls);
}

void EESETSETPlayer::FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls)
{
    SHOW_ACTION(mPlayerAction);
    controls->mActions[0]->SetTriggerEvent(kTriggerSelectionChanged, mEvent);
    mActions[mAction]->FUN_0057e942(controls);
    controls->mPlayers[0]->FUN_00586d87(effect->mPlayers);
    mActions[mAction]->FUN_0057e8a6(effect, controls);
}

void EESETSETPlayer::FUN_0057e942(Class_00571b93 *controls)
{
    GERectangle rectangle;
    std::vector<UWideString> names;
    UWideString text;
    GE2DPoint location;
    U32 i;

    gResource->GetString(0x769a, text);
    location.SetXY(4.0f, 448.0f);
    PUT_LABEL(controls->mLabels[0], 210.0f);

    gResource->GetString(0x7692, text);
    location.SetXY(10.0f, 473.0f);
    PUT_LABEL(controls->mLabels[1], 200.0f);

    location.SetXY(10.0f, 498.0f);
    PUT_LIST(controls->mActions[0], 200);
    FILL_LIST(controls->mActions[0], 0x730c, 0x7317);
    SHOW(controls->mActions[0]);

    gResource->GetString(0x502b, text);
    location.SetXY(220.0f, 473.0f);
    PUT_LABEL(controls->mLabels[2], 175.0f);

    location.SetXY(220.0f, 498.0f);
    PUT_PLAYERS(controls->mPlayers[0], 0x80);
    SHOW(controls->mPlayers[0]);
}

void EESETSETPlayer::FUN_0057ebe1(EESMEffect *effect, Class_00571b93 *controls)
{
    UWideString name;
    UWideString format;
    UWideString word;
    UWideString action;
    UWideString player;
    UWideString value;
    UWideString &effectName = effect->mName;

    name = effectName;
    if (name.GetLength() > 0 && name[0] == '<') {
        U32 which = controls->mPlayers[0]->FUN_00586d28();
        U32 place;

        if (which <= 6) {
            gResource->GetString(0x717a + which, player);
        } else {
            gResource->GetString(0x7181, format);
            sprintf(player, format, which - 6);
        }
        gResource->GetString(0x730c + mAction, action);
        place = action.Find(" ", 0);
        if (place > 0)
            word.CopyString(action, place);
        else
            word = action;
        switch (mAction) {
        case 3:
            which = controls->mPlayers[1]->FUN_00586d28();
            if (which <= 6) {
                gResource->GetString(0x717a + which, value);
            } else {
                gResource->GetString(0x7181, format);
                sprintf(value, format, which - 6);
            }
            value += " ";
            value += controls->mLists[1]->GetTextLabel()->GetText(0);
            break;
        case 4:
            value = controls->mLists[1]->GetTextLabel()->GetText(0);
            break;
        case 5:
            value += controls->mRadios[2]->GetIsChecked() ? " + " : " - ";
            value += controls->mLists[1]->GetTextLabel()->GetText(0);
            break;
        case 6:
            value += controls->mNumbers[0]->GetLine(0);
            break;
        }
        {
            UWideString open("<");

            name = open + word + " " + player + " " + value + ">";
        }
        effectName = name;
        SCREEN->mName->SetText(name);
    }
}

// the list has the areas or the objects, and the label says which (our name)
static void FUN_00577c21(UITextLabel *label, EESETSEScenarioComboBox *list, bool isArea)
{
    std::vector<UWideString> names;
    UWideString text;
    UIEvent *event;
    U32 i;

    if (isArea) {
        list->mKind = kReferenceAreas;
        gResource->GetString(0x765f, text);
        SCENARIO->FUN_005a3187(names);
    } else {
        list->mKind = kReferenceObjects;
        gResource->GetString(0x765e, text);
        SCENARIO->FUN_005a371b(names);
    }
    label->SetText(text);
    list->DeleteAllEntries();
    FILL_LIST_NAMES(list);
    WITHOUT_EVENT(list, list->SetCurrentSelection(0));
}

#define USE_PLACE(label, reference, radio)                                                                            \
    UITextLabel *name = (UITextLabel *)form->GetControlById(kTriggersEffectLabelFirst + label);                       \
    EESETSEScenarioComboBox *list =                                                                                   \
        (EESETSEScenarioComboBox *)form->GetControlById(kTriggersEffectReferenceFirst + reference);                   \
                                                                                                                      \
    FUN_00577c21(name, list, ((UIControl *)entity)->GetID() == kTriggersEffectRadioFirst + radio);                    \
    return 0
#define SHOW_PLACE(isArea, area, object, label, reference, first)                                                     \
    if (isArea) {                                                                                                     \
        controls->mRadios[first]->Check();                                                                            \
        FUN_00577c21(label, reference, true);                                                                         \
        WITHOUT_EVENT(reference, reference->SetCurrentSelection(area));                                               \
    } else {                                                                                                          \
        controls->mRadios[first + 1]->Check();                                                                        \
        FUN_00577c21(label, reference, false);                                                                        \
        WITHOUT_EVENT(reference, reference->SetCurrentSelection(object));                                             \
    }
#define PUT_SLOT(at, width, height) GERectangle(at, GE2DPoint((at).GetX() + (width), (at).GetY() + (height)))
#define PUT_PLACE_LIST(label, reference)                                                                              \
    label->SetRectangle(rectangle);                                                                                   \
    label->SetText(UWideString("----"));                                                                              \
    SHOW(label);                                                                                                      \
    location.SetY(label->GetRectangle().GetBottom() + 1.0f);                                                          \
    PUT_LIST(reference, 175);                                                                                         \
    SHOW(reference)

S32 EESEEUseAreaObject::ProcessEvent(UIForm *form, UIEntity *entity)
{
    USE_PLACE(3, 1, 0);
}

void EESETSETMiniMapFlare::FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls)
{
    effect->mUnknown18f = controls->mRadios[0]->GetIsChecked();
    if (controls->mReferences[1]->GetSelection() != -1) {
        if (effect->mUnknown18f)
            effect->mArea178 = controls->mReferences[1]->GetSelection();
        else
            effect->mObject17c = controls->mReferences[1]->GetSelection();
    }
    controls->mRadios[1]->SetTriggerEvent(kTriggerChecked, NULL);
    controls->mRadios[0]->SetTriggerEvent(kTriggerChecked, NULL);
}

void EESETSETMiniMapFlare::FUN_0057e86d(Class_00571b93 *controls)
{
    HIDE(controls->mLabels[3]);
    HIDE(controls->mReferences[1]);
    HIDE(controls->mRadios[1]);
    HIDE(controls->mRadios[0]);
    controls->mRadios[1]->SetTriggerEvent(kTriggerChecked, NULL);
    controls->mRadios[0]->SetTriggerEvent(kTriggerChecked, NULL);
    SHOW_FORM_CONTROL(controls->mReferences[1]);
}

void EESETSETMiniMapFlare::FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls)
{
    UIEvent *event;

    WITHOUT_EVENT(controls->mPlayers[0], controls->mPlayers[0]->FUN_00586d87(effect->mPlayers));
    SHOW_PLACE(effect->mUnknown18f, effect->mArea178, effect->mObject17c, controls->mLabels[3],
        controls->mReferences[1], 0);
    event = new EESEEUseAreaObject;
    controls->mRadios[0]->SetTriggerEvent(kTriggerChecked, event);
    controls->mRadios[1]->SetTriggerEvent(kTriggerChecked, event);
    event->Dereference();
}

void EESETSETMiniMapFlare::FUN_0057e942(Class_00571b93 *controls)
{
    GERectangle rectangle;
    std::vector<UWideString> names;
    UWideString text;
    GE2DPoint location(430.0f, 473.0f);
    GEText *label;

    gResource->GetString(0x76ae, text);
    PUT_RADIO(controls->mRadios[0]);
    location.SetY(controls->mRadios[0]->GetRectangle().GetBottom() + 1.0f);
    gResource->GetString(0x76af, text);
    PUT_RADIO(controls->mRadios[1]);

    location.SetXY(controls->mRadios[1]->GetRectangle().GetRight() + 10.0f, 473.0f);
    rectangle = PUT_SLOT(location, 175.0f, 18.0f);
    PUT_PLACE_LIST(controls->mLabels[3], controls->mReferences[1]);
    controls->mReferences[1]->SetTriggerEvent(kTriggerSelectionChanged, NULL);

    controls->mPlayers[0]->SetShown(0x88);
    location.SetXY(220.0f, 473.0f);
    controls->mLabels[2]->SetLocation(location);
    location.SetY(498.0f);
    controls->mPlayers[0]->SetLocation(location);
    controls->mPlayers[0]->SetShown(0x88);
    HIDE_FORM_CONTROL(controls->mReferences[1]);
}

#define SHOW_PLAYERS                                                                                                  \
    UIEvent *event;                                                                                                   \
                                                                                                                      \
    WITHOUT_EVENT(controls->mPlayers[0], controls->mPlayers[0]->FUN_00586d87(effect->mPlayers))

void EESETSETPCameraFadeIn::FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls)
{
    SHOW_PLAYERS;
}

void EESETSETPCameraFadeIn::FUN_0057e942(Class_00571b93 *controls)
{
    controls->mPlayers[0]->SetShown(0xde);
}

void EESETSETPCameraFadeOut::FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls)
{
    SHOW_PLAYERS;
}

void EESETSETPCameraFadeOut::FUN_0057e942(Class_00571b93 *controls)
{
    controls->mPlayers[0]->SetShown(0xde);
}

void EESETSETPVisibility::FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls)
{
    SHOW_PLAYERS;
}

void EESETSETPVisibility::FUN_0057e942(Class_00571b93 *controls)
{
    controls->mPlayers[0]->SetShown(0xde);
}

void EESETSETPlayerCivPoint::FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls)
{
    effect->mUnknown16c = atoi(controls->mNumbers[0]->GetLine(0));
}

void EESETSETPlayerCivPoint::FUN_0057e86d(Class_00571b93 *controls)
{
    HIDE(controls->mLabels[3]);
    HIDE(controls->mNumbers[0]);
}

void EESETSETPlayerCivPoint::FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls)
{
    SHOW_PLAYERS;
    controls->mNumbers[0]->SetText(effect->mUnknown16c);
}

void EESETSETPlayerCivPoint::FUN_0057e942(Class_00571b93 *controls)
{
    GERectangle rectangle;
    UWideString text;
    GE2DPoint location;

    gResource->GetString(0x767f, text);
    location.SetXY(405.0f, 473.0f);
    PUT_LABEL(controls->mLabels[3], 75.0f);
    location.SetY((KEPT)(controls->mLabels[3]->GetRectangle().GetBottom() + 5.0));
    controls->mNumbers[0]->SetText(1);
    controls->mNumbers[0]->SetLocation(location);
    SHOW(controls->mNumbers[0]);
    controls->mPlayers[0]->SetShown(0x88);
}

void EESETSETPlayerDiplomacy::FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls)
{
    effect->mUnknowne0 = controls->mPlayers[1]->FUN_00586d28();
    effect->mUnknowncc = controls->mLists[1]->GetSelection();
}

void EESETSETPlayerDiplomacy::FUN_0057e86d(Class_00571b93 *controls)
{
    HIDE(controls->mLabels[3]);
    HIDE(controls->mLabels[4]);
    HIDE(controls->mPlayers[1]);
    HIDE(controls->mLabels[5]);
    HIDE(controls->mLists[1]);
}

void EESETSETPlayerDiplomacy::FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls)
{
    SHOW_PLAYERS;
    WITHOUT_EVENT(controls->mPlayers[1], controls->mPlayers[1]->FUN_00586d87(effect->mUnknowne0));
    WITHOUT_EVENT(controls->mLists[1], controls->mLists[1]->SetCurrentSelection(effect->mUnknowncc));
}

void EESETSETPlayerDiplomacy::FUN_0057e942(Class_00571b93 *controls)
{
    GERectangle rectangle;
    UWideString text;
    GE2DPoint location;
    U32 i;

    gResource->GetString(0x7693, text);
    location.SetXY(405.0f, 498.0f);
    rectangle = PLACE(location, 20.0f);
    controls->mLabels[3]->SetRectangle(rectangle);
    controls->mLabels[3]->SetText(text);
    controls->mLabels[3]->SetAlignment(1);
    SHOW(controls->mLabels[3]);

    gResource->GetString(0x502b, text);
    location.SetX(controls->mLabels[3]->GetRectangle().GetRight() + 10.0f);
    location.SetY(473.0f);
    PUT_LABEL(controls->mLabels[4], 175.0f);
    location.SetY(498.0f);
    PUT_PLAYERS(controls->mPlayers[1], 0x99);
    SHOW(controls->mPlayers[1]);

    gResource->GetString(0x769d, text);
    location.SetY(controls->mPlayers[1]->GetRectangle().GetBottom() + 5.0f);
    PUT_LABEL(controls->mLabels[5], 100.0f);
    location.SetY(controls->mLabels[5]->GetRectangle().GetBottom() + 3.0f);
    PUT_LIST(controls->mLists[1], 100);
    FILL_LIST(controls->mLists[1], 0x7346, 0x7347);
    SHOW(controls->mLists[1]);
    controls->mPlayers[0]->SetShown(0x99);
}

void EESETSETPlayerResource::FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls)
{
    effect->mUnknownc8 = controls->mLists[1]->GetSelection();
    effect->mUnknown170 = controls->mActions[2]->GetSelection();
    effect->mUnknown174 = atoi(controls->mNumbers[0]->GetLine(0));
}

void EESETSETPlayerResource::FUN_0057e86d(Class_00571b93 *controls)
{
    HIDE(controls->mLabels[3]);
    HIDE(controls->mLists[1]);
    HIDE(controls->mActions[2]);
    HIDE(controls->mLabels[4]);
    HIDE(controls->mNumbers[0]);
}

void EESETSETPlayerResource::FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls)
{
    SHOW_PLAYERS;
    WITHOUT_EVENT(controls->mLists[1], if (effect->mUnknownc8 != controls->mLists[1]->GetSelection())
        controls->mLists[1]->SetCurrentSelection(effect->mUnknownc8));
    if (effect->mUnknown170 != controls->mActions[2]->GetSelection())
        controls->mActions[2]->SetCurrentSelection(effect->mUnknown170);
    controls->mNumbers[0]->SetText(effect->mUnknown174);
}

void EESETSETPlayerResource::FUN_0057e942(Class_00571b93 *controls)
{
    GERectangle rectangle;
    UWideString text;
    UWideString line;
    UWideString other;
    UWideString kind;
    GE2DPoint location;
    U32 i;
    U32 j;

    gResource->GetString(0x767c, text);
    location.SetXY(405.0f, 473.0f);
    PUT_LABEL(controls->mLabels[3], 75.0f);

    location.SetX(controls->mLabels[3]->GetRectangle().GetRight() + 5.0f);
    controls->mLists[1]->DeleteAllEntries();
    for (i = 0; i <= 10; i++) {
        gResource->GetString(0x73e6 + i, text);
        controls->mLists[1]->AppendLine(text);
    }
    gResource->GetString(0x79e0, text);
    for (j = i; j < i + 10; j++) {
        sprintf(line, "%s%d", (const char *)text, j - i);
        controls->mLists[1]->AppendLine(line);
    }
    for (j = 0x75a4; j <= 0x75a8; j++) {
        gResource->GetString(j, kind);
        gResource->GetString(0x7bd6, other);
        sprintf(line, "%s %s", (const char *)kind, (const char *)other);
        controls->mLists[1]->AppendLine(line);
        gResource->GetString(0x7bd8, other);
        sprintf(line, "%s %s", (const char *)kind, (const char *)other);
        controls->mLists[1]->AppendLine(line);
    }
    for (j = 0x79e1; j <= 0x79fe; j++) {
        // the original looks at the wrong one of its counters here (docs/BUGS.md)
#ifdef PORT
        if (j - 0x79e0 != 0x16 && j - 0x79e0 != 0x17)
#else
        if (i - 0x79e0 != 0x16 && i - 0x79e0 != 0x17)
#endif
            gResource->GetString(j, text);
        else
            gResource->GetString(0x79fe, text);
        controls->mLists[1]->AppendLine(text);
    }
    controls->mLists[1]->GetGEText()->SetFont(gFontArial10);
    controls->mLists[1]->ChangeWidth(125);
    controls->mLists[1]->SetLocation(location);
    SHOW(controls->mLists[1]);

    location.SetY(controls->mLabels[3]->GetRectangle().GetBottom() + 3.0f);
    controls->mActions[2]->DeleteAllEntries();
    FILL_LIST(controls->mActions[2], 0x733c, 0x733e);
    controls->mActions[2]->ChangeWidth(165);
    controls->mActions[2]->SetLocation(location);
    SHOW(controls->mActions[2]);

    gResource->GetString(0x767f, text);
    location.SetY(controls->mActions[2]->GetRectangle().GetBottom() + 5.0f);
    PUT_LABEL(controls->mLabels[4], 75.0f);
    location.SetX(controls->mActions[2]->GetRectangle().GetRight() - controls->mNumbers[0]->GetWidth());
    controls->mNumbers[0]->SetText(0);
    controls->mNumbers[0]->SetLocation(location);
    SHOW(controls->mNumbers[0]);
    controls->mPlayers[0]->SetShown(0x98);
}

void EESETSETPlayerTechnology::FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls)
{
    effect->mTech = mTechs[controls->mLists[1]->GetSelection()];
    effect->mUnknown191 = controls->mRadios[2]->GetIsChecked();
}

void EESETSETPlayerTechnology::FUN_0057e86d(Class_00571b93 *controls)
{
    HIDE(controls->mRadios[2]);
    HIDE(controls->mRadios[3]);
    HIDE(controls->mLabels[3]);
    HIDE(controls->mLists[1]);
}

void EESETSETPlayerTechnology::FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls)
{
    std::vector<S32>::iterator at;
    S32 tech;

    SHOW_PLAYERS;
    // the original keeps the first control's event here (docs/BUGS.md)
#ifdef PORT
    event = controls->mLists[1]->GetTriggerEvent(kTriggerSelectionChanged);
#else
    controls->mLists[1]->GetTriggerEvent(kTriggerSelectionChanged);
#endif
    if (event != NULL) {
        event->Reference();
        controls->mLists[1]->SetTriggerEvent(kTriggerSelectionChanged, NULL);
    }
    tech = effect->mTech;
    at = std::find(mTechs.begin(), mTechs.end(), tech);
    if (at != mTechs.end())
        controls->mLists[1]->SetCurrentSelection(at - mTechs.begin());
    else
        controls->mLists[1]->SetCurrentSelection(0);
    if (event != NULL) {
        controls->mLists[1]->SetTriggerEvent(kTriggerSelectionChanged, event);
        event->Dereference();
    }
    if (effect->mUnknown191)
        controls->mRadios[2]->Check();
    else
        controls->mRadios[3]->Check();
}

void EESETSETPlayerTechnology::FUN_0057e942(Class_00571b93 *controls)
{
    GERectangle rectangle;
    UWideString text;
    GE2DPoint location;
    GEText *label;
    U32 i;

    if (!DAT_00919e64) {
        DAT_00917de8.FUN_005bbad8(&mTechs);
        for (i = 0; i < kEpochCount; i++)
            mTechs.push_back(i);
        for (i = 0; i < mTechs.size();) {
            if (DAT_00917de8.FUN_004019a1(mTechs[i])->mData->mField_f4 == true)
                i++;
            else
                mTechs.erase(mTechs.begin() + i);
        }
        std::sort(mTechs.begin(), mTechs.end(), ConditionTechLess());
        DAT_00919e64 = true;
    }

    gResource->GetString(0x769e, text);
    location.SetXY(405.0f, 448.0f);
    PUT_RADIO(controls->mRadios[2]);
    gResource->GetString(0x503b, text);
    location.SetY(controls->mRadios[2]->GetRectangle().GetBottom() + 1.0f);
    PUT_RADIO(controls->mRadios[3]);

    gResource->GetString(0x7685, text);
    location.SetXY(405.0f, 498.0f);
    PUT_LABEL(controls->mLabels[3], 254.0f);
    location.SetY(controls->mLabels[3]->GetRectangle().GetBottom() + 3.0f);
    controls->mLists[1]->DeleteAllEntries();
    for (i = 0; i < mTechs.size(); i++) {
        EETechTreeNode *node = DAT_00917de8.FUN_004019a1(mTechs[i]);

        if (node != NULL)
            GetDataName(node->mData, text);
        else
            text = "";
        if (node != NULL && text == "FONTS")
            sprintf(text, "BAD Node %d - (name not available in release)", node->mData->mId);
        controls->mLists[1]->AppendLine(text);
    }
    controls->mLists[1]->ChangeWidth(254);
    controls->mLists[1]->SetLocation(location);
    SHOW(controls->mLists[1]);
    controls->mPlayers[0]->SetShown(0x98);
    SPEND(2, SCENARIO->mObjects.size());
}

void EESETSETPlayerVictory::FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls)
{
    UIEvent *event;

    WITHOUT_ITS_EVENT(controls->mPlayers[0], controls->mPlayers[0]->FUN_00586d87(effect->mPlayers));
}

void EESETSETPlayerVictory::FUN_0057e942(Class_00571b93 *controls)
{
    controls->mPlayers[0]->SetShown(0xde);
}

S32 EESEEMoveAreaObject::ProcessEvent(UIForm *form, UIEntity *entity)
{
    USE_PLACE(3, 1, 0);
}

S32 EESEEFaceAreaObject::ProcessEvent(UIForm *form, UIEntity *entity)
{
    USE_PLACE(4, 2, 2);
}

void EESETSETPlayerView::FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls)
{
    effect->mUnknown18f = controls->mRadios[0]->GetIsChecked();
    if (controls->mReferences[1]->GetSelection() != -1) {
        if (effect->mUnknown18f)
            effect->mArea178 = controls->mReferences[1]->GetSelection();
        else
            effect->mObject17c = controls->mReferences[1]->GetSelection();
    }
    effect->mUnknown189 = controls->mRadios[2]->GetIsChecked();
    if (controls->mReferences[2]->GetSelection() != -1) {
        if (effect->mUnknown189)
            effect->mArea120 = controls->mReferences[2]->GetSelection();
        else
            effect->mObject124 = controls->mReferences[2]->GetSelection();
    }
    effect->mUnknown18a = controls->mChecks[1]->GetIsChecked();
    effect->mUnknown18b = controls->mChecks[0]->GetIsChecked();
    effect->mUnknown114 = controls->mSliders[0]->GetCurrentRangeValue();
    effect->mUnknown118 = controls->mSliders[1]->GetCurrentRangeValue();
    controls->mRadios[1]->SetTriggerEvent(kTriggerChecked, NULL);
    controls->mRadios[0]->SetTriggerEvent(kTriggerChecked, NULL);
    controls->mRadios[3]->SetTriggerEvent(kTriggerChecked, NULL);
    controls->mRadios[2]->SetTriggerEvent(kTriggerChecked, NULL);
}

void EESETSETPlayerView::FUN_0057e86d(Class_00571b93 *controls)
{
    GE2DPoint location;

    HIDE(controls->mLabels[3]);
    HIDE(controls->mReferences[1]);
    HIDE(controls->mRadios[1]);
    HIDE(controls->mRadios[0]);
    HIDE(controls->mLabels[5]);
    HIDE(controls->mLabels[6]);
    HIDE(controls->mChecks[1]);
    HIDE(controls->mChecks[0]);
    HIDE(controls->mLabels[4]);
    HIDE(controls->mReferences[2]);
    HIDE(controls->mRadios[3]);
    HIDE(controls->mRadios[2]);
    HIDE(controls->mSliders[0]);
    HIDE(controls->mSliders[1]);
    controls->mSliders[0]->SetTriggerEvent(kTriggerRangeChanged, NULL);
    controls->mSliders[1]->SetTriggerEvent(kTriggerRangeChanged, NULL);
    HIDE(controls->mLabels[7]);
    HIDE(controls->mLabels[9]);
    HIDE(controls->mLabels[8]);
    HIDE(controls->mLabels[10]);
    SHOW_FORM_CONTROL(controls->mReferences[1]);
    controls->mRadios[1]->SetTriggerEvent(kTriggerChecked, NULL);
    controls->mRadios[0]->SetTriggerEvent(kTriggerChecked, NULL);
    controls->mRadios[3]->SetTriggerEvent(kTriggerChecked, NULL);
    controls->mRadios[2]->SetTriggerEvent(kTriggerChecked, NULL);
    location.SetXY(220.0f, 473.0f);
    controls->mLabels[2]->SetLocation(location);
    location.SetY(498.0f);
    controls->mPlayers[0]->SetLocation(location);
}

void EESETSETPlayerView::FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls)
{
    SHOW_PLAYERS;
    SHOW_PLACE(effect->mUnknown18f, effect->mArea178, effect->mObject17c, controls->mLabels[3],
        controls->mReferences[1], 0);
    SHOW_PLACE(effect->mUnknown189, effect->mArea120, effect->mObject124, controls->mLabels[4],
        controls->mReferences[2], 2);
    if (controls->mChecks[1]->GetIsChecked() != effect->mUnknown18a)
        controls->mChecks[1]->SetChecked(effect->mUnknown18a);
    if (controls->mChecks[0]->GetIsChecked() != effect->mUnknown18b)
        controls->mChecks[0]->SetChecked(effect->mUnknown18b);
    if (controls->mSliders[0]->GetCurrentRangeValue() != effect->mUnknown114)
        controls->mSliders[0]->SetCurrentRangeValue(effect->mUnknown114);
    controls->mSliders[0]->FireTriggerEvent(kTriggerRangeChanged);
    if (controls->mSliders[1]->GetCurrentRangeValue() != effect->mUnknown118)
        controls->mSliders[1]->SetCurrentRangeValue(effect->mUnknown118);
    controls->mSliders[1]->FireTriggerEvent(kTriggerRangeChanged);

    event = new EESEEMoveAreaObject;
    controls->mRadios[0]->SetTriggerEvent(kTriggerChecked, event);
    controls->mRadios[1]->SetTriggerEvent(kTriggerChecked, event);
    event->Dereference();
    event = new EESEEFaceAreaObject;
    controls->mRadios[2]->SetTriggerEvent(kTriggerChecked, event);
    controls->mRadios[3]->SetTriggerEvent(kTriggerChecked, event);
    event->Dereference();
}

#define PUT_PLAYERS_BELOW                                                                                             \
    controls->mPlayers[0]->SetShown(0x88);                                                                            \
    location.SetXY(10.0f, 522.0f);                                                                                    \
    controls->mLabels[2]->SetLocation(location);                                                                      \
    location.SetY(545.0f);                                                                                            \
    controls->mPlayers[0]->SetLocation(location);                                                                     \
    controls->mPlayers[0]->SetShown(0x88)
#define PUT_CHECK(check)                                                                                              \
    check->SetLocation(location);                                                                                     \
    check->SetText(text, gFontArial12);                                                                               \
    check->ChangeWidth(100);                                                                                          \
    SHOW(check);                                                                                                      \
    COLOR_BUTTON(check)
#define PUT_ANGLE(name, number, slider, last)                                                                         \
    PUT_LABEL(name, 140.0f);                                                                                          \
    location.SetX(name->GetRectangle().GetRight() + 1.0f);                                                            \
    rectangle = PLACE(location, 70.0f);                                                                               \
    number->SetRectangle(rectangle);                                                                                  \
    SHOW(number);                                                                                                     \
    location.SetX(controls->mLabels[6]->GetRectangle().GetRight() + 5.0f);                                            \
    location.SetY(name->GetRectangle().GetBottom() + 1.0f);                                                           \
    rectangle = PLACE(location, 210.0f);                                                                              \
    slider->SetRectangle(rectangle);                                                                                  \
    slider->SetRange(0, last);                                                                                        \
    slider->SetPageSize(1);                                                                                           \
    SHOW(slider)

void EESETSETPlayerView::FUN_0057e942(Class_00571b93 *controls)
{
    GERectangle rectangle;
    std::vector<UWideString> names;
    UWideString text;
    GE2DPoint location(220.0f, 473.0f);
    GEText *label;
    UIESliderChange *change;

    gResource->GetString(0x76ae, text);
    PUT_RADIO(controls->mRadios[0]);
    location.SetY(controls->mRadios[0]->GetRectangle().GetBottom() + 1.0f);
    gResource->GetString(0x76af, text);
    PUT_RADIO(controls->mRadios[1]);
    location.SetX(220.0f);
    location.SetY(controls->mRadios[1]->GetRectangle().GetBottom() + 3.0f);
    rectangle = PUT_SLOT(location, 175.0f, 18.0f);
    PUT_PLACE_LIST(controls->mLabels[3], controls->mReferences[1]);
    controls->mReferences[1]->SetTriggerEvent(kTriggerSelectionChanged, NULL);
    PUT_PLAYERS_BELOW;

    location.SetX(220.0f);
    location.SetY(448.0f);
    gResource->GetString(0x77b6, text);
    PUT_LABEL(controls->mLabels[5], 175.0f);
    location.SetX(controls->mLabels[5]->GetRectangle().GetRight() + 5.0f);
    location.SetY(473.0f);
    gResource->GetString(0x76ae, text);
    PUT_RADIO(controls->mRadios[2]);
    location.SetY(controls->mRadios[2]->GetRectangle().GetBottom() + 1.0f);
    gResource->GetString(0x76af, text);
    PUT_RADIO(controls->mRadios[3]);
    location.SetX(controls->mLabels[5]->GetRectangle().GetRight() + 5.0f);
    location.SetY(controls->mRadios[3]->GetRectangle().GetBottom() + 3.0f);
    rectangle = PUT_SLOT(location, 175.0f, 18.0f);
    PUT_PLACE_LIST(controls->mLabels[4], controls->mReferences[2]);
    PUT_PLAYERS_BELOW;

    location.SetX(controls->mLabels[5]->GetRectangle().GetRight() + 5.0f);
    location.SetY(448.0f);
    gResource->GetString(0x77bc, text);
    PUT_LABEL(controls->mLabels[6], 175.0f);
    location.SetX(controls->mLabels[6]->GetRectangle().GetRight() + 5.0f);
    location.SetY(448.0f);
    gResource->GetString(0x77bd, text);
    PUT_CHECK(controls->mChecks[1]);
    location.SetX(controls->mChecks[1]->GetRectangle().GetRight() + 10.0f);
    location.SetY(448.0f);
    gResource->GetString(0x77be, text);
    PUT_CHECK(controls->mChecks[0]);

    location.SetX(controls->mLabels[6]->GetRectangle().GetRight() + 5.0f);
    location.SetY(controls->mRadios[3]->GetRectangle().GetBottom() + 3.0f);
    gResource->GetString(0x77c3, text);
    PUT_ANGLE(controls->mLabels[8], controls->mLabels[10], controls->mSliders[1], 101);
    change = new UIESliderChange(controls->mLabels[10], 1.0f, -51);
    gResource->GetString(0x6d60, text);
    change->AddString(-51.0f, UWideString("Current"));
    change->AddString(-50.0f, UWideString("HighPitch"));
    change->AddString(-1.0f, UWideString("LowPitch"));
    change->AddString(0.0f, UWideString("None"));
    change->AddString(1.0f, UWideString("Close In"));
    change->AddString(50.0f, UWideString("UpFarBack"));
    controls->mSliders[1]->SetTriggerEvent(kTriggerRangeChanged, change);
    change->Dereference();
    controls->mLabels[10]->SetText(controls->mSliders[1]->GetCurrentRangeValue() - 10);

    location.SetX(controls->mLabels[6]->GetRectangle().GetRight() + 5.0f);
    location.SetY(473.0f);
    gResource->GetString(0x77bf, text);
    PUT_ANGLE(controls->mLabels[7], controls->mLabels[9], controls->mSliders[0], 100);
    change = new UIESliderChange(controls->mLabels[9], 1.0f, 0);
    gResource->GetString(0x505d, text);
    change->AddString(0.0f, text);
    gResource->GetString(0x77c1, text);
    change->AddString(1.0f, text);
    gResource->GetString(0x77c0, text);
    change->AddString(100.0f, text);
    controls->mSliders[0]->SetTriggerEvent(kTriggerRangeChanged, change);
    change->Dereference();
    controls->mLabels[9]->SetText(controls->mSliders[0]->GetCurrentRangeValue());
    HIDE_FORM_CONTROL(controls->mReferences[1]);
}
