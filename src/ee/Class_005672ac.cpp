#include "Class_005672ac.h"

#include "../lle/GEFont.h"
#include "../lle/GEText.h"
#include "../lle/UICheckBox.h"
#include "../lle/UIForm.h"
#include "../lle/UISlider.h"
#include "../lle/UITextLabel.h"
#include "../lle/UResourceFile.h"
#include "EEPlayer.h"
#include "EESEPlayerControls.h"
#include "EEWorld.h"
#include "EEWorldTable.h"
#include "EmpireEarth.h"
#ifdef PORT
#include "../common/Edition.h"
#endif

#define TEXT_COLOR GEColor(254.0f / 255.0f, 247.0f / 255.0f, 32.0f / 255.0f)

// rows of DAT_00917bb0
const U32 kWorldRowUnitLimits = 0x1a;           // the least and the most
const U32 kWorldRowUnitLimit = 0x1b;            // and what it is at first

const U32 kButtonCount = 120;                   // one for each two of the 16

Class_005672ac::Class_005672ac(U32 &index, U32 &id, UIForm *form)
{
    GE2DPoint location;
    UWideString text;
    GEText *label;
    UIEvent *event;

    FUN_005685a3(index, id, form);
    EESEUIBDiplomacy::FUN_00566f6e(form);
    mButtons = new EESEUIBDiplomacy *[kButtonCount];
    for (U32 i = 0; i < 16; i++)
        FUN_0056835a(i + 1, index, id, form);

    gResource->GetString(0x7710, text);
    location.SetXY(7.0f, 50.0f);
    mLabel = new UITextLabel(text, gFontArial18, kPlayersDiplomacyLabel, GERectangle(location, 555, 25), form, kLabelSingleLine, index, 0);
    mLabel->SetBgOpacity(0.4f);
    mLabel->SetAlignment(1);
    label = mLabel->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mLabel, kPlayersDiplomacyGroup);
    index++;

    gResource->GetString(0x761d, text);
    location.SetXY(600.0f, 50.0f);
    mOptionsLabel = new UITextLabel(text, gFontArial18, kPlayersOptionsLabel, GERectangle(location, 175, 25), form, kLabelSingleLine, index, 0);
    mOptionsLabel->SetBgOpacity(0.4f);
    mOptionsLabel->SetAlignment(1);
    label = mOptionsLabel->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mOptionsLabel, kPlayersDiplomacyGroup);
    index++;

    gResource->GetString(0x76f0, text);
    location.SetXY(600.0f, 100.0f);
    mUnitLimitLabel = new UITextLabel(text, gFontArial12, kPlayersUnitLimitLabel, GERectangle(location, 175, gFontArial12->GetHeight()), form, kLabelSingleLine, index, 0);
    mUnitLimitLabel->SetBgOpacity(0.4f);
    label = mUnitLimitLabel->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mUnitLimitLabel, kPlayersDiplomacyGroup);
    index++;

    location.SetY(mUnitLimitLabel->GetRectangle().GetBottom() + 1.0f);
    mUnitLimit = new UISlider(kPlayersUnitLimit, GERectangle(location, 125, 20), kSliderHorizontal, form, index, 2);
    mUnitLimit->SetBgOpacity(0.4f);
    mUnitLimit->SetPageSize(1);
    mUnitLimit->SetRange(DAT_00917bb0.GetField_10(kWorldRowUnitLimits), DAT_00917bb0.GetField_14(kWorldRowUnitLimits));
    mUnitLimit->SetCurrentRangeValue(DAT_00917bb0.GetField_10(kWorldRowUnitLimit));
    form->AddControl(mUnitLimit, kPlayersDiplomacyGroup);
    index++;

    location.SetX(mUnitLimit->GetRectangle().GetRight() + 1.0f);
    location.SetY(mUnitLimit->GetRectangle().GetTop());
    mUnitLimitValue = new UITextLabel(UWideString("0"), gFontArial12, kPlayersUnitLimitValue, GERectangle(location, 50, gFontArial12->GetHeight()), form, kLabelSingleLine, index, 0);
    mUnitLimitValue->SetBgOpacity(0.4f);
    label = mUnitLimitValue->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mUnitLimitValue, kPlayersDiplomacyGroup);
    index++;
    mUnitLimitValue->SetText(DAT_00917bb0.GetField_10(kWorldRowUnitLimit));
    event = new EESEEGameUnitLimit(mUnitLimitValue);
    mUnitLimit->SetTriggerEvent(kTriggerRangeChanged, event);
    event->Dereference();

    location.SetX(mUnitLimit->GetRectangle().GetLeft());
    location.SetY(mUnitLimit->GetRectangle().GetBottom() + 1.0f);
    gResource->GetString(0x76f1, text);
    mPerPlayerLabel = new UITextLabel(text, gFontArial12, kPlayersPerPlayerLabel, GERectangle(location, 125, gFontArial12->GetHeight()), form, kLabelSingleLine, index, 0);
    mPerPlayerLabel->SetBgOpacity(0.4f);
    label = mPerPlayerLabel->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mPerPlayerLabel, kPlayersDiplomacyGroup);
    index++;

    location.SetX(mPerPlayerLabel->GetRectangle().GetRight() + 1.0f);
    location.SetY(mPerPlayerLabel->GetRectangle().GetTop());
    mPerPlayer = new UITextLabel(UWideString("0"), gFontArial12, kPlayersPerPlayer, GERectangle(location, 50, gFontArial12->GetHeight()), form, kLabelSingleLine, index, 0);
    mPerPlayer->SetBgOpacity(0.4f);
    label = mPerPlayer->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mPerPlayer, kPlayersDiplomacyGroup);
    index++;
    mPerPlayer->SetText(DAT_00917bb0.GetField_10(kWorldRowUnitLimit) / 2);

    location.SetX(mPerPlayerLabel->GetRectangle().GetLeft());
    location.SetY(mPerPlayerLabel->GetRectangle().GetBottom() + 5.0f);
    gResource->GetString(0x76f2, text);
    mWondersLabel = new UITextLabel(text, gFontArial12, kPlayersWondersLabel, GERectangle(location, 175, gFontArial12->GetHeight()), form, kLabelSingleLine, index, 0);
    mWondersLabel->SetBgOpacity(0.4f);
    label = mWondersLabel->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mWondersLabel, kPlayersDiplomacyGroup);
    index++;

    location.SetX(mPerPlayerLabel->GetRectangle().GetLeft());
    location.SetY(mWondersLabel->GetRectangle().GetBottom() + 1.0f);
    mWonders = new UISlider(kPlayersWonders, GERectangle(location, 125, 20), kSliderHorizontal, form, index, 2);
    mWonders->SetBgOpacity(0.4f);
    mWonders->SetPageSize(1);
    mWonders->SetRange(0, 6);
    mWonders->SetCurrentRangeValue(3);
    form->AddControl(mWonders, kPlayersDiplomacyGroup);
    index++;

    location.SetX(mWonders->GetRectangle().GetRight() + 1.0f);
    location.SetY(mWonders->GetRectangle().GetTop());
    mWondersValue = new UITextLabel(UWideString("0"), gFontArial12, kPlayersWondersValue, GERectangle(location, 50, gFontArial12->GetHeight()), form, kLabelSingleLine, index, 0);
    mWondersValue->SetBgOpacity(0.4f);
    label = mWondersValue->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mWondersValue, kPlayersDiplomacyGroup);
    index++;
    mWondersValue->SetText(3);
    event = new UIESliderChange(mWondersValue, 1.0f, 0);
    mWonders->SetTriggerEvent(kTriggerRangeChanged, event);
    event->Dereference();

    location.SetX(mWonders->GetRectangle().GetLeft());
    location.SetY(mWonders->GetRectangle().GetBottom() + 5.0f);
    gResource->GetString(0x76f3, text);
    mVictoryAllowed = new UICheckBox(kPlayersVictoryAllowed, text, gFontArial12, GERectangle(location, 175, 20), form, index, 0, false);
    mVictoryAllowed->SetBgOpacity(0.4f);
    label = mVictoryAllowed->GetTextLabel()->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mVictoryAllowed, kPlayersDiplomacyGroup);
    index++;

    location.SetX(mVictoryAllowed->GetRectangle().GetLeft());
    location.SetY(mVictoryAllowed->GetRectangle().GetBottom() + 5.0f);
    gResource->GetString(0x76f4, text);
    mLockTeams = new UICheckBox(kPlayersLockTeams, text, gFontArial12, GERectangle(location, 175, 20), form, index, 0, false);
    mLockTeams->SetBgOpacity(0.4f);
    label = mLockTeams->GetTextLabel()->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mLockTeams, kPlayersDiplomacyGroup);
    index++;

    location.SetX(mLockTeams->GetRectangle().GetLeft());
    location.SetY(mLockTeams->GetRectangle().GetBottom() + 5.0f);
    gResource->GetString(0x76f5, text);
    mCheatCodes = new UICheckBox(kPlayersCheatCodes, text, gFontArial12, GERectangle(location, 175, 20), form, index, 0, false);
    mCheatCodes->SetBgOpacity(0.4f);
    label = mCheatCodes->GetTextLabel()->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mCheatCodes, kPlayersDiplomacyGroup);
    index++;

    location.SetX(mCheatCodes->GetRectangle().GetLeft());
    location.SetY(mCheatCodes->GetRectangle().GetBottom() + 5.0f);
    gResource->GetString(0x76f6, text);
    mUnitImprovements = new UICheckBox(kPlayersUnitImprovements, text, gFontArial12, GERectangle(location, 175, 20), form, index, 0, false);
    mUnitImprovements->SetBgOpacity(0.4f);
    label = mUnitImprovements->GetTextLabel()->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mUnitImprovements, kPlayersDiplomacyGroup);
    index++;
#ifdef PORT
    mCarbon = NULL;
    if (IsConquest()) {
        location.SetX(mUnitImprovements->GetRectangle().GetLeft());
        location.SetY(mUnitImprovements->GetRectangle().GetBottom() + 5.0f);
        gResource->GetString(0x771d, text);
        mCarbon = new UICheckBox(kPlayersCarbon, text, gFontArial12, GERectangle(location, 175, 20), form, index, 0, false);
        mCarbon->SetBgOpacity(0.4f);
        label = mCarbon->GetTextLabel()->GetGEText();
        label->SetFgColor(TEXT_COLOR);
        label->SetIsTransparent(true);
        form->AddControl(mCarbon, kPlayersDiplomacyGroup);
        index++;
    }
#endif
}

Class_005672ac::~Class_005672ac()
{
    U32 i;

    for (i = 0; i < 15; i++) {
        delete mColumns[i];
        delete mRows[i];
        delete mNames[i];
    }
    for (i = 0; i < kButtonCount; i++)
        delete mButtons[i];
    EESEUIBDiplomacy::FUN_005671e0();
    delete mUnitLimitLabel;
    delete mUnitLimitValue;
    delete mPerPlayerLabel;
    delete mPerPlayer;
    delete mWondersLabel;
    delete mWondersValue;
    delete mUnitLimit;
    delete mWonders;
    delete mVictoryAllowed;
    delete mLockTeams;
    delete mCheatCodes;
    delete mUnitImprovements;
#ifdef PORT
    delete mCarbon;
#endif
    delete mOptionsLabel;
    delete mLabel;
}

void Class_005672ac::FUN_00568279(U32 playerCount)
{
    U32 i;

    for (i = 0; i < 15; i++) {
        if (i + 1 < playerCount)
            mColumns[i]->SetDisplayMode(kDisplayShown);
        else
            mColumns[i]->SetDisplayMode(kDisplayHidden);
        if (i < playerCount - 1) {
            mRows[i]->SetDisplayMode(kDisplayShown);
            mNames[i]->SetDisplayMode(kDisplayShown);
        } else {
            mRows[i]->SetDisplayMode(kDisplayHidden);
            mNames[i]->SetDisplayMode(kDisplayHidden);
        }
    }
    for (i = 2; i - 1 < 16; i++) {
        U32 first = FUN_00568acc(i - 1);

        for (U32 j = i; j <= 16; j++) {
            if (j > playerCount)
                mButtons[first - i + j]->SetDisplayMode(kDisplayHidden);
            else
                mButtons[first - i + j]->SetDisplayMode(kDisplayShown);
        }
    }
    mPerPlayer->SetText((U32)mUnitLimit->GetCurrentRangeValue() / playerCount);
}

void Class_005672ac::FUN_0056835a(U32 player, U32 &index, U32 &id, UIForm *form)
{
    GE2DPoint location;
    U32 first = FUN_00568acc(player);
    U32 end = first - player + 16;

    location.SetX(player * 25.0f + 162.0f);
    location.SetY((player - 1) * 25.0f + 125.0f);
    for (; first < end; first++) {
        mButtons[first] = new EESEUIBDiplomacy(id, location, form, index, 0);
        form->AddControl(mButtons[first], kPlayersDiplomacyGroup);
        index++;
        location.SetX(location.GetX() + 25.0f);
        id++;
    }
}

void Class_005672ac::FUN_0056842d()
{
    for (U32 i = 1; i < EEWorld::DAT_00918300.mPlayerCount; i++) {
        EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(i);
        U32 first = FUN_00568acc(i);

        if (i < EEWorld::DAT_00918300.mPlayerCount - 1)
            mNames[i - 1]->SetText(player->mName);
        U32 next = i + 1;

        for (U32 j = next; j < EEWorld::DAT_00918300.mPlayerCount; j++) {
            EESEUIBDiplomacy *button;
            U32 isEnemy = EEWorld::DAT_00918300.GetPlayer(j)->mIsEnemy[i];

            if (player->mIsEnemy[j] > isEnemy)
                isEnemy = player->mIsEnemy[j];
            button = mButtons[j - next + first];
            button->mIsEnemy = isEnemy;
            button->FUN_00567211();
        }
    }
    mUnitLimit->SetCurrentRangeValue(EEWorld::DAT_00918300.mUnknownd0);
    mWonders->SetCurrentRangeValue(EEWorld::DAT_00918300.mUnknownb88);
    mVictoryAllowed->SetChecked(EEWorld::DAT_00918300.mUnknownb96);
    mLockTeams->SetChecked(EEWorld::DAT_00918300.mUnknownb9f);
    mCheatCodes->SetChecked(EEWorld::DAT_00918300.mUnknownb9a);
    mUnitImprovements->SetChecked(EEWorld::DAT_00918300.mUnknownb9b);
#ifdef PORT
    if (mCarbon != NULL)
        mCarbon->SetChecked(EEWorld::DAT_00918300.mUsesCarbon);
#endif
}

void Class_005672ac::FUN_005685a3(U32 &index, U32 &id, UIForm *form)
{
    GE2DPoint location;
    UWideString text;
    GEText *label;
    U32 i;

    for (i = 0; i < 15; i++) {
        location.SetXY((i + 1) * 25.0f + 162.0f, 100.0f);
        sprintf(text, "%d", i + 2);
        mColumns[i] = new UITextLabel(text, gFontArial14, id, GERectangle(location, 23, 23), form, kLabelSingleLine, index, 0);
        mColumns[i]->SetAlignment(1);
        mColumns[i]->SetBgOpacity(0.4f);
        label = mColumns[i]->GetGEText();
        label->SetFgColor(TEXT_COLOR);
        label->SetIsTransparent(true);
        form->AddControl(mColumns[i], kPlayersDiplomacyGroup);
        index++;
        id++;
    }
    for (i = 0; i < 15; i++) {
        location.SetXY(137.0f, i * 25.0f + 125.0f);
        sprintf(text, "%d", i + 1);
        mRows[i] = new UITextLabel(text, gFontArial14, id, GERectangle(location, 23, 23), form, kLabelSingleLine, index, 0);
        mRows[i]->SetAlignment(1);
        mRows[i]->SetBgOpacity(0.4f);
        label = mRows[i]->GetGEText();
        label->SetFgColor(TEXT_COLOR);
        label->SetIsTransparent(true);
        form->AddControl(mRows[i], kPlayersDiplomacyGroup);
        index++;
        id++;

        location.SetX(7.0f);
        mNames[i] = new UITextLabel(UWideString(""), gFontArial14, id, GERectangle(location, 125, 23), form, kLabelSingleLine, index, 0);
        mNames[i]->SetAlignment(0);
        mNames[i]->SetBgOpacity(0.4f);
        label = mNames[i]->GetGEText();
        label->SetFgColor(TEXT_COLOR);
        label->SetIsTransparent(true);
        form->AddControl(mNames[i], kPlayersDiplomacyGroup);
        index++;
        id++;
    }
}

void Class_005672ac::FUN_005688b9()
{
    for (U32 i = 1, next = 2; i <= 16; i++, next++) {
        if (EEWorld::DAT_00918300.GetPlayer(i) != NULL) {
            U32 first = FUN_00568acc(i);

            for (U32 j = next; j <= 16; j++) {
                if (EEWorld::DAT_00918300.GetPlayer(j) != NULL) {
                    U32 isEnemy = mButtons[j - next + first]->mIsEnemy;

                    EEWorld::DAT_00918300.FUN_0052d5d7(i, j, isEnemy);
                    EEWorld::DAT_00918300.FUN_0052d5d7(j, i, isEnemy);
                }
            }
        }
    }
    if (EEWorld::DAT_00918300.GetPlayer(0) != NULL) {
        EEWorld::DAT_00918300.FUN_0053ba3c(mUnitLimit->GetCurrentRangeValue());
        EEWorld::DAT_00918300.mOptions.mGameUnitLimit = mUnitLimit->GetCurrentRangeValue();
        EEWorld::DAT_00918300.mUnknownb88 = mWonders->GetCurrentRangeValue();
        EEWorld::DAT_00918300.mOptions.mWondersForVictory = mWonders->GetCurrentRangeValue();
        EEWorld::DAT_00918300.mUnknownb96 = mVictoryAllowed->GetIsChecked();
        EEWorld::DAT_00918300.mOptions.mVictoryAllowed = mVictoryAllowed->GetIsChecked();
        EEWorld::DAT_00918300.mUnknownb9f = mLockTeams->GetIsChecked();
        EEWorld::DAT_00918300.mOptions.mLockTeams = mLockTeams->GetIsChecked();
        EEWorld::DAT_00918300.mUnknownb9a = mCheatCodes->GetIsChecked();
        EEWorld::DAT_00918300.mOptions.mCheatCodes = mCheatCodes->GetIsChecked();
        EEWorld::DAT_00918300.mUnknownb9b = mUnitImprovements->GetIsChecked();
#ifdef PORT
        if (mCarbon != NULL)
            EEWorld::DAT_00918300.mUsesCarbon = mCarbon->GetIsChecked();
#endif
    }
}

U32 Class_005672ac::FUN_00568acc(U32 player) const
{
    U32 count = 16 - player;

    return kButtonCount - (S32)((count + 1) * count * 0.5f);
}
