#include "EESETSCondition.h"

#include "../lle/GEText.h"
#include "../lle/UICheckBox.h"
#include "../lle/UIComboBox.h"
#include "../lle/UIEditBox.h"
#include "../lle/UIForm.h"
#include "../lle/UITextLabel.h"
#include "../lle/UResourceFile.h"
#include "Class_0056e14f.h"
#include "EEScenarioManager.h"
#include "EESEPlayerScreen.h"
#include "EESETriggerScreen.h"
#include "EESETSComboBoxes.h"
#include "EESMCondition.h"
#include "EEUIFScenarioEditor.h"
#include "EEUIManager.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

#include <stdio.h>

// The compiler inlines so much in a function, and no more: the original has something that is gone
// but counts (docs/GAMECODE.md): the unused sizes below
#define TEXT_COLOR GEColor(254.0f / 255.0f, 247.0f / 255.0f, 32.0f / 255.0f)
#define SCENARIO EEWorld::DAT_00918300.GetScenarioManager()

EESETSCondition::EESETSCondition(GEFont *font, UIForm *form, U32 &index)
{
    UWideString text;
    std::vector<UWideString> kinds;
    GE2DPoint location;
    GEText *label;
    UIEvent *event;
    U32 i;

    mControls = new Class_0056e14f(font, form, index);

    gResource->GetString(0x7682, text);
    location.SetXY(329.0f, 336.0f);
    mKindLabel = new UITextLabel(text, font, kTriggersConditionKindLabel, GERectangle(location, 200.0f, 20.0f), form, 0, index, 0);
    mKindLabel->SetBgOpacity(0.4f);
    label = mKindLabel->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mKindLabel, kTriggersGroupConditions);
    index++;

    location.SetXY(329.0f, mKindLabel->GetRectangle().GetBottom() + 4.0f);
    kinds.resize(6);
    for (i = 0; i < 6; i++)
        gResource->GetString(0x7274 + i, kinds[i]);
    mKindList = new UIComboBox(kTriggersConditionKind, kComboBoxLabel, kinds, font, GERectangle(location, 200.0f, 20.0f), 400, form, index, 0, 2);
    event = new EESEEChangeConditionType;
    mKindList->SetTriggerEvent(kTriggerSelectionChanged, event);
    event->Dereference();
    mKindList->SetTextBoxBgOpacity(0.4f);
    mKindList->SetListBoxAlwaysDirty(true);
    label = mKindList->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    mKindList->SetListBoxSelectedBgColor(GEColor(0.0f, 0.0f, 1.0f));
    mKindList->SetBgOpacity(1.0f);
    form->AddControl(mKindList, kTriggersGroupConditions);
    index++;

    mKinds[kConditionChat] = new EESETSCTChatMessage;
    mKinds[kConditionTrigger] = new EESETSCTTriggerAttribute;
    mKinds[kConditionQuantity] = new EESETSCTPlayerResource;
    mKinds[kConditionTech] = new EESETSCTPlayerResearch;
    mKinds[kConditionAlways] = new EESETSCTAlwaysTrue;
    mKinds[kConditionDiplomacy] = new EESETSCTDiplomacy;
    mKinds[kConditionTime] = new EESETSCTGame;
    mKind = kConditionObject;
}

EESETSCondition::~EESETSCondition()
{
    delete mControls;
    delete mKindList;
    delete mKindLabel;
    delete mKinds[kConditionChat];
    delete mKinds[kConditionTrigger];
    delete mKinds[kConditionQuantity];
    delete mKinds[kConditionTech];
    delete mKinds[kConditionAlways];
    delete mKinds[kConditionDiplomacy];
    delete mKinds[kConditionTime];
}

void EESETSCondition::FUN_0056eeb9()
{
    EESMCondition *condition = SCENARIO->FUN_0056d186(mSelection + 1);
    U32 kind = mKindList->GetSelection() + kConditionQuantity;

    if (kind != mKind) {
        mKinds[mKind]->FUN_0056f6f5(mControls);
        mKind = kind;
        mKinds[mKind]->FUN_0056f729(mControls);
        mKinds[mKind]->FUN_0056f711(condition, mControls);
        FUN_0056f1b0();
    }
}

void EESETSCondition::FUN_0056d787()
{
    SCENARIO->FUN_0059ff9d();
}

void EESETSCondition::FUN_0056d87c()
{
    SCENARIO->FUN_005a0a3c(mSelection + 1);
}

void EESETSCondition::FUN_0056d88e()
{
    SCENARIO->FUN_005a3c59(mSelection + 1);
}

void EESETSCondition::FUN_0056d8a0()
{
    SCENARIO->FUN_005a0d2b(mSelection + 1);
}

void EESETSCondition::FUN_0056d8d5()
{
    SCENARIO->FUN_005a1144(mSelection + 1);
}

void EESETSCondition::FUN_0056d8e7()
{
    EEUIFScenarioEditor *form = (EEUIFScenarioEditor *)mKindLabel->GetForm();
    U32 playerCount = form->FUN_00589864()->FUN_005660de();
    U32 i;

    gUIManager->GetScenarioEditor()->FUN_005604ba()->FUN_0056cc80();
    gUIManager->GetScenarioEditor()->FUN_005604ba()->FUN_0056d0fd();
    for (i = 0; i < 2; i++)
        mControls->mPlayers[i]->mPlayerCount = playerCount;
    if (mKind == kConditionAlways || mKind == kConditionObject)
        mKind = kConditionQuantity;
    mKinds[mKind]->FUN_0056f729(mControls);
    FUN_0056f1b0();
}

void EESETSCondition::FUN_0056d919()
{
    UWideString text;
    EESMCondition *condition = SCENARIO->FUN_0056d186(mSelection + 1);

    if (condition->mKind != kConditionAlways) {
        EESETriggerScreen *screen = gUIManager->GetScenarioEditor()->FUN_005604ba();

        condition->mName = UWideString(screen->FUN_0056f4af());
        gUIManager->GetScenarioEditor()->FUN_005604ba()->mDescription->GetAllText(text);
        condition->mUnknown18 = text;
        mKinds[mKind]->FUN_0056f6ba(condition, mControls);
        condition->mKind = mKind;
    }

    SCENARIO->mObjects.size(), SCENARIO->mObjects.size();
}

void EESETSCondition::FUN_0056da2f(std::vector<UWideString> &names)
{
    SCENARIO->FUN_005a3406(names);
}

void EESETSCondition::FUN_0056da41()
{
    mKindLabel->SetDisplayMode(kDisplayHidden);
    mKindList->SetDisplayMode(kDisplayHidden);
}

void EESETSCondition::FUN_0056da64()
{
    EESMCondition *condition = SCENARIO->FUN_0056d186(mSelection + 1);

    if (condition != NULL) {
        EESETriggerScreen *screen = gUIManager->GetScenarioEditor()->FUN_005604ba();

        screen->FUN_0057316a();
        screen = gUIManager->GetScenarioEditor()->FUN_005604ba();
        screen->mName->SetText(condition->mName);
        screen = gUIManager->GetScenarioEditor()->FUN_005604ba();
        screen->mDescription->SetText(condition->mUnknown18);
        if (mKind != condition->mKind) {
            mKinds[mKind]->FUN_0056f6f5(mControls);
            mKind = condition->mKind;
            if (mKind > kConditionObject)
                mKindList->SetCurrentSelection((S32)condition->mKind - 2);
            if (condition->mKind != kConditionObject)
                mKinds[mKind]->FUN_0056f729(mControls);
        }
        if (condition->mKind != kConditionObject) {
            mKinds[mKind]->FUN_0056f711(condition, mControls);
            FUN_0056f1b0();
        }
    }
    SCENARIO->mObjects.size(), SCENARIO->mObjects.size(), SCENARIO->mObjects.size(), SCENARIO->mObjects.size();
}

void EESETSCondition::FUN_0056dbe0()
{
    SCENARIO->FUN_005a05c9();
}

void EESETSCondition::FUN_0056f1b0()
{
    UWideString name;
    UWideString kind;
    UWideString part;
    EESMCondition *condition = SCENARIO->FUN_0056d186(mSelection + 1);

    if (condition != NULL) {
        UWideString &conditionName = condition->mName;

        name = conditionName;
        if (name.GetLength() > 0 && name[0] == '<') {
            U32 place;

            gResource->GetString(0x7272 + mKind, kind);
            place = kind.Find(" ", 0);
            if (place > 0)
                name.CopyString(kind, place);
            else
                name = kind;
            if (mKind == kConditionTech || mKind == kConditionDiplomacy || mKind == kConditionQuantity) {
                U32 which = mControls->mPlayers[0]->FUN_00586d28();

                if (which <= 6) {
                    gResource->GetString(0x717a + which, part);
                } else {
                    gResource->GetString(0x7181, part);
                    sprintf(part, part, which - 6);
                }
                name += " ";
                name += part;
            }
            switch (mKind) {
            case kConditionTrigger:
                name += mControls->mReferences[0]->GetTextLabel()->GetText(0);
                break;
            case kConditionChat:
                name += "=\"";
                name += mControls->mText->GetLine(0);
                name += "\"";
                break;
            }
            {
                UWideString open("<");

                name = open + name + ">";
            }
            conditionName = name;
            gUIManager->GetScenarioEditor()->FUN_005604ba()->mName->SetText(name);
        }
    }
    SCENARIO->mObjects.size();
}

void EESETSCondition::FUN_0056dc8d()
{
    mKindLabel->SetDisplayMode(kDisplayShown);
    mKindList->SetDisplayMode(kDisplayShown);
}

const char *EESETriggerScreen::FUN_0056f4af() const
{
    return mName->GetLine(0);
}

EESETSCTPlayerResource::EESETSCTPlayerResource()
{
    mEvent = new EESEEConditionPlayerResource;
}
