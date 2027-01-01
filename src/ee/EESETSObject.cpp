#include "EESETSObject.h"

#include "../common/Spend.h"
#include "../lle/GEFont.h"
#include "../lle/GEText.h"
#include "../lle/ISEntity.h"
#include "../lle/UICheckBox.h"
#include "../lle/UIForm.h"
#include "../lle/UIManager.h"
#include "../lle/UITextLabel.h"
#include "../lle/UITriStateCheckBox.h"
#include "../lle/UResourceFile.h"
#include "EEScenarioManager.h"
#include "EESEPlayerScreen.h"
#include "EESETriggerControls.h"
#include "EESETriggerScreen.h"
#include "EESMObject.h"
#include "EEUICSelectUnits.h"
#include "EEUIFScenarioEditor.h"
#include "EEUIManager.h"
#include "EEUnit.h"
#include "EEUnitAction.h"
#include "EEUnitClass.h"
#include "EEUnitSet.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

#include <algorithm>
#include <stdio.h>

#define TEXT_COLOR GEColor(254.0f / 255.0f, 247.0f / 255.0f, 32.0f / 255.0f)
#define SCENARIO EEWorld::DAT_00918300.GetScenarioManager()
#define SCREEN gUIManager->GetScenarioEditor()->FUN_005604ba()
#define INLINE_SCREEN ((EESETriggerScreen *)gUIManager->GetScenarioEditor()->mGroups[EEUIFScenarioEditor::kPageTriggers])
#define TAB ((EESETSObject *)INLINE_SCREEN->GetTab(kTriggersTabObjects))

#define SHOW(control) control->SetDisplayMode(kDisplayShown)
#define HIDE(control) control->SetDisplayMode(kDisplayHidden)

// The mType list has the types of units first, and then the sets
#ifdef PORT
#define kFirstSet (U32)(IsConquest() ? 0x75 : 0x71)
#define kStringTypes (IsConquest() ? 0x7ccf : 0x7d01)
#else
const U32 kFirstSet = 0x71;                     // (our name)
const S32 kStringTypes = 0x7d01;                // (our name)
#endif

bool EESETSObject::DAT_008ada00 = true;

#define COLOR_TEXT(text)                                                                                              \
    label = text;                                                                                                     \
    label->SetFgColor(TEXT_COLOR);                                                                                    \
    label->SetIsTransparent(true)
#define ADD(control)                                                                                                  \
    form->AddControl(control, kTriggersGroupObjects);                                                                 \
    index++
#define ADD_LABEL(member, id, width)                                                                                  \
    member = new UITextLabel(text, font, id, GERectangle(location, width, font->GetHeight()), form, 0, index, 0);     \
    member->SetBgOpacity(0.4f);                                                                                       \
    COLOR_TEXT(member->GetGEText());                                                                                  \
    ADD(member)
#define COLOR_LIST(member)                                                                                            \
    COLOR_TEXT(member->GetGEText());                                                                                  \
    member->SetListBoxSelectedBgColor(GEColor(0.0f, 0.0f, 1.0f));                                                     \
    member->SetBgOpacity(1.0f);                                                                                       \
    ADD(member)
#define ADD_LIST(member)                                                                                              \
    member->SetTextBoxBgOpacity(0.4f);                                                                                \
    member->SetListBoxAlwaysDirty(true);                                                                              \
    COLOR_LIST(member)
#define CHECK_EVENT(member)                                                                                           \
    event = new EESEEObjectCheck;                                                                                     \
    member->SetTriggerEvent(kTriggerChecked, event);                                                                  \
    member->SetTriggerEvent(kTriggerUnchecked, event);                                                                \
    event->Dereference()
#define ADD_BOX(member)                                                                                               \
    member->SetBgOpacity(0.4f);                                                                                       \
    CHECK_EVENT(member);                                                                                              \
    COLOR_TEXT(member->GetTextLabel()->GetGEText());                                                                  \
    ADD(member)

EESETSObject::EESETSObject(GEFont *font, UIForm *form, U32 &index)
{
    GE2DPoint location;
    UWideString text;
    std::vector<UWideString> names;
    UWideString format;
    GEText *label;
    UIEvent *event;
    U32 i;
    U32 set;

    mClick = new EESETSAMouseClick;
    mLasso = new EESETSALasso;
    mSelectUnits = new EESEUICTriggerSelectUnits(form, kTriggersObjectSelectUnits, index, mClick, mLasso);
    form->AddControl(mSelectUnits, 0);
    index++;

    gResource->GetString(0x7664, text);
    location.SetXY(329.0f, 336.0f);
    mSelect = new UIRadioButton(kTriggersObjectSelect, text, font, GERectangle(location, 200.0f, 20.0f), form, index, 0,
                                false, true, false);
    mSelect->SetBgOpacity(0.4f);
    event = new EESEEObjectDetail;
    mSelect->SetTriggerEvent(kTriggerChecked, event);
    event->Dereference();
    COLOR_TEXT(mSelect->GetTextLabel()->GetGEText());
    ADD(mSelect);

    gResource->GetString(0x7665, text);
    location.SetX(329.0f);
    location.SetY(mSelect->GetRectangle().GetBottom() + 1.0f);
    mFind = new UIRadioButton(kTriggersObjectFind, text, font, GERectangle(location, 200.0f, 20.0f), form, index, 0,
                              false, false, false);
    mFind->SetBgOpacity(0.4f);
    event = new EESEEObjectDetail;
    mFind->SetTriggerEvent(kTriggerChecked, event);
    event->Dereference();
    COLOR_TEXT(mFind->GetTextLabel()->GetGEText());
    ADD(mFind);

    location.SetXY(329.0f, 398.0f);
    gResource->GetString(0x7669, text);
    ADD_LABEL(mFromLabel, kTriggersObjectFromLabel, 75.0f);
    location.SetX(341.0f);
    location.SetY(mFromLabel->GetRectangle().GetBottom() + 2.0f);
    mFrom = new EESETSAEditBox(kTriggersObjectFrom, font, 5, true, location, 50, font->GetHeight() + 6, form, index, 2);
    mFrom->SetBgOpacity(0.4f);
    COLOR_TEXT(mFrom->GetGEText());
    ADD(mFrom);

    location.SetXY(429.0f, 398.0f);
    gResource->GetString(0x766a, text);
    ADD_LABEL(mToLabel, kTriggersObjectToLabel, 75.0f);
    location.SetX(441.0f);
    location.SetY(mToLabel->GetRectangle().GetBottom() + 2.0f);
    mTo = new EESETSAEditBox(kTriggersObjectTo, font, 5, true, location, 50, font->GetHeight() + 6, form, index, 2);
    mTo->SetBgOpacity(0.4f);
    COLOR_TEXT(mTo->GetGEText());
    ADD(mTo);

    gResource->GetString(0x766b, text);
    location.SetX(379.0f);
    location.SetY(mFind->GetRectangle().GetBottom() + 2.0f);
    mFindsAnew = new UICheckBox(kTriggersObjectFindsAnew, text, font, GERectangle(location, 100.0f, 20.0f), form, index, 0,
                                false);
    mFindsAnew->SetBgOpacity(0.4f);
    COLOR_TEXT(mFindsAnew->GetTextLabel()->GetGEText());
    ADD(mFindsAnew);

    location.SetXY(589.0f, 290.0f);
    gResource->GetString(0x7666, text);
    ADD_LABEL(mPlayersLabel, kTriggersObjectLabel, 200.0f);
    location.SetX(589.0f);
    location.SetY(mPlayersLabel->GetRectangle().GetBottom() + 1.0f);
    mPlayers = new EESETSUICBPlayer(kTriggersObjectPlayers, kComboBoxLabel, std::vector<UWideString>(), gFontArial10, location,
                                    200, 400, form, index, 0, 0);
    ADD_LIST(mPlayers);

    location.SetX(589.0f);
    location.SetY(mPlayers->GetRectangle().GetBottom() + 3.0f);
    gResource->GetString(0x503a, text);
    ADD_LABEL(mTypeLabel, kTriggersObjectLabel, 200.0f);
    location.SetX(589.0f);
    location.SetY(mTypeLabel->GetRectangle().GetBottom() + 1.0f);
    names.resize(kFirstSet);
    for (i = 0; i < kFirstSet; i++)
        gResource->GetString(kStringTypes + i, names[i]);
    gResource->GetString(0x7711, format);
    for (set = 0, i++; set < DAT_00917570.FUN_0040dd91(); set++) {
        if (DAT_00917570.FUN_0040dd73(set) != NULL && DAT_00917570.FUN_0040dd73(set)->mUnknown39 == true) {
            names.push_back(UWideString());
            sprintf(names[i - 1], format, DAT_00917570.FUN_0040dd73(set)->GetName());
            mSets.push_back(set);
            i++;
        }
    }
    mType = new EESETSAComboBox(kTriggersObjectPlayers, kComboBoxLabel, names, gFontArial10, location, 200, 400, form, index,
                                0, 2);
    ADD_LIST(mType);

    location.SetX(589.0f);
    location.SetY(mType->GetRectangle().GetBottom() + 3.0f);
    gResource->GetString(0x7667, text);
    ADD_LABEL(mClassLabel, kTriggersObjectLabel, 200.0f);
    location.SetX(589.0f);
    location.SetY(mClassLabel->GetRectangle().GetBottom() + 1.0f);
    mClass = new EESETSAComboBox(kTriggersObjectPlayers, kComboBoxLabel, std::vector<UWideString>(), gFontArial10, location,
                                 200, 400, form, index, 0, 2);
    ADD_LIST(mClass);

    location.SetX(589.0f);
    location.SetY(mClass->GetRectangle().GetBottom() + 3.0f);
    gResource->GetString(0x76a7, text);
    ADD_LABEL(mAmongLabel, kTriggersObjectLabel, 200.0f);
    location.SetX(589.0f);
    location.SetY(mAmongLabel->GetRectangle().GetBottom() + 1.0f);
    mAmong = new EESETSAComboBox(kTriggersObjectAmong, kComboBoxLabel, std::vector<UWideString>(), gFontArial10, location,
                                 200, 400, form, index, 0, 2);
    ADD_LIST(mAmong);

    location.SetXY(589.0f, 290.0f);
    gResource->GetString(0x7672, text);
    ADD_LABEL(mUnitsLabel, kTriggersObjectUnitsLabel, 200.0f);
    location.SetX(589.0f);
    location.SetY(mUnitsLabel->GetRectangle().GetBottom() + 1.0f);
    mUnitList = new EESETSOUnitList(kTriggersObjectUnitList, std::vector<UWideString>(), gFontArial10, false, location, 200,
                                    mTo->GetRectangle().GetBottom() - location.GetY(), form, index, 3);
    event = new EESEEObjectUnitSelect;
    mUnitList->SetTriggerEvent(kTriggerSelectionChanged, event);
    event->Dereference();
    mUnitList->SetBgOpacity(0.4f);
    mUnitList->SetScrollBarBgOpacity(0.4f);
    COLOR_TEXT(mUnitList->GetGEText());
    mUnitList->GetSelectedBackground()->SetColor(GEColor(0.0f, 0.0f, 1.0f));
    ADD(mUnitList);

    // below: what else the units have to be
    gResource->GetString(0x766c, text);
    location.SetXY(4.0f, 448.0f);
    mInArea = new UITriStateCheckBox(kTriggersObjectInArea, text, font, GERectangle(location, 100.0f, 20.0f), form, index, 0);
    ADD_BOX(mInArea);
    location.SetXY(114.0f, 448.0f);
    mArea = new EESETSEScenarioComboBox(kTriggersTabObjects, kReferenceAreas, kTriggersObjectArea, kComboBoxLabel,
                                        std::vector<UWideString>(), gFontArial10, location, 270.0f, 400, form, index, 0, 2);
    ADD_LIST(mArea);

    text = "";
    location.SetXY(4.0f, 484.0f);
    mIsNear = new UITriStateCheckBox(kTriggersObjectIsNear, text, font, GERectangle(location, 22.0f, 20.0f), form, index, 0);
    CHECK_EVENT(mIsNear);
    ADD(mIsNear);
    location.SetX(mIsNear->GetRectangle().GetRight() + 2.0f);
    names.resize(3);
    for (i = 0; i < 3; i++)
        gResource->GetString(0x7149 + i, names[i]);
    mDistance = new UIComboBox(kTriggersObjectNear, kComboBoxLabel, names, gFontArial10, GERectangle(location, 80.0f, 20.0f),
                               400, form, index, 0, 2);
    mDistance->SetTextBoxBgOpacity(0.4f);
    COLOR_LIST(mDistance);
    location.SetX(114.0f);
    mNearObject = new UIComboBox(kTriggersObjectNear, kComboBoxLabel, std::vector<UWideString>(), gFontArial10,
                                 GERectangle(location, 270.0f, 20.0f), 400, form, index, 0, 2);
    ADD_LIST(mNearObject);

    gResource->GetString(0x7670, text);
    location.SetXY(4.0f, 520.0f);
    mInRange = new UITriStateCheckBox(kTriggersObjectInRange, text, font, GERectangle(location, 110.0f, 20.0f), form, index, 0);
    ADD_BOX(mInRange);
    location.SetX(4.0f);
    location.SetY(mInRange->GetRectangle().GetBottom() + 1.0f);
    names.resize(75);
    for (i = 0; i < 75; i++)
        gResource->GetString(0x71ac + i, names[i]);
    mProperty = new UIComboBox(kTriggersObjectProperty, kComboBoxLabel, names, gFontArial10, GERectangle(location, 225.0f, 20.0f),
                               400, form, index, 0, 2);
    ADD_LIST(mProperty);

    location.SetX(mInRange->GetRectangle().GetRight() + 130.0f);
    location.SetY(mInRange->GetRectangle().GetTop());
    gResource->GetString(0x7669, text);
    mRangeFromLabel = new UITextLabel(text, font, kTriggersObjectProperty, GERectangle(location, 45.0f, 20.0f), form, 0, index, 0);
    mRangeFromLabel->SetBgOpacity(0.4f);
    COLOR_TEXT(mRangeFromLabel->GetGEText());
    ADD(mRangeFromLabel);
    location.SetY(mRangeFromLabel->GetRectangle().GetBottom() + 1.0f);
    mRangeFrom = new UIEditBox(kTriggersObjectInRange, gFontArial10, 5, true, GERectangle(location, 45.0f, 20.0f), form, index, 2,
                               false, false);
    mRangeFrom->SetBgOpacity(0.4f);
    COLOR_TEXT(mRangeFrom->GetGEText());
    ADD(mRangeFrom);

    location.SetX(mInRange->GetRectangle().GetRight() + 180.0f);
    location.SetY(mInRange->GetRectangle().GetTop());
    gResource->GetString(0x766a, text);
    mRangeToLabel = new UITextLabel(text, font, kTriggersObjectRangeToLabel, GERectangle(location, 45.0f, 20.0f), form, 0, index, 0);
    mRangeToLabel->SetBgOpacity(0.4f);
    COLOR_TEXT(mRangeToLabel->GetGEText());
    ADD(mRangeToLabel);
    location.SetY(mRangeToLabel->GetRectangle().GetBottom() + 1.0f);
    mRangeTo = new UIEditBox(kTriggersObjectRangeTo, gFontArial10, 5, true, GERectangle(location, 45.0f, 20.0f), form, index, 2,
                             false, false);
    mRangeTo->SetBgOpacity(0.4f);
    COLOR_TEXT(mRangeTo->GetGEText());
    ADD(mRangeTo);

    location.SetX(mInRange->GetRectangle().GetRight() + 230.0f);
    location.SetY(mInRange->GetRectangle().GetTop());
    text = "%";
    mPercentLabel = new UITextLabel(text, font, kTriggersObjectPercentLabel, GERectangle(location, 20.0f, 20.0f), form, 0, index, 0);
    mPercentLabel->SetBgOpacity(0.4f);
    COLOR_TEXT(mPercentLabel->GetGEText());
    ADD(mPercentLabel);
    location.SetY(mPercentLabel->GetRectangle().GetBottom() + 1.0f);
    text = "";
    mInPercent = new UICheckBox(kTriggersObjectInPercent, text, font, GERectangle(location, 20.0f, 20.0f), form, index, 0, false);
    mInPercent->SetBgOpacity(0.4f);
    ADD(mInPercent);

    gResource->GetString(0x766d, text);
    location.SetXY(404.0f, 448.0f);
    mIsVisible = new UITriStateCheckBox(kTriggersObjectIsVisible, text, font, GERectangle(location, 100.0f, 20.0f), form, index, 0);
    CHECK_EVENT(mIsVisible);
    mIsVisible->SetBgOpacity(0.4f);
    COLOR_TEXT(mIsVisible->GetTextLabel()->GetGEText());
    ADD(mIsVisible);
    location.SetXY(508.0f, 448.0f);
    mVisiblePlayers = new EESETSUICBPlayer(kTriggersObjectVisiblePlayers, kComboBoxLabel, std::vector<UWideString>(), gFontArial10,
                                      location, 150, 400, form, index, 0, 2);
    ADD_LIST(mVisiblePlayers);

    gResource->GetString(0x766e, text);
    location.SetXY(404.0f, 484.0f);
    mIsDoing = new UITriStateCheckBox(kTriggersObjectIsDoing, text, font, GERectangle(location, 100.0f, 20.0f), form, index, 0);
    ADD_BOX(mIsDoing);
    location.SetXY(508.0f, 484.0f);
    mState = new UIComboBox(kTriggersObjectState, kComboBoxLabel, std::vector<UWideString>(), gFontArial10,
                            GERectangle(location, 150.0f, 20.0f), 400, form, index, 0, 2);
    ADD_LIST(mState);

    gResource->GetString(0x766f, text);
    location.SetXY(404.0f, 520.0f);
    mIsSelected = new UITriStateCheckBox(kTriggersObjectIsSelected, text, font, GERectangle(location, 100.0f, 20.0f), form, index, 0);
    ADD_BOX(mIsSelected);
    location.SetXY(508.0f, 520.0f);
    mSelectedPlayers = new EESETSUICBPlayer(kTriggersObjectSelectedPlayers, kComboBoxLabel, std::vector<UWideString>(), gFontArial10,
                                        location, 150, 400, form, index, 0, 2);
    SPEND(2, names.back());
    ADD_LIST(mSelectedPlayers);

    FUN_00583475(true);
}

void EESETSOUnitList::ChangeSelectionIndex(U32 index, bool, bool shouldScroll)
{
    UILBString::ChangeSelectionIndex(index, false, shouldScroll);
    FireTriggerEvent(kTriggerSelectionChanged);
}

void EESETSAMouseClick::FUN_0040164c()
{
    EESEAMouseClick::FUN_0040164c();
    TAB->FUN_0058281d();
}

void EESETSALasso::FUN_0040164c()
{
    EESEALasso::FUN_0040164c();
    TAB->FUN_0058281d();
}

EESETSAComboBox::EESETSAComboBox(U32 id, U32 textBoxType, const std::vector<UWideString> &lines, GEFont *font,
                                 const GE2DPoint &location, U32 width, U32 listHeight, UIForm *form, U32 index,
                                 U32 maxCharacters, U32 borderThickness)
    : UIComboBox(id, textBoxType, lines, font, GERectangle(location, width, 20), listHeight, form, index, maxCharacters,
                 borderThickness)
{
}

void EESETSAComboBox::ChangeSelection()
{
    UIComboBox::ChangeSelection();
    TAB->FUN_0058281d();
}

void EESETSAEditBox::ProcessEnterKey()
{
    UIEditBox::ProcessEnterKey();
    TAB->FUN_0056d919();
    TAB->FUN_0058281d();
}

EESETSObject::~EESETSObject()
{
    delete mNearObject;
    delete mAmong;
    delete mFind;
    delete mTo;
    delete mToLabel;
    delete mFrom;
    delete mFromLabel;
    delete mFindsAnew;
    delete mPlayers;
    delete mPlayersLabel;
    delete mType;
    delete mTypeLabel;
    delete mClass;
    delete mClassLabel;
    delete mAmongLabel;
    delete mUnitList;
    delete mUnitsLabel;
    delete mInArea;
    delete mArea;
    delete mIsNear;
    delete mInRange;
    delete mProperty;
    delete mIsVisible;
    delete mVisiblePlayers;
    delete mIsDoing;
    delete mState;
    delete mIsSelected;
    delete mSelectedPlayers;
    delete mRangeFrom;
    delete mRangeFromLabel;
    delete mRangeTo;
    delete mRangeToLabel;
    delete mDistance;
    delete mSelectUnits;
    delete mSelect;
    delete mPercentLabel;
    delete mInPercent;
    mLasso->Dereference();
    mClick->Dereference();
}

void EESETSObject::FUN_0056d787()
{
    SCENARIO->FUN_005a0213();
}

void EESETSObject::FUN_0056d87c()
{
    SCENARIO->FUN_005a0b2e(mSelection + 1);
}

void EESETSObject::FUN_0056d88e()
{
    SCENARIO->FUN_005a3cc1(mSelection + 1);
}

void EESETSObject::FUN_0056d8a0()
{
    gUIManager->GetScenarioEditor()->FUN_0058f623();
    SCENARIO->FUN_005a0e1f(mSelection + 1);
}

void EESETSObject::FUN_00581950()
{
    if (mUnitList != NULL)
        mUnitList->DeleteAllEntries();
}

void EESETSObject::FUN_0056d8c4()
{
    ((EEUIFScenarioEditor *)mSelectUnits->GetForm())->FUN_0058f623();
}

void EESETSObject::FUN_0058196e()
{
    if (mIsSelecting) {
        HIDE(mPlayers);
        HIDE(mPlayersLabel);
        HIDE(mClassLabel);
        HIDE(mClass);
        HIDE(mAmongLabel);
        HIDE(mAmong);
        HIDE(mType);
        HIDE(mTypeLabel);
        HIDE(mFromLabel);
        HIDE(mToLabel);
        HIDE(mFrom);
        HIDE(mTo);
        HIDE(mFindsAnew);
        SHOW(mUnitList);
        SHOW(mUnitsLabel);
    } else {
        SHOW(mPlayers);
        SHOW(mPlayersLabel);
        SHOW(mClassLabel);
        SHOW(mClass);
        SHOW(mAmongLabel);
        SHOW(mAmong);
        SHOW(mType);
        SHOW(mTypeLabel);
        SHOW(mFromLabel);
        SHOW(mToLabel);
        SHOW(mFrom);
        SHOW(mTo);
        SHOW(mFindsAnew);
        HIDE(mUnitList);
        HIDE(mUnitsLabel);
    }
}

void EESETSObject::FUN_0056d8d5()
{
    SCENARIO->FUN_005a1505(mSelection + 1);
}

// The classes in the order of their names, and the first, which isn't one, before them
struct ClassNameOrder {                         // (our name)
    bool operator()(const U32 &first, const U32 &second) const
    {
        UWideString firstName;
        UWideString secondName;

        if (first != 0) {
            if (EEUnitClass::DAT_009418a0[first] != NULL)
                gResource->GetString(EEUnitClass::DAT_009418a0[first]->GetNameString(), firstName);
            if (EEUnitClass::DAT_009418a0[second] != NULL)
                gResource->GetString(EEUnitClass::DAT_009418a0[second]->GetNameString(), secondName);
            return firstName < secondName;
        }
        return true;
    }
};

void EESETSObject::FUN_0056d8e7()
{
    std::vector<UWideString> names;
    UWideString text;
    U32 i;
    U32 playerCount = ((EEUIFScenarioEditor *)mInArea->GetForm())->GetPlayerScreen()->FUN_005660de();

    SPEND(8, SCENARIO->mObjects.size());
    SCREEN->FUN_0056cc80();
    SCREEN->FUN_0056d0fd();
    mVisiblePlayers->mPlayerCount = playerCount;
    mVisiblePlayers->SetShown(0xc6);
    mSelectedPlayers->mPlayerCount = playerCount;
    mSelectedPlayers->SetShown(0x82);
    mPlayers->mPlayerCount = playerCount;
    mPlayers->SetShown(0xe7);

    mArea->DeleteAllEntries();
    SCENARIO->FUN_005a3187(names);
    for (i = 0; i < names.size(); i++)
        mArea->AppendLine(names[i]);

    if (DAT_008ada00) {
        mClass->DeleteAllEntries();
        mClasses.push_back(0);
        for (i = 1; i < kUnitClassCount; i++) {
            EEUnitClass *unitClass = EEUnitClass::DAT_009418a0[i];

            if (unitClass != NULL && unitClass->mClassType != 9 && unitClass->mClassType != 12 && unitClass->mField_318 == true)
                mClasses.push_back(i);
        }
        std::sort(mClasses.begin(), mClasses.end(), ClassNameOrder());
        gResource->GetString(0x32c8, text);
        mClass->AppendLine(text);
        for (i = 1; i < mClasses.size(); i++) {
            gResource->GetString(EEUnitClass::DAT_009418a0[mClasses[i]]->GetNameString(), text);
            mClass->AppendLine(text);
        }
        DAT_008ada00 = false;
    }

    mState->DeleteAllEntries();
    for (i = 0; i < 16002; i++) {
        switch (i) {
        case 1000:
        case 1002:
        case 1003:
        case 1006:
        case 1008:
        case 1009:
        case 1012:
        case 1013:
        case 1017:
        case 2001:
        case 2004:
        case 2011:
        case 2017:
        case 2021:
        case 4002:
        case 4004:
        case 4012:
        case 4026:
        case 5000:
        case 6001:
        case 6002:
        case 10003:
        case 15000:
        case 15001: {
            std::map<U32, UString>::iterator state = EEUnitAction::DAT_00941858.find(i);

            if (state != EEUnitAction::DAT_00941858.end())
                mState->AppendLine(UWideString((*state).second));
            break;
        }
        }
    }
}

#ifdef PORT
// A range the wrong way round: the original makes the end the same as the start
static void PutInOrder(UIEditBox *from, UIEditBox *to)
{
    S32 first = from->GetTextAsInt(0);
    S32 last = to->GetTextAsInt(0);

    if (last < first) {
        from->SetText(last);
        to->SetText(first);
    }
}
#endif

void EESETSObject::FUN_0056d919()
{
    std::vector<U32> units;
    UString state;
    UWideString name;
    U32 unitClass;
    EESMObject *object = SCENARIO->FUN_00579460(mSelection + 1);

    name = gUIManager->GetScenarioEditor()->GetTriggerScreen()->FUN_0056f4af();
    object->FUN_005b8f23(name);
    object->mUnknown80 = mSelect->GetIsChecked();
    object->FUN_005b90a3(mUnits);
#ifdef PORT
    PutInOrder(mFrom, mTo);
#endif
    if (mTo->GetTextAsInt(0) < mFrom->GetTextAsInt(0))
        mTo->SetText(mFrom->GetTextAsInt(0));
    else if (mFrom->GetTextAsInt(0) > mTo->GetTextAsInt(0))
        mFrom->SetText(mTo->GetTextAsInt(0));
    object->mCountFrom = mFrom->GetTextAsInt(0);
    object->mCountTo = mTo->GetTextAsInt(0);
    object->mUnknown81 = mFindsAnew->GetIsChecked();
    object->mPlayers = mPlayers->FUN_00586d28();
    object->mType = mType->GetSelection() < kFirstSet ? mType->GetSelection() : mSets[mType->GetSelection() - kFirstSet] + kFirstSet;
    unitClass = mClass->GetSelection();
    if (unitClass == -1)
        unitClass = 0;
    object->mDbObject = mClasses[unitClass];
    object->FUN_005b8fb2(mAmong->GetSelection());

    object->mInArea = mInArea->GetCheckState();
    object->mIsNear = mIsNear->GetCheckState();
    object->mInRange = mInRange->GetCheckState();
    object->mUnknown74 = mIsVisible->GetCheckState();
    object->mUnknown78 = mIsDoing->GetCheckState();
    object->mUnknown7c = mIsSelected->GetCheckState();
    if (mArea->GetSelection() != -1)
        object->mArea = mArea->GetSelection();
    else
        object->mInArea = kCheckOff;
    object->mDistance = mDistance->GetSelection();
    if (mNearObject->GetSelection() != -1)
        object->mNearObject = mNearObject->GetSelection();
    else
        object->mIsNear = kCheckOff;
    object->mProperty = mProperty->GetSelection();
#ifdef PORT
    PutInOrder(mRangeFrom, mRangeTo);
#endif
    if (mRangeTo->GetTextAsInt(0) < mRangeFrom->GetTextAsInt(0))
        mRangeTo->SetText(mRangeFrom->GetTextAsInt(0));
    else if (mRangeFrom->GetTextAsInt(0) > mRangeTo->GetTextAsInt(0))
        mRangeFrom->SetText(mRangeTo->GetTextAsInt(0));
    object->mRangeFrom = mRangeFrom->GetTextAsInt(0);
    object->mRangeTo = mRangeTo->GetTextAsInt(0);
    object->mInPercent = mInPercent->GetIsChecked();
    object->mUnknown58 = mVisiblePlayers->FUN_00586d28();
    state = mState->GetListBox()->GetData(mState->GetSelection());
    object->mUnknown5c = (*EEUnitAction::DAT_00941868.find(state)).second;
    SPEND(3, units.size());
    object->mUnknown60 = mSelectedPlayers->FUN_00586d28();
}

void EESETSObject::FUN_0056da2f(std::vector<UWideString> &names)
{
    SCENARIO->FUN_005a365b(names);
}

bool EESETSObject::FUN_0058223d()
{
    return mSelect->GetIsChecked();
}

void EESETSObject::FUN_0056da41()
{
    HIDE(mSelect);
    HIDE(mFind);
    HIDE(mFrom);
    HIDE(mTo);
    HIDE(mFromLabel);
    HIDE(mToLabel);
    HIDE(mFindsAnew);
    HIDE(mPlayersLabel);
    HIDE(mPlayers);
    HIDE(mTypeLabel);
    HIDE(mType);
    HIDE(mClassLabel);
    HIDE(mClass);
    HIDE(mAmongLabel);
    HIDE(mAmong);
    HIDE(mUnitsLabel);
    HIDE(mUnitList);
}

#define CHOOSE(list, line)                                                                                            \
    if (line < list->GetListBox()->GetLineCount())                                                                    \
        list->SetCurrentSelection(line);                                                                              \
    else if (list->GetListBox()->GetLineCount() > 0)

void EESETSObject::FUN_0056da64()
{
    std::vector<UWideString> names;
    std::vector<UWideString> states;
    std::vector<U32> units;
    EEUIFScenarioEditor *form = (EEUIFScenarioEditor *)mInArea->GetForm();
    EESMObject *object;
    U32 type;
    U32 i;

    mNearObject->DeleteAllEntries();
    mAmong->DeleteAllEntries();
    SCENARIO->FUN_005a371b(names);
    for (i = 0; i < names.size(); i++) {
        mNearObject->AppendLine(names[i]);
        mAmong->AppendLine(names[i]);
    }

    object = SCENARIO->FUN_00579460(mSelection + 1);
    gUIManager->GetScenarioEditor()->GetTriggerScreen()->mName->SetText(object->mName);
    if (object->mUnknown80)
        mSelect->Check();
    else
        mFind->Check();
    object->FUN_005b7b02(units);
    form->FUN_0058f623();
    mUnits.clear();
    for (i = 0; i < units.size(); i++) {
        EEUnit *unit = EEWorld::DAT_00918300.GetUnit(units[i]);

        if (unit != NULL)
            form->FUN_0058e1e7(unit);
    }
    mFrom->SetText(object->mCountFrom);
    mTo->SetText(object->mCountTo);
    mFindsAnew->SetChecked(object->mUnknown81);
    mPlayers->FUN_00586d87(object->mPlayers);

    type = object->mType;
    if (type >= kFirstSet) {
        if (std::find(mSets.begin(), mSets.end(), type - kFirstSet) != mSets.end())
            type = std::find(mSets.begin(), mSets.end(), object->mType - kFirstSet) - mSets.begin() + kFirstSet;
        else
            type = 0;
    }
    if (type < mType->GetListBox()->GetLineCount())
        mType->SetCurrentSelection(type);
    else
        mType->SetCurrentSelection(0);
    mClass->SetCurrentSelection(0);
    for (i = 0; i < mClasses.size(); i++) {
        if (mClasses[i] == object->mDbObject) {
            mClass->SetCurrentSelection(i);
            break;
        }
    }

    mInArea->SetCheckState(object->mInArea);
    mIsNear->SetCheckState(object->mIsNear);
    mInRange->SetCheckState(object->mInRange);
    mIsVisible->SetCheckState(object->mUnknown74);
    mIsDoing->SetCheckState(object->mUnknown78);
    mIsSelected->SetCheckState(object->mUnknown7c);
    CHOOSE(mArea, object->GetArea())
        mArea->SetCurrentSelection(0);
    mDistance->SetCurrentSelection(object->mDistance);
    CHOOSE(mNearObject, object->GetNearObject())
        mNearObject->SetCurrentSelection(0);
#ifdef PORT
    CHOOSE(mAmong, object->GetAmongObject())
        mAmong->SetCurrentSelection(0);
#else
    CHOOSE(mAmong, object->GetAmongObject())
        mNearObject->SetCurrentSelection(0);    // the wrong list (docs/BUGS.md)
#endif
    mProperty->SetCurrentSelection(object->mProperty);
    mRangeFrom->SetText(object->mRangeFrom);
    mRangeTo->SetText(object->mRangeTo);
    mInPercent->SetChecked(object->mInPercent);
    mVisiblePlayers->FUN_00586d87(object->mUnknown58);

    states = mState->GetListBox()->GetDataArray();
    for (i = 0; i < states.size(); i++) {
        std::map<U32, UString>::iterator state = EEUnitAction::DAT_00941858.find((S32)object->mUnknown5c);

        if (state != EEUnitAction::DAT_00941858.end() && states[i] == (*state).second) {
            mState->SetCurrentSelection(i);
            goto chosen;
        }
    }
    mState->SetCurrentSelection(0);
chosen:
    mSelectedPlayers->FUN_00586d87(object->mUnknown60);
    SPEND(10, SCENARIO->mObjects.size());
    FUN_0058281d();
}

void EESETSObject::FUN_0056dbe0()
{
    SCENARIO->FUN_005a081f();
}

void EESETSObject::FUN_0058281d()
{
    UWideString name;
    UWideString word;
    UWideString units;
    UWideString number;
    EEUIFScenarioEditor *form = (EEUIFScenarioEditor *)mSelectUnits->GetForm();
    EESMObject *object;
    U32 count;
    U32 unitID;
    U32 i;

    if (mSelect->GetIsChecked()) {
        mUnitList->DeleteAllEntries();
        count = form->FUN_005604a1();
        mUnits.resize(count);
        for (i = 0; i < count; i++) {
            gResource->GetString(form->GetSelected(i)->mClass->GetNameString(), name);
            mUnitList->AppendLine(name);
            unitID = form->GetSelected(i)->mUnitID;
            mUnits[i] = unitID;
        }
    }

    object = SCENARIO->FUN_00579460(mSelection + 1);
    if (object != NULL) {
        UWideString &objectName = object->mName;

        name = objectName;
        if (name.GetLength() > 0 && name[0] == '<') {
            if (mSelect->GetIsChecked() == true) {
                if (form->FUN_005604a1() > 0) {
                    gResource->GetString(form->GetSelected(0)->mClass->GetNameString(), word);
                    sprintf(number, "%d", form->GetSelected(0)->mUnitID % 1000);
                    word = UWideString(word + number);
                } else
                    gResource->GetString(0x32c9, word);
                if (form->FUN_005604a1() > 1)
                    word = word + "+";
            } else {
                S32 among = mAmong->GetSelection();

                if (among == 0) {
                    if (mClass->GetSelection() == 0) {
                        if (mType->GetSelection() == 0) {
                            word = mPlayers->GetListBox()->GetData(mPlayers->GetSelection());
                            word += " ";
                            gResource->GetString(0x5033, units);
                            word += units;
                        } else
                            word = mType->GetListBox()->GetData(mType->GetSelection());
                    } else
                        word = mClass->GetListBox()->GetData(mClass->GetSelection());
                } else {
                    UWideString start("#:");

                    word = start + SCENARIO->FUN_00579460(among)->mName;
                }
                if (mFindsAnew->GetIsChecked() == true)
                    word = word + "*";
            }
            {
                UWideString open("<");

                name = open + word + ">";
            }
            object->FUN_005b8f23(name);
    SPEND(2, SCENARIO->mObjects.size());
            INLINE_SCREEN->mName->SetText(objectName);
        }
    }
}

void EESETSObject::FUN_00582c2a(UITriStateCheckBox *box)
{
    U32 isShown = box->GetCheckState() != kCheckOff;

    switch (box->GetID()) {
    case kTriggersObjectInArea:
        mArea->SetDisplayMode(isShown);
        break;
    case kTriggersObjectIsNear:
        mNearObject->SetDisplayMode(isShown);
        break;
    case kTriggersObjectInRange:
        mProperty->SetDisplayMode(isShown);
        mRangeFrom->SetDisplayMode(isShown);
        mRangeFromLabel->SetDisplayMode(isShown);
        mRangeTo->SetDisplayMode(isShown);
        mRangeToLabel->SetDisplayMode(isShown);
        mPercentLabel->SetDisplayMode(isShown);
        mInPercent->SetDisplayMode(isShown);
        break;
    case kTriggersObjectIsVisible:
        mVisiblePlayers->SetDisplayMode(isShown);
        break;
    case kTriggersObjectIsDoing:
        mState->SetDisplayMode(isShown);
        break;
    case kTriggersObjectIsSelected:
        mSelectedPlayers->SetDisplayMode(isShown);
        break;
    }
}

void EESETSObject::FUN_0056dc8d()
{
    SHOW(mSelect);
    SHOW(mFind);
    FUN_0058196e();
}

void EESETSObject::FUN_0056dccf(const GE2DPoint &mouse)
{
    if (DAT_00919470.GetViewRectangle().Contains(mouse) && mSelect->GetIsChecked()
        && (UIManager::GetLMouseButton()->JustPressed() || UIManager::GetRMouseButton()->JustPressed()))
        mSelectUnits->FUN_00643852(mouse);
}
