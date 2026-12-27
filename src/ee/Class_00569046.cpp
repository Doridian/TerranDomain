#include "Class_00569046.h"

#include "../lle/FSFileSpec.h"
#include "../lle/FSPath.h"
#include "../lle/GEFont.h"
#include "../lle/GEText.h"
#include "../lle/UICheckBox.h"
#include "../lle/UIComboBox.h"
#include "../lle/UIEditBox.h"
#include "../lle/UIESliderChange.h"
#include "../lle/UIForm.h"
#include "../lle/UILBString.h"
#include "../lle/UISlider.h"
#include "../lle/UITextLabel.h"
#include "../lle/UResourceFile.h"
#include "EECivilizationManager.h"
#include "EEColorTable.h"
#include "EEComputerPlayer.h"
#include "EEPlayer.h"
#include "EESEPlayerControls.h"
#include "EESEPlayerScreen.h"
#include "EETechTree.h"
#include "EEUIBColor.h"
#include "EEUIFScenarioEditor.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "UnitFunctions.h"

#include <set>

#define TEXT_COLOR GEColor(254.0f / 255.0f, 247.0f / 255.0f, 32.0f / 255.0f)

const U32 kEpochStrings = 0x75c1;               // the names of the epochs
const U32 kEpochCount = 14;

Class_00569046::Class_00569046(U32 &id, float y, GEFont *font, U32 &index, U32 player, UIForm *form, bool isWorld)
{
    GE2DPoint location;
    UWideString string;
    UWideString name;
    std::vector<UWideString> epochs;
    GEText *text;
    UIEvent *event;
    U32 i;

    location.SetY(y);
    if (!isWorld) {
        if (player == 1) {
            gResource->GetString(0x5048, name);
        } else {
            gResource->GetString(0x502b, string);
            sprintf(name, "%s %d", (const char *)string, player);
        }
        location.SetX(5.0f);
        mLabel = new UITextLabel(name, font, 0x13d, GERectangle(location, 100, 24), form, kLabelSingleLine, index, 0);
        mLabel->SetAlignment(0);
        mLabel->SetBgOpacity(0.4f);
        text = mLabel->GetGEText();
        text->SetFgColor(TEXT_COLOR);
        text->SetIsTransparent(true);
        form->AddControl(mLabel, kPlayersGroup);
        index++;
    } else {
        mLabel = NULL;
    }

    sprintf(string, "%d", 1000);
    for (i = 0; i < 5; i++) {
        location.SetX(i * 55.0f + 145.0f);
        mResources[i] = new UIEditBox(id, font, 6, true, GERectangle(location, 55, 24), form, index, 2, false, false);
        mResources[i]->SetBgOpacity(0.4f);
        mResources[i]->SetText(string);
        text = mResources[i]->GetGEText();
        text->SetFgColor(TEXT_COLOR);
        text->SetIsTransparent(true);
        form->AddControl(mResources[i], kPlayersGroup);
        id++;
        index++;
    }

    epochs.resize(kEpochCount);
    for (i = 0; i < kEpochCount; i++)
        gResource->GetString(kEpochStrings + i, epochs.begin()[i]);

    location.SetX(620.0f);
    mEndEpoch = new UIComboBox(id, 1, epochs, font, GERectangle(location, 175, 20), 400, form, index, 0, 2);
    mEndEpoch->SetBgOpacity(0.4f);
    mEndEpoch->SetTextBoxBgOpacity(0.4f);
    text = mEndEpoch->GetGEText();
    text->SetFgColor(TEXT_COLOR);
    text->SetIsTransparent(true);
    mEndEpoch->SetListBoxSelectedBgColor(GEColor(0.0f, 0.0f, 1.0f));
    mEndEpoch->SetCurrentSelection(isWorld ? kEpochCount - 1 : 0);
    form->AddControl(mEndEpoch, kPlayersGroup);
    id++;
    index++;

    location.SetX(440.0f);
    mStartEpoch = new UIComboBox(id, 1, epochs, font, GERectangle(location, 175, 20), 400, form, index, 0, 2);
    mStartEpoch->SetBgOpacity(0.4f);
    mStartEpoch->SetTextBoxBgOpacity(0.4f);
    text = mStartEpoch->GetGEText();
    text->SetFgColor(TEXT_COLOR);
    text->SetIsTransparent(true);
    mStartEpoch->SetListBoxSelectedBgColor(GEColor(0.0f, 0.0f, 1.0f));
    mStartEpoch->SetCurrentSelection(0);
    event = new EESEEChangeStartEpoch(mEndEpoch);
    mStartEpoch->SetTriggerEvent(kTriggerSelectionChanged, event);
    event->Dereference();
    form->AddControl(mStartEpoch, kPlayersGroup);
    id++;
    index++;

    location.SetX(325.0f);
    mCivilization = new UIComboBox(id, 1, std::vector<UWideString>(), font, GERectangle(location, 175, 20), 400, form, index, 0, 2);
    mCivilization->SetBgOpacity(0.4f);
    mCivilization->SetTextBoxBgOpacity(0.4f);
    text = mCivilization->GetGEText();
    text->SetFgColor(TEXT_COLOR);
    text->SetIsTransparent(true);
    mCivilization->SetListBoxSelectedBgColor(GEColor(0.0f, 0.0f, 1.0f));
    form->AddControl(mCivilization, kPlayersGroup);
    id++;
    index++;

    if (!isWorld) {
        location.SetX(145.0f);
        mName = new UIEditBox(id, font, 50, false, GERectangle(location, 175, 20), form, index, 2, false, false);
        text = mName->GetGEText();
        text->SetFgColor(TEXT_COLOR);
        text->SetIsTransparent(true);
        mName->SetBgOpacity(0.5f);
        form->AddControl(mName, kPlayersGroup);
        id++;
        index++;

        location.SetX(110.0f);
        mColor = new EEUIBColor(player, id, location, form, index);
        form->AddControl(mColor, kPlayersGroup);
        id++;
        index++;

        location.SetX(519.0f);
        mComputerOnly = new UICheckBox(id, UWideString(""), font, GERectangle(location, 20, 20), form, index, 0, false);
        form->AddControl(mComputerOnly, kPlayersGroup);
        id++;
        index++;

        location.SetX(574.0f);
        mSharesSight = new UICheckBox(id, UWideString(""), font, GERectangle(location, 20, 20), form, index, 0, false);
        form->AddControl(mSharesSight, kPlayersGroup);
        id++;
        index++;
    } else {
        mName = NULL;
        mColor = NULL;
        mComputerOnly = NULL;
        mSharesSight = NULL;
    }

    location.SetX(182.0f);
    mPlays = new UICheckBox(id, UWideString(""), font, GERectangle(location, 20, 20), form, index, 0, false);
    form->AddControl(mPlays, kPlayersGroup);
    id++;
    index++;

    location.SetX(232.0f);
    mPaysOnePercent = new UICheckBox(id, UWideString(""), font, GERectangle(location, 20, 20), form, index, 0, false);
    form->AddControl(mPaysOnePercent, kPlayersGroup);
    id++;
    index++;

    location.SetX(282.0f);
    mAttacks = new UICheckBox(id, UWideString(""), font, GERectangle(location, 20, 20), form, index, 0, false);
    form->AddControl(mAttacks, kPlayersGroup);
    id++;
    index++;

    location.SetX(332.0f);
    mDefends = new UICheckBox(id, UWideString(""), font, GERectangle(location, 20, 20), form, index, 0, false);
    form->AddControl(mDefends, kPlayersGroup);
    id++;
    index++;

    location.SetX(382.0f);
    mBuildsAndRepairs = new UICheckBox(id, UWideString(""), font, GERectangle(location, 20, 20), form, index, 0, false);
    form->AddControl(mBuildsAndRepairs, kPlayersGroup);
    id++;
    index++;

    location.SetX(432.0f);
    mExplores = new UICheckBox(id, UWideString(""), font, GERectangle(location, 20, 20), form, index, 0, false);
    form->AddControl(mExplores, kPlayersGroup);
    id++;
    index++;

    location.SetX(482.0f);
    mIgnoresHumansLevel = new UICheckBox(id, UWideString(""), font, GERectangle(location, 20, 20), form, index, 0, false);
    form->AddControl(mIgnoresHumansLevel, kPlayersGroup);
    id++;
    index++;

    location.SetX(532.0f);
    mGathers = new UICheckBox(id, UWideString(""), font, GERectangle(location, 20, 20), form, index, 0, false);
    form->AddControl(mGathers, kPlayersGroup);
    id++;
    index++;

    location.SetX(570.0f);
    mCitizenShare = new UISlider(id, GERectangle(location, 116, 20), kSliderHorizontal, form, index, 2);
    mCitizenShare->SetPageSize(1);
    mCitizenShare->SetRange(0, 100);
    mCitizenShare->SetCurrentRangeValue(0);
    form->AddControl(mCitizenShare, kPlayersGroup);
    id++;
    index++;

    location.SetX(mCitizenShare->GetRectangle().GetRight() + 5.0f);
    mCitizenShareLabel = new UITextLabel(UWideString("0"), font, id, GERectangle(location, 50, font->GetHeight()), form,
        kLabelSingleLine, index, 0);
    mCitizenShareLabel->SetBgOpacity(0.5f);
    text = mCitizenShareLabel->GetGEText();
    text->SetFgColor(TEXT_COLOR);
    text->SetIsTransparent(true);
    form->AddControl(mCitizenShareLabel, kPlayersGroup);
    id++;
    index++;
    event = new UIESliderChange(mCitizenShareLabel, 1.0f, 0);
    mCitizenShare->SetTriggerEvent(kTriggerRangeChanged, event);
    event->Dereference();
    mCitizenShareLabel->SetText(0);
}

Class_00569046::~Class_00569046()
{
    delete mLabel;
    delete mStartEpoch;
    delete mEndEpoch;
    delete mName;
    delete mColor;
    delete mCivilization;
    delete mComputerOnly;
    delete mSharesSight;
    for (U32 i = 0; i < 5; i++)
        delete mResources[i];
    delete mPlays;
    delete mPaysOnePercent;
    delete mAttacks;
    delete mDefends;
    delete mBuildsAndRepairs;
    delete mExplores;
    delete mIgnoresHumansLevel;
    delete mGathers;
    delete mCitizenShare;
    delete mCitizenShareLabel;
}

void Class_00569046::FUN_0056a144(const Class_00569046 *other)
{
    S32 selection;
    S32 end;

    if (other->mColor != NULL && mColor != NULL && mColor->GetDisplayMode() == kDisplayShown)
        mColor->FUN_0063e222(other->mColor->GetColor());
    S32 start = mStartEpoch->GetSelection();
    selection = other->mStartEpoch->GetSelection();
    if (selection != -1 && mStartEpoch->GetDisplayMode() == kDisplayShown)
        mStartEpoch->SetCurrentSelection(selection);
    end = other->mEndEpoch->GetSelection();
    if (end != -1 && mEndEpoch->GetDisplayMode() == kDisplayShown)
        mEndEpoch->SetCurrentSelection(end - start + selection);
    selection = other->mCivilization->GetSelection();
    if (selection != -1 && mCivilization->GetDisplayMode() == kDisplayShown)
        mCivilization->SetCurrentSelection(selection);
    if (other->mName != NULL && mName != NULL)
        mName->SetText(UWideString(other->mName->GetText(0)));
    if (other->mComputerOnly != NULL && mComputerOnly != NULL && mComputerOnly->GetDisplayMode() == kDisplayShown)
        mComputerOnly->SetChecked(other->mComputerOnly->GetIsChecked());
    if (other->mSharesSight != NULL && mSharesSight != NULL && mSharesSight->GetDisplayMode() == kDisplayShown)
        mSharesSight->SetChecked(other->mSharesSight->GetIsChecked());
    for (U32 i = 0; i < 5; i++) {
        if (mResources[i]->GetDisplayMode() == kDisplayShown)
            mResources[i]->SetText(UWideString(other->mResources[i]->GetText(0)));
    }
    if (mPlays->GetDisplayMode() == kDisplayShown)
        mPlays->SetChecked(other->mPlays->GetIsChecked());
    if (mPaysOnePercent->GetDisplayMode() == kDisplayShown)
        mPaysOnePercent->SetChecked(other->mPaysOnePercent->GetIsChecked());
    if (mAttacks->GetDisplayMode() == kDisplayShown)
        mAttacks->SetChecked(other->mAttacks->GetIsChecked());
    if (mDefends->GetDisplayMode() == kDisplayShown)
        mDefends->SetChecked(other->mDefends->GetIsChecked());
    if (mBuildsAndRepairs->GetDisplayMode() == kDisplayShown)
        mBuildsAndRepairs->SetChecked(other->mBuildsAndRepairs->GetIsChecked());
    if (mExplores->GetDisplayMode() == kDisplayShown)
        mExplores->SetChecked(other->mExplores->GetIsChecked());
    if (mIgnoresHumansLevel->GetDisplayMode() == kDisplayShown)
        mIgnoresHumansLevel->SetChecked(other->mIgnoresHumansLevel->GetIsChecked());
    if (mGathers->GetDisplayMode() == kDisplayShown)
        mGathers->SetChecked(other->mGathers->GetIsChecked());
    if (mCitizenShare->GetDisplayMode() == kDisplayShown)
        mCitizenShare->SetCurrentRangeValue(other->mCitizenShare->GetCurrentRangeValue());
}

void Class_00569046::FUN_0056a380(U32 page, U32 player)
{
    EEPlayer *shown;
    U32 i;

    if (player > 0)
        shown = EEWorld::DAT_00918300.GetPlayer(player);
    else
        shown = NULL;
    FUN_0056a4db();
    switch (page) {
    case kPlayersPageStart:
        if (mLabel != NULL)
            mLabel->SetDisplayMode(kDisplayShown);
        mStartEpoch->SetDisplayMode(kDisplayShown);
        mEndEpoch->SetDisplayMode(kDisplayShown);
        if (mColor != NULL)
            mColor->SetDisplayMode(kDisplayShown);
        for (i = 0; i < 5; i++)
            mResources[i]->SetDisplayMode(kDisplayShown);
        break;

    case kPlayersPagePlayers:
        if (mLabel != NULL)
            mLabel->SetDisplayMode(kDisplayShown);
        if (mColor != NULL)
            mColor->SetDisplayMode(kDisplayShown);
        mCivilization->SetDisplayMode(kDisplayShown);
        if (mName != NULL)
            mName->SetDisplayMode(kDisplayShown);
        if (shown != NULL) {
            mSharesSight->SetDisplayMode(kDisplayShown);
            if (shown->mComputerPlayer != NULL)
                mComputerOnly->SetDisplayMode(kDisplayShown);
        }
        break;

    case kPlayersPageComputer:
        if (mLabel != NULL)
            mLabel->SetDisplayMode(kDisplayShown);
        if (mColor != NULL)
            mColor->SetDisplayMode(kDisplayShown);
        if (shown == NULL || shown->mComputerPlayer != NULL) {
            mPlays->SetDisplayMode(kDisplayShown);
            mPaysOnePercent->SetDisplayMode(kDisplayShown);
            mAttacks->SetDisplayMode(kDisplayShown);
            mDefends->SetDisplayMode(kDisplayShown);
            mBuildsAndRepairs->SetDisplayMode(kDisplayShown);
            mExplores->SetDisplayMode(kDisplayShown);
            mIgnoresHumansLevel->SetDisplayMode(kDisplayShown);
            mGathers->SetDisplayMode(kDisplayShown);
            mCitizenShare->SetDisplayMode(kDisplayShown);
            mCitizenShareLabel->SetDisplayMode(kDisplayShown);
        }
        break;
    }
}

void Class_00569046::FUN_0056a4db()
{
    if (mLabel != NULL)
        mLabel->SetDisplayMode(kDisplayHidden);
    mStartEpoch->SetDisplayMode(kDisplayHidden);
    mEndEpoch->SetDisplayMode(kDisplayHidden);
    if (mColor != NULL)
        mColor->SetDisplayMode(kDisplayHidden);
    mCivilization->SetDisplayMode(kDisplayHidden);
    if (mName != NULL)
        mName->SetDisplayMode(kDisplayHidden);
    if (mComputerOnly != NULL)
        mComputerOnly->SetDisplayMode(kDisplayHidden);
    if (mSharesSight != NULL)
        mSharesSight->SetDisplayMode(kDisplayHidden);
    for (U32 i = 0; i < 5; i++)
        mResources[i]->SetDisplayMode(kDisplayHidden);
    mPlays->SetDisplayMode(kDisplayHidden);
    mPaysOnePercent->SetDisplayMode(kDisplayHidden);
    mAttacks->SetDisplayMode(kDisplayHidden);
    mDefends->SetDisplayMode(kDisplayHidden);
    mBuildsAndRepairs->SetDisplayMode(kDisplayHidden);
    mExplores->SetDisplayMode(kDisplayHidden);
    mIgnoresHumansLevel->SetDisplayMode(kDisplayHidden);
    mGathers->SetDisplayMode(kDisplayHidden);
    mCitizenShare->SetDisplayMode(kDisplayHidden);
    mCitizenShareLabel->SetDisplayMode(kDisplayHidden);
}

void Class_00569046::FUN_0056a5b1(U32 player)
{
    S32 start = mStartEpoch->GetSelection();
    S32 end = mEndEpoch->GetSelection();
    EETechTree *techTree = EEWorld::DAT_00918300.GetPlayer(player)->mTechTree;

    if (start != techTree->GetCurrentEpoch())
        mStartEpoch->GetForm()->GetManager()->GetScenarioEditor()->GetPlayerScreen()->FUN_00566417(player, true);
    techTree->FUN_005bc8f6(start, start + end);
}

void Class_00569046::FUN_0056a60b(U32 player)
{
    std::set<UString> files;
    std::set<UString>::iterator file = NULL;
    FSFileSpec spec;
    EEPlayerOptions options;
    UWideString string;
    std::vector<UWideString> epochs;
    EEPlayer *shown = EEWorld::DAT_00918300.GetPlayer(player);
    UWideString text;
    U32 i;

    mCivilization->DeleteAllEntries();
    gResource->GetString(0x32c9, string);
    mCivilization->AppendLine(string);
    for (i = 0; i < DAT_00913bd8.GetCount(); i++) {
        DbPremadeCivRow row = DAT_00913bd8.mCivilizations[i];

        gResource->GetString(row.nameString, string);
        mCivilization->AppendLine(string);
    }
    DAT_00919790->ListFiles("*" + DAT_00919e50, files);
    for (file = files.begin(); file != files.end(); ++file)
        mCivilization->AppendLine(UWideString((*file).GetIndexedSubstring(0, (*file).GetLength() - 5)));
    mCivilization->SetCurrentSelection(0);
    if (player > 0) {
        for (i = 0; i < 5; i++) {
            sprintf(text, "%d", shown->mResources[i + 2]);
            mResources[i]->SetText(text);
        }
        options = EEWorld::DAT_00918300.mOptions.mPlayers[player - 1];
        mColor->FUN_0063e222(options.mColor);
        mComputerOnly->SetChecked(options.mField_36);
        mSharesSight->SetChecked(shown->mUnknownb3f);
        mStartEpoch->SetCurrentSelection(shown->mTechTree->GetCurrentEpoch());
        for (i = shown->mTechTree->GetCurrentEpoch(); i < kEpochCount; i++) {
            gResource->GetString(kEpochStrings + i, text);
            epochs.push_back(text);
        }
        mEndEpoch->DeleteAllEntries();
        mEndEpoch->AppendStringArray(epochs);
        mEndEpoch->SetCurrentSelection(shown->mTechTree->GetCurrentEpoch() <= shown->mTechTree->GetEndEpoch()
            ? shown->mTechTree->GetEndEpoch() - shown->mTechTree->GetCurrentEpoch() : 0);
        mName->SetText(shown->mName);
        if (shown->mUnknown7ac.GetLength() > 0) {
            for (i = 0; i < DAT_00913bd8.GetCount(); i++) {
                DbPremadeCivRow row = DAT_00913bd8.mCivilizations.begin()[i];

                if (UString(row.name) == shown->mUnknown7ac)
                    break;
            }
            if (i != DAT_00913bd8.GetCount()) {
                mCivilization->SetCurrentSelection(i + 1);
            } else {
                for (; i < mCivilization->GetListBox()->GetLineCount(); i++) {
                    string = *mCivilization->GetListBox()->GetLines().begin()[i];
                    if (string == (const char *)shown->mUnknown7ac)
                        break;
                }
                if (i < mCivilization->GetListBox()->GetLineCount()) {
                    mCivilization->SetCurrentSelection(i);
                } else {
                    mCivilization->SetCurrentSelection(0);
                    gResource->GetString(0x7700, string);
                    mCivilization->GetTextLabel()->SetText(string, true);
                }
            }
        } else {
            mCivilization->SetCurrentSelection(0);
        }
        if (shown->mComputerPlayer != NULL) {
            mPlays->SetChecked(shown->mComputerPlayer->mUnknownef9);
            mPaysOnePercent->SetChecked(shown->mComputerPlayer->mPaysOnePercent);
            mAttacks->SetChecked(shown->mComputerPlayer->mAttacks);
            mDefends->SetChecked(shown->mComputerPlayer->mDefends);
            mBuildsAndRepairs->SetChecked(shown->mComputerPlayer->mBuildsAndRepairs);
            mExplores->SetChecked(shown->mComputerPlayer->mExplores);
            mIgnoresHumansLevel->SetChecked(shown->mComputerPlayer->mIgnoresHumansLevel);
            mGathers->SetChecked(shown->mComputerPlayer->mGathers);
            mCitizenShare->SetCurrentRangeValue((S32)(shown->mComputerPlayer->GetCitizenShare() * 100.0f + 0.0001f));
            mCitizenShareLabel->SetText(mCitizenShare->GetCurrentRangeValue());
        }
    }
}

void Class_00569046::FUN_0056ab3f(U32 player)
{
    EEPlayerOptions options;
    UString civilization;
    UWideString none;
    EEPlayer *shown = EEWorld::DAT_00918300.GetPlayer(player);
    bool isChanged = false;

    for (U32 i = 0; i < 5; i++)
        shown->mResources[i + 2] = mResources[i]->GetTextAsInt(0);
    if (shown->GetColor() != FUN_00526b85(mColor->GetColor()))
        mColor->GetForm()->GetManager()->GetScenarioEditor()->GetPlayerScreen()->SetHasNewColor();
    shown->FUN_00526b3a(FUN_00526b85(mColor->GetColor()));
    if (player > 0)
        options = EEWorld::DAT_00918300.mOptions.mPlayers[player - 1];
    options.mColor = mColor->GetColor();
    options.mField_36 = mComputerOnly->GetIsChecked();
    if (player > 0)
        EEWorld::DAT_00918300.mOptions.mPlayers[player - 1] = options;
    shown->mName = UWideString(mName->GetLine(0));
    shown->FUN_0055bbed(mSharesSight->GetIsChecked(), EEWorld::DAT_00918300.mMap);

    U32 selection = mCivilization->GetSelection();

    gResource->GetString(0x7700, none);
    if (selection > 0 && selection <= DAT_00913bd8.mCivilizations.size()) {
        DbPremadeCivRow row = DAT_00913bd8.mCivilizations[selection - 1];

        civilization = row.name;
    } else {
        civilization = UString(mCivilization->GetListBox()->GetLines()[selection]);
    }
    if (selection == 0) {
        if (shown->mUnknown7ac.GetLength() > 0 && mCivilization->GetTextLabel()->GetLines()[0] != none) {
            shown->mUnknown468.mUnknown0.clear();
            shown->mUnknown468.mUnknown34 = shown->mUnknown468.mUnknown38;
            isChanged = true;
            shown->mUnknown7ac = UString("");
        }
    } else if (civilization != shown->mUnknown7ac) {
        shown->mUnknown7ac = civilization;
        FUN_00668465(shown->mUnknown7ac, shown);
        isChanged = true;
    }
    if (shown->mComputerPlayer != NULL) {
        shown->mComputerPlayer->FUN_0043f3e7(mPlays->GetIsChecked());
        shown->mComputerPlayer->mPaysOnePercent = mPaysOnePercent->GetIsChecked();
        shown->mComputerPlayer->mAttacks = mAttacks->GetIsChecked();
        shown->mComputerPlayer->mDefends = mDefends->GetIsChecked();
        shown->mComputerPlayer->mBuildsAndRepairs = mBuildsAndRepairs->GetIsChecked();
        shown->mComputerPlayer->mExplores = mExplores->GetIsChecked();
        shown->mComputerPlayer->mIgnoresHumansLevel = mIgnoresHumansLevel->GetIsChecked();
        shown->mComputerPlayer->mGathers = mGathers->GetIsChecked();
        shown->mComputerPlayer->FUN_0043f42e(mCitizenShare->GetCurrentRangeValue() * 0.01f);
    }
    if (isChanged == true)
        mGathers->GetForm()->GetManager()->GetScenarioEditor()->GetPlayerScreen()->FUN_00566417(shown->mNumber, false);
}
