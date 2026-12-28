#include "EESETSEffectTypes.h"

#include "DbCPBehavior.h"
#include "EESETSEffectMacros.h"
#include "EEUnitClass.h"
#include "../common/NoItems.h"

#include <algorithm>
#include <stdio.h>

// inline calls whose results nobody uses: each brings the limit nearer from which on the compiler calls
#define SPEND4(items) (items).size(), (items).size(), (items).size(), (items).size()

EESETSETAI::EESETSETAI()
{
    mActions[0] = new EESETSETModifyAIMilitaryTarget;
    mActions[1] = new EESETSETCreateAIMilitaryGroup;
    mActions[2] = new EESETSETBuildObject;
    mActions[3] = new EESETSETMaintainObject;
    mActions[4] = new EESETSETToggleAI;
    mActions[5] = new EESETSETSetAIAttribute;
    mActions[6] = new EESETSETSetFavoriteUnit;
    mAction = 0;
    mEvent = new EESEEChangeEffectAction;
}

EESETSETAI::~EESETSETAI()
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

EFFECT_ACTION_CHOSEN(EESETSETAI)

void EESETSETAI::FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls)
{
    WRITE_ACTION(mComputerAction);
    effect->mPlayers = controls->mPlayers[0]->FUN_00586d28();
    WRITE_REST;
}

void EESETSETAI::FUN_0057e86d(Class_00571b93 *controls)
{
    HIDE(controls->mLabels[0]);
    HIDE(controls->mLabels[1]);
    HIDE(controls->mActions[0]);
    HIDE(controls->mPlayers[0]);
    HIDE(controls->mPlayers[2]);
    mActions[mAction]->FUN_0057e86d(controls);
}

void EESETSETAI::FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls)
{
    UIEvent *event;

    SHOW_ACTION(mComputerAction);
    controls->mActions[0]->SetTriggerEvent(kTriggerSelectionChanged, mEvent);
    WITHOUT_EVENT(controls->mPlayers[0], controls->mPlayers[0]->FUN_00586d87(effect->mPlayers));
    mActions[mAction]->FUN_0057e942(controls);
    mActions[mAction]->FUN_0057e8a6(effect, controls);
}

void EESETSETAI::FUN_0057e942(Class_00571b93 *controls)
{
    GERectangle rectangle;
    UWideString text;
    GE2DPoint location;
    U32 i;

    gResource->GetString(0x76fb, text);
    location.SetXY(4.0f, 448.0f);
    PUT_LABEL(controls->mLabels[0], 206.0f);

    gResource->GetString(0x7692, text);
    location.SetXY(10.0f, 473.0f);
    PUT_LABEL(controls->mLabels[1], 200.0f);

    location.SetXY(10.0f, 498.0f);
    PUT_LIST(controls->mActions[0], 200);
    FILL_LIST(controls->mActions[0], 0x73fa, 0x7400);
    SHOW(controls->mActions[0]);

    gResource->GetString(0x502b, text);
    location.SetXY(220.0f, 473.0f);
    PUT_LABEL(controls->mLabels[2], 175.0f);

    location.SetXY(220.0f, 498.0f);
    PUT_PLAYERS(controls->mPlayers[0], 0x94);
    SHOW(controls->mPlayers[0]);
}

EFFECT_NAME(EESETSETAI, 0x73fa)

void EESETSETBuildObject::FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls)
{
    effect->mObject124 = controls->mReferences[1]->GetSelection();
}

void EESETSETBuildObject::FUN_0057e86d(Class_00571b93 *controls)
{
    HIDE(controls->mLabels[3]);
    HIDE(controls->mReferences[1]);
}

void EESETSETBuildObject::FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls)
{
    UIEvent *event;

    WITHOUT_EVENT(controls->mReferences[1], controls->mReferences[1]->SetCurrentSelection(effect->mObject124));
}

void EESETSETBuildObject::FUN_0057e942(Class_00571b93 *controls)
{
    GERectangle rectangle;
    UWideString text;
    GE2DPoint location;
    std::vector<UWideString> names;

    location.SetXY(405.0f, 473.0f);
    rectangle = PLACE(location, 200.0f);
    gResource->GetString(0x765e, text);
    controls->mLabels[3]->SetRectangle(rectangle);
    controls->mLabels[3]->SetText(text);
    SHOW(controls->mLabels[3]);

    location.SetY(controls->mLabels[3]->GetRectangle().GetBottom() + 3.0f);
    controls->mReferences[1]->SetLocation(location);
    controls->mReferences[1]->ChangeWidth(200);
    controls->mReferences[1]->mKind = kReferenceObjects;
    controls->mReferences[1]->DeleteAllEntries();
    SCENARIO->FUN_005a371b(names);
    controls->mReferences[1]->AppendStringArray(names);
    SHOW(controls->mReferences[1]);
}

S32 EESETSETCAMGModifyObject::ProcessEvent(UIForm *, UIEntity *entity)
{
    UILBString *list = (UILBString *)entity;
    U32 line;

    if (list->GetCurrentSelection(line) == 0) {
        if (list->GetID() == kTriggersEffectStringsFirst)
            mType->FUN_00573a09(line, mOthers, mGroup);
        else
            mType->FUN_00573f1c(line, mOthers, mGroup);
    }
    return 0;
}

void EESETSETCreateAIMilitaryGroup::FUN_00573a09(U32 line, UILBString *others, UILBString *group)
{
    UWideString name(others->GetDataArray()[line]);
    U32 object = mOthers[line];
    U32 place;

    for (place = 0; place < mGroup.size(); place++) {
        if (object < mGroup[place])
            break;
    }
    group->InsertLine(name, place);
    mGroup.insert(mGroup.begin() + place, object);
    others->DeleteLine(line);
    mOthers.erase(mOthers.begin() + line);
}

void EESETSETCreateAIMilitaryGroup::FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls)
{
    U32 place = controls->mReferences[1]->GetSelection();

    if (controls->mRadios[0]->GetIsChecked() == true) {
        effect->mUnknown189 = true;
        effect->mArea120 = place;
    } else {
        effect->mUnknown189 = false;
        effect->mObject124 = place;
    }
    effect->mUnknown18a = controls->mChecks[0]->GetIsChecked();
    effect->mUnknown18b = controls->mChecks[1]->GetIsChecked();
    effect->mObjects = mGroup;
    controls->mRadios[0]->SetTriggerEvent(kTriggerChecked, NULL);
    controls->mRadios[1]->SetTriggerEvent(kTriggerChecked, NULL);
}

void EESETSETCreateAIMilitaryGroup::FUN_0057e86d(Class_00571b93 *controls)
{
    HIDE(controls->mRadios[0]);
    HIDE(controls->mRadios[1]);
    HIDE(controls->mReferences[1]);
    HIDE(controls->mLabels[3]);
    HIDE(controls->mChecks[1]);
    HIDE(controls->mChecks[0]);
    HIDE(controls->mLabels[4]);
    HIDE(controls->mLabels[5]);
    controls->mLabels[5]->SetAlignment(0);
    HIDE(controls->mStrings[0]);
    HIDE(controls->mStrings[1]);
    controls->mStrings[0]->SetTriggerEvent(kTriggerLineDown, NULL);
    controls->mStrings[1]->SetTriggerEvent(kTriggerLineDown, NULL);
    controls->mRadios[0]->SetTriggerEvent(kTriggerChecked, NULL);
    controls->mRadios[1]->SetTriggerEvent(kTriggerChecked, NULL);
    SHOW(controls->mStrings[1]->GetForm()->GetControlById(8));
}

void EESETSETCreateAIMilitaryGroup::FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls)
{
    std::vector<UWideString> names;
    std::vector<U32> objects;
    UIEvent *event;
    U32 i;

    if (effect->mUnknown189) {
        controls->mRadios[0]->Check();
        FUN_0056054d(controls->mReferences[1], controls->mLabels[3], true);
        WITHOUT_EVENT(controls->mReferences[1], controls->mReferences[1]->SetCurrentSelection(effect->mArea120));
    } else {
        controls->mRadios[1]->Check();
        FUN_0056054d(controls->mReferences[1], controls->mLabels[3], false);
        WITHOUT_EVENT(controls->mReferences[1], controls->mReferences[1]->SetCurrentSelection(effect->mObject124));
    }
    if (controls->mChecks[0]->GetIsChecked() != effect->mUnknown18a)
        controls->mChecks[0]->SetChecked(effect->mUnknown18a);
    if (controls->mChecks[1]->GetIsChecked() != effect->mUnknown18b)
        controls->mChecks[1]->SetChecked(effect->mUnknown18b);

    mOthers.clear();
    mGroup.clear();
    controls->mStrings[1]->DeleteAllEntries();
    controls->mStrings[0]->DeleteAllEntries();
    mGroup = effect->mObjects;
    SCENARIO->FUN_005a371b(names);
    for (i = 1; i < names.size(); i++) {
        if (std::find(mGroup.begin(), mGroup.end(), i) == mGroup.end()) {
            mOthers.push_back(i);
            controls->mStrings[0]->AppendLine(names[i]);
        } else {
            controls->mStrings[1]->AppendLine(names[i]);
        }
    }

    event = new EESEEUseObjectArea(controls->mLabels[3], controls->mReferences[1], controls->mRadios[0]);
    controls->mRadios[0]->SetTriggerEvent(kTriggerChecked, event);
    controls->mRadios[1]->SetTriggerEvent(kTriggerChecked, event);
    event->Dereference();
}

void EESETSETCreateAIMilitaryGroup::FUN_00573f1c(U32 line, UILBString *others, UILBString *group)
{
    UWideString name(group->GetDataArray()[line]);
    U32 object = mGroup[line];
    U32 place;

    for (place = 0; place < mOthers.size(); place++) {
        if (object < mOthers[place])
            break;
    }
    others->InsertLine(name, place);
    mOthers.insert(mOthers.begin() + place, object);
    group->DeleteLine(line);
    mGroup.erase(mGroup.begin() + line);
}

void EESETSETCreateAIMilitaryGroup::FUN_0057e942(Class_00571b93 *controls)
{
    GERectangle rectangle;
    UWideString text;
    GE2DPoint location;
    GEText *label;
    UIEvent *event;

    location.SetXY(4.0f, 524.0f);
    controls->mChecks[0]->SetLocation(location);
    gResource->GetString(0x504e, text);
    controls->mChecks[0]->SetText(text, gFontArial12);
    controls->mChecks[0]->ChangeWidth(85);
    SHOW(controls->mChecks[0]);
    COLOR_BUTTON(controls->mChecks[0]);

    location.SetY(controls->mChecks[0]->GetRectangle().GetBottom() + 1.0f);
    controls->mChecks[1]->SetLocation(location);
    gResource->GetString(0x5056, text);
    controls->mChecks[1]->SetText(text, gFontArial12);
    controls->mChecks[1]->ChangeWidth(85);
    SHOW(controls->mChecks[1]);
    COLOR_BUTTON(controls->mChecks[1]);

    location.SetX(controls->mChecks[0]->GetRectangle().GetRight() + 5.0f);
    location.SetY(524.0f);
    gResource->GetString(0x76ae, text);
    PUT_RADIO(controls->mRadios[0]);
    location.SetY(controls->mRadios[0]->GetRectangle().GetBottom() + 1.0f);
    gResource->GetString(0x76af, text);
    PUT_RADIO(controls->mRadios[1]);

    location.SetX(controls->mRadios[0]->GetRectangle().GetRight() + 5.0f);
    location.SetY(524.0f);
    rectangle = PLACE(location, 175.0f);
    controls->mLabels[3]->SetRectangle(rectangle);
    controls->mLabels[3]->SetText(UWideString("----"));
    SHOW(controls->mLabels[3]);
    location.SetY(controls->mLabels[3]->GetRectangle().GetBottom() + 3.0f);
    PUT_LIST(controls->mReferences[1], 175);
    SHOW(controls->mReferences[1]);

    gResource->GetString(0x5057, text);
    location.SetXY(405.0f, 448.0f);
    PUT_LABEL(controls->mLabels[4], 195.0f);
    gResource->GetString(0x5058, text);
    location.SetX(controls->mLabels[4]->GetRectangle().GetRight() + 1.0f);
    location.SetY(448.0f);
    rectangle = PLACE(location, 195.0f);
    controls->mLabels[5]->SetRectangle(rectangle);
    controls->mLabels[5]->SetText(text);
    controls->mLabels[5]->SetAlignment(2);
    SHOW(controls->mLabels[5]);

    location.SetX(controls->mLabels[4]->GetRectangle().GetLeft());
    location.SetY(473.0f);
    rectangle = GERectangle(location, GE2DPoint(location.GetX() + 195.0f, 563.0f));
    controls->mStrings[0]->SetRectangle(rectangle);
    controls->mStrings[0]->SetBgOpacity(0.4f);
    controls->mStrings[0]->SetScrollBarBgOpacity(0.4f);
    event = new EESETSETCAMGModifyObject(this, controls->mStrings[0], controls->mStrings[1]);
    controls->mStrings[0]->SetTriggerEvent(kTriggerLineUp, event);
    label = controls->mStrings[0]->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    SHOW(controls->mStrings[0]);

    location.SetX(controls->mStrings[0]->GetRectangle().GetRight() + 1.0f);
    location.SetY(473.0f);
    rectangle = GERectangle(location, GE2DPoint(location.GetX() + 195.0f, 563.0f));
    controls->mStrings[1]->SetRectangle(rectangle);
    controls->mStrings[1]->SetBgOpacity(0.4f);
    controls->mStrings[1]->SetScrollBarBgOpacity(0.4f);
    controls->mStrings[1]->SetTriggerEvent(kTriggerLineUp, event);
    event->Dereference();
    label = controls->mStrings[1]->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    SHOW(controls->mStrings[1]);
    HIDE(controls->mStrings[1]->GetForm()->GetControlById(8));
}

void EESETSETMaintainObject::FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls)
{
    effect->mObject124 = controls->mReferences[1]->GetSelection();
}

void EESETSETMaintainObject::FUN_0057e86d(Class_00571b93 *controls)
{
    HIDE(controls->mLabels[3]);
    HIDE(controls->mReferences[1]);
}

void EESETSETMaintainObject::FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls)
{
    UIEvent *event = controls->mReferences[1]->GetTriggerEvent(kTriggerSelectionChanged);

    if (event != NULL) {
        event->Reference();
        controls->mReferences[1]->SetTriggerEvent(kTriggerSelectionChanged, NULL);
    }
    controls->mReferences[1]->SetCurrentSelection(effect->mObject124);
    if (event != NULL) {
        event->Dereference();
        controls->mReferences[1]->SetTriggerEvent(kTriggerSelectionChanged, event);
    }
}

void EESETSETMaintainObject::FUN_0057e942(Class_00571b93 *controls)
{
    GERectangle rectangle;
    UWideString text;
    GE2DPoint location;
    std::vector<UWideString> names;

    location.SetXY(405.0f, 473.0f);
    rectangle = PLACE(location, 200.0f);
    gResource->GetString(0x765e, text);
    controls->mLabels[3]->SetRectangle(rectangle);
    controls->mLabels[3]->SetText(text);
    SHOW(controls->mLabels[3]);

    location.SetY(controls->mLabels[3]->GetRectangle().GetBottom() + 3.0f);
    controls->mReferences[1]->SetLocation(location);
    controls->mReferences[1]->ChangeWidth(200);
    controls->mReferences[1]->mKind = kReferenceObjects;
    controls->mReferences[1]->DeleteAllEntries();
    SCENARIO->FUN_005a371b(names);
    controls->mReferences[1]->AppendStringArray(names);
    SHOW(controls->mReferences[1]);
}

void EESETSETModifyAIMilitaryTarget::FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls)
{
    U32 place = controls->mReferences[1]->GetSelection();

    if (controls->mRadios[2]->GetIsChecked() == true) {
        effect->mUnknown189 = true;
        effect->mArea120 = place;
    } else {
        effect->mUnknown189 = false;
        effect->mObject124 = place;
    }
    effect->mUnknown18c = controls->mRadios[0]->GetIsChecked();
    effect->mUnknown18a = controls->mRadios[4]->GetIsChecked();
    controls->mRadios[2]->SetTriggerEvent(kTriggerChecked, NULL);
    controls->mRadios[3]->SetTriggerEvent(kTriggerChecked, NULL);
}

void EESETSETModifyAIMilitaryTarget::FUN_0057e86d(Class_00571b93 *controls)
{
    HIDE(controls->mRadios[0]);
    HIDE(controls->mRadios[1]);
    HIDE(controls->mRadios[3]);
    HIDE(controls->mRadios[2]);
    HIDE(controls->mRadios[4]);
    HIDE(controls->mRadios[5]);
    HIDE(controls->mReferences[1]);
    HIDE(controls->mLabels[3]);
    controls->mRadios[2]->SetTriggerEvent(kTriggerChecked, NULL);
    controls->mRadios[3]->SetTriggerEvent(kTriggerChecked, NULL);
}

void EESETSETModifyAIMilitaryTarget::FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls)
{
    UIEvent *event = controls->mReferences[1]->GetTriggerEvent(kTriggerSelectionChanged);

    if (event != NULL) {
        event->Reference();
        controls->mReferences[1]->SetTriggerEvent(kTriggerSelectionChanged, NULL);
    }
    if (effect->mUnknown189) {
        controls->mRadios[2]->Check();
        FUN_0056054d(controls->mReferences[1], controls->mLabels[3], true);
        controls->mReferences[1]->SetCurrentSelection(effect->mArea120);
        controls->mReferences[1]->mKind = kReferenceAreas;
    } else {
        controls->mRadios[3]->Check();
        FUN_0056054d(controls->mReferences[1], controls->mLabels[3], false);
        controls->mReferences[1]->SetCurrentSelection(effect->mObject124);
        controls->mReferences[1]->mKind = kReferenceObjects;
    }
    if (event != NULL) {
        controls->mReferences[1]->SetTriggerEvent(kTriggerSelectionChanged, event);
        event->Dereference();
    }
    if (effect->mUnknown18c)
        controls->mRadios[0]->Check();
    else
        controls->mRadios[1]->Check();
    if (effect->mUnknown18a == true)
        controls->mRadios[4]->Check();
    else
        controls->mRadios[5]->Check();

    event = new EESEEUseObjectArea(controls->mLabels[3], controls->mReferences[1], controls->mRadios[2]);
    controls->mRadios[2]->SetTriggerEvent(kTriggerChecked, event);
    controls->mRadios[3]->SetTriggerEvent(kTriggerChecked, event);
    event->Dereference();
}

void EESETSETModifyAIMilitaryTarget::FUN_0057e942(Class_00571b93 *controls)
{
    GERectangle rectangle;
    UWideString text;
    GE2DPoint location;
    GEText *label;

    gResource->GetString(0x769e, text);
    location.SetXY(405.0f, 473.0f);
    PUT_RADIO(controls->mRadios[0]);
    gResource->GetString(0x503b, text);
    location.SetY(controls->mRadios[0]->GetRectangle().GetBottom() + 1.0f);
    PUT_RADIO(controls->mRadios[1]);

    location.SetX(controls->mRadios[1]->GetRectangle().GetRight() + 5.0f);
    location.SetY(473.0f);
    gResource->GetString(0x504e, text);
    PUT_RADIO(controls->mRadios[4]);
    location.SetY(controls->mRadios[4]->GetRectangle().GetBottom() + 1.0f);
    gResource->GetString(0x504f, text);
    PUT_RADIO(controls->mRadios[5]);

    location.SetX(270.0f);
    location.SetY(controls->mPlayers[0]->GetRectangle().GetBottom() + 5.0f);
    gResource->GetString(0x76ae, text);
    PUT_RADIO(controls->mRadios[2]);
    location.SetY(controls->mRadios[2]->GetRectangle().GetBottom() + 1.0f);
    gResource->GetString(0x76af, text);
    PUT_RADIO(controls->mRadios[3]);

    location.SetX(405.0f);
    location.SetY(controls->mPlayers[0]->GetRectangle().GetBottom() + 5.0f);
    rectangle = PLACE(location, 175.0f);
    controls->mLabels[3]->SetRectangle(rectangle);
    controls->mLabels[3]->SetText(UWideString("----"));
    SHOW(controls->mLabels[3]);
    location.SetY(controls->mLabels[3]->GetRectangle().GetBottom() + 3.0f);
    PUT_LIST(controls->mReferences[1], 175);
    SHOW(controls->mReferences[1]);
}

S32 EESETSETSAAAttributeChange::ProcessEvent(UIForm *, UIEntity *entity)
{
    mType->FUN_0057d409(((UIComboBox *)entity)->GetSelection(), mControls);
    return 0;
}

void EESETSETSetAIAttribute::FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls)
{
    U32 line = controls->mActions[1]->GetSelection();
    DbCPBehaviorRow row = DAT_008cfa80[mAttributes[line]];

    effect->mUnknowne8 = mAttributes.begin()[line];
    SCENARIO->mObjects.size(), SCENARIO->mObjects.size();
    effect->mUnknown114 = controls->mLabels[6]->GetTextAsInt(0);
    effect->mUnknown118 = controls->mLabels[9]->GetTextAsInt(0);
    effect->mUnknown110 = (float)controls->mSliders[2]->GetCurrentRangeValue() / row.cDivisor;
}

void EESETSETSetAIAttribute::FUN_0057e86d(Class_00571b93 *controls)
{
    HIDE(controls->mLabels[4]);
    HIDE(controls->mLabels[7]);
    HIDE(controls->mLabels[10]);
    HIDE(controls->mLabels[3]);
    HIDE(controls->mActions[1]);
    HIDE(controls->mSliders[0]);
    HIDE(controls->mSliders[1]);
    HIDE(controls->mSliders[2]);
    HIDE(controls->mLabels[6]);
    HIDE(controls->mLabels[9]);
    HIDE(controls->mLabels[12]);
    controls->mLabels[6]->SetAlignment(0);
    controls->mLabels[9]->SetAlignment(0);
    controls->mLabels[12]->SetAlignment(0);
    HIDE(controls->mLabels[5]);
    HIDE(controls->mLabels[8]);
    HIDE(controls->mLabels[11]);
    controls->mLabels[5]->SetAlignment(0);
    controls->mLabels[8]->SetAlignment(0);
    controls->mLabels[11]->SetAlignment(0);
    HIDE(controls->mSliders[0]);
    HIDE(controls->mSliders[1]);
    HIDE(controls->mSliders[2]);
    controls->mSliders[0]->SetTriggerEvent(kTriggerRangeChanged, NULL);
    controls->mSliders[1]->SetTriggerEvent(kTriggerRangeChanged, NULL);
    controls->mSliders[2]->SetTriggerEvent(kTriggerRangeChanged, NULL);
    controls->mLabels[4]->SetStringTableID(0);
    controls->mLabels[6]->SetStringTableID(0);
    controls->mSliders[0]->SetStringTableID(0);
    controls->mLabels[5]->SetStringTableID(0);
    controls->mLabels[7]->SetStringTableID(0);
    controls->mLabels[9]->SetStringTableID(0);
    controls->mSliders[1]->SetStringTableID(0);
    controls->mLabels[8]->SetStringTableID(0);
    controls->mLabels[10]->SetStringTableID(0);
    controls->mLabels[12]->SetStringTableID(0);
    controls->mSliders[2]->SetStringTableID(0);
    controls->mLabels[11]->SetStringTableID(0);
    controls->mActions[1]->SetTriggerEvent(kTriggerSelectionChanged, NULL);
}

void EESETSETSetAIAttribute::FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls)
{
    UWideString text;
    DbCPBehaviorRow row;
    std::vector<U32>::iterator at;
    UIEvent *event;
    S32 value;

    controls->mActions[1]->SetTriggerEvent(kTriggerSelectionChanged, NULL);
    at = std::find(mAttributes.begin(), mAttributes.end(), (S32)effect->mUnknowne8);
    if (at != mAttributes.end()) {
        controls->mActions[1]->SetCurrentSelection(at - mAttributes.begin());
        row = DAT_008cfa80[mAttributes[at - mAttributes.begin()]];
        FUN_0057d409(at - mAttributes.begin(), controls);
    } else {
        controls->mActions[1]->SetCurrentSelection(0);
        row = DAT_008cfa80[mAttributes[0]];
        FUN_0057d409(0, controls);
    }
    if (controls->mSliders[0]->GetCurrentRangeValue() != effect->mUnknown114)
        controls->mSliders[0]->SetCurrentRangeValue(effect->mUnknown114);
    controls->mLabels[6]->SetText(effect->mUnknown114);
    if (controls->mSliders[1]->GetCurrentRangeValue() != effect->mUnknown118)
        controls->mSliders[1]->SetCurrentRangeValue(effect->mUnknown118);
    controls->mLabels[9]->SetText(effect->mUnknown118);
    if (row.cDivisor == 0)
        row.cDivisor = 1;
    value = (S32)(effect->GetUnknown110() * row.cDivisor + 0.0001f);
    if (controls->mSliders[2]->GetCurrentRangeValue() != value)
        controls->mSliders[2]->SetCurrentRangeValue(value);
    sprintf(text, "%g", effect->mUnknown110);
    controls->mLabels[12]->SetText(text);

    event = new EESETSETSAAAttributeChange(this, controls);
    controls->mActions[1]->SetTriggerEvent(kTriggerSelectionChanged, event);
    event->Dereference();
    SCENARIO->mObjects.size();
}

#define PUT_NUMBER(label, width)                                                                                      \
    rectangle = PLACE(location, width);                                                                               \
    label->SetRectangle(rectangle);                                                                                   \
    SHOW(label);                                                                                                      \
    label->SetAlignment(2)
#define PUT_SLIDER(slider, number)                                                                                    \
    rectangle = PLACE(location, 125.0f);                                                                              \
    slider->SetRectangle(rectangle);                                                                                  \
    SHOW(slider);                                                                                                     \
    event = new UIESliderChange(number, 1.0f, 0);                                                                     \
    slider->SetTriggerEvent(kTriggerRangeChanged, event);                                                             \
    event->Dereference()

void EESETSETSetAIAttribute::FUN_0057e942(Class_00571b93 *controls)
{
    GERectangle rectangle;
    UWideString text;
    GE2DPoint location;
    UIEvent *event;
    U32 i;

    SPEND4(kNoItems), SPEND4(kNoItems), SPEND4(kNoItems), SPEND4(kNoItems);
    location.SetXY(405.0f, 473.0f);
    rectangle = PLACE(location, 200.0f);
    gResource->GetString(0x7695, text);
    controls->mLabels[3]->SetRectangle(rectangle);
    controls->mLabels[3]->SetText(text);
    SHOW(controls->mLabels[3]);
    location.SetY(498.0f);
    PUT_LIST(controls->mActions[1], 200);
    mAttributes.clear();
    for (i = 0; i < kCPBehaviorCount; i++) {
        DbCPBehaviorRow row = DAT_008cfa80[i];

        if (row.inEditor == true) {
            gResource->GetString(0x6d60 + i, text);
            controls->mActions[1]->AppendLine(text);
            mAttributes.push_back(i);
        }
    }
    SHOW(controls->mActions[1]);

    location.SetXY(10.0f, 524.0f);
    rectangle = PLACE(location, 125.0f);
    gResource->GetString(0x5059, text);
    controls->mLabels[4]->SetRectangle(rectangle);
    controls->mLabels[4]->SetText(text);
    SHOW(controls->mLabels[4]);
    location.SetX(controls->mLabels[4]->GetRectangle().GetRight() + 1.0f);
    PUT_NUMBER(controls->mLabels[5], 49.0f);
    location.SetX(10.0f);
    location.SetY(controls->mLabels[4]->GetRectangle().GetBottom() + 1.0f);
    PUT_SLIDER(controls->mSliders[0], controls->mLabels[6]);
    location.SetX(controls->mSliders[0]->GetRectangle().GetRight() + 1.0f);
    PUT_NUMBER(controls->mLabels[6], 49.0f);

    location.SetXY(220.0f, 524.0f);
    rectangle = PLACE(location, 125.0f);
    gResource->GetString(0x505a, text);
    controls->mLabels[7]->SetRectangle(rectangle);
    controls->mLabels[7]->SetText(text);
    location.SetX(controls->mLabels[7]->GetRectangle().GetRight() + 1.0f);
    PUT_NUMBER(controls->mLabels[8], 49.0f);
    location.SetX(220.0f);
    location.SetY(controls->mLabels[7]->GetRectangle().GetBottom() + 1.0f);
    PUT_SLIDER(controls->mSliders[1], controls->mLabels[9]);
    location.SetX(controls->mSliders[1]->GetRectangle().GetRight() + 1.0f);
    PUT_NUMBER(controls->mLabels[9], 49.0f);

    location.SetXY(405.0f, 524.0f);
    rectangle = PLACE(location, 125.0f);
    gResource->GetString(0x505b, text);
    controls->mLabels[10]->SetRectangle(rectangle);
    controls->mLabels[10]->SetText(text);
    SHOW(controls->mLabels[10]);
    location.SetX(controls->mLabels[10]->GetRectangle().GetRight() + 1.0f);
    PUT_NUMBER(controls->mLabels[11], 49.0f);
    location.SetX(405.0f);
    location.SetY(controls->mLabels[10]->GetRectangle().GetBottom() + 1.0f);
    PUT_SLIDER(controls->mSliders[2], controls->mLabels[12]);
    location.SetX(controls->mSliders[2]->GetRectangle().GetRight() + 1.0f);
    PUT_NUMBER(controls->mLabels[12], 49.0f);
}

void EESETSETSetAIAttribute::FUN_0057d409(U32 line, Class_00571b93 *controls)
{
    UWideString text;
    DbCPBehaviorRow row = DAT_008cfa80[mAttributes[line]];
    float divisor;
    float modifier;

    if (row.aMin != row.aMax) {
        sprintf(text, "%d:%d", row.aMin, row.aMax);
        controls->mLabels[5]->SetText(text);
        controls->mSliders[0]->SetRange(row.aMin, row.aMax);
        controls->mSliders[0]->SetCurrentRangeValue(row.aMin);
        controls->mLabels[6]->SetText(controls->mSliders[0]->GetCurrentRangeValue());
        SHOW(controls->mLabels[4]);
        SHOW(controls->mLabels[6]);
        SHOW(controls->mSliders[0]);
        SHOW(controls->mLabels[5]);
        controls->mLabels[4]->SetStringTableID(0x6f54 + mAttributes[line]);
        controls->mLabels[6]->SetStringTableID(0x6f54 + mAttributes[line]);
        controls->mSliders[0]->SetStringTableID(0x6f54 + mAttributes[line]);
        controls->mLabels[5]->SetStringTableID(0x6f54 + mAttributes[line]);
    } else {
        HIDE(controls->mLabels[4]);
        HIDE(controls->mLabels[6]);
        HIDE(controls->mSliders[0]);
        HIDE(controls->mLabels[5]);
    }
    if (row.bMin != row.bMax) {
        sprintf(text, "%d:%d", row.bMin, row.bMax);
        controls->mLabels[8]->SetText(text);
        controls->mSliders[1]->SetRange(row.bMin, row.bMax);
        controls->mSliders[1]->SetCurrentRangeValue(row.bMin);
        controls->mLabels[9]->SetText(controls->mSliders[1]->GetCurrentRangeValue());
        SHOW(controls->mLabels[7]);
        SHOW(controls->mLabels[9]);
        SHOW(controls->mSliders[1]);
        SHOW(controls->mLabels[8]);
        controls->mLabels[7]->SetStringTableID(0x6f54 + mAttributes[line]);
        controls->mLabels[9]->SetStringTableID(0x6f54 + mAttributes[line]);
        controls->mSliders[1]->SetStringTableID(0x6f54 + mAttributes[line]);
        controls->mLabels[8]->SetStringTableID(0x6f54 + mAttributes[line]);
    } else {
        HIDE(controls->mLabels[7]);
        HIDE(controls->mLabels[9]);
        HIDE(controls->mSliders[1]);
        HIDE(controls->mLabels[8]);
    }
    if (row.cMin != row.cMax) {
        sprintf(text, "%d:%d", row.cMin, row.cMax);
        controls->mLabels[11]->SetText(text);
        if (row.cDivisor == 0)
            row.cDivisor = 1;
        controls->mSliders[2]->SetRange(row.cMin, row.cMax);
        controls->mSliders[2]->SetCurrentRangeValue(row.cMin);
        divisor = (float)row.cDivisor;
        modifier = 1.0f / divisor;
        ((UIESliderChange *)controls->mSliders[2]->GetTriggerEvent(kTriggerRangeChanged))->SetModifier(modifier);
        sprintf(text, "%g", controls->mSliders[2]->GetCurrentRangeValue() / (float)row.cDivisor);
        controls->mLabels[12]->SetText(text);
        SHOW(controls->mLabels[10]);
        SHOW(controls->mLabels[12]);
        SHOW(controls->mSliders[2]);
        SHOW(controls->mLabels[11]);
        controls->mLabels[10]->SetStringTableID(0x6f54 + mAttributes[line]);
        controls->mLabels[12]->SetStringTableID(0x6f54 + mAttributes[line]);
        controls->mSliders[2]->SetStringTableID(0x6f54 + mAttributes[line]);
        controls->mLabels[11]->SetStringTableID(0x6f54 + mAttributes[line]);
    } else {
        HIDE(controls->mLabels[10]);
        HIDE(controls->mLabels[12]);
        HIDE(controls->mSliders[2]);
        HIDE(controls->mLabels[11]);
    }
}

void EESETSETSetFavoriteUnit::FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls)
{
    if (controls->mActions[1]->GetSelection() != -1)
        effect->mObject = mAir[controls->mActions[1]->GetSelection()];
    if (controls->mActions[2]->GetSelection() != -1)
        effect->mUnknown114 = mLand[controls->mActions[2]->GetSelection()];
    if (controls->mActions[3]->GetSelection() != -1)
        effect->mUnknown118 = mWater[controls->mActions[3]->GetSelection()];
}

void EESETSETSetFavoriteUnit::FUN_0057e86d(Class_00571b93 *controls)
{
    HIDE(controls->mLabels[3]);
    HIDE(controls->mLabels[4]);
    HIDE(controls->mLabels[5]);
    HIDE(controls->mActions[1]);
    HIDE(controls->mActions[2]);
    HIDE(controls->mActions[3]);
}

void EESETSETSetFavoriteUnit::FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls)
{
    std::vector<U32>::iterator at;
    U32 air = effect->mObject;

    at = std::find(mAir.begin(), mAir.end(), air);
    if (at != mAir.end())
        controls->mActions[1]->SetCurrentSelection(at - mAir.begin());
    else
        controls->mActions[1]->SetCurrentSelection(0);
    at = std::find(mLand.begin(), mLand.end(), (U32)effect->mUnknown114);
    if (at != mLand.end())
        controls->mActions[2]->SetCurrentSelection(at - mLand.begin());
    else
        controls->mActions[2]->SetCurrentSelection(0);
    at = std::find(mWater.begin(), mWater.end(), (U32)effect->mUnknown118);
    if (at != mWater.end())
        controls->mActions[3]->SetCurrentSelection(at - mWater.begin());
    else
        controls->mActions[3]->SetCurrentSelection(0);
}

#define FILL_UNITS(list, units)                                                                                       \
    for (i = 0; i < units.size(); i++) {                                                                              \
        gResource->GetString(EEUnitClass::DAT_009418a0[units[i]]->GetNameString(), text);                             \
        list->AppendLine(text);                                                                                       \
    }

void EESETSETSetFavoriteUnit::FUN_0057e942(Class_00571b93 *controls)
{
    GERectangle rectangle;
    UWideString text;
    GE2DPoint location;
    U32 i;

    mLand.clear();
    mWater.clear();
    mAir.clear();
    for (i = 0; i < EEUnitClass::GetAll().size(); i++) {
        EEUnitClass *unit = EEUnitClass::DAT_009418a0[EEUnitClass::GetAll()[i]];

        if (unit->mField_318 == true) {
            if ((unit->mTerrain & kUnitInAir) == kUnitInAir)
                mAir.push_back(unit->GetIndex());
            else if ((unit->mTerrain & kUnitOnWater) == kUnitOnWater)
                mWater.push_back(unit->GetIndex());
            else
                mLand.push_back(unit->GetIndex());
        }
    }

    location.SetX(10.0f);
    location.SetY(controls->mPlayers[0]->GetRectangle().GetBottom() + 5.0f);
    rectangle = PLACE(location, 200.0f);
    controls->mLabels[3]->SetRectangle(rectangle);
    gResource->GetString(0x7c76, text);
    controls->mLabels[3]->SetText(text);
    SHOW(controls->mLabels[3]);
    location.SetX(controls->mLabels[3]->GetRectangle().GetRight() + 10.0f);
    rectangle = PLACE(location, 200.0f);
    controls->mLabels[4]->SetRectangle(rectangle);
    gResource->GetString(0x7c75, text);
    controls->mLabels[4]->SetText(text);
    SHOW(controls->mLabels[4]);
    location.SetX(controls->mLabels[4]->GetRectangle().GetRight() + 10.0f);
    rectangle = PLACE(location, 200.0f);
    controls->mLabels[5]->SetRectangle(rectangle);
    gResource->GetString(0x7c77, text);
    controls->mLabels[5]->SetText(text);
    SHOW(controls->mLabels[5]);

    location.SetX(controls->mLabels[3]->GetRectangle().GetLeft());
    location.SetY(controls->mLabels[3]->GetRectangle().GetBottom() + 3.0f);
    PUT_LIST(controls->mActions[1], 200);
    FILL_UNITS(controls->mActions[1], mAir);
    SHOW(controls->mActions[1]);
    location.SetX(controls->mLabels[4]->GetRectangle().GetLeft());
    location.SetY(controls->mLabels[4]->GetRectangle().GetBottom() + 3.0f);
    PUT_LIST(controls->mActions[2], 200);
    FILL_UNITS(controls->mActions[2], mLand);
    SHOW(controls->mActions[2]);
    location.SetX(controls->mLabels[5]->GetRectangle().GetLeft());
    location.SetY(controls->mLabels[5]->GetRectangle().GetBottom() + 3.0f);
    PUT_LIST(controls->mActions[3], 200);
    FILL_UNITS(controls->mActions[3], mWater);
    SHOW(controls->mActions[3]);
}

void EESETSETToggleAI::FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls)
{
    effect->mUnknown188 = controls->mRadios[0]->GetIsChecked();
    effect->mUnknownec = controls->mActions[1]->GetSelection();
}

void EESETSETToggleAI::FUN_0057e86d(Class_00571b93 *controls)
{
    HIDE(controls->mLabels[3]);
    HIDE(controls->mActions[1]);
    HIDE(controls->mRadios[0]);
    HIDE(controls->mRadios[1]);
}

void EESETSETToggleAI::FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls)
{
    UIEvent *event;

    if (effect->mUnknown188 == true)
        controls->mRadios[0]->Check();
    else
        controls->mRadios[1]->Check();
    WITHOUT_ITS_EVENT(controls->mActions[1], controls->mActions[1]->SetCurrentSelection(effect->mUnknownec));
}

void EESETSETToggleAI::FUN_0057e942(Class_00571b93 *controls)
{
    std::vector<UWideString> names;
    GERectangle rectangle;
    UWideString text;
    GE2DPoint location;
    GEText *label;
    U32 i;

    location.SetXY(405.0f, 473.0f);
    rectangle = PLACE(location, 200.0f);
    gResource->GetString(0x76fc, text);
    controls->mLabels[3]->SetRectangle(rectangle);
    controls->mLabels[3]->SetText(text);
    SHOW(controls->mLabels[3]);

    location.SetY(controls->mLabels[3]->GetRectangle().GetBottom() + 3.0f);
    PUT_LIST(controls->mActions[1], 200);
    FILL_LIST(controls->mActions[1], 0x73b9, 0x73c0);
    SHOW(controls->mActions[1]);

    location.SetY(524.0f);
    gResource->GetString(0x76fd, text);
    PUT_RADIO(controls->mRadios[0]);
    location.SetY(controls->mRadios[0]->GetRectangle().GetBottom() + 1.0f);
    gResource->GetString(0x76fe, text);
    PUT_RADIO(controls->mRadios[1]);
}
