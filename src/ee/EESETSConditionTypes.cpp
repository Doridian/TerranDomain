#include "EESETSCondition.h"

#include "../lle/GEFont.h"
#include "../lle/GEText.h"
#include "../lle/UICheckBox.h"
#include "../lle/UIEditBox.h"
#include "../lle/UIForm.h"
#include "../lle/UIRadioButton.h"
#include "../lle/UISlider.h"
#include "../lle/UITextLabel.h"
#include "../lle/UResourceFile.h"
#include "Class_0056e14f.h"
#include "EEScenarioManager.h"
#include "EESETriggerControls.h"
#include "EESETSComboBoxes.h"
#include "EESMCondition.h"
#include "EETechTree.h"
#include "EEUIFScenarioEditor.h"
#include "EEUIManager.h"
#include "EEUnitClass.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

#include <algorithm>
#include <stdio.h>

// The compiler inlines so much in a function, and no more: the original has something that is gone
// but counts (docs/GAMECODE.md): the unused sizes below
#define TEXT_COLOR GEColor(254.0f / 255.0f, 247.0f / 255.0f, 32.0f / 255.0f)
#define SCENARIO EEWorld::DAT_00918300.GetScenarioManager()
#define SPEND4(items) (items).size(), (items).size(), (items).size(), (items).size()
// a place and what is as large from there (our name)
#define PLACE(at, width) GERectangle(at, GE2DPoint((at).GetX() + (width), (at).GetY() + 20.0f))

bool EESETSCTPlayerResearch::DAT_00919e60 = false;

void EESETSCTAlwaysTrue::FUN_0056f6f5(Class_0056e14f *controls)
{
    UIForm *form = controls->mNumbers[0]->GetForm();

    form->GetControlById(kTriggersConditionKindLabel)->SetDisplayMode(kDisplayShown);
    form->GetControlById(kTriggersConditionKind)->SetDisplayMode(kDisplayShown);
    form->GetControlById(kTriggersName)->SetDisplayMode(kDisplayShown);
    form->GetControlById(kTriggersNameLabel)->SetDisplayMode(kDisplayShown);
    form->GetControlById(kTriggersDuplicate)->SetDisplayMode(kDisplayShown);
    form->GetControlById(kTriggersDelete)->SetDisplayMode(kDisplayShown);
}

void EESETSCTAlwaysTrue::FUN_0056f729(Class_0056e14f *controls)
{
    UIForm *form = controls->mNumbers[0]->GetForm();

    form->GetControlById(kTriggersConditionKindLabel)->SetDisplayMode(kDisplayHidden);
    form->GetControlById(kTriggersConditionKind)->SetDisplayMode(kDisplayHidden);
    form->GetControlById(kTriggersName)->SetDisplayMode(kDisplayHidden);
    form->GetControlById(kTriggersNameLabel)->SetDisplayMode(kDisplayHidden);
    form->GetControlById(kTriggersDuplicate)->SetDisplayMode(kDisplayHidden);
    form->GetControlById(kTriggersDelete)->SetDisplayMode(kDisplayHidden);
}

void EESETSCTChatMessage::FUN_0056f6ba(EESMCondition *condition, Class_0056e14f *controls)
{
    UWideString chat(controls->mText->GetLine(0));

    condition->mChat = chat;
}

void EESETSCTChatMessage::FUN_0056f6f5(Class_0056e14f *controls)
{
    controls->mText->SetDisplayMode(kDisplayHidden);
    controls->mLabels[0]->SetDisplayMode(kDisplayHidden);
}

void EESETSCTChatMessage::FUN_0056f711(EESMCondition *condition, Class_0056e14f *controls)
{
    controls->mText->SetText(condition->mChat);
}

void EESETSCTChatMessage::FUN_0056f729(Class_0056e14f *controls)
{
    GERectangle rectangle;
    UWideString text;
    UWideString empty;
    UIEvent *event;

    gResource->GetString(0x76c6, text);
    rectangle = GERectangle(4.0f, 448.0f, 304.0f, 468.0f);
    controls->mLabels[0]->SetRectangle(rectangle);
    controls->mLabels[0]->SetText(text);
    controls->mLabels[0]->SetDisplayMode(kDisplayShown);

    rectangle = GERectangle(14.0f, 473.0f, 304.0f, 493.0f);
    controls->mText->SetText(empty);
    controls->mText->SetRectangle(rectangle);
    controls->mText->SetDisplayMode(kDisplayShown);
    event = new EESEESelectName;
    controls->mText->SetTriggerEvent(kTriggerEnter, event);
    event->Dereference();
}

void EESETSCTDiplomacy::FUN_0056f6ba(EESMCondition *condition, Class_0056e14f *controls)
{
    condition->mPlayers = controls->mPlayers[0]->FUN_00586d28();
    condition->mOtherPlayers = controls->mPlayers[1]->FUN_00586d28();
    condition->mRelation = controls->mLists[0]->GetSelection();
}

void EESETSCTDiplomacy::FUN_0056f6f5(Class_0056e14f *controls)
{
    controls->mLabels[0]->SetDisplayMode(kDisplayHidden);
    controls->mPlayers[0]->SetDisplayMode(kDisplayHidden);
    controls->mLabels[1]->SetDisplayMode(kDisplayHidden);
    controls->mLabels[1]->SetAlignment(0);
    controls->mPlayers[1]->SetDisplayMode(kDisplayHidden);
    controls->mLabels[2]->SetDisplayMode(kDisplayHidden);
    controls->mLabels[2]->SetAlignment(0);
    controls->mLists[0]->SetDisplayMode(kDisplayHidden);
    controls->mLabels[3]->SetDisplayMode(kDisplayHidden);
}

void EESETSCTDiplomacy::FUN_0056f711(EESMCondition *condition, Class_0056e14f *controls)
{
    controls->mPlayers[0]->FUN_00586d87(condition->mPlayers);
    controls->mPlayers[1]->FUN_00586d87(condition->mOtherPlayers);
    controls->mLists[0]->SetCurrentSelection(condition->mRelation);
}

void EESETSCTDiplomacy::FUN_0056f729(Class_0056e14f *controls)
{
    GERectangle rectangle;
    UWideString text;
    GE2DPoint location;
    U32 i;

    gResource->GetString(0x7686, text);
    location.SetXY(4.0f, 448.0f);
    rectangle = PLACE(location, 300.0f);
    controls->mLabels[0]->SetRectangle(rectangle);
    controls->mLabels[0]->SetText(text);
    controls->mLabels[0]->SetDisplayMode(kDisplayShown);

    gResource->GetString(0x502b, text);
    location.SetY(controls->mLabels[0]->GetRectangle().GetBottom() + 8.0f);
    rectangle = PLACE(location, 150.0f);
    controls->mLabels[3]->SetRectangle(rectangle);
    controls->mLabels[3]->SetText(text);
    controls->mLabels[3]->SetDisplayMode(kDisplayShown);

    location.SetY(controls->mLabels[0]->GetRectangle().GetBottom() + 30.0f);
    controls->mPlayers[0]->SetLocation(location);
    controls->mPlayers[0]->SetShown(kWhichPlayersMask);
    controls->mPlayers[0]->SetDisplayMode(kDisplayShown);

    gResource->GetString(0x7687, text);
    location.SetX(controls->mPlayers[0]->GetRectangle().GetRight() + 10.0f);
    location.SetY(controls->mLabels[0]->GetRectangle().GetBottom() + 8.0f);
    rectangle = PLACE(location, 323.0f);
    controls->mLabels[1]->SetRectangle(rectangle);
    controls->mLabels[1]->SetText(text);
    controls->mLabels[1]->SetAlignment(1);
    controls->mLabels[1]->SetDisplayMode(kDisplayShown);

    location.SetX(controls->mPlayers[0]->GetRectangle().GetRight() + 10.0f);
    location.SetY(controls->mLabels[0]->GetRectangle().GetBottom() + 30.0f);
    controls->mPlayers[1]->SetLocation(location);
    controls->mPlayers[1]->SetShown(kWhichPlayersMask);
    controls->mPlayers[1]->SetDisplayMode(kDisplayShown);

    gResource->GetString(0x7688, text);
    location.SetX(controls->mPlayers[1]->GetRectangle().GetRight() + 2.0f);
    rectangle = PLACE(location, 20.0f);
    controls->mLabels[2]->SetRectangle(rectangle);
    controls->mLabels[2]->SetText(text);
    controls->mLabels[2]->SetAlignment(1);
    controls->mLabels[2]->SetDisplayMode(kDisplayShown);

    location.SetX(controls->mLabels[2]->GetRectangle().GetRight() + 2.0f);
    controls->mLists[0]->DeleteAllEntries();
    for (i = 0x7346; i <= 0x7347; i++) {
        gResource->GetString(i, text);
        controls->mLists[0]->AppendLine(text);
    }
    controls->mLists[0]->ChangeWidth(150);
    controls->mLists[0]->SetLocation(location);
    controls->mLists[0]->SetDisplayMode(kDisplayShown);
}

void EESETSCTGame::FUN_0056f6ba(EESMCondition *condition, Class_0056e14f *controls)
{
    condition->mTestDifficulty = controls->mChecks[0]->GetIsChecked();
    condition->mDifficulty = controls->mLists[0]->GetSelection();
    condition->mTestTime = controls->mChecks[1]->GetIsChecked();
    condition->mTimeFrom = controls->mNumbers[0]->GetTextAsInt(0);
    if (condition->mTimeFrom > condition->mTimeTo)
        condition->mTimeTo = condition->mTimeFrom;
    condition->mTimeTo = controls->mNumbers[1]->GetTextAsInt(0);
    if (condition->mTimeTo < condition->mTimeFrom)
        condition->mTimeFrom = condition->mTimeTo;
    condition->mTestHour = controls->mChecks[2]->GetIsChecked();
    condition->mHour = controls->mSlider->GetCurrentRangeValue();
    SCENARIO->mObjects.size();
}

void EESETSCTGame::FUN_0056f6f5(Class_0056e14f *controls)
{
    controls->mLabels[0]->SetDisplayMode(kDisplayHidden);
    controls->mChecks[0]->SetDisplayMode(kDisplayHidden);
    controls->mLists[0]->SetDisplayMode(kDisplayHidden);
    controls->mChecks[1]->SetDisplayMode(kDisplayHidden);
    controls->mLabels[1]->SetDisplayMode(kDisplayHidden);
    controls->mNumbers[0]->SetDisplayMode(kDisplayHidden);
    controls->mLabels[2]->SetDisplayMode(kDisplayHidden);
    controls->mNumbers[1]->SetDisplayMode(kDisplayHidden);
    controls->mLabels[2]->SetAlignment(0);
    controls->mLabels[1]->SetAlignment(0);
    controls->mChecks[2]->SetDisplayMode(kDisplayHidden);
    controls->mSlider->SetDisplayMode(kDisplayHidden);
    controls->mSlider->SetTriggerEvent(kTriggerRangeChanged, NULL);
    controls->mLabels[3]->SetDisplayMode(kDisplayHidden);
    controls->mChecks[2]->SetTriggerEvent(kTriggerChecked, NULL);
    controls->mChecks[2]->SetTriggerEvent(kTriggerUnchecked, NULL);
    controls->mChecks[0]->SetTriggerEvent(kTriggerChecked, NULL);
    controls->mChecks[0]->SetTriggerEvent(kTriggerUnchecked, NULL);
    controls->mChecks[1]->SetTriggerEvent(kTriggerChecked, NULL);
    controls->mChecks[1]->SetTriggerEvent(kTriggerUnchecked, NULL);
}

void EESETSCTGame::FUN_0056f711(EESMCondition *condition, Class_0056e14f *controls)
{
    controls->mChecks[0]->SetChecked(condition->mTestDifficulty);
    controls->mLists[0]->SetCurrentSelection(condition->mDifficulty);
    controls->mChecks[1]->SetChecked(condition->mTestTime);
    controls->mNumbers[0]->SetText(condition->mTimeFrom);
    controls->mNumbers[1]->SetText(condition->mTimeTo);
    controls->mChecks[2]->SetChecked(condition->mTestHour);
    controls->mSlider->SetCurrentRangeValue(condition->mHour);
}

void EESETSCTGame::FUN_0056f729(Class_0056e14f *controls)
{
    GERectangle rectangle;
    UWideString text;
    GE2DPoint location;
    EESEECheckDisplay *event;
    EESEESliderChange *change;
    GEText *label;
    U32 i;

    gResource->GetString(0x7689, text);
    location.SetXY(4.0f, 448.0f);
    rectangle = PLACE(location, 300.0f);
    controls->mLabels[0]->SetRectangle(rectangle);
    controls->mLabels[0]->SetText(text);
    controls->mLabels[0]->SetDisplayMode(kDisplayShown);

    gResource->GetString(0x768a, text);
    location.SetX(controls->mLabels[0]->GetRectangle().GetLeft() + 10.0f);
    location.SetY(controls->mLabels[0]->GetRectangle().GetBottom() + 10.0f);
    controls->mChecks[0]->SetLocation(location);
    controls->mChecks[0]->ChangeWidth(200);
    controls->mChecks[0]->SetText(text, gFontArial12);
    controls->mChecks[0]->SetDisplayMode(kDisplayShown);
    event = new EESEECheckDisplay;
    controls->mChecks[0]->SetTriggerEvent(kTriggerChecked, event);
    controls->mChecks[0]->SetTriggerEvent(kTriggerUnchecked, event);
    event->AddControl(controls->mLists[0]);
    event->Dereference();
    label = controls->mChecks[0]->GetTextLabel()->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);

    location.SetY(controls->mChecks[0]->GetRectangle().GetBottom() + 3.0f);
    controls->mLists[0]->DeleteAllEntries();
    for (i = 0x73e1; i <= 0x73e3; i++) {
        gResource->GetString(i, text);
        controls->mLists[0]->AppendLine(text);
    }
    controls->mLists[0]->ChangeWidth(200);
    controls->mLists[0]->SetLocation(location);
    controls->mLists[0]->SetDisplayMode(kDisplayShown);

    gResource->GetString(0x768b, text);
    location.SetX(controls->mLists[0]->GetRectangle().GetRight() + 10.0f);
    location.SetY(controls->mChecks[0]->GetRectangle().GetTop());
    controls->mChecks[1]->SetLocation(location);
    controls->mChecks[1]->ChangeWidth(200);
    controls->mChecks[1]->SetText(text, gFontArial12);
    controls->mChecks[1]->SetDisplayMode(kDisplayShown);
    event = new EESEECheckDisplay;
    controls->mChecks[1]->SetTriggerEvent(kTriggerChecked, event);
    controls->mChecks[1]->SetTriggerEvent(kTriggerUnchecked, event);
    event->AddControl(controls->mLabels[1]);
    event->AddControl(controls->mNumbers[0]);
    event->AddControl(controls->mLabels[2]);
    event->AddControl(controls->mNumbers[1]);
    event->Dereference();
    label = controls->mChecks[1]->GetTextLabel()->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);

    gResource->GetString(0x7669, text);
    location.SetX(controls->mChecks[1]->GetRectangle().GetLeft() + 40.0f);
    location.SetY(controls->mChecks[1]->GetRectangle().GetBottom() + 3.0f);
    rectangle = PLACE(location, 60.0f);
    controls->mLabels[1]->SetRectangle(rectangle);
    controls->mLabels[1]->SetText(text);
    controls->mLabels[1]->SetAlignment(1);
    controls->mLabels[1]->SetDisplayMode(kDisplayShown);

    location.SetY(controls->mLabels[1]->GetRectangle().GetBottom() + 3.0f);
    controls->mNumbers[0]->SetLocation(location);
    controls->mNumbers[0]->SetText((U32)0);
    controls->mNumbers[0]->SetDisplayMode(kDisplayShown);

    gResource->GetString(0x766a, text);
    location.SetX(controls->mLabels[1]->GetRectangle().GetRight() + 10.0f);
    location.SetY(controls->mLabels[1]->GetRectangle().GetTop());
    rectangle = PLACE(location, 60.0f);
    controls->mLabels[2]->SetRectangle(rectangle);
    controls->mLabels[2]->SetText(text);
    controls->mLabels[2]->SetAlignment(1);
    controls->mLabels[2]->SetDisplayMode(kDisplayShown);

    location.SetY(controls->mLabels[2]->GetRectangle().GetBottom() + 3.0f);
    controls->mNumbers[1]->SetLocation(location);
    controls->mNumbers[1]->SetText((U32)0);
    controls->mNumbers[1]->SetDisplayMode(kDisplayShown);

    gResource->GetString(0x76bf, text);
    location.SetX(controls->mChecks[1]->GetRectangle().GetRight() + 10.0f);
    location.SetY(controls->mChecks[0]->GetRectangle().GetTop());
    controls->mChecks[2]->SetLocation(location);
    controls->mChecks[2]->ChangeWidth(200);
    controls->mChecks[2]->SetText(text, gFontArial12);
    controls->mChecks[2]->SetDisplayMode(kDisplayShown);
    event = new EESEECheckDisplay;
    controls->mChecks[2]->SetTriggerEvent(kTriggerChecked, event);
    controls->mChecks[2]->SetTriggerEvent(kTriggerUnchecked, event);
    event->AddControl(controls->mSlider);
    event->AddControl(controls->mLabels[3]);
    event->Dereference();
    label = controls->mChecks[2]->GetTextLabel()->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);

    location.SetX(controls->mChecks[2]->GetRectangle().GetLeft() + 60.0f);
    location.SetY(controls->mChecks[2]->GetRectangle().GetBottom() + 3.0f);
    controls->mSlider->SetRange(0, 23);
    controls->mSlider->SetLocation(location);
    controls->mSlider->SetPageSize(1);
    controls->mSlider->SetDisplayMode(kDisplayShown);
    change = new EESEESliderChange(controls->mLabels[3], "%2.0f", 1.0f, 0.0f);
    controls->mSlider->SetTriggerEvent(kTriggerRangeChanged, change);
    change->Dereference();

    location.SetX(controls->mSlider->GetRectangle().GetRight() + 2.0f);
    rectangle = PLACE(location, 20.0f);
    controls->mLabels[3]->SetRectangle(rectangle);
    controls->mLabels[3]->SetText(controls->mSlider->GetCurrentRangeValue());
    controls->mLabels[3]->SetAlignment(1);
    controls->mLabels[3]->SetDisplayMode(kDisplayShown);
    SPEND4(SCENARIO->mObjects), SPEND4(SCENARIO->mObjects), SPEND4(SCENARIO->mObjects);
}

void EESETSCTPlayerResearch::FUN_0056f6ba(EESMCondition *condition, Class_0056e14f *controls)
{
    condition->mPlayers = controls->mPlayers[0]->FUN_00586d28();
    condition->mTech = mTechs[controls->mLists[0]->GetSelection()];
}

void EESETSCTPlayerResearch::FUN_0056f6f5(Class_0056e14f *controls)
{
    controls->mLabels[0]->SetDisplayMode(kDisplayHidden);
    controls->mPlayers[0]->SetDisplayMode(kDisplayHidden);
    controls->mLabels[1]->SetDisplayMode(kDisplayHidden);
    controls->mLists[0]->SetDisplayMode(kDisplayHidden);
}

void EESETSCTPlayerResearch::FUN_0056f711(EESMCondition *condition, Class_0056e14f *controls)
{
    std::vector<S32>::iterator at;
    S32 tech;

    controls->mPlayers[0]->FUN_00586d87(condition->mPlayers);
    tech = condition->mTech;
    at = std::find(mTechs.begin(), mTechs.end(), tech);
    if (at != mTechs.end())
        controls->mLists[0]->SetCurrentSelection(at - mTechs.begin());
    else
        controls->mLists[0]->SetCurrentSelection(0);
}

// The name of what a technology makes, or its own (our name)
__forceinline void GetDataName(const TechData_005bd8cf *data, UWideString &name)
{
    if (data->mObject >= 0) {
        if (EEUnitClass::DAT_009418a0[data->mObject] != NULL)
            gResource->GetString(EEUnitClass::DAT_009418a0[data->mObject]->GetNameString(), name);
        else
            gResource->GetString(data->mNameString, name);
    } else {
        gResource->GetString(data->mNameString, name);
    }
}

// The same, of its number (our name)
__forceinline void GetTechName(const S32 &id, UWideString &name)
{
    EETechTreeNode *node = DAT_00917de8.FUN_004019a1(id);

    if (node != NULL)
        GetDataName(node->mData, name);
    else
        name = "";
}

// By their names (our name)
class ConditionTechLess {
public:
    bool operator()(const S32 &first, const S32 &second) const
    {
        UWideString firstName;
        UWideString secondName;

        GetTechName(first, firstName);
        GetTechName(second, secondName);
        return firstName < secondName;
    }
};

void EESETSCTPlayerResearch::FUN_0056f729(Class_0056e14f *controls)
{
    GERectangle rectangle;
    UWideString text;
    GE2DPoint location;
    U32 i;

    if (!DAT_00919e60) {
        DAT_00917de8.FUN_005bbad8(&mTechs);
        for (i = 0; i < kEpochCount; i++)
            mTechs.push_back(i);
        for (i = 0; i < mTechs.size();) {
            if (DAT_00917de8.FUN_004019a1(mTechs[i])->mData->mField_f4 != true
                || DAT_00917de8.FUN_004019a1(mTechs[i])->mData->mMakesObject)
                mTechs.erase(mTechs.begin() + i);
            else
                i++;
        }
        std::sort(mTechs.begin(), mTechs.end(), ConditionTechLess());
        DAT_00919e60 = true;
    }

    gResource->GetString(0x7683, text);
    location.SetXY(4.0f, 448.0f);
    rectangle = PLACE(location, 300.0f);
    controls->mLabels[0]->SetRectangle(rectangle);
    controls->mLabels[0]->SetText(text);
    controls->mLabels[0]->SetDisplayMode(kDisplayShown);

    location.SetY(controls->mLabels[0]->GetRectangle().GetBottom() + 10.0f);
    controls->mPlayers[0]->SetLocation(location);
    controls->mPlayers[0]->SetShown(kWhichPlayersMask);
    controls->mPlayers[0]->SetDisplayMode(kDisplayShown);

    gResource->GetString(0x7684, text);
    location.SetX(controls->mPlayers[0]->GetRectangle().GetRight() + 10.0f);
    rectangle = PLACE(location, 200.0f);
    controls->mLabels[1]->SetRectangle(rectangle);
    controls->mLabels[1]->SetText(text);
    controls->mLabels[1]->SetDisplayMode(kDisplayShown);

    location.SetY(controls->mLabels[1]->GetRectangle().GetBottom() + 10.0f);
    controls->mLists[0]->DeleteAllEntries();
    for (i = 0; i < mTechs.size(); i++) {
        GetTechName(mTechs[i], text);
        controls->mLists[0]->AppendLine(text);
    }
    controls->mLists[0]->ChangeWidth(250);
    controls->mLists[0]->SetLocation(location);
    controls->mLists[0]->SetDisplayMode(kDisplayShown);
    SCENARIO->mObjects.size();
}

void EESETSCTPlayerResource::FUN_0056f6ba(EESMCondition *condition, Class_0056e14f *controls)
{
    condition->mPlayers = controls->mPlayers[0]->FUN_00586d28();
    condition->mQuantity = controls->mLists[0]->GetSelection();
    condition->mComparison = controls->mLists[1]->GetSelection();
    condition->mValue = controls->mNumbers[0]->GetTextAsInt(0);
    condition->mOtherPlayers = controls->mPlayers[1]->FUN_00586d28();
    condition->mOtherQuantity = controls->mLists[2]->GetSelection();
    condition->mWithOtherPlayers = controls->mRadios[1]->GetIsChecked();
    SCENARIO->mObjects.size();
}

void EESETSCTPlayerResource::FUN_0056f6f5(Class_0056e14f *controls)
{
    controls->mLabels[0]->SetDisplayMode(kDisplayHidden);
    controls->mPlayers[0]->SetDisplayMode(kDisplayHidden);
    controls->mLabels[2]->SetDisplayMode(kDisplayHidden);
    controls->mLists[0]->SetDisplayMode(kDisplayHidden);
    controls->mLists[1]->SetDisplayMode(kDisplayHidden);
    controls->mRadios[0]->SetDisplayMode(kDisplayHidden);
    controls->mRadios[1]->SetDisplayMode(kDisplayHidden);
    controls->mNumbers[0]->SetDisplayMode(kDisplayHidden);
    controls->mPlayers[1]->SetDisplayMode(kDisplayHidden);
    controls->mLists[2]->SetDisplayMode(kDisplayHidden);
    controls->mRadios[0]->SetTriggerEvent(kTriggerChecked, NULL);
    controls->mRadios[1]->SetTriggerEvent(kTriggerChecked, NULL);
}

void EESETSCTPlayerResource::FUN_0056f711(EESMCondition *condition, Class_0056e14f *controls)
{
    UIRadioButton *radio;

    controls->mPlayers[0]->FUN_00586d87(condition->mPlayers);
    controls->mLists[0]->SetCurrentSelection(condition->mQuantity);
    controls->mLists[1]->SetCurrentSelection(condition->mComparison);
    controls->mNumbers[0]->SetText(condition->mValue);
    controls->mPlayers[1]->FUN_00586d87(condition->mOtherPlayers);
    controls->mLists[2]->SetCurrentSelection(condition->mOtherQuantity);
    if (condition->mWithOtherPlayers)
        radio = controls->mRadios[1];
    else
        radio = controls->mRadios[0];
    radio->Check();
    mEvent->ProcessEvent(gUIManager->GetScenarioEditor(), radio);
}

void EESETSCTPlayerResource::FUN_0056f729(Class_0056e14f *controls)
{
    GERectangle rectangle;
    std::vector<UWideString> lines;
    UWideString text;
    UWideString other;
    UWideString both;
    GE2DPoint location;
    GEText *label;
    U32 i;

    gResource->GetString(0x767b, text);
    location.SetXY(4.0f, 448.0f);
    rectangle = PLACE(location, 300.0f);
    controls->mLabels[0]->SetRectangle(rectangle);
    controls->mLabels[0]->SetText(text);
    controls->mLabels[0]->SetDisplayMode(kDisplayShown);

    location.SetY(controls->mLabels[0]->GetRectangle().GetBottom() + 10.0f);
    controls->mPlayers[0]->SetLocation(location);
    controls->mPlayers[0]->SetShown(kWhichPlayersMask);
    controls->mPlayers[0]->SetDisplayMode(kDisplayShown);

    gResource->GetString(0x767e, text);
    location.SetX(controls->mPlayers[0]->GetRectangle().GetRight() + 2.0f);
    rectangle = PLACE(location, 10.0f);
    controls->mLabels[2]->SetRectangle(rectangle);
    controls->mLabels[2]->SetAlignment(1);
    controls->mLabels[2]->SetText(text);
    controls->mLabels[2]->SetDisplayMode(kDisplayShown);

    for (i = 0; i <= 10; i++) {
        gResource->GetString(0x73e6 + i, text);
        lines.push_back(text);
    }
    gResource->GetString(0x79e0, text);
    for (i = 0; i < 10; i++) {
        sprintf(other, "%s%d", (const char *)text, i);
        lines.push_back(other);
    }
    for (i = 0x75a4; i <= 0x75a8; i++) {
        gResource->GetString(i, text);
        gResource->GetString(0x7bd6, other);
        sprintf(both, "%s %s", (const char *)text, (const char *)other);
        lines.push_back(both);
        gResource->GetString(0x7bd8, other);
        sprintf(both, "%s %s", (const char *)text, (const char *)other);
        lines.push_back(both);
    }
    for (i = 0x79e1; i <= 0x79fe; i++) {
        if (i - 0x79e0 != 0x16 && i - 0x79e0 != 0x17)
            gResource->GetString(i, text);
        else
            gResource->GetString(0x79fe, text);
        lines.push_back(text);
    }

    location.SetX(controls->mLabels[2]->GetRectangle().GetRight() + 2.0f);
    controls->mLists[0]->DeleteAllEntries();
    controls->mLists[2]->DeleteAllEntries();
    for (i = 0; i < lines.size(); i++) {
        controls->mLists[0]->AppendLine(lines[i]);
        controls->mLists[2]->AppendLine(lines[i]);
    }
    lines.clear();
    controls->mLists[0]->GetGEText()->SetFont(gFontArial10);
    controls->mLists[0]->GetListBox()->GetGEText()->SetFont(gFontArial10);
    controls->mLists[0]->ChangeWidth(125);
    controls->mLists[0]->SetLocation(location);
    controls->mLists[0]->SetDisplayMode(kDisplayShown);

    for (i = 0; i < 5; i++) {
        gResource->GetString(0x727e + i, text);
        lines.push_back(text);
    }
    location.SetX(controls->mLists[0]->GetRectangle().GetRight() + 5.0f);
    controls->mLists[1]->DeleteAllEntries();
    for (i = 0; i < 5; i++)
        controls->mLists[1]->AppendLine(lines[i]);
    lines.clear();
    controls->mLists[1]->ChangeWidth(50);
    controls->mLists[1]->SetLocation(location);
    controls->mLists[1]->SetDisplayMode(kDisplayShown);

    gResource->GetString(0x7681, text);
    location.SetX(controls->mLists[1]->GetRectangle().GetRight() + 5.0f);
    controls->mRadios[0]->SetText(text, gFontArial12);
    label = controls->mRadios[0]->GetTextLabel()->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    controls->mRadios[0]->SetLocation(location);
    controls->mRadios[0]->SetDisplayMode(kDisplayShown);

    gResource->GetString(0x7680, text);
    location.SetY(controls->mRadios[0]->GetRectangle().GetBottom() + 5.0f);
    controls->mRadios[1]->SetText(text, gFontArial12);
    label = controls->mRadios[1]->GetTextLabel()->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    controls->mRadios[1]->SetLocation(location);
    controls->mRadios[1]->SetDisplayMode(kDisplayShown);

    location.SetX(controls->mRadios[0]->GetRectangle().GetRight() + 5.0f);
    location.SetY(controls->mRadios[0]->GetRectangle().GetTop());
    controls->mNumbers[0]->SetText((U32)0);
    controls->mNumbers[0]->SetLocation(location);
    controls->mNumbers[0]->SetDisplayMode(kDisplayShown);

    controls->mPlayers[1]->SetLocation(location);
    controls->mPlayers[1]->SetShown(kWhichPlayersMask);
    controls->mPlayers[1]->SetDisplayMode(kDisplayShown);

    location.SetY(controls->mPlayers[1]->GetRectangle().GetBottom() + 5.0f);
    controls->mLists[2]->GetGEText()->SetFont(gFontArial10);
    controls->mLists[2]->GetListBox()->GetGEText()->SetFont(gFontArial10);
    controls->mLists[2]->ChangeWidth(125);
    controls->mLists[2]->SetLocation(location);
    controls->mLists[2]->SetDisplayMode(kDisplayShown);

    controls->mRadios[0]->SetTriggerEvent(kTriggerChecked, mEvent);
    controls->mRadios[1]->SetTriggerEvent(kTriggerChecked, mEvent);
    controls->mRadios[0]->Check();
}

void EESETSCTTriggerAttribute::FUN_0056f6ba(EESMCondition *condition, Class_0056e14f *controls)
{
    EESETSEScenarioComboBox *list = controls->mReferences[0];

    if (list->GetSelection() != -1)
        condition->mTrigger = list->GetSelection();
    condition->mIsEnabled = controls->mChecks[0]->GetIsChecked();
    condition->mIsFired = controls->mChecks[1]->GetIsChecked();
}

void EESETSCTTriggerAttribute::FUN_0056f6f5(Class_0056e14f *controls)
{
    controls->mChecks[1]->SetDisplayMode(kDisplayHidden);
    controls->mChecks[0]->SetDisplayMode(kDisplayHidden);
    controls->mReferences[0]->SetDisplayMode(kDisplayHidden);
    controls->mLabels[0]->SetDisplayMode(kDisplayHidden);
    controls->mLabels[1]->SetDisplayMode(kDisplayHidden);
}

void EESETSCTTriggerAttribute::FUN_0056f711(EESMCondition *condition, Class_0056e14f *controls)
{
    controls->mReferences[0]->SetCurrentSelection(condition->mTrigger);
    controls->mChecks[0]->SetChecked(condition->mIsEnabled);
    controls->mChecks[1]->SetChecked(condition->mIsFired);
}

void EESETSCTTriggerAttribute::FUN_0056f729(Class_0056e14f *controls)
{
    GERectangle rectangle;
    std::vector<UWideString> names;
    UWideString text;
    GE2DPoint location;
    GEText *label;
    U32 i;

    gResource->GetString(0x7677, text);
    location.SetXY(4.0f, 448.0f);
    rectangle = PLACE(location, 300.0f);
    controls->mLabels[0]->SetRectangle(rectangle);
    controls->mLabels[0]->SetText(text);
    controls->mLabels[0]->SetDisplayMode(kDisplayShown);

    gResource->GetString(0x7678, text);
    location.SetXY(14.0f, 473.0f);
    rectangle = PLACE(location, 290.0f);
    controls->mLabels[1]->SetRectangle(rectangle);
    controls->mLabels[1]->SetText(text);
    controls->mLabels[1]->SetDisplayMode(kDisplayShown);

    location.SetY(498.0f);
    controls->mReferences[0]->DeleteAllEntries();
    SCENARIO->FUN_005a37da(names);
    for (i = 0; i < names.size(); i++)
        controls->mReferences[0]->AppendLine(names[i]);
    controls->mReferences[0]->SetLocation(location);
    controls->mReferences[0]->ChangeWidth(290);
    controls->mReferences[0]->SetDisplayMode(kDisplayShown);
    controls->mReferences[0]->mKind = kReferenceTriggers;

    location.SetX(controls->mReferences[0]->GetRectangle().GetRight() + 10.0f);
    gResource->GetString(0x7679, text);
    controls->mChecks[0]->SetLocation(location);
    controls->mChecks[0]->ChangeWidth(100);
    controls->mChecks[0]->SetText(text, gFontArial12);
    controls->mChecks[0]->SetDisplayMode(kDisplayShown);
    label = controls->mChecks[0]->GetTextLabel()->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);

    location.SetY(controls->mChecks[0]->GetRectangle().GetBottom() + 10.0f);
    gResource->GetString(0x767a, text);
    controls->mChecks[1]->SetLocation(location);
    controls->mChecks[1]->ChangeWidth(100);
    controls->mChecks[1]->SetText(text, gFontArial12);
    controls->mChecks[1]->SetDisplayMode(kDisplayShown);
    label = controls->mChecks[1]->GetTextLabel()->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
}
