#include "EESEPlayerControls.h"

#include "../lle/GEBitmap.h"
#include "../lle/GEFont.h"
#include "../lle/GESurface.h"
#include "../lle/GEText.h"
#include "../lle/GETexture.h"
#include "../lle/GETextureCoordinate.h"
#include "../lle/UIForm.h"
#include "../lle/UILBString.h"
#include "../lle/UIManager.h"
#include "../lle/UResourceFile.h"
#include "EESEATechTree.h"
#include "EESEPlayerScreen.h"
#include "EESEUITechListBox.h"
#include "EETechTree.h"
#include "EEUIFScenarioEditor.h"
#include "EEUIManager.h"
#include "EEUserInterface.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

TMPoll EESEBSelect::DAT_00919dd0(500, kTimeMilliseconds, false);
TMPoll EESEBSelect::DAT_00919da8(200, kTimeMilliseconds, false);
GEBitmap *EESEUIBDiplomacy::DAT_00919e38[2];
GEBitmap *EESEUIBDiplomacy::DAT_00919e40[2];
GEBitmap *EESEUIBDiplomacy::DAT_00919e48[2];

S32 EESEEDisplayEpoch::ProcessEvent(UIForm *form, UIEntity *entity)
{
    ((EEUIFScenarioEditor *)form)->FUN_00589864()->FUN_00566d62();
    return 0;
}

EESEPSSetPlayers::EESEPSSetPlayers(const GE2DPoint &location, GEFont *font, UIForm *form, U32 index)
    : UIButton(kPlayersSetAll, NULL, NULL, NULL, GERectangle(location, 100, 25), form, index, 3)
{
    UWideString text;

    gResource->GetString(0x502a, text);
    SetText(text, font);
    GEText *label = GetGEText();
    label->SetFgColor(GEColor(1.0f, 1.0f, 1.0f));
    label->SetIsTransparent(true);
}

void EESEPSSetPlayers::ButtonUp()
{
    ((EEUIFScenarioEditor *)mForm)->FUN_00589864()->FUN_00566571();
    UIButton::ButtonUp();
}

EESEBSelect::EESEBSelect(U32 id, const GE2DPoint &location, UIForm *form, GEFont *font, U32 index)
    : UIButton(id, NULL, NULL, NULL, GERectangle(location, 40, 25), form, index, 3)
{
    UWideString text;

    switch (id) {
    case kPlayersToUnavailable:
        text = ">";
        break;
    case kPlayersToAvailable:
        text = "<";
        break;
    case kPlayersAllToUnavailable:
        text = ">>";
        break;
    case kPlayersAllToAvailable:
        text = "<<";
        break;
    }
    SetText(text, font);
    GEText *label = GetGEText();
    label->SetIsTransparent(true);
    label->SetFgColor(GEColor(1.0f, 1.0f, 1.0f));
}

void EESEBSelect::ButtonDown()
{
    if (mID >= kPlayersToUnavailable && mID <= kPlayersToAvailable) {
        if (DAT_00919dd0.GetIsRunning()) {
            if (DAT_00919dd0.Poll() > 0) {
                FUN_00563603();
                DAT_00919da8.Start();
                DAT_00919dd0.Stop();
            }
        } else if (DAT_00919da8.GetIsRunning()) {
            if (DAT_00919da8.Poll() > 0)
                FUN_00563603();
        } else {
            FUN_00563603();
            DAT_00919dd0.Start();
        }
    }
    UIButton::ButtonDown();
}

void EESEBSelect::ButtonUp()
{
    if (mID >= kPlayersAllToUnavailable && mID <= kPlayersAllToAvailable)
        FUN_00563603();
    DAT_00919da8.Stop();
    UIButton::ButtonUp();
}

void EESEBSelect::FUN_00563603()
{
    U32 first = 0;
    U32 last;
    UILBString *list;
    bool isAvailable;

    switch (mID) {
    case kPlayersToUnavailable:
        list = (UILBString *)mForm->GetControlById(kTechnologiesAvailable);
        if (list->GetCurrentSelection(first) != 0)
            return;
        last = first;
        isAvailable = true;
        break;
    case kPlayersToAvailable:
        list = (UILBString *)mForm->GetControlById(kTechnologiesUnavailable);
        if (list->GetCurrentSelection(first) != 0)
            return;
        last = first;
        isAvailable = false;
        break;
    case kPlayersAllToUnavailable:
        list = (UILBString *)mForm->GetControlById(kTechnologiesAvailable);
        last = list->GetLineCount();
        if (last <= 0)
            return;
        first = 0;
        last--;
        isAvailable = true;
        break;
    case kPlayersAllToAvailable:
        list = (UILBString *)mForm->GetControlById(kTechnologiesUnavailable);
        last = list->GetLineCount();
        if (last <= 0)
            return;
        first = 0;
        last--;
        isAvailable = false;
        break;
    default:
        return;
    }
    EESEATechTree *action = new EESEATechTree(first, last, gUIManager->GetScenarioEditor()->GetPlayers()->GetSelection() + 1,
        isAvailable);
    action->Dereference();
}

EESETab::EESETab(U32 id, const GE2DPoint &location, GEFont *font, UIForm *form, U32 index, bool isChecked)
    : UIRadioButton(id, UWideString(""), font, GERectangle(location, 150, 25), form, index, 3, true, isChecked, false)
{
    UWideString text;

    switch (id) {
    case kPlayersTabStart:
        gResource->GetString(0x5027, text);
        break;
    case kPlayersTabPlayers:
        gResource->GetString(0x5028, text);
        break;
    case kPlayersTabComputer:
        gResource->GetString(0x5055, text);
        break;
    case kPlayersTabTechnologies:
        gResource->GetString(0x5029, text);
        break;
    case kPlayersTabDiplomacy:
        gResource->GetString(0x5042, text);
        break;
    }
    SetDownCheckedBitmap(NULL);
    SetUpCheckedBitmap(NULL);
    SetDownUncheckedBitmap(NULL);
    SetUpUncheckedBitmap(NULL);
    UIButton::SetText(text, font);
    GEText *label = GetGEText();
    label->SetFgColor(GEColor(1.0f, 1.0f, 1.0f));
    label->SetIsTransparent(true);
}

void EESETab::Check()
{
    EEUIFScenarioEditor *editor = (EEUIFScenarioEditor *)mForm;

    switch (mID) {
    case kPlayersTabStart:
        editor->FUN_00589864()->FUN_00566887(kPlayersPageStart);
        break;
    case kPlayersTabPlayers:
        editor->FUN_00589864()->FUN_00566887(kPlayersPagePlayers);
        break;
    case kPlayersTabComputer:
        editor->FUN_00589864()->FUN_00566887(kPlayersPageComputer);
        break;
    case kPlayersTabTechnologies:
        editor->FUN_00589864()->FUN_00566887(kPlayersPageTechnologies);
        break;
    case kPlayersTabDiplomacy:
        editor->FUN_00589864()->FUN_00566887(kPlayersPageDiplomacy);
        break;
    }
    UIRadioButton::Check();
}

EESERBUnitTypes::EESERBUnitTypes(U32 id, const UWideString &text, GEFont *font, const GE2DPoint &location, U32 width,
                                 U32 height, UIForm *form, U32 index, U32 borderThickness, bool staysPressed,
                                 bool isChecked)
    : UIRadioButton(id, text, font, GERectangle(location, width, height), form, index, borderThickness, staysPressed,
                    isChecked, false)
{
}

void EESERBUnitTypes::Check()
{
    UIRadioButton::Check();
    gUIManager->GetScenarioEditor()->FUN_00589864()->FUN_0056676c();
}

EESECBMaxPlayer::EESECBMaxPlayer(U32 id, U32 textBoxType, const std::vector<UWideString> &lines, GEFont *font,
                                 const GE2DPoint &location, U32 width, U32 listHeight, UIForm *form, U32 index,
                                 U32 maxCharacters, U32 borderThickness)
    : UIComboBox(id, textBoxType, lines, font, GERectangle(location, width, 20), listHeight, form, index, maxCharacters,
                 borderThickness)
{
}

void EESECBMaxPlayer::ChangeSelection()
{
    EEUIFScenarioEditor *editor = (EEUIFScenarioEditor *)mForm;
    U32 selection;

    GetListBox()->GetCurrentSelection(selection);
    editor->FUN_00589864()->FUN_00563d1b(selection + 2);
    UIComboBox::ChangeSelection();
}

void EESEAChangeWorldPlayerCount::FUN_0040164c()
{
    EEWorld::DAT_00918300.mUnknownb8c = mCount;
}

EESEUIBDiplomacy::EESEUIBDiplomacy(U32 id, const GE2DPoint &location, UIForm *form, U32 index, U32 borderThickness)
    : UIButton(id, DAT_00919e38[1], DAT_00919e40[1], DAT_00919e48[1], GERectangle(location, 23, 23), form, index,
               borderThickness)
{
    mIsEnemy = 1;
}

void EESEUIBDiplomacy::FUN_00566f6e(UIForm *form)
{
    GETexture *texture = ((EEUIFScenarioEditor *)form)->GetButtonTexture();
    float size = texture->GetWidth();
    float top = 253.0f / size;
    float bottom = 230.0f / size;
    float scale = 23.0f / size;

    for (S32 i = 0; i < 2; i++) {
        float x = (U32)i * 46.0f;

        DAT_00919e38[i] = new GEBitmap;
        DAT_00919e38[i]->SetTexture(texture, form->GetManager()->GetScreen());
        DAT_00919e38[i]->SetTextureCoordinates(GETextureCoordinate(x / size, bottom), GETextureCoordinate((x + 23.0f) / size, bottom),
            GETextureCoordinate(x / size, top), GETextureCoordinate((x + 23.0f) / size, top));
        DAT_00919e38[i]->SetScale(scale);
        DAT_00919e48[i] = new GEBitmap;
        DAT_00919e48[i]->SetTexture(texture, form->GetManager()->GetScreen());
        DAT_00919e48[i]->SetTextureCoordinates(GETextureCoordinate((x + 23.0f) / size, bottom), GETextureCoordinate((x + 46.0f) / size, bottom),
            GETextureCoordinate((x + 23.0f) / size, top), GETextureCoordinate((x + 46.0f) / size, top));
        DAT_00919e48[i]->SetScale(scale);
        DAT_00919e40[i] = new GEBitmap;
        DAT_00919e40[i]->SetTexture(texture, form->GetManager()->GetScreen());
        DAT_00919e40[i]->SetTextureCoordinates(GETextureCoordinate(x / size, bottom), GETextureCoordinate((x + 23.0f) / size, bottom),
            GETextureCoordinate(x / size, top), GETextureCoordinate((x + 23.0f) / size, top));
        DAT_00919e40[i]->SetScale(scale);
    }
}

void EESEUIBDiplomacy::FUN_005671e0()
{
    for (S32 i = 0; i < 2; i++) {
        DAT_00919e38[i]->Dereference();
        DAT_00919e48[i]->Dereference();
        DAT_00919e40[i]->Dereference();
    }
}

void EESEUIBDiplomacy::FUN_00567211()
{
    SetPressedBitmap(DAT_00919e48[mIsEnemy]);
    SetFocusedBitmap(DAT_00919e40[mIsEnemy]);
    SetNormalBitmap(DAT_00919e38[mIsEnemy]);
    switch (mIsEnemy) {
    case 0:
        SetStringTableID(0x2198);
        break;
    case 1:
        SetStringTableID(0x2199);
        break;
    }
}

void EESEUIBDiplomacy::ButtonUp()
{
    mIsEnemy++;
    if (mIsEnemy == 2)
        mIsEnemy = 0;
    FUN_00567211();
    mForm->UpdateHelpString();
    UIButton::ButtonUp();
}

S32 EESEEChangeStartEpoch::ProcessEvent(UIForm *form, UIEntity *entity)
{
    UWideString text;
    std::vector<UWideString> epochs;
    U32 start;
    U32 end;

    if (((UIComboBox *)entity)->GetCurrentSelection(start) == 0 && mEndEpoch->GetCurrentSelection(end) == 0) {
        end += kEpochCount - mEndEpoch->GetListBox()->GetLineCount();
        for (U32 i = start; i < kEpochCount; i++) {
            gResource->GetString(0x75c1 + i, text);
            epochs.push_back(text);
        }
        mEndEpoch->DeleteAllEntries();
        mEndEpoch->AppendStringArray(epochs);
        if (start <= end)
            mEndEpoch->SetCurrentSelection(end - start);
        else
            mEndEpoch->SetCurrentSelection(0);
    }
    return 0;
}
