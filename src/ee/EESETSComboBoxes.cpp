#include "EESETSComboBoxes.h"

#include "../common/Spend.h"
#include "../lle/UIRadioButton.h"
#include "../lle/UITextLabel.h"
#include "../lle/UResourceFile.h"
#include "EEScenarioManager.h"
#include "EESETriggerControls.h"
#include "EESETriggerScreen.h"
#include "EESETSArea.h"
#include "EESMCondition.h"
#include "EEUIFScenarioEditor.h"
#include "EEUIManager.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

#include <stdio.h>

#define SCENARIO EEWorld::DAT_00918300.GetScenarioManager()

// The compiler inlines so much in a function, and no more: the original has something that is gone
// but counts (docs/GAMECODE.md): the unused sizes below

EESETSEScenarioComboBox::EESETSEScenarioComboBox(U32 tab, U32 kind, U32 id, U32 textBoxType, std::vector<UWideString> lines,
                                                 GEFont *font, const GE2DPoint &location, float width, U32 listHeight,
                                                 UIForm *form, U32 index, U32 maxCharacters, U32 borderThickness)
    : UIComboBox(id, textBoxType, lines, font, GERectangle(location, width, 20.0f), listHeight, form, index, maxCharacters,
                 borderThickness)
{
    mKind = kind;
    mTab = tab;
}

// The conditions' refresh the effects' (docs/BUGS.md)
void EESETSEScenarioComboBox::ChangeSelection()
{
    UIComboBox::ChangeSelection();
    switch (mTab) {
    case kTriggersTabTriggers:
        gUIManager->GetScenarioEditor()->FUN_005604ba()->mTabs[kTriggersTabTriggers]->FUN_0056f1b0();
        break;
    case kTriggersTabConditions:
#ifdef PORT
        gUIManager->GetScenarioEditor()->FUN_005604ba()->mTabs[kTriggersTabConditions]->FUN_0056f1b0();
#else
        gUIManager->GetScenarioEditor()->FUN_005604ba()->mTabs[kTriggersTabEffects]->FUN_0056f1b0();
#endif
        break;
    case kTriggersTabEffects:
        gUIManager->GetScenarioEditor()->FUN_005604ba()->mTabs[kTriggersTabEffects]->FUN_0056f1b0();
        break;
    case kTriggersTabObjects:
        gUIManager->GetScenarioEditor()->FUN_005604ba()->mTabs[kTriggersTabObjects]->FUN_0056f1b0();
        break;
    case kTriggersTabAreas:
        gUIManager->GetScenarioEditor()->FUN_005604ba()->mTabs[kTriggersTabAreas]->FUN_0056f1b0();
        break;
    }
    SPEND(2, SCENARIO->mObjects.size());
}

// The buttons of the conditions' tab and the objects' are the wrong way round (docs/BUGS.md)
S32 EESETSEScenarioComboBox::MouseRButtonUp()
{
    EESETriggerScreen *screen = gUIManager->GetScenarioEditor()->FUN_005604ba();

    switch (mKind) {
    case kReferenceTriggers: {
        U32 selection = GetSelection();

        if (selection != -1) {
            screen->PressTab(kTriggersTabTriggers);
            screen->mTabs[kTriggersTabTriggers]->SetSelection(selection);
            screen->FUN_0056cb0e(kTriggersTabFirst + kTriggersTabTriggers);
        }
        break;
    }
    case kReferenceConditions: {
        U32 selection = GetSelection();

        if (selection != -1) {
            U32 count = SCENARIO->mConditions.size();
            U32 i;

            // the objects' conditions are behind the others
            for (i = 0; i < count; i++) {
                if (SCENARIO->FUN_0056d186(i)->mKind == kConditionObject) {
                    if (i > 0 && selection >= i) {
#ifdef PORT
                        screen->PressTab(kTriggersTabObjects);
#else
                        screen->PressTab(kTriggersTabConditions);
#endif
                        screen->mTabs[kTriggersTabObjects]->SetSelection(selection - i);
                        screen->FUN_0056cb0e(kTriggersTabFirst + kTriggersTabObjects);
                        return 0;
                    }
                    break;
                }
            }
            if (selection > 0) {
#ifdef PORT
                screen->PressTab(kTriggersTabConditions);
#else
                screen->PressTab(kTriggersTabObjects);
#endif
                screen->mTabs[kTriggersTabConditions]->SetSelection(selection - 1);
                screen->FUN_0056cb0e(kTriggersTabFirst + kTriggersTabConditions);
            }
        }
        break;
    }
    case kReferenceEffects: {
        U32 selection = GetSelection();

        if (selection != -1 && selection > 0) {
            screen->PressTab(kTriggersTabEffects);
            screen->mTabs[kTriggersTabEffects]->SetSelection(selection - 1);
            screen->FUN_0056cb0e(kTriggersTabFirst + kTriggersTabEffects);
        }
        break;
    }
    case kReferenceObjects: {
        U32 selection = GetSelection();

        if (selection != -1 && selection > 0) {
            screen->PressTab(kTriggersTabObjects);
            screen->mTabs[kTriggersTabObjects]->SetSelection(selection - 1);
            screen->FUN_0056cb0e(kTriggersTabFirst + kTriggersTabObjects);
        }
        break;
    }
    case kReferenceAreas: {
        U32 selection = GetSelection();

        if (selection != -1 && selection > kFixedAreaCount - 1) {
            screen->PressTab(kTriggersTabAreas);
            screen->mTabs[kTriggersTabAreas]->SetSelection(selection - kFixedAreaCount);
            screen->FUN_0056cb0e(kTriggersTabFirst + kTriggersTabAreas);
        }
        break;
    }
    }
    return 0;
}

EESETSTriggerUIComboBox::EESETSTriggerUIComboBox(U32 kind, U32 id, U32 textBoxType, std::vector<UWideString> lines,
                                                 GEFont *font, const GE2DPoint &location, float width, U32 listHeight,
                                                 UIForm *form, U32 index, U32 maxCharacters, U32 borderThickness)
    : UIComboBox(id, textBoxType, lines, font, GERectangle(location, width, 20.0f), listHeight, form, index, maxCharacters,
                 borderThickness)
{
    mKind = kind;
}

S32 EESETSTriggerUIComboBox::MouseRButtonUp()
{
    EESETriggerScreen *screen = gUIManager->GetScenarioEditor()->FUN_005604ba();

    switch (mKind) {
    case kReferenceTriggers: {
        U32 selection = GetSelection();

        if (selection != -1) {
            screen->PressTab(kTriggersTabTriggers);
            screen->mTabs[kTriggersTabTriggers]->SetSelection(selection);
            screen->FUN_0056cb0e(kTriggersTabFirst + kTriggersTabTriggers);
        }
        break;
    }
    case kReferenceConditions: {
        U32 selection = GetSelection();

        if (selection != -1) {
            U32 count = SCENARIO->mConditions.size();
            U32 i;

            // the objects' conditions are behind the others
            for (i = 0; i < count; i++) {
                if (SCENARIO->FUN_0056d186(i)->mKind == kConditionObject) {
                    if (i > 0 && selection >= i) {
                        screen->PressTab(kTriggersTabObjects);
                        screen->mTabs[kTriggersTabObjects]->SetSelection(selection - i);
                        screen->FUN_0056cb0e(kTriggersTabFirst + kTriggersTabObjects);
                        return 0;
                    }
                    break;
                }
            }
            if (selection > 0) {
                screen->PressTab(kTriggersTabConditions);
                screen->mTabs[kTriggersTabConditions]->SetSelection(selection - 1);
                screen->FUN_0056cb0e(kTriggersTabFirst + kTriggersTabConditions);
            }
        }
        break;
    }
    case kReferenceEffects: {
        U32 selection = GetSelection();

        if (selection != -1 && selection > 0) {
            screen->PressTab(kTriggersTabEffects);
            screen->mTabs[kTriggersTabEffects]->SetSelection(selection - 1);
            screen->FUN_0056cb0e(kTriggersTabFirst + kTriggersTabEffects);
        }
        break;
    }
    case kReferenceObjects: {
        U32 selection = GetSelection();

        if (selection != -1 && selection > 0) {
            screen->PressTab(kTriggersTabObjects);
            screen->mTabs[kTriggersTabObjects]->SetSelection(selection - 1);
            screen->FUN_0056cb0e(kTriggersTabFirst + kTriggersTabObjects);
        }
        break;
    }
    case kReferenceAreas: {
        U32 selection = GetSelection();

        if (selection != -1 && selection > kFixedAreaCount - 1) {
            screen->PressTab(kTriggersTabAreas);
            screen->mTabs[kTriggersTabAreas]->SetSelection(selection - kFixedAreaCount);
            screen->FUN_0056cb0e(kTriggersTabFirst + kTriggersTabAreas);
        }
        break;
    }
    }
    return 0;
}

EESETSUICBPlayer::EESETSUICBPlayer(U32 id, U32 textBoxType, const std::vector<UWideString> &lines, GEFont *font,
                                   const GE2DPoint &location, U32 width, U32 listHeight, UIForm *form, U32 index,
                                   U32 maxCharacters, U32 borderThickness)
    : UIComboBox(id, textBoxType, lines, font, GERectangle(location, width, 20), listHeight, form, index, maxCharacters,
                 borderThickness)
{
}

EESETSUICBPlayer::~EESETSUICBPlayer()
{
}

U32 EESETSUICBPlayer::FUN_00586d28() const
{
    U32 selection = GetSelection();
    U32 line = 0;
    U32 which = 0;
    U32 bit;

    if (selection != -1) {
        for (bit = 1; bit <= 1 << kWhichPlayers; bit <<= 1) {
            if (bit & mShown) {
                if (bit == 1 << kWhichPlayers && selection < mPlayerCount + line) {
                    which += selection - line;
                    break;
                }
                if (selection == line)
                    break;
                line++;
            }
            which++;
        }
    }
    return which;
}

void EESETSUICBPlayer::FUN_00586d87(U32 which)
{
    U32 line = 0;
    U32 i = 0;
    U32 bit;

    for (bit = 1; bit <= 1 << kWhichPlayers; bit <<= 1) {
        if (i >= which)
            break;
        if (mShown & bit) {
            if (bit == 1 << kWhichPlayers && line < mPlayerCount + i) {
                line += which - kWhichPlayers;
                break;
            }
            if (line == which)
                break;
            line++;
        }
        i++;
    }
    SetCurrentSelection(line);
}

void EESETSUICBPlayer::FUN_00586dde()
{
    UWideString text;
    UWideString name;
    U32 i;

    DeleteAllEntries();
    if (mShown & 0x1) {
        gResource->GetString(0x717a, text);
        AppendLine(text);
    }
    if (mShown & 0x2) {
        gResource->GetString(0x717b, text);
        AppendLine(text);
    }
    if (mShown & 0x4) {
        gResource->GetString(0x717c, text);
        AppendLine(text);
    }
    if (mShown & 0x8) {
        gResource->GetString(0x717d, text);
        AppendLine(text);
    }
    if (mShown & 0x10) {
        gResource->GetString(0x717e, text);
        AppendLine(text);
    }
    if (mShown & 0x20) {
        gResource->GetString(0x717f, text);
        AppendLine(text);
    }
    if (mShown & 0x40) {
        gResource->GetString(0x7180, text);
        AppendLine(text);
    }
    if (mShown & 1 << kWhichPlayers) {
        gResource->GetString(0x7181, text);
        for (i = 1; i <= mPlayerCount; i++) {
            sprintf(name, text, i);
            AppendLine(name);
        }
    }
}

void EESETSUICBPlayer::ChangeSelection()
{
    UIComboBox::ChangeSelection();
    gUIManager->GetScenarioEditor()->FUN_005604ba()->FUN_0056d139();
}
