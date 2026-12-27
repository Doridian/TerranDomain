#define UILISTBOX_COUNT_IMPORTED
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
#include "../lle/UIManager.h"
#include "../lle/UISlider.h"
#include "../lle/UITextLabel.h"
#include "../lle/UResourceFile.h"
#include "CivilizationBuilder.h"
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

#define SPEND4(items) (items).size(), (items).size(), (items).size(), (items).size()
#define SPEND16(items) SPEND4(items), SPEND4(items), SPEND4(items), SPEND4(items)
#define TEXT_COLOR GEColor(254.0f / 255.0f, 247.0f / 255.0f, 32.0f / 255.0f)

const U32 kEpochStrings = 0x75c1;               // the names of the epochs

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
        if (player != 1) {
            gResource->GetString(0x502b, string);
            sprintf(name, "%s %d", (const char *)string, player);
        } else {
            gResource->GetString(0x5048, name);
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
        id++;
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
        index++;
        id++;
    }

    epochs.resize(kEpochCount);
    for (i = 0; i < kEpochCount; i++) {
        SPEND16(epochs), SPEND16(epochs), SPEND16(epochs);
        gResource->GetString(kEpochStrings + i, epochs[i]);
    }

    location.SetX(620.0f);
    mEndEpoch = new UIComboBox(id, 1, epochs, font, GERectangle(location, 175, 20), 400, form, index, 0, 2);
    mEndEpoch->SetBgOpacity(0.4f);
    mEndEpoch->SetTextBoxBgOpacity(0.4f);
    text = mEndEpoch->GetGEText();
    text->SetFgColor(TEXT_COLOR);
    text->SetIsTransparent(true);
    mEndEpoch->SetListBoxSelectedBgColor(GEColor(0.0f, 0.0f, 1.0f));
    mEndEpoch->SetCurrentSelection(isWorld == true ? kEpochCount - 1 : 0);
    form->AddControl(mEndEpoch, kPlayersGroup);
    index++;
    id++;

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
    index++;
    id++;

    location.SetX(325.0f);
    mCivilization = new UIComboBox(id, 1, std::vector<UWideString>(), font, GERectangle(location, 175, 20), 400, form, index, 0, 2);
    mCivilization->SetBgOpacity(0.4f);
    mCivilization->SetTextBoxBgOpacity(0.4f);
    text = mCivilization->GetGEText();
    text->SetFgColor(TEXT_COLOR);
    text->SetIsTransparent(true);
    mCivilization->SetListBoxSelectedBgColor(GEColor(0.0f, 0.0f, 1.0f));
    form->AddControl(mCivilization, kPlayersGroup);
    index++;
    id++;

    if (!isWorld) {
        location.SetX(145.0f);
        mName = new UIEditBox(id, font, 50, false, GERectangle(location, 175, 20), form, index, 2, false, false);
        text = mName->GetGEText();
        text->SetFgColor(TEXT_COLOR);
        text->SetIsTransparent(true);
        mName->SetBgOpacity(0.5f);
        form->AddControl(mName, kPlayersGroup);
        index++;
        id++;

        location.SetX(110.0f);
        mColor = new EEUIBColor(player, id, location, form, index);
        form->AddControl(mColor, kPlayersGroup);
        index++;
        id++;

        location.SetX(519.0f);
        mComputerOnly = new UICheckBox(id, UWideString(""), font, GERectangle(location, 20, 20), form, index, 0, false);
        form->AddControl(mComputerOnly, kPlayersGroup);
        index++;
        id++;

        location.SetX(574.0f);
        mSharesSight = new UICheckBox(id, UWideString(""), font, GERectangle(location, 20, 20), form, index, 0, false);
        form->AddControl(mSharesSight, kPlayersGroup);
        index++;
        id++;
    } else {
        mName = NULL;
        mColor = NULL;
        mComputerOnly = NULL;
        mSharesSight = NULL;
    }

    location.SetX(182.0f);
    mPlays = new UICheckBox(id, UWideString(""), font, GERectangle(location, 20, 20), form, index, 0, false);
    form->AddControl(mPlays, kPlayersGroup);
    index++;
    id++;

    location.SetX(232.0f);
    mPaysOnePercent = new UICheckBox(id, UWideString(""), font, GERectangle(location, 20, 20), form, index, 0, false);
    form->AddControl(mPaysOnePercent, kPlayersGroup);
    index++;
    id++;

    location.SetX(282.0f);
    mAttacks = new UICheckBox(id, UWideString(""), font, GERectangle(location, 20, 20), form, index, 0, false);
    form->AddControl(mAttacks, kPlayersGroup);
    index++;
    id++;

    location.SetX(332.0f);
    mDefends = new UICheckBox(id, UWideString(""), font, GERectangle(location, 20, 20), form, index, 0, false);
    form->AddControl(mDefends, kPlayersGroup);
    index++;
    id++;

    location.SetX(382.0f);
    mBuildsAndRepairs = new UICheckBox(id, UWideString(""), font, GERectangle(location, 20, 20), form, index, 0, false);
    form->AddControl(mBuildsAndRepairs, kPlayersGroup);
    index++;
    id++;

    location.SetX(432.0f);
    mExplores = new UICheckBox(id, UWideString(""), font, GERectangle(location, 20, 20), form, index, 0, false);
    form->AddControl(mExplores, kPlayersGroup);
    index++;
    id++;

    location.SetX(482.0f);
    mIgnoresHumansLevel = new UICheckBox(id, UWideString(""), font, GERectangle(location, 20, 20), form, index, 0, false);
    form->AddControl(mIgnoresHumansLevel, kPlayersGroup);
    index++;
    id++;

    location.SetX(532.0f);
    mGathers = new UICheckBox(id, UWideString(""), font, GERectangle(location, 20, 20), form, index, 0, false);
    form->AddControl(mGathers, kPlayersGroup);
    index++;
    id++;

    location.SetX(570.0f);
    mCitizenShare = new UISlider(id, GERectangle(location, 116, 20), kSliderHorizontal, form, index, 2);
    mCitizenShare->SetRange(0, 100);
    mCitizenShare->SetPageSize(1);
    form->AddControl(mCitizenShare, kPlayersGroup);
    index++;
    id++;

    location.SetX(mCitizenShare->GetRectangle().GetRight() + 5.0f);
    mCitizenShareLabel = new UITextLabel(UWideString(""), font, id, GERectangle(location, 50, 20), form,
        kLabelSingleLine, index, 0);
    text = mCitizenShareLabel->GetGEText();
    text->SetFgColor(TEXT_COLOR);
    text->SetIsTransparent(true);
    mCitizenShareLabel->SetBgOpacity(0.5f);
    form->AddControl(mCitizenShareLabel, kPlayersGroup);
    index++;
    id++;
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
    if (other->mColor != NULL && mColor != NULL && mColor->GetDisplayMode() == kDisplayShown)
        mColor->FUN_0063e222(other->mColor->GetColor());
    U32 start;
    U32 selection;
    U32 end;

    mStartEpoch->GetCurrentSelection(start);
    if (other->mStartEpoch->GetCurrentSelection(selection) == 0 && mStartEpoch->GetDisplayMode() == kDisplayShown)
        mStartEpoch->SetCurrentSelection(selection);
    if (other->mEndEpoch->GetCurrentSelection(end) == 0 && mEndEpoch->GetDisplayMode() == kDisplayShown)
        mEndEpoch->SetCurrentSelection(end - start + selection);
    if (other->mCivilization->GetCurrentSelection(end) == 0 && mCivilization->GetDisplayMode() == kDisplayShown)
        mCivilization->SetCurrentSelection(end);
    if (other->mName != NULL && mName != NULL) {
        UWideString text(other->mName->GetText(0));

        mName->SetText(text);
    }
    if (other->mComputerOnly != NULL && mComputerOnly != NULL && mComputerOnly->GetDisplayMode() == kDisplayShown)
        mComputerOnly->SetChecked(other->mComputerOnly->GetIsChecked());
    if (other->mSharesSight != NULL && mSharesSight != NULL && mSharesSight->GetDisplayMode() == kDisplayShown)
        mSharesSight->SetChecked(other->mSharesSight->GetIsChecked());
    for (U32 i = 0; i < 5; i++) {
        if (mResources[i]->GetDisplayMode() == kDisplayShown) {
            UWideString text(other->mResources[i]->GetText(0));

            mResources[i]->SetText(text);
        }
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
    EEPlayer *shown = EEWorld::DAT_00918300.GetPlayer(player);
    S32 start = mStartEpoch->GetSelection();
    S32 end = mEndEpoch->GetSelection() + start;

    if (start != shown->mTechTree->GetCurrentEpoch())
        ((EEUIFScenarioEditor *)mColor->GetForm())->FUN_00589864()->FUN_00566417(player, true);
    shown->mTechTree->FUN_005bc8f6(start, end);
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

    SPEND16(epochs), SPEND16(epochs), SPEND16(epochs), SPEND16(epochs), SPEND16(epochs), SPEND4(epochs), SPEND4(epochs), SPEND4(epochs);
    mCivilization->DeleteAllEntries();
    gResource->GetString(0x32c9, string);
    mCivilization->AppendLine(string);
    for (i = 0; i < DAT_00913bd8.FUN_0056b36e(); i++) {
        DbPremadeCivRow row = DAT_00913bd8.GetCivilization(i);

        gResource->GetString(row.nameString, string);
        mCivilization->AppendLine(string);
    }
    DAT_00919790->ListFiles(UString("*") + DAT_00919e50, files);
    for (file = files.begin(); file != files.end(); ++file)
        mCivilization->AppendLine(UWideString((*file).GetIndexedSubstring(0, (*file).GetLength() - 5)));
    mCivilization->SetCurrentSelection(0);
    if (player > 0) {
        for (i = 0; i < 5; i++) {
            sprintf(text, "%u", shown->mResources[i + 2]);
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
        if (shown->mTechTree->GetCurrentEpoch() <= shown->mTechTree->GetEndEpoch())
            mEndEpoch->SetCurrentSelection(shown->mTechTree->GetEndEpoch() - shown->mTechTree->GetCurrentEpoch());
        else
            mEndEpoch->SetCurrentSelection(0);
        mName->SetText(shown->mName);
        if (shown->mUnknown7ac.GetLength() > 0) {
            SPEND16(epochs);
            for (i = 0; i < DAT_00913bd8.FUN_0056b36e(); i++) {
                DbPremadeCivRow row = DAT_00913bd8.mCivilizations[i];

                if (UString(row.name) == shown->mUnknown7ac)
                    break;
            }
            if (i != DAT_00913bd8.FUN_0056b36e()) {
                mCivilization->SetCurrentSelection(i + 1);
            } else {
                for (;; i++) {
                    if (i < mCivilization->GetListBox()->GetLineCount()) {
                        string = mCivilization->GetListBox()->GetDataArray().begin()[i];
                        if (string == (const char *)shown->mUnknown7ac) {
                            mCivilization->SetCurrentSelection(i);
                            break;
                        }
                    } else {
                        mCivilization->SetCurrentSelection(0);
                        gResource->GetString(0x7700, string);
                        const_cast<UITextLabel *>(mCivilization->GetTextLabel())->SetText(string);
                        break;
                    }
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

    SPEND16(DAT_00913bd8.mCivilizations), SPEND4(DAT_00913bd8.mCivilizations), SPEND4(DAT_00913bd8.mCivilizations);

    for (U32 i = 0; i < 5; i++)
        shown->mResources[i + 2] = mResources[i]->GetTextAsInt(0);
    if (shown->mColor != EEColorTable::FUN_00526b85(mColor->GetColor()))
        ((EEUIFScenarioEditor *)mColor->GetForm())->GetPlayerScreen()->SetHasNewColor();
    shown->FUN_00526b3a(EEColorTable::FUN_00526b85(mColor->GetColor()));
    if (player > 0)
        options = EEWorld::DAT_00918300.mOptions.mPlayers[player - 1];
    options.mColor = mColor->GetColor();
    options.mField_36 = mComputerOnly->GetIsChecked();
    if (player > 0)
        EEWorld::DAT_00918300.mOptions.mPlayers[player - 1] = options;
    {
        UWideString text(mName->GetLine(0));

        shown->mName = text;
    }
    shown->FUN_0055bbed(mSharesSight->GetIsChecked(), EEWorld::DAT_00918300.mMap);

    SPEND16(DAT_00913bd8.mCivilizations), SPEND16(DAT_00913bd8.mCivilizations), SPEND16(DAT_00913bd8.mCivilizations);
    U32 selection = mCivilization->GetSelection();

    gResource->GetString(0x7700, none);
    if (selection > 0 && selection <= DAT_00913bd8.GetCount()) {
        DbPremadeCivRow row = DAT_00913bd8.GetCivilization(selection - 1);

        civilization = row.name;
    } else {
        civilization = UString(mCivilization->GetListBox()->GetData(selection));
    }
    if (selection == 0) {
        if (shown->mUnknown7ac.GetLength() > 0 && mCivilization->GetTextLabel()->GetText(0) != none) {
            Class_0052198c &bonuses = shown->mUnknown468;

            bonuses.mBonuses.clear();
            bonuses.mPoints = bonuses.mAllPoints;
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
        ((EEUIFScenarioEditor *)mGathers->GetForm())->FUN_00589864()->FUN_00566417(shown->GetPlayerNumber(), false);
}

// inline in the original, but it calls it
U32 EECivilizationManager::FUN_0056b36e() const
{
    return mCivilizations.size();
}
