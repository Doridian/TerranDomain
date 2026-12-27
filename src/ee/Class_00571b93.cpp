#include "Class_00571b93.h"

#include "../lle/GEFont.h"
#include "../lle/GERhombus.h"
#include "../lle/GEText.h"
#include "../lle/UICheckBox.h"
#include "../lle/UIEditBox.h"
#include "../lle/UIForm.h"
#include "../lle/UILBString.h"
#include "../lle/UIRadioButton.h"
#include "../lle/UISlider.h"
#include "../lle/UITextLabel.h"
#include "EESETriggerControls.h"
#include "EESETriggerScreen.h"
#include "EESETSComboBoxes.h"
#include "EEUIFScenarioEditor.h"
#include "EEUIManager.h"
#include "EmpireEarth.h"

#define TEXT_COLOR GEColor(254.0f / 255.0f, 247.0f / 255.0f, 32.0f / 255.0f)

// The controls are made one after the other in the same way (our names)
#define COLOR_TEXT(text)                                                                                              \
    label = text;                                                                                                     \
    label->SetFgColor(TEXT_COLOR);                                                                                    \
    label->SetIsTransparent(true)
#define ADD_CONTROL(control)                                                                                          \
    form->AddControl(control, kTriggersGroupEffects);                                                                 \
    index++;                                                                                                          \
    control->SetDisplayMode(kDisplayHidden)
#define ADD_LIST(list)                                                                                                \
    list->SetTextBoxBgOpacity(0.4f);                                                                                  \
    list->SetListBoxAlwaysDirty(true);                                                                                \
    COLOR_TEXT(list->GetGEText());                                                                                    \
    list->SetListBoxSelectedBgColor(GEColor(0.0f, 0.0f, 1.0f));                                                       \
    list->SetBgOpacity(1.0f);                                                                                         \
    ADD_CONTROL(list)
#define ADD_EDIT_BOX(box)                                                                                             \
    box->SetBgOpacity(0.4f);                                                                                          \
    COLOR_TEXT(box->GetGEText());                                                                                     \
    ADD_CONTROL(box)

Class_00571b93::Class_00571b93(GEFont *font, UIForm *form, U32 &index)
{
    GE2DPoint location;
    U32 kind = kReferenceTriggers;
    GEText *label;
    U32 i;

    for (i = 0; i < 13; i++) {
        mLabels[i] = new UITextLabel(UWideString(""), font, kTriggersEffectLabelFirst + i, GERectangle(location, 150.0f, 20.0f),
                                     form, 0, index, 0);
        ADD_EDIT_BOX(mLabels[i]);
    }
    for (i = 0; i < 2; i++) {
        mChecks[i] = new UICheckBox(kTriggersEffectCheckFirst + i, UWideString(""), font, GERectangle(location, 250.0f, 20.0f),
                                    form, index, 0, false);
        mChecks[i]->SetBgOpacity(0.4f);
        ADD_CONTROL(mChecks[i]);
    }
    for (i = 0; i < 4; i++) {
        mActions[i] = new UIComboBox(kTriggersEffectActionFirst + i, kComboBoxLabel, std::vector<UWideString>(), font,
                                     GERectangle(location, 290.0f, 20.0f), 400, form, index, 0, 2);
        ADD_LIST(mActions[i]);
    }
    for (i = 0; i < 2; i++) {
        mLists[i] = new EESETSEComboBox(kTriggersEffectListFirst + i, kComboBoxLabel, std::vector<UWideString>(), font, location,
                                        290, 400, form, index, 0, 2);
        ADD_LIST(mLists[i]);
    }
    for (i = 0; i < 4; i++) {
        switch (i) {
        case 0:
            kind = kReferenceTriggers;
            break;
        case 1:
        case 2:
            kind = kReferenceObjects;
            break;
        case 3:
            kind = kReferenceAreas;
            break;
        }
        mReferences[i] = new EESETSEScenarioComboBox(kTriggersTabEffects, kind, kTriggersEffectReferenceFirst + i,
                                                     kComboBoxLabel, std::vector<UWideString>(), font, location, 290.0f, 400,
                                                     form, index, 0, 2);
        ADD_LIST(mReferences[i]);
    }
    for (i = 0; i < 2; i++) {
        mNumbers[i] = new UIEditBox(kTriggersEffectNumberFirst + i, font, 6, true, GERectangle(location, 60.0f, 20.0f), form,
                                    index, 2, false, false);
        ADD_EDIT_BOX(mNumbers[i]);
    }
    for (i = 0; i < 2; i++) {
        if (i == 0)
            mTexts[i] = new UIEditBox(kTriggersEffectTextFirst + i, gFontArial10, 5, false, GERectangle(location, 250.0f, 80.0f),
                                      form, index, 2, true, false);
        else
            mTexts[i] = new UIEditBox(kTriggersEffectTextFirst + i, gFontArial10, 5, false, GERectangle(location, 225.0f, 80.0f),
                                      form, index, 2, true, false);
        ADD_EDIT_BOX(mTexts[i]);
    }

    mLine = new UIEditBox(kTriggersEffectLine, gFontArial10, 255, false, GERectangle(location, 250.0f, 20.0f), form, index, 2,
                          false, false);
    ADD_EDIT_BOX(mLine);
    mName = new UIEditBox(kTriggersEffectName, gFontArial10, 25, false, GERectangle(location, 100.0f, 20.0f), form, index, 2,
                          false, false);
    ADD_EDIT_BOX(mName);

    for (i = 0; i < 6; i++) {
        mRadios[i] = new UIRadioButton(kTriggersEffectRadioFirst + i, UWideString(""), font,
                                       GERectangle(location, 125.0f, 20.0f), form, index, 0, false, false, false);
        mRadios[i]->SetBgOpacity(0.4f);
        ADD_CONTROL(mRadios[i]);
        if (i & 1)
            index++;
    }
    for (i = 0; i < 4; i++) {
        mSliders[i] = new UISlider(kTriggersEffectSliderFirst + i, GERectangle(location, 100.0f, 20.0f), kSliderHorizontal, form,
                                   index, 2);
        mSliders[i]->SetBgOpacity(0.4f);
        mSliders[i]->SetPageSize(1);
        ADD_CONTROL(mSliders[i]);
    }
    for (i = 0; i < 3; i++) {
        mPlayers[i] = new EESETSUICBPlayer(kTriggersEffectPlayersFirst + i, kComboBoxLabel, std::vector<UWideString>(), font,
                                           location, 175, 400, form, index, 0, 2);
        ADD_LIST(mPlayers[i]);
    }
    for (i = 0; i < 2; i++) {
        mStrings[i] = new UILBString(kTriggersEffectStringsFirst + i, std::vector<UWideString>(), font, true,
                                     GERectangle(location, 150.0f, 150.0f), form, index, 2);
        ADD_EDIT_BOX(mStrings[i]);
        mStrings[i]->GetSelectedBackground()->SetColor(GEColor(0.0f, 0.0f, 1.0f));
    }
}

EESETSEComboBox::EESETSEComboBox(U32 id, U32 textBoxType, const std::vector<UWideString> &lines, GEFont *font,
                                 const GE2DPoint &location, U32 width, U32 listHeight, UIForm *form, U32 index,
                                 U32 maxCharacters, U32 borderThickness)
    : UIComboBox(id, textBoxType, lines, font, GERectangle(location, width, 20), listHeight, form, index, maxCharacters,
                 borderThickness)
{
}

void EESETSEComboBox::ChangeSelection()
{
    UIComboBox::ChangeSelection();
    gUIManager->GetScenarioEditor()->FUN_005604ba()->mTabs[kTriggersTabEffects]->FUN_0056f1b0();
}

Class_00571b93::~Class_00571b93()
{
    U32 i;

    for (i = 0; i < 13; i++)
        delete mLabels[i];
    for (i = 0; i < 4; i++)
        delete mActions[i];
    for (i = 0; i < 2; i++)
        delete mLists[i];
    for (i = 0; i < 4; i++)
        delete mReferences[i];
    delete mLine;
    for (i = 0; i < 2; i++)
        delete mTexts[i];
    for (i = 0; i < 2; i++)
        delete mNumbers[i];
    delete mName;
    for (i = 0; i < 6; i++)
        delete mRadios[i];
    for (i = 0; i < 3; i++)
        delete mPlayers[i];
    for (i = 0; i < 4; i++)
        delete mSliders[i];
    for (i = 0; i < 2; i++)
        delete mChecks[i];
    for (i = 0; i < 2; i++)
        delete mStrings[i];
}
