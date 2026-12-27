#include "EESEUITechListBox.h"

#include "../lle/GERasterizer.h"
#include "../lle/GERhombus.h"
#include "../lle/UICheckBox.h"
#include "../lle/UIForm.h"
#include "../lle/UIRadioButton.h"
#include "../lle/UIScrollBar.h"
#include "../lle/UResourceFile.h"
#include "EEPlayer.h"
#include "EESEPlayerControls.h"
#include "EESEPlayerScreen.h"
#include "EETechTree.h"
#include "EEUIFScenarioEditor.h"
#include "EEUIManager.h"
#include "EEUnitClass.h"
#include "EmpireEarth.h"

#include <algorithm>

// The compiler inlines so much in a function, and no more: the original has something that is gone
// but counts (docs/GAMECODE.md)
#define SPEND4(items) (items).size(), (items).size(), (items).size(), (items).size()
#define SPEND16(items) SPEND4(items), SPEND4(items), SPEND4(items), SPEND4(items)

// The orders of the technologies' ids, by the names of what they make or by their own, by their
// epochs first or not. These are our names
class TechObjectEpochLess {
public:
    bool operator()(const S32 &first, const S32 &second) const
    {
        UWideString firstName;
        UWideString secondName;

        gResource->GetString(EEUnitClass::DAT_009418a0[DAT_00917de8.FUN_004019a1(first)->mData->mObject]->GetNameString(), firstName);
        gResource->GetString(EEUnitClass::DAT_009418a0[DAT_00917de8.FUN_004019a1(second)->mData->mObject]->GetNameString(), secondName);
        return TechEpoch(first) < TechEpoch(second) || TechEpoch(first) == TechEpoch(second) && firstName < secondName;
    }
};

class TechNameEpochLess {
public:
    bool operator()(const S32 &first, const S32 &second) const
    {
        UWideString firstName;
        UWideString secondName;

        const TechData_005bd8cf *firstData = DAT_00917de8.FUN_004019a1(first)->mData;
        gResource->GetString(firstData->mNameString, firstName);
        const TechData_005bd8cf *secondData = DAT_00917de8.FUN_004019a1(second)->mData;
        gResource->GetString(secondData->mNameString, secondName);
        return TechEpoch(first) < TechEpoch(second) || TechEpoch(first) == TechEpoch(second) && firstName < secondName;
    }
};

class TechObjectLess {
public:
    bool operator()(const S32 &first, const S32 &second) const
    {
        UWideString firstName;
        UWideString secondName;

        gResource->GetString(EEUnitClass::DAT_009418a0[DAT_00917de8.FUN_004019a1(first)->mData->mObject]->GetNameString(), firstName);
        gResource->GetString(EEUnitClass::DAT_009418a0[DAT_00917de8.FUN_004019a1(second)->mData->mObject]->GetNameString(), secondName);
        return firstName < secondName;
    }
};

class TechNameLess {
public:
    bool operator()(const S32 &first, const S32 &second) const
    {
        UWideString firstName;
        UWideString secondName;

        const TechData_005bd8cf *firstData = DAT_00917de8.FUN_004019a1(first)->mData;
        gResource->GetString(firstData->mNameString, firstName);
        const TechData_005bd8cf *secondData = DAT_00917de8.FUN_004019a1(second)->mData;
        gResource->GetString(secondData->mNameString, secondName);
        return firstName < secondName;
    }
};

EESEUITechListBox::EESEUITechListBox(U32 id, std::vector<UWideString> &lines, GEFont *font, bool autoSelect,
                                     const GE2DPoint &location, U32 width, U32 height, UIForm *form, U32 index,
                                     U32 borderThickness)
    : UILBString(id, lines, font, autoSelect, GERectangle(location, width, height), form, index, borderThickness)
{
    GetSelectedBackground()->SetColor(GEColor(0.0f, 0.38f, 0.0f));
}

void EESEUITechListBox::FUN_005874d3(S32 id)
{
    mTechnologies.push_back(id);
}

S32 EESEUITechListBox::CopyData()
{
    EETechTree *techTree = gUIManager->GetScenarioEditor()->FUN_00589864()->FUN_005898b3()->mTechTree;
    S32 result = UILBString::CopyData();
    U32 selected;

    mTechnologies.size(), mTechnologies.size();
    mTechnologies.size(), mTechnologies.size(), mTechnologies.size(), mTechnologies.size(), mTechnologies.size(), mTechnologies.size();
    mUnknown14c.clear();
    if (result == 0) {
        U32 first;
        U32 end;

        if (mScrollBar != NULL) {
            first = mScrollBar->GetSlider()->GetCurrentRangeValue();
            end = first + mNumberLinesDisplayed;
        } else {
            first = 0;
            end = GetNumLines();
        }
        if (GetCurrentSelection(selected) == 0) {
            for (U32 i = first; i < end; i++) {
                EETechTreeNode *node = techTree->FUN_004019a1(mTechnologies[i]);

                if (i != selected) {
                    if (GetID() == kTechnologiesAvailable) {
                        if (node->FUN_005bf080(mTechnologies[selected]))
                            mUnknown14c.push_back(i - first);
                    } else {
                        if (techTree->FUN_004019a1(mTechnologies.begin()[selected])->FUN_005bf080(node->mData->mId))
                            mUnknown14c.push_back(i - first);
                    }
                }
            }
        }
    }
    return result;
}

void EESEUITechListBox::FUN_00587645()
{
    mTechnologies.clear();
    DeleteAllEntries();
}

S32 EESEUITechListBox::DrawPolygons()
{
    GERhombus background;
    GERectangle rectangle;
    S32 result = UILBString::DrawPolygons();

    if (mUnknown14c.size() > 0) {
        background.SetColor(GEColor(0.0f, 0.0f, 1.0f));
        rectangle.SetLeft(mCopiedTextRectangle.GetLeft());
        rectangle.SetRight(mCopiedTextRectangle.GetRight());
        for (U32 i = 0; i < mUnknown14c.size(); i++) {
            rectangle.SetTop((U32)(mUnknown14c.begin()[i] * mLineHeight) + mCopiedTextRectangle.GetTop());
            rectangle.SetBottom(mLineHeight + rectangle.GetTop());
            background.SetRectangle(rectangle);
            result = GetRasterizer()->Draw(&background, GetScreenIndex());
        }
    }
    return result;
}

void EESEUITechListBox::FUN_00587781(U32 first, U32 last)
{
    S32 next = kNoTechnology;
    EESEUITechListBox *other = (EESEUITechListBox *)gUIManager->GetScenarioEditor()->GetControlById(
        GetID() == kTechnologiesAvailable ? kTechnologiesUnavailable : kTechnologiesAvailable);
    EETechTree *techTree = gUIManager->GetScenarioEditor()->GetPlayerScreen()->FUN_005898b3()->mTechTree;
    bool hasReached = false;
    U32 selected;
    S32 otherSelected;
    std::vector<S32>::iterator at;

    if (other->GetCurrentSelection(selected) == 0)
        otherSelected = other->mTechnologies[selected];
    else
        otherSelected = kNoTechnology;
    for (at = mTechnologies.begin() + first; at != mTechnologies.begin() + last + 1; ++at) {
        techTree->FUN_004019a1(*at)->FUN_005bf3b3(GetID() == kTechnologiesAvailable, true);
        S32 epoch = techTree->FUN_004019a1(*at)->mEpoch;
        if (epoch <= techTree->GetCurrentEpoch())
            hasReached = true;
    }
    if (hasReached == true) {
        U32 player = techTree->FUN_005bc148()->GetPlayerNumber();

        gUIManager->GetScenarioEditor()->GetPlayerScreen()->FUN_00566417(player, false);
    }
    for (at = mTechnologies.begin() + last; at != mTechnologies.end(); ++at)
        if (techTree->FUN_004019a1(*at)->mIsObsoleteInEditor == (mID != kTechnologiesAvailable)) {
            next = *at;
            break;
        }
    if (next == kNoTechnology)
        for (at = mTechnologies.begin() + first; at != mTechnologies.begin(); --at)
            if (techTree->FUN_004019a1(*at)->mIsObsoleteInEditor == (mID != kTechnologiesAvailable)) {
                next = *at;
                break;
            }
    gUIManager->GetScenarioEditor()->FUN_00589864()->FUN_0056676c();
    if (next < kNoTechnology) {
        at = std::find(mTechnologies.begin(), mTechnologies.end(), next);
        ChangeSelectionIndex(at - mTechnologies.begin(), false, true);
    } else
        ChangeSelectionIndex(0, false, true);
    if (otherSelected < kNoTechnology) {
        at = std::find(other->mTechnologies.begin(), other->mTechnologies.end(), otherSelected);
        other->ChangeSelectionIndex(at - other->mTechnologies.begin(), false, true);
    } else
        other->ChangeSelectionIndex(0, false, true);
}

void EESEUITechListBox::FUN_00587a5f()
{
    UWideString text;
    UWideString name;
    S32 count = mTechnologies.size();
    bool showsEpochs = ((UICheckBox *)mForm->GetControlById(kPlayersDisplayEpoch))->GetIsChecked();
    bool isWithoutObject = ((UIRadioButton *)mForm->GetControlById(kPlayersUnitTypeFirst + 3))->GetIsChecked();
    U32 selected;

    if (showsEpochs) {
        if (!isWithoutObject)
            std::sort(mTechnologies.begin(), mTechnologies.end(), TechObjectEpochLess());
        else
            std::sort(mTechnologies.begin(), mTechnologies.end(), TechNameEpochLess());
    } else {
        if (!isWithoutObject)
            std::sort(mTechnologies.begin(), mTechnologies.end(), TechObjectLess());
        else
            std::sort(mTechnologies.begin(), mTechnologies.end(), TechNameLess());
    }
    mTechnologies.size(), mTechnologies.size(), mTechnologies.size(), mTechnologies.size(), mTechnologies.size(), mTechnologies.size(), mTechnologies.size(), mTechnologies.size(), mTechnologies.size(), mTechnologies.size(), mTechnologies.size(), mTechnologies.size(), mTechnologies.size(), mTechnologies.size(), mTechnologies.size(), mTechnologies.size(), mTechnologies.size(), mTechnologies.size(), mTechnologies.size(), mTechnologies.size(), mTechnologies.size(), mTechnologies.size(), mTechnologies.size(), mTechnologies.size(), mTechnologies.size(), mTechnologies.size(), mTechnologies.size(), mTechnologies.size(), mTechnologies.size(), mTechnologies.size(), mTechnologies.size(), mTechnologies.size(), mTechnologies.size(), mTechnologies.size(), mTechnologies.size(), mTechnologies.size(), mTechnologies.size(), mTechnologies.size(), mTechnologies.size(), mTechnologies.size();
    DeleteAllEntries();
    if (showsEpochs) {
        for (S32 i = 0; i < count; i++) {
            EETechTreeNode *node = DAT_00917de8.FUN_004019a1(mTechnologies[i]);

            sprintf(text, "%d: ", TechEpoch(node->mData->mId) + 1);
            if (!isWithoutObject)
                gResource->GetString(EEUnitClass::DAT_009418a0[node->mData->mObject]->GetNameString(), name);
            else
                gResource->GetString(node->mData->mNameString, name);
            text += name;
            AppendLine(text);
        }
    } else {
        for (S32 i = 0; i < count; i++) {
            EETechTreeNode *node = DAT_00917de8.FUN_004019a1(mTechnologies[i]);

            if (!isWithoutObject)
                gResource->GetString(EEUnitClass::DAT_009418a0[node->mData->mObject]->GetNameString(), text);
            else
                gResource->GetString(node->mData->mNameString, text);
            AppendLine(text);
        }
    }
    if (GetLineCount() > 0) {
        GetCurrentSelection(selected);
        if (mScrollBar != NULL)
            mScrollBar->SetCurrentRangeValue(selected);
    }
}
