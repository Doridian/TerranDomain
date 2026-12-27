#include "EESEPlayerScreen.h"

#include "../lle/GEFont.h"
#include "../lle/GEText.h"
#include "../lle/UICheckBox.h"
#include "../lle/UIForm.h"
#include "../lle/UITextLabel.h"
#include "../lle/UResourceFile.h"
#include "Class_00569046.h"
#include "Class_005672ac.h"
#include "EEMiniMap.h"
#include "EEPlayer.h"
#include "EESELoadThread.h"
#include "EESEPlayerControls.h"
#include "EESEUITechListBox.h"
#include "EETechTree.h"
#include "EEUIFScenarioEditor.h"
#include "EEUserInterface.h"
#include "EEUnitClass.h"
#include "EmpireEarth.h"

// The compiler inlines so much in a function, and no more: the original has something that is gone
// but counts (docs/GAMECODE.md)
#define SPEND4(items) (items).size(), (items).size(), (items).size(), (items).size()
#define TEXT_COLOR GEColor(254.0f / 255.0f, 247.0f / 255.0f, 32.0f / 255.0f)

std::vector<S32> EESEPlayerScreen::DAT_00919e28;
std::vector<S32> EESEPlayerScreen::DAT_00919e10;
std::vector<S32> EESEPlayerScreen::DAT_00919e00;
std::vector<S32> EESEPlayerScreen::DAT_00919df0;
UString DAT_00919e50(".civ");

EESEPlayerScreen::EESEPlayerScreen(U32 &index, UIForm *form, GEFont *font, UIComboBox *players)
{
    U32 id;

    FUN_00563eb8(index, form, font);
    FUN_0056575b(index, form, font);
    id = kPlayersDiplomacyFirst;
    mDiplomacy = new Class_005672ac(index, id, form);
    mUnknown136 = false;
    mPlayers = players;
}

EESEPlayerScreen::~EESEPlayerScreen()
{
    U32 i;

    delete mResourcesLabel;
    delete mCountLabel;
    delete mDiplomacy;
    for (i = 0; i < 5; i++)
        delete mResourceLabels[i];
    delete mComputerOnlyLabels[0];
    delete mComputerOnlyLabels[1];
    delete mSharingLabels[0];
    delete mSharingLabels[1];
    delete mStartEpochLabel;
    delete mEndEpochLabel;
    delete mPlayerLabel;
    delete mCount;
    delete mCivilizationLabel;
    delete mStartTab;
    delete mPlayersTab;
    delete mComputerTab;
    delete mTechnologiesTab;
    delete mDiplomacyTab;
    delete mSetAll;
    delete mTechnologiesPlayerLabel;
    delete mUnitTypesLabel;
    delete mAvailableLabel;
    delete mUnavailableLabel;
    delete mUnitTypes[0];
    delete mUnitTypes[1];
    delete mUnitTypes[2];
    delete mUnitTypes[3];
    delete mAvailable;
    delete mUnavailable;
    delete mSelectButtons[0];
    delete mSelectButtons[1];
    delete mSelectButtons[2];
    delete mSelectButtons[3];
    delete mAllPlayersLabel;
    delete mDisplayEpoch;
    delete mComputerLabels[0];
    delete mComputerLabels[1];
    delete mComputerLabels[2];
    delete mComputerLabels[3];
    delete mComputerLabels[4];
    delete mComputerLabels[5];
    delete mComputerLabels[6];
    delete mComputerLabels[7];
    delete mComputerLabels[8];
    for (i = 0; i < 17; i++)
        delete mRows[i];
}

void EESEPlayerScreen::FUN_00563d1b(U32 count)
{
    UWideString line;
    UWideString player;
    UWideString first;
    U32 i;

    mPlayers->DeleteAllEntries();
    gResource->GetString(0x502b, player);
    gResource->GetString(0x5048, first);
    for (i = 1; i <= count; i++) {
        mRows[i]->FUN_0056a380(mPage, i);
        if (i > 1)
            sprintf(line, "%s %d", (const char *)player, i);
        else
            line = first;
        mPlayers->AppendLine(line);
    }
    mPlayers->SetCurrentSelection(0);
    for (i = count + 1; i <= 16; i++)
        mRows[i]->FUN_0056a4db();
    mDiplomacy->FUN_00568279(count);

    EESEAChangeWorldPlayerCount *change = new EESEAChangeWorldPlayerCount(count + 1);

    gUserInterfaceThread->FUN_0066192f(change);
    change->Dereference();
}

void EESEPlayerScreen::FUN_0058bd25()
{
    mSelectButtons[3]->GetForm()->GetEntityGroup(kPlayersTechnologiesGroup)->Disable();
    mSelectButtons[3]->GetForm()->GetEntityGroup(kPlayersDiplomacyGroup)->Disable();
    mPlayers->SetDisplayMode(kDisplayHidden);
    FUN_0056643d();
}

void EESEPlayerScreen::FUN_00563eb8(U32 &index, UIForm *form, GEFont *font)
{
    GE2DPoint location;
    UWideString text;
    std::vector<UWideString> counts;
    GEText *label;
    U32 id;
    U32 i;

    mPage = kPlayersPageStart;

    gResource->GetString(0x762c, text);
    location.SetXY(145.0f, 25.0f);
    mResourcesLabel = new UITextLabel(text, font, kPlayersResourcesLabel, GERectangle(location, 290, (float)font->GetHeight()), form,
        kLabelSingleLine, index, 0);
    mResourcesLabel->SetAlignment(1);
    mResourcesLabel->SetBgOpacity(0.4f);
    label = mResourcesLabel->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mResourcesLabel, kPlayersGroup);
    index++;

    gResource->GetString(0x5020, text);
    location.SetXY(5.0f, 25.0f);
    mCountLabel = new UITextLabel(text, font, kPlayersCountLabel, GERectangle(location, 125, (float)font->GetHeight()), form,
        kLabelSingleLine, index, 0);
    mCountLabel->SetAlignment(1);
    mCountLabel->SetBgOpacity(0.4f);
    label = mCountLabel->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mCountLabel, kPlayersGroup);
    index++;

    for (i = 0; i < 5; i++) {
        gResource->GetString(0x75a4 + i, text);
        location.SetXY(i * 55.0f + 145.0f, 50.0f);
        mResourceLabels[i] = new UITextLabel(text, font, kPlayersResourceLabelFirst + i,
            GERectangle(location, 55, (float)font->GetHeight()), form, kLabelSingleLine, index, 0);
        mResourceLabels[i]->SetAlignment(1);
        mResourceLabels[i]->SetBgOpacity(0.4f);
        label = mResourceLabels[i]->GetGEText();
        label->SetFgColor(TEXT_COLOR);
        label->SetIsTransparent(true);
        form->AddControl(mResourceLabels[i], kPlayersGroup);
        index++;
    }

    gResource->GetString(0x5023, text);
    location.SetXY(440.0f, 50.0f);
    mStartEpochLabel = new UITextLabel(text, font, kPlayersStartEpochLabel, GERectangle(location, 175, (float)font->GetHeight()), form,
        kLabelSingleLine, index, 0);
    mStartEpochLabel->SetAlignment(1);
    mStartEpochLabel->SetBgOpacity(0.4f);
    label = mStartEpochLabel->GetGEText();
    SPEND4(counts), SPEND4(counts), SPEND4(counts), SPEND4(counts);
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mStartEpochLabel, kPlayersGroup);
    index++;

    gResource->GetString(0x5044, text);
    location.SetXY(620.0f, 50.0f);
    mEndEpochLabel = new UITextLabel(text, font, kPlayersEndEpochLabel, GERectangle(location, 175, (float)font->GetHeight()), form,
        kLabelSingleLine, index, 0);
    mEndEpochLabel->SetAlignment(1);
    mEndEpochLabel->SetBgOpacity(0.4f);
    label = mEndEpochLabel->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mEndEpochLabel, kPlayersGroup);
    index++;

    gResource->GetString(0x76f7, text);
    location.SetXY(505.0f, 25.0f);
    mComputerOnlyLabels[0] = new UITextLabel(text, font, kPlayersComputerOnlyLabel, GERectangle(location, 48, (float)font->GetHeight()), form,
        kLabelSingleLine, index, 0);
    mComputerOnlyLabels[0]->SetAlignment(1);
    mComputerOnlyLabels[0]->SetBgOpacity(0.4f);
    label = mComputerOnlyLabels[0]->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mComputerOnlyLabels[0], kPlayersGroup);
    index++;

    gResource->GetString(0x76f8, text);
    location.SetXY(505.0f, 50.0f);
    mComputerOnlyLabels[1] = new UITextLabel(text, font, kPlayersComputerOnlyLabel2, GERectangle(location, 48, (float)font->GetHeight()), form,
        kLabelSingleLine, index, 0);
    mComputerOnlyLabels[1]->SetAlignment(1);
    mComputerOnlyLabels[1]->SetBgOpacity(0.4f);
    label = mComputerOnlyLabels[1]->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mComputerOnlyLabels[1], kPlayersGroup);
    index++;

    gResource->GetString(0x76f9, text);
    location.SetXY(560.0f, 25.0f);
    mSharingLabels[0] = new UITextLabel(text, font, kPlayersSharingLabel, GERectangle(location, 48, (float)font->GetHeight()), form,
        kLabelSingleLine, index, 0);
    mSharingLabels[0]->SetAlignment(1);
    mSharingLabels[0]->SetBgOpacity(0.4f);
    label = mSharingLabels[0]->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mSharingLabels[0], kPlayersGroup);
    index++;

    gResource->GetString(0x76fa, text);
    location.SetXY(560.0f, 50.0f);
    mSharingLabels[1] = new UITextLabel(text, font, kPlayersSharingLabel2, GERectangle(location, 48, (float)font->GetHeight()), form,
        kLabelSingleLine, index, 0);
    mSharingLabels[1]->SetAlignment(1);
    mSharingLabels[1]->SetBgOpacity(0.4f);
    label = mSharingLabels[1]->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mSharingLabels[1], kPlayersGroup);
    index++;

    gResource->GetString(0x502c, text);
    location.SetXY(325.0f, 50.0f);
    mCivilizationLabel = new UITextLabel(text, font, kPlayersCivilizationLabel, GERectangle(location, 175, (float)font->GetHeight()), form,
        kLabelSingleLine, index, 0);
    mCivilizationLabel->SetAlignment(1);
    mCivilizationLabel->SetBgOpacity(0.4f);
    label = mCivilizationLabel->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mCivilizationLabel, kPlayersGroup);
    index++;

    gResource->GetString(0x502b, text);
    location.SetXY(145.0f, 50.0f);
    mPlayerLabel = new UITextLabel(text, font, kPlayersPlayerLabel, GERectangle(location, 175, (float)font->GetHeight()), form,
        kLabelSingleLine, index, 0);
    mPlayerLabel->SetAlignment(1);
    mPlayerLabel->SetBgOpacity(0.4f);
    label = mPlayerLabel->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mPlayerLabel, kPlayersGroup);
    index++;

    gResource->GetString(0x504c, text);
    location.SetXY(158.0f, 50.0f);
    mComputerLabels[0] = new UITextLabel(text, font, kPlayersComputerLabelFirst, GERectangle(location, 75, (float)font->GetHeight()), form,
        kLabelSingleLine, index, 0);
    mComputerLabels[0]->SetAlignment(1);
    mComputerLabels[0]->SetBgOpacity(0.4f);
    label = mComputerLabels[0]->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mComputerLabels[0], kPlayersGroup);
    index++;

    gResource->GetString(0x504d, text);
    location.SetXY(208.0f, 25.0f);
    mComputerLabels[1] = new UITextLabel(text, font, kPlayersComputerLabelFirst + 1, GERectangle(location, 75, (float)font->GetHeight()), form,
        kLabelSingleLine, index, 0);
    mComputerLabels[1]->SetAlignment(1);
    mComputerLabels[1]->SetBgOpacity(0.4f);
    label = mComputerLabels[1]->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mComputerLabels[1], kPlayersGroup);
    index++;

    gResource->GetString(0x504e, text);
    location.SetXY(258.0f, 50.0f);
    mComputerLabels[2] = new UITextLabel(text, font, kPlayersComputerLabelFirst + 2, GERectangle(location, 75, (float)font->GetHeight()), form,
        kLabelSingleLine, index, 0);
    mComputerLabels[2]->SetAlignment(1);
    mComputerLabels[2]->SetBgOpacity(0.4f);
    label = mComputerLabels[2]->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mComputerLabels[2], kPlayersGroup);
    index++;

    gResource->GetString(0x504f, text);
    location.SetXY(308.0f, 25.0f);
    mComputerLabels[3] = new UITextLabel(text, font, kPlayersComputerLabelFirst + 3, GERectangle(location, 75, (float)font->GetHeight()), form,
        kLabelSingleLine, index, 0);
    mComputerLabels[3]->SetAlignment(1);
    mComputerLabels[3]->SetBgOpacity(0.4f);
    label = mComputerLabels[3]->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mComputerLabels[3], kPlayersGroup);
    index++;

    gResource->GetString(0x5050, text);
    location.SetXY(358.0f, 50.0f);
    mComputerLabels[4] = new UITextLabel(text, gFontArial10, kPlayersComputerLabelFirst + 4, GERectangle(location, 75, (float)font->GetHeight()), form,
        kLabelSingleLine, index, 0);
    mComputerLabels[4]->SetAlignment(1);
    mComputerLabels[4]->SetBgOpacity(0.4f);
    label = mComputerLabels[4]->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mComputerLabels[4], kPlayersGroup);
    index++;

    gResource->GetString(0x5051, text);
    location.SetXY(408.0f, 25.0f);
    mComputerLabels[5] = new UITextLabel(text, font, kPlayersComputerLabelFirst + 5, GERectangle(location, 75, (float)font->GetHeight()), form,
        kLabelSingleLine, index, 0);
    mComputerLabels[5]->SetAlignment(1);
    mComputerLabels[5]->SetBgOpacity(0.4f);
    label = mComputerLabels[5]->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mComputerLabels[5], kPlayersGroup);
    index++;

    gResource->GetString(0x5052, text);
    location.SetXY(458.0f, 50.0f);
    mComputerLabels[6] = new UITextLabel(text, font, kPlayersComputerLabelFirst + 6, GERectangle(location, 75, (float)font->GetHeight()), form,
        kLabelSingleLine, index, 0);
    mComputerLabels[6]->SetAlignment(1);
    mComputerLabels[6]->SetBgOpacity(0.4f);
    label = mComputerLabels[6]->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mComputerLabels[6], kPlayersGroup);
    index++;

    gResource->GetString(0x5053, text);
    location.SetXY(508.0f, 25.0f);
    mComputerLabels[7] = new UITextLabel(text, font, kPlayersComputerLabelFirst + 7, GERectangle(location, 75, (float)font->GetHeight()), form,
        kLabelSingleLine, index, 0);
    mComputerLabels[7]->SetAlignment(1);
    mComputerLabels[7]->SetBgOpacity(0.4f);
    label = mComputerLabels[7]->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mComputerLabels[7], kPlayersGroup);
    index++;

    gResource->GetString(0x5054, text);
    location.SetXY(570.0f, 50.0f);
    mComputerLabels[8] = new UITextLabel(text, font, kPlayersComputerLabelFirst + 8, GERectangle(location, 175, (float)font->GetHeight()), form,
        kLabelSingleLine, index, 0);
    mComputerLabels[8]->SetAlignment(1);
    mComputerLabels[8]->SetBgOpacity(0.4f);
    label = mComputerLabels[8]->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mComputerLabels[8], kPlayersGroup);
    index++;

    gResource->GetString(0x5025, text);
    location.SetXY(5.0f, 74.0f);
    mAllPlayersLabel = new UITextLabel(text, font, kPlayersWorldLabel, GERectangle(location, 100, (float)font->GetHeight()), form,
        kLabelSingleLine, index, 0);
    mAllPlayersLabel->SetAlignment(1);
    mAllPlayersLabel->SetBgOpacity(0.4f);
    label = mAllPlayersLabel->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mAllPlayersLabel, kPlayersGroup);
    index++;

    counts.resize(15);
    gResource->GetString(0x5026, text);
    for (i = 2; i <= 16; i++)
        sprintf(counts[i - 2], "%d %s", i, (const char *)text);
    location.SetXY(5.0f, 47.0f);
    mCount = new EESECBMaxPlayer(kPlayersCount, 1, counts, font, location, 125, font->GetHeight() * 16, form, index, 0, 2);
    label = mCount->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    mCount->SetListBoxSelectedBgColor(GEColor(0.0f, 0.0f, 1.0f));
    mCount->SetTextBoxBgOpacity(0.4f);
    form->AddControl(mCount, kPlayersGroup);
    index++;

    location.SetX(5.0f);
    location.SetY(mAllPlayersLabel->GetRectangle().GetBottom() + 2.0f);
    mSetAll = new EESEPSSetPlayers(location, font, form, index);
    mSetAll->SetBgOpacity(1.0f);
    form->AddControl(mSetAll, kPlayersGroup);
    index++;

    id = kPlayersRowFirst;
    location.SetY(74.0f);
    mRows[0] = new Class_00569046(id, location.GetY(), font, index, 0, form, true);
    location.SetY(130.0f);
    for (i = 1; i <= 16; i++)
        mRows[i] = new Class_00569046(id, (i - 1) * 26.0f + location.GetY(), font, index, i, form, false);

    location.SetXY(0.0f, 0.0f);
    mStartTab = new EESETab(kPlayersTabStart, location, font, form, index, true);
    mStartTab->SetBgOpacity(1.0f);
    form->AddControl(mStartTab, kPlayersGroup);
    form->AddControl(mStartTab, kPlayersTechnologiesGroup);
    form->AddControl(mStartTab, kPlayersDiplomacyGroup);
    index++;

    location.SetXY(mStartTab->GetRectangle().GetRight() + 1.0f, 0.0f);
    mPlayersTab = new EESETab(kPlayersTabPlayers, location, font, form, index, false);
    mPlayersTab->SetBgOpacity(1.0f);
    form->AddControl(mPlayersTab, kPlayersGroup);
    form->AddControl(mPlayersTab, kPlayersTechnologiesGroup);
    form->AddControl(mPlayersTab, kPlayersDiplomacyGroup);
    index++;

    location.SetXY(mPlayersTab->GetRectangle().GetRight() + 1.0f, 0.0f);
    mComputerTab = new EESETab(kPlayersTabComputer, location, font, form, index, false);
    mComputerTab->SetBgOpacity(1.0f);
    form->AddControl(mComputerTab, kPlayersGroup);
    form->AddControl(mComputerTab, kPlayersTechnologiesGroup);
    form->AddControl(mComputerTab, kPlayersDiplomacyGroup);
    index++;

    location.SetXY(mComputerTab->GetRectangle().GetRight() + 1.0f, 0.0f);
    mTechnologiesTab = new EESETab(kPlayersTabTechnologies, location, font, form, index, false);
    mTechnologiesTab->SetBgOpacity(1.0f);
    form->AddControl(mTechnologiesTab, kPlayersGroup);
    form->AddControl(mTechnologiesTab, kPlayersTechnologiesGroup);
    form->AddControl(mTechnologiesTab, kPlayersDiplomacyGroup);
    index++;

    location.SetXY(mTechnologiesTab->GetRectangle().GetRight() + 1.0f, 0.0f);
    mDiplomacyTab = new EESETab(kPlayersTabDiplomacy, location, font, form, index, false);
    mDiplomacyTab->SetBgOpacity(1.0f);
    form->AddControl(mDiplomacyTab, kPlayersGroup);
    form->AddControl(mDiplomacyTab, kPlayersTechnologiesGroup);
    form->AddControl(mDiplomacyTab, kPlayersDiplomacyGroup);
    index++;
}

void EESEPlayerScreen::FUN_0056575b(U32 &index, UIForm *form, GEFont *font)
{
    GE2DPoint location;
    UWideString text;
    GEText *label;
    UIEvent *event;
    U32 i;

    gResource->GetString(0x502b, text);
    location.SetXY(5.0f, 50.0f);
    mTechnologiesPlayerLabel = new UITextLabel(text, font, kPlayersPlayerToEditLabel, GERectangle(location, 140, (float)font->GetHeight()), form,
        kLabelSingleLine, index, 0);
    mTechnologiesPlayerLabel->SetAlignment(0);
    mTechnologiesPlayerLabel->SetBgOpacity(0.4f);
    label = mTechnologiesPlayerLabel->GetGEText();
    SPEND4(DAT_00919e28), SPEND4(DAT_00919e28), SPEND4(DAT_00919e28), SPEND4(DAT_00919e28);
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mTechnologiesPlayerLabel, kPlayersTechnologiesGroup);
    index++;

    gResource->GetString(0x5032, text);
    location.SetXY(5.0f, 200.0f);
    mUnitTypesLabel = new UITextLabel(text, font, kPlayersUnitTypesLabel, GERectangle(location, 140, (float)font->GetHeight()), form,
        kLabelSingleLine, index, 0);
    mUnitTypesLabel->SetAlignment(0);
    mUnitTypesLabel->SetBgOpacity(0.4f);
    label = mUnitTypesLabel->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mUnitTypesLabel, kPlayersTechnologiesGroup);
    index++;

    gResource->GetString(0x5030, text);
    location.SetXY(245.0f, 50.0f);
    mAvailableLabel = new UITextLabel(text, font, kPlayersAvailableLabel, GERectangle(location, 250, (float)font->GetHeight()), form,
        kLabelSingleLine, index, 0);
    mAvailableLabel->SetAlignment(1);
    mAvailableLabel->SetBgOpacity(0.4f);
    label = mAvailableLabel->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mAvailableLabel, kPlayersTechnologiesGroup);
    index++;

    gResource->GetString(0x5031, text);
    location.SetXY(545.0f, 50.0f);
    mUnavailableLabel = new UITextLabel(text, font, kPlayersUnavailableLabel, GERectangle(location, 250, (float)font->GetHeight()), form,
        kLabelSingleLine, index, 0);
    mUnavailableLabel->SetAlignment(1);
    mUnavailableLabel->SetBgOpacity(0.4f);
    label = mUnavailableLabel->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mUnavailableLabel, kPlayersTechnologiesGroup);
    index++;

    location.SetXY(5.0f, 220.0f);
    for (i = 0; i < 4; i++) {
        gResource->GetString(0x5033 + i, text);
        mUnitTypes[i] = new EESERBUnitTypes(kPlayersUnitTypeFirst + i, text, font, location, 140, 24, form, index, 0, false, i == 0);
        mUnitTypes[i]->GetTextLabel()->SetBgOpacity(0.4f);
        label = mUnitTypes[i]->GetTextLabel()->GetGEText();
        label->SetFgColor(TEXT_COLOR);
        label->SetIsTransparent(true);
        form->AddControl(mUnitTypes[i], kPlayersTechnologiesGroup);
        index++;
        location.SetY(mUnitTypes[i]->GetRectangle().GetBottom() + 2.0f);
    }

    location.SetXY(245.0f, 74.0f);
    mAvailable = new EESEUITechListBox(kTechnologiesAvailable, std::vector<UWideString>(), font, false, location, 250, 450, form, index, 3);
    label = mAvailable->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    mAvailable->SetScrollBarBgOpacity(0.4f);
    mAvailable->SetBgOpacity(0.4f);
    form->AddControl(mAvailable, kPlayersTechnologiesGroup);
    index++;

    location.SetXY(500.0f, 240.0f);
    mSelectButtons[0] = new EESEBSelect(kPlayersToUnavailable, location, form, font, index);
    mSelectButtons[0]->SetBgOpacity(1.0f);
    form->AddControl(mSelectButtons[0], kPlayersTechnologiesGroup);
    index++;

    location.SetXY(500.0f, 271.0f);
    mSelectButtons[1] = new EESEBSelect(kPlayersToAvailable, location, form, font, index);
    mSelectButtons[1]->SetBgOpacity(1.0f);
    form->AddControl(mSelectButtons[1], kPlayersTechnologiesGroup);
    index++;

    location.SetXY(500.0f, 302.0f);
    mSelectButtons[2] = new EESEBSelect(kPlayersAllToUnavailable, location, form, font, index);
    mSelectButtons[2]->SetBgOpacity(1.0f);
    form->AddControl(mSelectButtons[2], kPlayersTechnologiesGroup);
    index++;

    location.SetXY(500.0f, 333.0f);
    mSelectButtons[3] = new EESEBSelect(kPlayersAllToAvailable, location, form, font, index);
    mSelectButtons[3]->SetBgOpacity(1.0f);
    form->AddControl(mSelectButtons[3], kPlayersTechnologiesGroup);
    index++;

    location.SetXY(545.0f, 74.0f);
    mUnavailable = new EESEUITechListBox(kTechnologiesUnavailable, std::vector<UWideString>(), font, false, location, 250, 450, form, index, 3);
    label = mUnavailable->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    mUnavailable->SetBgOpacity(0.4f);
    mUnavailable->SetScrollBarBgOpacity(0.4f);
    form->AddControl(mUnavailable, kPlayersTechnologiesGroup);
    index++;

    location.SetXY(5.0f, 370.0f);
    gResource->GetString(0x5043, text);
    mDisplayEpoch = new UICheckBox(kPlayersDisplayEpoch, text, gFontArial14,
        GERectangle(location, 150, gFontArial14->GetHeight() + 1.0f), form, index, 0, false);
    mDisplayEpoch->SetBgOpacity(0.4f);
    event = new EESEEDisplayEpoch;
    mDisplayEpoch->SetTriggerEvent(kTriggerChecked, event);
    mDisplayEpoch->SetTriggerEvent(kTriggerUnchecked, event);
    event->Dereference();
    label = mDisplayEpoch->GetTextLabel()->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mDisplayEpoch, kPlayersTechnologiesGroup);
    index++;
}

U32 EESEPlayerScreen::FUN_005660de() const
{
    return GetPlayerCount();
}

void EESEPlayerScreen::FUN_005660fd()
{
    UWideString text;
    UWideString line;
    U32 i;

    mResourcesLabel->SetDisplayMode(kDisplayShown);
    mStartEpochLabel->SetDisplayMode(kDisplayShown);
    mEndEpochLabel->SetDisplayMode(kDisplayShown);
    for (i = 0; i < 5; i++)
        mResourceLabels[i]->SetDisplayMode(kDisplayShown);
    mCivilizationLabel->SetDisplayMode(kDisplayHidden);
    mPlayerLabel->SetDisplayMode(kDisplayHidden);
    mComputerOnlyLabels[0]->SetDisplayMode(kDisplayHidden);
    mComputerOnlyLabels[1]->SetDisplayMode(kDisplayHidden);
    mSharingLabels[0]->SetDisplayMode(kDisplayHidden);
    mSharingLabels[1]->SetDisplayMode(kDisplayHidden);
    mComputerLabels[0]->SetDisplayMode(kDisplayHidden);
    mComputerLabels[1]->SetDisplayMode(kDisplayHidden);
    mComputerLabels[2]->SetDisplayMode(kDisplayHidden);
    mComputerLabels[3]->SetDisplayMode(kDisplayHidden);
    mComputerLabels[4]->SetDisplayMode(kDisplayHidden);
    mComputerLabels[5]->SetDisplayMode(kDisplayHidden);
    mComputerLabels[6]->SetDisplayMode(kDisplayHidden);
    mComputerLabels[7]->SetDisplayMode(kDisplayHidden);
    mComputerLabels[8]->SetDisplayMode(kDisplayHidden);
    mCount->DeleteAllEntries();
    gResource->GetString(0x5026, text);
    for (i = 2; i < EEWorld::DAT_00918300.mPlayerCount; i++) {
        sprintf(line, "%d %s", i, (const char *)text);
        mCount->AppendLine(line);
    }

    U32 count = GetPlayerCount();

    for (i = 0; i <= count; i++)
        mRows[i]->FUN_0056a380(kPlayersPageStart, i);
    for (i = count + 1; i <= 16; i++)
        mRows[i]->FUN_0056a4db();
    mCount->SetCurrentSelection(EEWorld::DAT_00918300.mUnknownb8c - 3);
    FUN_00563d1b(EEWorld::DAT_00918300.mUnknownb8c - 1);
    FUN_005665f7();
}

void EESEPlayerScreen::FUN_005662ca()
{
    FUN_005660fd();
    for (U32 i = 0; i < EEWorld::DAT_00918300.mPlayerCount; i++)
        mRows[i]->FUN_0056a60b(i);
    mDiplomacy->FUN_0056842d();
}

void EESEPlayerScreen::FUN_0058bf37()
{
    GE2DPoint location(5.0f, 74.0f);

    mPage = kPlayersPageStart;
    mStartTab->Check();
    if (mTechnologiesTab->GetIsChecked()) {
        mStartTab->GetForm()->GetEntityGroup(kPlayersTechnologiesGroup)->Disable();
        mStartTab->GetForm()->GetEntityGroup(kPlayersGroup)->Disable();
        mStartTab->GetForm()->GetEntityGroup(kPlayersDiplomacyGroup)->Enable();
    } else if (mComputerTab->GetIsChecked()) {
        mStartTab->GetForm()->GetEntityGroup(kPlayersTechnologiesGroup)->Enable();
        mStartTab->GetForm()->GetEntityGroup(kPlayersGroup)->Disable();
        mStartTab->GetForm()->GetEntityGroup(kPlayersDiplomacyGroup)->Disable();
        mPlayers->SetDisplayMode(kDisplayShown);
    } else {
        mStartTab->GetForm()->GetEntityGroup(kPlayersTechnologiesGroup)->Disable();
        mStartTab->GetForm()->GetEntityGroup(kPlayersGroup)->Enable();
        mStartTab->GetForm()->GetEntityGroup(kPlayersDiplomacyGroup)->Disable();
    }
    mPlayers->SetLocation(location);
}

void EESEPlayerScreen::FUN_00566417(U32 player, bool keepsState)
{
    mChanges[player].mIsNew = true;
    if (!mChanges[player].mKeepsState)
        mChanges[player].mKeepsState = keepsState;
}

void EESEPlayerScreen::FUN_0056643d()
{
    U32 count;
    U32 i;

    count = GetPlayerCount() + 1;
    for (i = 1; i < count; i++)
        mRows[i]->FUN_0056a5b1(i);
    FUN_005665a4();
    for (i = 0; i <= 16; i++) {
        if (mChanges[i].mIsNew == true)
            ((EEUIFScenarioEditor *)mAllPlayersLabel->GetForm())->GetUnknown200()->FUN_00563102(
                i, EEWorld::DAT_00918300.GetPlayer(i)->mTechTree->GetStartEpoch());
    }
    for (i = 0; i <= 16; i++) {
        if (mChanges[i].mIsNew == true)
            ((EEUIFScenarioEditor *)mAllPlayersLabel->GetForm())->GetUnknown200()->FUN_0056311d(i, mChanges[i].mKeepsState);
    }
    for (i = 0; i <= 16; i++) {
        if (mChanges[i].mIsNew == true) {
            ((EEUIFScenarioEditor *)mAllPlayersLabel->GetForm())->GetUnknown200()->FUN_005104ad(
                i, EEWorld::DAT_00918300.GetPlayer(i)->mTechTree->GetStartEpoch());
            mChanges[i].mKeepsState = false;
            mChanges[i].mIsNew = false;
        }
    }
    if (mUnknown136 == true) {
        if (DAT_009428a8 != NULL)
            DAT_009428a8->FUN_005150f2();
        mUnknown136 = false;
    }
}

void EESEPlayerScreen::FUN_00566571()
{
    for (U32 i = 1; i < EEWorld::DAT_00918300.mPlayerCount; i++)
        mRows[i]->FUN_0056a144(mRows[0]);
}

void EESEPlayerScreen::FUN_005665a4()
{
    for (U32 i = 1; i < EEWorld::DAT_00918300.mPlayerCount; i++) {
        if (EEWorld::DAT_00918300.GetPlayer(i) != NULL)
            mRows[i]->FUN_0056ab3f(i);
    }
    mDiplomacy->FUN_005688b9();
    DAT_009428a8->FUN_00515404();
}

void EESEPlayerScreen::FUN_005665f7()
{
    std::vector<S32> ids;
    U32 count;

    DAT_00917de8.FUN_005bbad8(&ids);
    count = ids.size();
    DAT_00919e28.clear();
    DAT_00919e10.clear();
    DAT_00919df0.clear();
    DAT_00919e00.clear();
    for (U32 i = 0; i < count; i++) {
        S32 object = DAT_00917de8.FUN_004019a1(ids[i])->mData->mObject;

        if (object >= 0) {
            EEUnitClass *unitClass = EEUnitClass::DAT_009418a0[object];

            if (unitClass != NULL) {
                if (unitClass->Slot54())
                    DAT_00919e10.push_back(ids[i]);
                else if (unitClass->GetField_224() == 27)
                    DAT_00919e00.push_back(ids[i]);
                else
                    DAT_00919e28.push_back(ids[i]);
            } else {
                DAT_00919df0.push_back(ids[i]);
            }
        } else {
            ids.size();
            DAT_00919df0.push_back(ids[i]);
        }
    }
    FUN_0056676c();
}

void EESEPlayerScreen::FUN_0056676c()
{
    EETechTree *techTree = EEWorld::DAT_00918300.GetPlayer(mPlayers->GetSelection() + 1)->mTechTree;
    std::vector<S32> *ids;
    U32 count;

    if (mUnitTypes[0]->GetIsChecked())
        ids = &DAT_00919e28;
    else if (mUnitTypes[1]->GetIsChecked())
        ids = &DAT_00919e10;
    else if (mUnitTypes[2]->GetIsChecked())
        ids = &DAT_00919e00;
    else
        ids = &DAT_00919df0;
    mUnavailable->FUN_00587645();
    mAvailable->FUN_00587645();
    count = ids->size();
    mUnavailable->Reserve(count);
    mAvailable->Reserve(count);
    for (U32 i = 0; i < count; i++) {
        EETechTreeNode *node = techTree->FUN_004019a1((*ids)[i]);

        if (node->mData->mField_f4 == true) {
            if (node->mIsObsoleteInEditor)
                mUnavailable->FUN_005874d3((*ids)[i]);
            else
                mAvailable->FUN_005874d3((*ids)[i]);
        }
    }
    mAvailable->FUN_00587a5f();
    mUnavailable->FUN_00587a5f();
}

void EESEPlayerScreen::FUN_00566887(U32 page)
{
    UIForm *form = mStartTab->GetForm();
    U32 count;
    U32 i;

    if (mPage == page)
        return;
    mPage = page;
    switch (page) {
    case kPlayersPageTechnologies:
        form->GetEntityGroup(kPlayersGroup)->Disable();
        form->GetEntityGroup(kPlayersTechnologiesGroup)->Enable();
        form->GetEntityGroup(kPlayersDiplomacyGroup)->Disable();
        mPlayers->SetDisplayMode(kDisplayShown);
        break;

    case kPlayersPageDiplomacy:
        form->GetEntityGroup(kPlayersGroup)->Disable();
        form->GetEntityGroup(kPlayersTechnologiesGroup)->Disable();
        form->GetEntityGroup(kPlayersDiplomacyGroup)->Enable();
        mPlayers->SetDisplayMode(kDisplayHidden);
        break;

    case kPlayersPageComputer:
        form->GetEntityGroup(kPlayersGroup)->Enable();
        form->GetEntityGroup(kPlayersDiplomacyGroup)->Disable();
        form->GetEntityGroup(kPlayersTechnologiesGroup)->Disable();
        mResourcesLabel->SetDisplayMode(kDisplayHidden);
        mStartEpochLabel->SetDisplayMode(kDisplayHidden);
        mEndEpochLabel->SetDisplayMode(kDisplayHidden);
        mPlayers->SetDisplayMode(kDisplayHidden);
        for (i = 0; i < 5; i++)
            mResourceLabels[i]->SetDisplayMode(kDisplayHidden);
        mCivilizationLabel->SetDisplayMode(kDisplayHidden);
        mPlayerLabel->SetDisplayMode(kDisplayHidden);
        mComputerOnlyLabels[0]->SetDisplayMode(kDisplayHidden);
        mComputerOnlyLabels[1]->SetDisplayMode(kDisplayHidden);
        mSharingLabels[0]->SetDisplayMode(kDisplayHidden);
        mSharingLabels[1]->SetDisplayMode(kDisplayHidden);
        mComputerLabels[0]->SetDisplayMode(kDisplayShown);
        mComputerLabels[1]->SetDisplayMode(kDisplayShown);
        mComputerLabels[2]->SetDisplayMode(kDisplayShown);
        mComputerLabels[3]->SetDisplayMode(kDisplayShown);
        mComputerLabels[4]->SetDisplayMode(kDisplayShown);
        mComputerLabels[5]->SetDisplayMode(kDisplayShown);
        mComputerLabels[6]->SetDisplayMode(kDisplayShown);
        mComputerLabels[7]->SetDisplayMode(kDisplayShown);
        mComputerLabels[8]->SetDisplayMode(kDisplayShown);
        count = GetPlayerCount();
        for (i = 0; i <= count; i++)
            mRows[i]->FUN_0056a380(kPlayersPageComputer, i);
        for (i = count + 1; i <= 16; i++)
            mRows[i]->FUN_0056a4db();
        break;

    case kPlayersPagePlayers:
        form->GetEntityGroup(kPlayersGroup)->Enable();
        form->GetEntityGroup(kPlayersDiplomacyGroup)->Disable();
        form->GetEntityGroup(kPlayersTechnologiesGroup)->Disable();
        mResourcesLabel->SetDisplayMode(kDisplayHidden);
        mStartEpochLabel->SetDisplayMode(kDisplayHidden);
        mEndEpochLabel->SetDisplayMode(kDisplayHidden);
        mPlayers->SetDisplayMode(kDisplayHidden);
        for (i = 0; i < 5; i++)
            mResourceLabels[i]->SetDisplayMode(kDisplayHidden);
        mCivilizationLabel->SetDisplayMode(kDisplayShown);
        mPlayerLabel->SetDisplayMode(kDisplayShown);
        mComputerOnlyLabels[0]->SetDisplayMode(kDisplayShown);
        mComputerOnlyLabels[1]->SetDisplayMode(kDisplayShown);
        mSharingLabels[0]->SetDisplayMode(kDisplayShown);
        mSharingLabels[1]->SetDisplayMode(kDisplayShown);
        mComputerLabels[0]->SetDisplayMode(kDisplayHidden);
        mComputerLabels[1]->SetDisplayMode(kDisplayHidden);
        mComputerLabels[2]->SetDisplayMode(kDisplayHidden);
        mComputerLabels[3]->SetDisplayMode(kDisplayHidden);
        mComputerLabels[4]->SetDisplayMode(kDisplayHidden);
        mComputerLabels[5]->SetDisplayMode(kDisplayHidden);
        mComputerLabels[6]->SetDisplayMode(kDisplayHidden);
        mComputerLabels[7]->SetDisplayMode(kDisplayHidden);
        mComputerLabels[8]->SetDisplayMode(kDisplayHidden);
        count = GetPlayerCount();
        for (i = 0; i <= count; i++)
            mRows[i]->FUN_0056a380(kPlayersPagePlayers, i);
        for (i = count + 1; i <= 16; i++)
            mRows[i]->FUN_0056a4db();
        break;

    case kPlayersPageStart:
        form->GetEntityGroup(kPlayersGroup)->Enable();
        form->GetEntityGroup(kPlayersTechnologiesGroup)->Disable();
        form->GetEntityGroup(kPlayersDiplomacyGroup)->Disable();
        mResourcesLabel->SetDisplayMode(kDisplayShown);
        mStartEpochLabel->SetDisplayMode(kDisplayShown);
        mEndEpochLabel->SetDisplayMode(kDisplayShown);
        for (i = 0; i < 5; i++)
            mResourceLabels[i]->SetDisplayMode(kDisplayShown);
        mCivilizationLabel->SetDisplayMode(kDisplayHidden);
        mPlayerLabel->SetDisplayMode(kDisplayHidden);
        mPlayers->SetDisplayMode(kDisplayHidden);
        mComputerOnlyLabels[0]->SetDisplayMode(kDisplayHidden);
        mComputerOnlyLabels[1]->SetDisplayMode(kDisplayHidden);
        mSharingLabels[0]->SetDisplayMode(kDisplayHidden);
        mSharingLabels[1]->SetDisplayMode(kDisplayHidden);
        mComputerLabels[0]->SetDisplayMode(kDisplayHidden);
        mComputerLabels[1]->SetDisplayMode(kDisplayHidden);
        mComputerLabels[2]->SetDisplayMode(kDisplayHidden);
        mComputerLabels[3]->SetDisplayMode(kDisplayHidden);
        mComputerLabels[4]->SetDisplayMode(kDisplayHidden);
        mComputerLabels[5]->SetDisplayMode(kDisplayHidden);
        mComputerLabels[6]->SetDisplayMode(kDisplayHidden);
        mComputerLabels[7]->SetDisplayMode(kDisplayHidden);
        mComputerLabels[8]->SetDisplayMode(kDisplayHidden);
        count = GetPlayerCount();
        for (i = 0; i <= count; i++)
            mRows[i]->FUN_0056a380(kPlayersPageStart, i);
        for (i = count + 1; i <= 16; i++)
            mRows[i]->FUN_0056a4db();
        break;
    }
}

void EESEPlayerScreen::FUN_00566d62()
{
    mAvailable->FUN_00587a5f();
    mUnavailable->FUN_00587a5f();
}

// inline in the original, but it calls it
EEPlayer *EESEPlayerScreen::FUN_005898b3() const
{
    return EEWorld::DAT_00918300.GetPlayer(mPlayers->GetSelection() + 1);
}
