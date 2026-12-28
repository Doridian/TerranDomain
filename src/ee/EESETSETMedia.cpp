#include "EESETSEffectTypes.h"

#include "EESETSEffectMacros.h"
#include "../common/Spend.h"

#include <stdlib.h>

EESETSETMedia::EESETSETMedia()
{
    mActions[0] = new EESETSETMediaPlayGraphic(true);
    mActions[1] = new EESETSETMediaChangeText;
    mActions[2] = new EESETSETMediaSendDialog;
    mActions[3] = new EESETSETMediaSendMessage;
    mAction = 0;
    mEvent = new EESEEChangeEffectAction;
}

EESETSETMedia::~EESETSETMedia()
{
    delete mActions[0];
    delete mActions[1];
    delete mActions[2];
    delete mActions[3];
    mEvent->Dereference();
}

EFFECT_ACTION_CHOSEN(EESETSETMedia)

void EESETSETMedia::FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls)
{
    WRITE_ACTION(mTextAction);
    WRITE_REST;
}

void EESETSETMedia::FUN_0057e86d(Class_00571b93 *controls)
{
    HIDE(controls->mLabels[0]);
    HIDE(controls->mLabels[1]);
    HIDE(controls->mActions[0]);
    mActions[mAction]->FUN_0057e86d(controls);
}

void EESETSETMedia::FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls)
{
    SHOW_ACTION(mTextAction);
    controls->mActions[0]->SetTriggerEvent(kTriggerSelectionChanged, mEvent);
    mActions[mAction]->FUN_0057e942(controls);
    mActions[mAction]->FUN_0057e8a6(effect, controls);
}

void EESETSETMedia::FUN_0057e942(Class_00571b93 *controls)
{
    GERectangle rectangle;
    UWideString text;
    GE2DPoint location;
    U32 i;

    gResource->GetString(0x769f, text);
    location.SetXY(4.0f, 448.0f);
    PUT_LABEL(controls->mLabels[0], 206.0f);

    gResource->GetString(0x7692, text);
    location.SetXY(10.0f, 473.0f);
    PUT_LABEL(controls->mLabels[1], 200.0f);

    location.SetXY(10.0f, 498.0f);
    PUT_LIST(controls->mActions[0], 200);
    FILL_LIST(controls->mActions[0], 0x7355, 0x7358);
    SHOW(controls->mActions[0]);
}

EFFECT_NAME(EESETSETMedia, 0x7355)

S32 EESEEClearAddLine::ProcessEvent(UIForm *form, UIEntity *entity)
{
    if (((UIControl *)entity)->GetID() == kTriggersEffectRadioFirst) {
        form->GetControlById(kTriggersEffectLine)->SetDisplayMode(kDisplayHidden);
        form->GetControlById(kTriggersEffectLabelFirst + 3)->SetDisplayMode(kDisplayHidden);
    } else {
        form->GetControlById(kTriggersEffectLine)->SetDisplayMode(kDisplayShown);
        form->GetControlById(kTriggersEffectLabelFirst + 3)->SetDisplayMode(kDisplayShown);
    }
    return 0;
}

void EESETSETMediaChangeText::FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls)
{
    UWideString text;

    effect->mObjectiveList = controls->mLists[1]->GetSelection();
    effect->mClearsList = controls->mRadios[0]->GetIsChecked();
    if (!effect->mClearsList) {
        text = controls->mLine->GetLine(0);
        effect->mObjective = text;
    }
}

void EESETSETMediaChangeText::FUN_0057e86d(Class_00571b93 *controls)
{
    HIDE(controls->mLabels[2]);
    HIDE(controls->mLists[1]);
    HIDE(controls->mRadios[0]);
    HIDE(controls->mRadios[1]);
    HIDE(controls->mLabels[3]);
    HIDE(controls->mLine);
    controls->mRadios[0]->SetTriggerEvent(kTriggerChecked, NULL);
    controls->mRadios[1]->SetTriggerEvent(kTriggerChecked, NULL);
}

void EESETSETMediaChangeText::FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls)
{
    UIEvent *event;

    WITHOUT_EVENT(controls->mLists[1], controls->mLists[1]->SetCurrentSelection(effect->mObjectiveList));
    if (effect->mClearsList) {
        controls->mRadios[0]->Check();
        HIDE(controls->mLine);
    } else {
        controls->mRadios[1]->Check();
        controls->mLine->SetText(effect->mObjective);
    }
}

void EESETSETMediaChangeText::FUN_0057e942(Class_00571b93 *controls)
{
    GERectangle rectangle;
    UWideString text;
    GE2DPoint location;
    GEText *label;
    UIEvent *event;
    U32 i;

    gResource->GetString(0x76a2, text);
    location.SetXY(220.0f, 473.0f);
    PUT_LABEL(controls->mLabels[2], 150.0f);
    location.SetY(498.0f);
    PUT_LIST(controls->mLists[1], 150);
    FILL_LIST(controls->mLists[1], 0x736e, 0x7370);
    SHOW(controls->mLists[1]);

    location.SetX(controls->mLists[1]->GetRectangle().GetRight() + 10.0f);
    location.SetY(473.0f);
    gResource->GetString(0x76a3, text);
    controls->mRadios[0]->SetText(text, gFontArial12);
    event = new EESEEClearAddLine;
    controls->mRadios[0]->SetTriggerEvent(kTriggerChecked, event);
    COLOR_BUTTON(controls->mRadios[0]);
    controls->mRadios[0]->SetLocation(location);
    SHOW(controls->mRadios[0]);
    location.SetY(controls->mRadios[0]->GetRectangle().GetBottom() + 1.0f);
    gResource->GetString(0x76a4, text);
    controls->mRadios[1]->SetText(text, gFontArial12);
    controls->mRadios[1]->SetTriggerEvent(kTriggerChecked, event);
    event->Dereference();
    COLOR_BUTTON(controls->mRadios[1]);
    controls->mRadios[1]->SetLocation(location);
    SHOW(controls->mRadios[1]);

    gResource->GetString(0x76a8, text);
    location.SetX(controls->mLists[1]->GetRectangle().GetLeft());
    location.SetY(controls->mLists[1]->GetRectangle().GetBottom() + 5.0f);
    PUT_LABEL(controls->mLabels[3], 150.0f);
    location.SetX(controls->mRadios[0]->GetRectangle().GetLeft());
    controls->mLine->ChangeWidth(250);
    controls->mLine->SetText(UWideString(""));
    controls->mLine->SetLocation(location);
    SHOW(controls->mLine);
}

void EESETSETMediaPlayGraphic::FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls)
{
    UWideString text;

    text = controls->mLine->GetLine(0);
    if (mIsSound)
        effect->mSound = text;
}

void EESETSETMediaPlayGraphic::FUN_0057e86d(Class_00571b93 *controls)
{
    HIDE(controls->mLabels[2]);
    HIDE(controls->mLine);
}

void EESETSETMediaPlayGraphic::FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls)
{
    if (mIsSound)
        controls->mLine->SetText(effect->mSound);
}

void EESETSETMediaPlayGraphic::FUN_0057e942(Class_00571b93 *controls)
{
    GERectangle rectangle;
    UWideString text;
    UWideString word;
    GE2DPoint location;

    gResource->GetString(0x76a5, text);
    if (mIsSound)
        gResource->GetString(0x76a6, word);
    else
        gResource->GetString(0x76a7, word);
    text += word;
    location.SetXY(220.0f, 473.0f);
    PUT_LABEL(controls->mLabels[2], 250.0f);
    location.SetY(498.0f);
    controls->mLine->ChangeWidth(250);
    controls->mLine->SetText(UWideString(""));
    controls->mLine->SetLocation(location);
    SHOW(controls->mLine);
}

S32 EESETSETMSDCameraScrollChange::ProcessEvent(UIForm *, UIEntity *)
{
    mType->FUN_00577855(mControls);
    return 0;
}

void EESETSETMediaSendDialog::FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls)
{
    UWideString text;

    if (controls->mReferences[1]->GetSelection() != -1)
        effect->mObject = controls->mReferences[1]->GetSelection();
    effect->mUnknownd4 = controls->mPlayers[0]->FUN_00586d28();
    effect->mTextSeconds = controls->mNumbers[0]->GetTextAsInt(0);
    controls->mTexts[1]->GetAllText(text);
    effect->mText = text;
    text = controls->mLine->GetLine(0);
    effect->mSound = text;
    effect->mUnknown114 = controls->mSliders[0]->GetCurrentRangeValue() - 1;
    SPEND(2, SCENARIO->mObjects.size());
}

void EESETSETMediaSendDialog::FUN_0057e86d(Class_00571b93 *controls)
{
    HIDE(controls->mLabels[2]);
    HIDE(controls->mPlayers[0]);
    HIDE(controls->mLabels[3]);
    HIDE(controls->mNumbers[0]);
    HIDE(controls->mLabels[4]);
    HIDE(controls->mTexts[1]);
    HIDE(controls->mLine);
    HIDE(controls->mLabels[5]);
    HIDE(controls->mLabels[6]);
    HIDE(controls->mReferences[1]);
    HIDE(controls->mSliders[0]);
    HIDE(controls->mLabels[7]);
    HIDE(controls->mLabels[8]);
    SHOW(controls->mLabels[8]->GetForm()->GetControlById(8));
}

void EESETSETMediaSendDialog::FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls)
{
    UIEvent *event;

    WITHOUT_EVENT(controls->mPlayers[0], controls->mPlayers[0]->FUN_00586d87(effect->mUnknownd4));
    controls->mNumbers[0]->SetText(effect->mTextSeconds);
    controls->mTexts[1]->SetText(effect->mText);
    WITHOUT_EVENT(controls->mReferences[1], controls->mReferences[1]->SetCurrentSelection(effect->mObject));
    controls->mLine->SetText(effect->mSound);
    if (controls->mSliders[0]->GetCurrentRangeValue() != effect->mUnknown114 + 1)
        controls->mSliders[0]->SetCurrentRangeValue(effect->mUnknown114 + 1);
    FUN_00577855(controls);
}

void EESETSETMediaSendDialog::FUN_0057e942(Class_00571b93 *controls)
{
    std::vector<UWideString> names;
    GERectangle rectangle;
    UWideString text;
    UWideString word;
    GE2DPoint location;
    UIEvent *event;
    U32 i;

    gResource->GetString(0x502b, text);
    location.SetXY(220.0f, 448.0f);
    PUT_LABEL(controls->mLabels[2], 175.0f);
    location.SetY(controls->mLabels[2]->GetRectangle().GetBottom() + 3.0f);
    PUT_PLAYERS(controls->mPlayers[0], 0x8a);
    SHOW(controls->mPlayers[0]);

    location.SetXY(220.0f, 522.0f);
    gResource->GetString(0x76a5, text);
    gResource->GetString(0x76a6, word);
    text += word;
    PUT_LABEL(controls->mLabels[5], 175.0f);
    location.SetY(controls->mLabels[5]->GetRectangle().GetBottom() + 2.0f);
    controls->mLine->ChangeWidth(175);
    controls->mLine->SetText(UWideString(""));
    controls->mLine->SetLocation(location);
    SHOW(controls->mLine);

    gResource->GetString(0x76a0, text);
    location.SetX(controls->mPlayers[0]->GetRectangle().GetRight() + 10.0f);
    location.SetY(448.0f);
    PUT_LABEL(controls->mLabels[4], 225.0f);
    location.SetY(controls->mLabels[4]->GetRectangle().GetBottom() + 3.0f);
    controls->mTexts[1]->SetLocation(location);
    controls->mTexts[1]->SetText(UWideString(""));
    SHOW(controls->mTexts[1]);

    location.SetX(controls->mLabels[4]->GetRectangle().GetRight() + 5.0f);
    location.SetY(448.0f);
    rectangle = PLACE(location, 160.0f);
    gResource->GetString(0x505c, text);
    controls->mLabels[7]->SetRectangle(rectangle);
    controls->mLabels[7]->SetText(text);
    SHOW(controls->mLabels[7]);
    location.SetX(controls->mLabels[7]->GetRectangle().GetLeft());
    location.SetY(controls->mLabels[7]->GetRectangle().GetBottom() + 1.0f);
    rectangle = PLACE(location, 110.0f);
    controls->mSliders[0]->SetRectangle(rectangle);
    SHOW(controls->mSliders[0]);
    event = new EESETSETMSDCameraScrollChange(this, controls);
    controls->mSliders[0]->SetTriggerEvent(kTriggerRangeChanged, event);
    event->Dereference();
    controls->mSliders[0]->SetRange(0, 11);
    controls->mSliders[0]->SetCurrentRangeValue(0);
    location.SetX(controls->mSliders[0]->GetRectangle().GetRight() + 1.0f);
    rectangle = PLACE(location, 49.0f);
    controls->mLabels[8]->SetRectangle(rectangle);
    SHOW(controls->mLabels[8]);
    controls->mLabels[8]->SetAlignment(2);
    controls->mLabels[8]->SetText(controls->mSliders[0]->GetCurrentRangeValue());

    gResource->GetString(0x76a1, text);
    location.SetX(controls->mLabels[7]->GetRectangle().GetLeft());
    location.SetY(controls->mLabels[8]->GetRectangle().GetBottom() + 5.0f);
    PUT_LABEL(controls->mLabels[3], 160.0f);
    location.SetY(controls->mLabels[3]->GetRectangle().GetBottom() + 1.0f);
    controls->mNumbers[0]->SetText(0);
    controls->mNumbers[0]->SetLocation(location);
    SHOW(controls->mNumbers[0]);

    gResource->GetString(0x765e, text);
    location.SetXY(10.0f, 522.0f);
    PUT_LABEL(controls->mLabels[6], 200.0f);
    location.SetY(controls->mLabels[6]->GetRectangle().GetBottom() + 2.0f);
    PUT_LIST(controls->mReferences[1], 200);
    controls->mReferences[1]->mKind = kReferenceObjects;
    SCENARIO->FUN_005a371b(names);
    FILL_LIST_NAMES(controls->mReferences[1]);
    SHOW(controls->mReferences[1]);
    HIDE(controls->mLabels[8]->GetForm()->GetControlById(8));
}

void EESETSETMediaSendDialog::FUN_00577855(Class_00571b93 *controls)
{
    UWideString text;

    if (controls->mSliders[0]->GetCurrentRangeValue() == 0) {
        gResource->GetString(0x76fe, text);
        controls->mLabels[8]->SetText(text);
    } else if (controls->mSliders[0]->GetCurrentRangeValue() == 1) {
        gResource->GetString(0x505d, text);
        controls->mLabels[8]->SetText(text);
    } else {
        controls->mLabels[8]->SetText(controls->mSliders[0]->GetCurrentRangeValue() - 1);
    }
}

void EESETSETMediaSendMessage::FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls)
{
    UWideString text;

    effect->mUnknownd4 = controls->mPlayers[0]->FUN_00586d28();
    effect->mTextSeconds = atoi(controls->mNumbers[0]->GetLine(0));
    controls->mTexts[0]->GetAllText(text);
    effect->mText = text;
}

void EESETSETMediaSendMessage::FUN_0057e86d(Class_00571b93 *controls)
{
    HIDE(controls->mLabels[2]);
    HIDE(controls->mPlayers[0]);
    HIDE(controls->mLabels[3]);
    HIDE(controls->mNumbers[0]);
    HIDE(controls->mLabels[4]);
    HIDE(controls->mTexts[0]);
}

void EESETSETMediaSendMessage::FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls)
{
    UIEvent *event;

    WITHOUT_EVENT(controls->mPlayers[0], controls->mPlayers[0]->FUN_00586d87(effect->mUnknownd4));
    controls->mNumbers[0]->SetText(effect->mTextSeconds);
    controls->mTexts[0]->SetText(effect->mText);
}

void EESETSETMediaSendMessage::FUN_0057e942(Class_00571b93 *controls)
{
    GERectangle rectangle;
    UWideString text;
    GE2DPoint location;

    gResource->GetString(0x502b, text);
    location.SetXY(220.0f, 448.0f);
    PUT_LABEL(controls->mLabels[2], 175.0f);
    location.SetY(controls->mLabels[2]->GetRectangle().GetBottom() + 3.0f);
    PUT_PLAYERS(controls->mPlayers[0], 0x8a);
    SHOW(controls->mPlayers[0]);

    gResource->GetString(0x76a1, text);
    location.SetY(controls->mPlayers[0]->GetRectangle().GetBottom() + 5.0f);
    PUT_LABEL(controls->mLabels[3], 175.0f);
    location.SetY(controls->mLabels[3]->GetRectangle().GetBottom() + 3.0f);
    controls->mNumbers[0]->SetText(0);
    controls->mNumbers[0]->SetLocation(location);
    SHOW(controls->mNumbers[0]);

    gResource->GetString(0x76a0, text);
    location.SetX(controls->mPlayers[0]->GetRectangle().GetRight() + 10.0f);
    location.SetY(448.0f);
    PUT_LABEL(controls->mLabels[4], 250.0f);
    location.SetY(controls->mLabels[4]->GetRectangle().GetBottom() + 3.0f);
    controls->mTexts[0]->SetText(UWideString(""));
    controls->mTexts[0]->SetLocation(location);
    SHOW(controls->mTexts[0]);
}
