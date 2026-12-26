#include "EEUIBUpgrade.h"

#include "../lle/SESoundManager.h"
#include "../lle/TMTimer.h"
#include "../lle/UIForm.h"
#include "../lle/UIManager.h"
#include "../lle/UITextLabel.h"
#include "../lle/UResourceFile.h"
#include "EEAUpgradeImprovement.h"
#include "EEComplexUnit.h"
#include "EEPlayer.h"
#include "EESelectedGroup.h"
#include "EESoundObject.h"
#include "EETechTree.h"
#include "EEUIFScenarioEditor.h"
#include "EEUnitClass.h"
#include "EEUnitClassImprovement.h"
#include "EEUnitClassUpgrade.h"
#include "EEUserInterface.h"
#include "EEWorld.h"
#include "EEWorldTable.h"
#include "EmpireEarth.h"

const U32 kSoundUpgrade = 0x207;                // (our names)
const U32 kSoundCannot = 0x208;
const S32 kStringCannotImprove = 0x7544;
const S32 kStringNotOwn = 0x7546;

static const float DAT_00833c9c = 0.15f;        // how much of the background is seen; three times that of the border

#define PLAY(sound) \
    gSoundManager->Play(EESoundObject::FUN_00405a58(sound)->GetSound(), 1.0f, 0.0f, 1.0f, false, NULL)

EEUIBUpgrade::EEUIBUpgrade(U32 id, const GE2DPoint &location, U32 width, U32 height, UIForm *form, U32 index,
    bool isEditor, U32 borderThickness)
    : UIButton(id, NULL, NULL, NULL, GERectangle(location, width, height), form, index, borderThickness)
{
    mIsEditor = isEditor;
    mCount = 0;
    mHelpLevel = 0;
    mWhenSaid = 0;
    mLabel = NULL;
    UIControl::SetBgOpacity(DAT_00833c9c);
    SetBorderOpacity(DAT_00833c9c * 3.0f);
    SetBorderThickness(1);
    mIsFinal = false;
}

void EEUIBUpgrade::ButtonDown()
{
    if (!FUN_0064050d())
        UIButton::ButtonDown();
    mForm->UpdateHelpString();
}

void EEUIBUpgrade::ButtonUp()
{
    UWideString text;
    EEUnit *unit = NULL;

    if (FUN_00640476(&unit, &text)) {
        if (unit != NULL) {
            PLAY(kSoundUpgrade);
            (new EEAUpgradeImprovement(unit, mImprovement, true, !mIsEditor))->Dereference();
        }
    } else if (!FUN_0064050d()) {
        PLAY(kSoundCannot);
        if (text.GetLength() > 0) {
            if (TMGetTime() - mWhenSaid > DAT_00917bb0.GetField_10(75)) {
                gUserInterfaceThread->FUN_00661f79(text, 0);
                mWhenSaid = TMGetTime();
            }
        }
    }
    mForm->UpdateHelpString();
    if (mState == kButtonPressed)
        UIButton::ButtonUp();
}

S32 EEUIBUpgrade::CopyData()
{
    S32 result = UIButton::CopyData();
    if (result == 0 && mLabel != NULL) {
        mForm->GetManager()->AddDirtyRectangle(mLabel->GetRectangle(), mForm);
        result = mLabel->CopyData();
    }
    return result;
}

S32 EEUIBUpgrade::DrawText()
{
    S32 result = UIButton::DrawText();
    if (result == 0 && mLabel != NULL)
        result = mLabel->DrawText();
    return result;
}

bool EEUIBUpgrade::FUN_00640476(EEUnit **unit, UWideString *text)
{
    bool result = false;

    if (!mIsEditor) {
        EESelectedGroup *selection = EEWorld::DAT_00918300.GetOwnPlayer()->mPredictedSelection;
        if (selection != NULL) {
            EEUnit *selected = selection->FUN_004039d7();
            if (selected != NULL && EEWorld::DAT_00918300.mUnknownb9b == true
                && selected->GetPlayer()->FUN_00555575(selected->GetClass()->GetIndex(), mImprovement, text)) {
                result = true;
                *unit = selected;
            }
        }
    } else {
        *unit = ((EEUIFScenarioEditor *)mForm)->FUN_00597169();
        if (*unit != NULL
            && (*unit)->GetUpgrade()->GetCanImprove(mImprovement) == true)
            result = true;
    }
    return result;
}

bool EEUIBUpgrade::FUN_0064050d()
{
    bool result = true;

    if (!mIsEditor) {
        EESelectedGroup *selection = EEWorld::DAT_00918300.GetOwnPlayer()->mPredictedSelection;
        if (selection != NULL) {
            EEUnit *unit = selection->FUN_004039d7();
            if (unit != NULL && EEWorld::DAT_00918300.mUnknownb9b == true
                && !unit->GetPlayer()->FUN_00556c16(unit->GetClass()->GetIndex(), mImprovement)
                && unit->GetClass()->GetUpgradeTable()->GetStep(mImprovement) > 0.0f)
                result = false;
        }
    } else {
        EEUnit *unit = ((EEUIFScenarioEditor *)mForm)->FUN_00597169();
        if (unit != NULL
            && unit->GetUpgrade()->GetCanImprove(mImprovement) == true)
            result = false;
    }
    return result;
}

bool EEUIBUpgrade::GetHelpString(UWideString &text) const
{
    UWideString part;
    bool result = true;

    if (!mIsEditor) {
        if (EEWorld::DAT_00918300.GetOwnPlayer()->mPredictedSelection->FUN_0055d82a() != 0) {
            if (EEWorld::DAT_00918300.mUnknownb9b == true) {
                if (mImprovement != kUpgradeNone) {
                    EEComplexUnit *unit = EEWorld::DAT_00918300.GetOwnPlayer()->mPredictedSelection->FUN_0055d81b(0);
                    unit->GetUpgrade()->FUN_00627915(part, mImprovement);
                    text += part;
                    EEUCUpgradeTable *table = unit->GetClass()->GetUpgradeTable();
                    if (table->GetStep(mImprovement) > 0.0f
                        && !unit->GetPlayer()->FUN_00556c16(unit->GetClass()->GetIndex(), mImprovement)) {
                        S32 level = unit->GetPlayer()->FUN_00556b41(unit->GetClass()->GetIndex(), mImprovement);
                        unit->GetUpgrade()->FUN_006278fd(part, mImprovement, level);
                        text += part;
                        text += ": ";
                        EETechTree *technologies = EEWorld::DAT_00918300.GetOwnPlayer()->GetTechTree();
                        EETechTreeNode *node = technologies->FUN_004019a1(
                            EEUnitClass::GetTechOf(unit->GetClass()->GetIndex()));
                        if (node != NULL) {
                            node->FUN_005be9f9(part, unit->GetClass()->GetIndex(), table->GetCost(mImprovement) * level);
                            text += part;
                        } else {
                            text += "No Technology Node Associated With This Object";
                        }
                    } else {
                        text += " ";
                        gResource->GetString(kStringCannotImprove, part);
                        text += part;
                    }
                } else {
                    UIControl::GetHelpString(text);
                }
            } else {
                gResource->GetString(kStringNotOwn, part);
                text = part;
            }
        } else {
            result = false;
        }
    } else {
        EEComplexUnit *unit = ((EEUIFScenarioEditor *)mForm)->FUN_00597169()->GetComplexUnit();
        if (unit != NULL) {
            if (unit->GetUpgrade()->GetCanImprove(mImprovement)) {
                S32 level = unit->GetPlayer()->FUN_00556b41(unit->GetClass()->GetIndex(), mImprovement);
                unit->GetUpgrade()->FUN_00627915(part, mImprovement);
                text = part;
                unit->GetUpgrade()->FUN_006278fd(part, mImprovement, level);
                text += " ";
                text += part;
            } else {
                text += " ";
                gResource->GetString(kStringCannotImprove, part);
                text += part;
            }
        } else {
            result = false;
        }
    }
    return result;
}

S32 EEUIBUpgrade::MouseMove(const GE2DPoint &location)
{
    UWideString text;
    UIForm *form = mForm;

    if (EEWorld::DAT_00918300.GetOwnPlayer()->mPredictedSelection->FUN_0055d82a() != 0) {
        if (mImprovement != kUpgradeNone) {
            EEComplexUnit *unit = EEWorld::DAT_00918300.GetOwnPlayer()->mPredictedSelection->FUN_0055d81b(0);
            if (unit->GetPlayer()->FUN_00556b41(unit->GetClass()->GetIndex(), mImprovement) != mHelpLevel) {
                mHelpLevel = unit->GetPlayer()->FUN_00556b41(unit->GetClass()->GetIndex(), mImprovement);
                GetHelpString(text);
                if (form->GetHelpTextLabel() != NULL)
                form->GetHelpTextLabel()->SetText(text);
            }
        } else {
            UIControl::GetHelpString(text);
            if (form->GetHelpTextLabel() != NULL)
                form->GetHelpTextLabel()->SetText(text);
        }
    }
    return UIButton::MouseMove(location);
}

void EEUIBUpgrade::MouseOver()
{
    EEUnit *unit = NULL;
    if (FUN_00640476(&unit, NULL))
        UIButton::MouseOver();
}

S32 EEUIBUpgrade::MouseRButtonDown()
{
    CaptureMouse();
    ButtonDown();
    return 0;
}

S32 EEUIBUpgrade::MouseRButtonUp()
{
    EEUnit *unit = NULL;

    if (mRectangle.Contains(GetMouseLocation())) {
        if (!mIsEditor) {
            EESelectedGroup *selection = EEWorld::DAT_00918300.GetOwnPlayer()->mPredictedSelection;
            if (selection != NULL)
                unit = selection->FUN_004039d7();
        } else {
            unit = ((EEUIFScenarioEditor *)mForm)->FUN_00597169();
        }
        if (unit != NULL)
            (new EEAUpgradeImprovement(unit, mImprovement, false, !mIsEditor))->Dereference();
    }
    mForm->UpdateHelpString();
    unit = NULL;
    if (FUN_00640476(&unit, NULL))
        UIButton::ButtonUp();
    ReleaseCapturedMouse();
    return 0;
}

void EEUIBUpgrade::SetDirty(bool isDirty)
{
    if (isDirty == true && mLabel != NULL)
        mLabel->SetDirty(true);
    UIControl::SetDirty(isDirty);
}

void EEUIBUpgrade::FUN_00640aa3(const UWideString &text)
{
    if (mLabel != NULL && text != mLabel->GetText(0)) {
        mLabel->SetText(text);
        SetDirty(true);
    }
    if (mIsFinal != FUN_0064050d()) {
        mIsFinal = FUN_0064050d();
        if (!mIsFinal) {
            SetBgOpacity(DAT_00833c9c);
            SetBorderOpacity(DAT_00833c9c * 3.0f);
            SetBorderThickness(1);
        } else {
            SetBgOpacity(0.0f);
            SetBorderThickness(0);
        }
        SetDirty(true);
    }
}

S32 EEUIBUpgrade::MouseLButtonDown()
{
    return UIButton::MouseLButtonDown();
}
