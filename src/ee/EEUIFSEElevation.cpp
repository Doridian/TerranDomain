#include "EEUIFSEElevation.h"

#include "../lle/GEColor.h"
#include "../lle/GEFont.h"
#include "../lle/GEText.h"
#include "../lle/UIESliderChange.h"
#include "../lle/UIForm.h"
#include "../lle/UIManager.h"
#include "../lle/UIRadioButton.h"
#include "../lle/UISlider.h"
#include "../lle/UITextLabel.h"
#include "../lle/UResourceFile.h"
#include "../lle/UWideString.h"
#include "Class_005900bb.h"
#include "EEMouse.h"
#include "EERenderObject.h"
#include "EEUIEElevationTool.h"
#include "EEUIFScenarioEditor.h"
#include "EEUIFSEESElevation.h"
#include "EEUIFSEPaintElevation.h"
#include "EmpireEarth.h"
#include "UnitFunctions.h"

#define TEXT_COLOR GEColor(254.0f / 255.0f, 247.0f / 255.0f, 32.0f / 255.0f)

EEUIFSEElevation::EEUIFSEElevation(EEAScroll *scroll, Class_005900bb *brush, U32 &index, UIForm *form, GEFont *font)
{
    UWideString text;
    GE2DPoint location;
    GEText *label;

    mWorld = new EEUIFSEPaintElevation(scroll, brush, kElevationWorld, location, 800, 438, form, index);
    index++;
    form->AddControl(mWorld, 2);

    gResource->GetString(0x7701, text);
    location = GE2DPoint(130.0f, 448.0f);
    mLevels = new UIRadioButton(kElevationLevels, text, gFontArial12, GERectangle(location, 140.0f, 20.0f), form, index,
                                0, false, true, false);
    mLevels->GetTextLabel()->SetBgOpacity(0.4f);
    label = mLevels->GetTextLabel()->GetGEText();
    label->SetIsTransparent(true);
    label->SetFgColor(TEXT_COLOR);
    EEUIEElevationTool *event = new EEUIEElevationTool;
    mLevels->SetTriggerEvent(kTriggerChecked, event);
    form->AddControl(mLevels, 2);
    index++;

    gResource->GetString(0x7702, text);
    location.SetY(mLevels->GetRectangle().GetBottom() + 1.0f);
    mMountains = new UIRadioButton(kElevationMountains, text, gFontArial12, GERectangle(location, 140.0f, 20.0f), form,
                                   index, 0, false, false, false);
    mMountains->GetTextLabel()->SetBgOpacity(0.4f);
    label = mMountains->GetTextLabel()->GetGEText();
    label->SetIsTransparent(true);
    label->SetFgColor(TEXT_COLOR);
    mMountains->SetTriggerEvent(kTriggerChecked, event);
    form->AddControl(mMountains, 2);
    index++;

    gResource->GetString(0x7703, text);
    location.SetY(mMountains->GetRectangle().GetBottom() + 1.0f);
    mSmooth = new UIRadioButton(kElevationSmooth, text, gFontArial12, GERectangle(location, 140.0f, 20.0f), form, index,
                                0, false, false, false);
    mSmooth->GetTextLabel()->SetBgOpacity(0.4f);
    label = mSmooth->GetTextLabel()->GetGEText();
    label->SetIsTransparent(true);
    label->SetFgColor(TEXT_COLOR);
    mSmooth->SetTriggerEvent(kTriggerChecked, event);
    event->Dereference();
    form->AddControl(mSmooth, 2);
    index++;

    location = GE2DPoint(280.0f, 448.0f);
    gResource->GetString(0x4e32, text);
    mTitle = new UITextLabel(text, font, kElevationTitle, GERectangle(location, 60.0f, font->GetHeight()), form,
                             kLabelSingleLine, index, 0);
    index++;
    mTitle->SetBgOpacity(0.4f);
    label = mTitle->GetGEText();
    label->SetIsTransparent(true);
    label->SetFgColor(TEXT_COLOR);
    mTitle->SetAlignment(1);
    form->AddControl(mTitle, 2);

    location.SetY(mTitle->GetRectangle().GetBottom() + 1.0f);
    gResource->GetString(0x4e33, text);
    mTitle2 = new UITextLabel(text, font, kElevationTitle2, GERectangle(location, 60.0f, mTitle->GetHeight()), form,
                              kLabelSingleLine, index, 0);
    index++;
    mTitle2->SetBgOpacity(0.4f);
    label = mTitle2->GetGEText();
    label->SetIsTransparent(true);
    label->SetFgColor(TEXT_COLOR);
    mTitle2->SetAlignment(1);
    form->AddControl(mTitle2, 2);

    location = GE2DPoint(297.0f, 564.0f - font->GetHeight());
    mValue = new UITextLabel(UWideString("krtsmMaxElevationLevel"), font, kElevationValue,
                             GERectangle(location, 20.0f, font->GetHeight()), form, kLabelSingleLine, index, 0);
    index++;
    mValue->SetBgOpacity(0.4f);
    label = mValue->GetGEText();
    label->SetIsTransparent(true);
    label->SetFgColor(TEXT_COLOR);
    mValue->SetAlignment(1);
    form->AddControl(mValue, 2);

    location.SetY(mTitle2->GetRectangle().GetBottom() + 1.0f);
    mLevelSlider = new EEUIFSEESElevation(kElevationLevelSlider, location,
        (S32)(mValue->GetRectangle().GetTop() - (mTitle2->GetRectangle().GetBottom() + 1.0f)), form, index);
    index++;
    mLevelSlider->SetRange(0, kElevationLowest + kElevationHighest);
    mLevelSlider->SetCurrentRangeValue(mLevelSlider->GetMaxRange() - kElevationLowest);
    mLevelSlider->SetPageSize(1);
    mLevelSlider->SetBgColor(GEColor(0.2f, 0.2f, 0.2f));
    mLevelSlider->SetBgOpacity(0.4f);

    location.SetY(mTitle2->GetRectangle().GetBottom() + 1.0f);
    mMountainSlider = new UISlider(kElevationMountainSlider, GERectangle(location, 20.0f,
        mValue->GetRectangle().GetTop() - (mTitle2->GetRectangle().GetBottom() + 1.0f)), kSliderVertical, form, index, 2);
    index++;
    mMountainSlider->SetRange(0, 16);
    mMountainSlider->SetCurrentRangeValue(mMountainSlider->GetMaxRange() - 6);
    mMountainSlider->SetPageSize(1);
    mMountainSlider->SetBgColor(GEColor(0.2f, 0.2f, 0.2f));
    mMountainSlider->SetBgOpacity(0.4f);
    UIESliderChange *change = new UIESliderChange(mValue, -4.0f, kElevationHighest);
    mMountainSlider->SetTriggerEvent(kTriggerRangeChanged, change);
    change->Dereference();
    mValue->SetText(mLevelSlider->GetMaxRange() - mLevelSlider->GetCurrentRangeValue() - kElevationLowest);
    form->AddControl(mMountainSlider, 2);
    form->AddControl(mLevelSlider, 2);
    mMountainSlider->SetDisplayMode(kDisplayHidden);
}

EEUIFSEElevation::~EEUIFSEElevation()
{
    delete mWorld;
    delete mLevels;
    delete mMountains;
    delete mSmooth;
    delete mLevelSlider;
    delete mValue;
    delete mTitle;
    delete mTitle2;
    delete mMountainSlider;
}

void EEUIFSEElevation::FUN_0058b9f4()
{
    UIForm *form = mTitle2->GetForm();

    if (form == form->GetManager()->GetCurrentForm())
        FUN_0058c4f1(gMouse->mPosition);
}

void EEUIFSEElevation::FUN_0058c4f1(const GE2DPoint &mouse)
{
    EEUIFScenarioEditor *editor = (EEUIFScenarioEditor *)mTitle2->GetForm();
    RTSTile *tile;
    S32 x;
    S32 y;

    if (DAT_00919470.GetViewRectangle().Contains(mouse)) {
        FUN_0066322b(mouse, tile, x, y, false);
        editor->mBrush->mIsShown = true;
        float placeX = x;
        float placeY = y;
        editor->mBrush->FUN_0059051e(placeX, placeY, false);
    } else
        editor->GetBrush()->mIsShown = false;
}
