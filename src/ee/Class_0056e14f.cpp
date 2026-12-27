#include "Class_0056e14f.h"

#include "../lle/GEFont.h"
#include "../lle/GEText.h"
#include "../lle/UICheckBox.h"
#include "../lle/UIEditBox.h"
#include "../lle/UIForm.h"
#include "../lle/UIRadioButton.h"
#include "../lle/UISlider.h"
#include "../lle/UITextLabel.h"
#include "EESETriggerControls.h"
#include "EESETSComboBoxes.h"
#include "EmpireEarth.h"

#define TEXT_COLOR GEColor(254.0f / 255.0f, 247.0f / 255.0f, 32.0f / 255.0f)

Class_0056e14f::Class_0056e14f(GEFont *font, UIForm *form, U32 &index)
{
    GE2DPoint location;
    GEText *label;
    U32 i;

    for (i = 0; i < 5; i++) {
        mLabels[i] = new UITextLabel(UWideString(""), font, kTriggersConditionLabelFirst + i, GERectangle(location, 150.0f, 20.0f), form,
                                     0, index, 0);
        mLabels[i]->SetBgOpacity(0.4f);
        label = mLabels[i]->GetGEText();
        label->SetFgColor(TEXT_COLOR);
        label->SetIsTransparent(true);
        form->AddControl(mLabels[i], kTriggersGroupConditions);
        index++;
        mLabels[i]->SetDisplayMode(kDisplayHidden);
    }
    for (i = 0; i < 3; i++) {
        mLists[i] = new EESETSCComboBox(kTriggersConditionListFirst + i, kComboBoxLabel, std::vector<UWideString>(), font, location,
                                        290, 400, form, index, 0, 2);
        mLists[i]->SetTextBoxBgOpacity(0.4f);
        mLists[i]->SetListBoxAlwaysDirty(true);
        label = mLists[i]->GetGEText();
        label->SetFgColor(TEXT_COLOR);
        label->SetIsTransparent(true);
        mLists[i]->SetListBoxSelectedBgColor(GEColor(0.0f, 0.0f, 1.0f));
        mLists[i]->SetBgOpacity(1.0f);
        form->AddControl(mLists[i], kTriggersGroupConditions);
        index++;
        mLists[i]->SetDisplayMode(kDisplayHidden);
    }
    for (i = 0; i < 4; i++) {
        mReferences[i] = new EESETSEScenarioComboBox(1, kReferenceTriggers, kTriggersConditionReferenceFirst + i, kComboBoxLabel,
                                                     std::vector<UWideString>(), font, location, 290.0f, 400, form, index,
                                                     0, 2);
        mReferences[i]->SetTextBoxBgOpacity(0.4f);
        mReferences[i]->SetListBoxAlwaysDirty(true);
        label = mReferences[i]->GetGEText();
        label->SetFgColor(TEXT_COLOR);
        label->SetIsTransparent(true);
        mReferences[i]->SetListBoxSelectedBgColor(GEColor(0.0f, 0.0f, 1.0f));
        mReferences[i]->SetBgOpacity(1.0f);
        form->AddControl(mReferences[i], kTriggersGroupConditions);
        index++;
        mReferences[i]->SetDisplayMode(kDisplayHidden);
    }
    for (i = 0; i < 2; i++) {
        mNumbers[i] = new UIEditBox(kTriggersConditionNumberFirst + i, font, 6, true, GERectangle(location, 60.0f, 20.0f), form,
                                    index, 2, false, false);
        mNumbers[i]->SetBgOpacity(0.4f);
        label = mNumbers[i]->GetGEText();
        label->SetFgColor(TEXT_COLOR);
        label->SetIsTransparent(true);
        form->AddControl(mNumbers[i], kTriggersGroupConditions);
        index++;
        mNumbers[i]->SetDisplayMode(kDisplayHidden);
    }

    mText = new UIEditBox(kTriggersConditionText, gFontArial10, 255, false, GERectangle(location, 120.0f, 20.0f), form, index, 2,
                          false, false);
    mText->SetBgOpacity(0.4f);
    label = mText->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mText, kTriggersGroupConditions);
    index++;
    mText->SetDisplayMode(kDisplayHidden);

    for (i = 0; i < 3; i++) {
        mChecks[i] = new UICheckBox(kTriggersConditionCheckFirst + i, UWideString(""), font, GERectangle(location, 250.0f, 20.0f), form,
                                    index, 0, false);
        mChecks[i]->SetBgOpacity(0.4f);
        form->AddControl(mChecks[i], kTriggersGroupConditions);
        index++;
        mChecks[i]->SetDisplayMode(kDisplayHidden);
    }
    for (i = 0; i < 2; i++) {
        mRadios[i] = new UIRadioButton(kTriggersConditionRadioFirst + i, UWideString(""), font,
                                       GERectangle(location, 150.0f, 20.0f), form, index, 0, false, false, false);
        mRadios[i]->SetBgOpacity(0.4f);
        form->AddControl(mRadios[i], kTriggersGroupConditions);
        index++;
        mRadios[i]->SetDisplayMode(kDisplayHidden);
    }
    for (i = 0; i < 2; i++) {
        mPlayers[i] = new EESETSUICBPlayer(kTriggersConditionPlayersFirst + i, kComboBoxLabel, std::vector<UWideString>(), font,
                                           location, 150, 400, form, index, 0, 2);
        mPlayers[i]->SetTextBoxBgOpacity(0.4f);
        mPlayers[i]->SetListBoxAlwaysDirty(true);
        label = mPlayers[i]->GetGEText();
        label->SetFgColor(TEXT_COLOR);
        label->SetIsTransparent(true);
        mPlayers[i]->SetListBoxSelectedBgColor(GEColor(0.0f, 0.0f, 1.0f));
        mPlayers[i]->SetBgOpacity(1.0f);
        form->AddControl(mPlayers[i], kTriggersGroupConditions);
        index++;
        mPlayers[i]->SetDisplayMode(kDisplayHidden);
    }

    mSlider = new UISlider(kTriggersConditionSlider, GERectangle(location, 100.0f, 20.0f), kSliderHorizontal, form, index, 2);
    mSlider->SetBgOpacity(0.4f);
    form->AddControl(mSlider, kTriggersGroupConditions);
    index++;
    mSlider->SetDisplayMode(kDisplayHidden);
}

EESETSCComboBox::EESETSCComboBox(U32 id, U32 textBoxType, const std::vector<UWideString> &lines, GEFont *font,
                                 const GE2DPoint &location, U32 width, U32 listHeight, UIForm *form, U32 index,
                                 U32 maxCharacters, U32 borderThickness)
    : UIComboBox(id, textBoxType, lines, font, GERectangle(location, width, 20), listHeight, form, index, maxCharacters,
                 borderThickness)
{
}

Class_0056e14f::~Class_0056e14f()
{
    U32 i;

    for (i = 0; i < 5; i++)
        delete mLabels[i];
    for (i = 0; i < 3; i++)
        delete mLists[i];
    for (i = 0; i < 4; i++)
        delete mReferences[i];
    for (i = 0; i < 2; i++)
        delete mNumbers[i];
    delete mText;
    for (i = 0; i < 3; i++)
        delete mChecks[i];
    for (i = 0; i < 2; i++)
        delete mRadios[i];
    for (i = 0; i < 2; i++)
        delete mPlayers[i];
    delete mSlider;
}

EESETSEScenarioComboBox::EESETSEScenarioComboBox(U32 tab, U32 kind, U32 id, U32 textBoxType, std::vector<UWideString> lines,
                                                 GEFont *font, const GE2DPoint &location, float width, U32 listHeight,
                                                 UIForm *form, U32 index, U32 maxCharacters, U32 borderThickness)
    : UIComboBox(id, textBoxType, lines, font, GERectangle(location, width, 20.0f), listHeight, form, index, maxCharacters,
                 borderThickness)
{
    mKind = kind;
    mTab = tab;
}
