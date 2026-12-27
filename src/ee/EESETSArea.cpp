#include "EESETSArea.h"

#include "../lle/GE3DLine.h"
#include "../lle/GEFont.h"
#include "../lle/GEText.h"
#include "../lle/GEWindow.h"
#include "../lle/ISEntity.h"
#include "../lle/UIButton.h"
#include "../lle/UIComboBox.h"
#include "../lle/UIEditBox.h"
#include "../lle/UIForm.h"
#include "../lle/UIManager.h"
#include "../lle/UITextLabel.h"
#include "../lle/UResourceFile.h"
#include "Class_005900bb.h"
#include "EEAScroll.h"
#include "EEMap.h"
#include "EEMouse.h"
#include "EEScenarioManager.h"
#include "EESEAPaintArea.h"
#include "EESETriggerScreen.h"
#include "EESMArea.h"
#include "EEUIFScenarioEditor.h"
#include "EEUIManager.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "RTSTile.h"

#define TEXT_COLOR GEColor(254.0f / 255.0f, 247.0f / 255.0f, 32.0f / 255.0f)
#define SCENARIO EEWorld::DAT_00918300.GetScenarioManager()

EESETSArea::EESETSArea(GEFont *font, UIForm *form, U32 &index)
{
    std::vector<UWideString> kinds;
    UWideString text;
    UIEvent *event;
    GEText *label;
    GE2DPoint location;
    S32 i;

    gResource->GetString(0x7676, text);
    location.SetXY(329.0f, 412.0f);
    mLabel = new UITextLabel(text, font, kTriggersAreaLabel, GERectangle(location, 250.0f, 20.0f), form, 0, index, 0);
    mLabel->SetBgOpacity(0.4f);
    mLabel->SetAlignment(1);
    label = mLabel->GetGEText();
    label->SetFgColor(GEColor(1.0f, 0.0f, 0.0f));
    label->SetIsTransparent(true);
    form->AddControl(mLabel, kTriggersGroupAreas);
    index++;

    kinds.clear();
    for (i = 0x77ec; i <= 0x77ee; i++) {
        gResource->GetString(i, text);
        kinds.push_back(text);
    location.SetXY(329.0f, 336.0f);
    }
    mKind = new UIComboBox(kTriggersAreaKind, kComboBoxLabel, kinds, font, GERectangle(location, 250.0f, 20.0f), 100, form, index, 0x100, 0);
    mKind->SetBgOpacity(1.0f);
    mKind->SetTextBoxBgOpacity(0.4f);
    mKind->SetListBoxAlwaysDirty(true);
    mKind->GetGEText()->SetFgColor(TEXT_COLOR);
    mKind->GetGEText()->SetIsTransparent(true);
    event = new EESEEAreaCheck;
    mKind->SetTriggerEvent(kTriggerSelectionChanged, event);
    event->Dereference();
    form->AddControl(mKind, kTriggersGroupAreas);
    index++;

    gResource->GetString(0x7675, text);
    location.SetXY(329.0f, 412.0f);
    mCenter = new UIButton(kTriggersAreaCenter, NULL, NULL, NULL, GERectangle(location, 250.0f, 20.0f), form, index, 2);
    mCenter->SetBgOpacity(0.4f);
    event = new EESEECenterCameraOnArea;
    mCenter->SetTriggerEvent(kTriggerButtonUp, event);
    event->Dereference();
    mCenter->SetText(text, font);
    label = mCenter->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mCenter, kTriggersGroupAreas);
    index++;

    mIsRectangle = true;
    mHasRectangle = false;
    mHasPoint = false;
    mPaint = NULL;
}

EESETSArea::~EESETSArea()
{
    delete mKind;
    delete mCenter;
    delete mLabel;
    if (mPaint != NULL)
        mPaint->Dereference();
}

void EESETSArea::FUN_0056d787()
{
    SCENARIO->FUN_0059feb8();
}

void EESETSArea::FUN_0056d792()
{
    U32 x;
    U32 y;
    float z;
    GE3DPoint ground;
    GE3DLine line;

    if (mIsRectangle == true && mPaint != NULL && DAT_00919470.GetViewRectangle().Contains(gMouse->GetLocation())) {
        if (EEWorld::DAT_00918300.GetMap()->FUN_00512344(gMouse->GetLocation(), x, y, true) == NULL) {
            RTSTile *tile = EEWorld::DAT_00918300.GetMap()->FUN_00511f4d(gMouse->GetLocation(), (S32 &)x, (S32 &)y);

            EEWorld::DAT_00918300.GetMap()->FUN_00512075(gMouse->GetLocation(), line);
            line.SolveForZ(tile->GetHeight(), z, ground);
            x = (U32)ground.GetX();
            y = (U32)ground.GetY();
        }
        mPaint->FUN_005980f4(x, y);
    }
}

void EESETSArea::FUN_0056d87c()
{
    SCENARIO->FUN_005a09e2(mSelection + kFixedAreaCount);
}

void EESETSArea::FUN_0056d88e()
{
    SCENARIO->FUN_005a3c25(mSelection + kFixedAreaCount);
}

void EESETSArea::FUN_0056d8a0()
{
    EEUIFScenarioEditor *form = (EEUIFScenarioEditor *)mCenter->GetForm();

    SCENARIO->FUN_005a0cb2(mSelection + kFixedAreaCount);
    form->GetBrush()->SetIsShown(false);
}

void EESETSArea::FUN_0056d8c4()
{
    ((EEUIFScenarioEditor *)mCenter->GetForm())->GetBrush()->SetIsShown(false);
}

void EESETSArea::FUN_0056d8d5()
{
    SCENARIO->FUN_005a0ff9(mSelection + kFixedAreaCount);
}

void EESETSArea::FUN_0056d8e7()
{
    gUIManager->GetScenarioEditor()->FUN_005604ba()->FUN_0056cc80();
    gUIManager->GetScenarioEditor()->FUN_005604ba()->FUN_0056d0fd();
}

void EESETSArea::FUN_0056d919()
{
    UWideString text;
    EESMArea *area = SCENARIO->FUN_0056dfb7(GetSelection() + kFixedAreaCount);

    EESETriggerScreen *screen = gUIManager->GetScenarioEditor()->FUN_005604ba();
    area->mName = UWideString(screen->mName->GetText(0));
    screen = gUIManager->GetScenarioEditor()->FUN_005604ba();
    screen->mDescription->GetAllText(text);
    area->mUnknown18 = text;
    area->mUnknown5c = mKind->GetSelection();
    if (mHasRectangle)
        area->FUN_0056e0f1(mRectangle);
    if (mHasPoint)
        area->FUN_0056e126(U2DPoint<S32>(mPoint));
    SCENARIO->mAreas.size(), SCENARIO->mAreas.size(), SCENARIO->mAreas.size(), SCENARIO->mAreas.size();
}

bool EESETSArea::FUN_0056d9f3(GE2DPoint &middle)
{
    bool result = false;

    if (mIsRectangle) {
        if (mHasRectangle) {
            result = true;
            mRectangle.GetCenter(middle);
        }
    } else if (mHasPoint) {
        result = true;
        middle = mPoint;
    }
    return result;
}

void EESETSArea::FUN_0056da2f(std::vector<UWideString> &names)
{
    SCENARIO->FUN_005a30c7(names);
}

void EESETSArea::FUN_0056da41()
{
    mLabel->SetDisplayMode(kDisplayHidden);
    mKind->SetDisplayMode(kDisplayHidden);
    mCenter->SetDisplayMode(kDisplayHidden);
}

void EESETSArea::FUN_0056da64()
{
    EEUIFScenarioEditor *form = (EEUIFScenarioEditor *)mCenter->GetForm();
    U32 place = mSelection + kFixedAreaCount;


    EEScenarioManager *scenario = SCENARIO;

    if (place < scenario->GetAreaCount()) {
        EESMArea *area = scenario->GetAreaAt(place);

        if (area != NULL) {
            gUIManager->GetScenarioEditor()->GetTriggerScreen()->FUN_0057316a();
            gUIManager->GetScenarioEditor()->GetTriggerScreen()->mName->SetText(area->mName);
            gUIManager->GetScenarioEditor()->GetTriggerScreen()->mDescription->SetText(area->mUnknown18);
            mRectangle = area->mRectangle;
            mPoint = GE2DPoint(area->mPoint.GetX(), area->mPoint.GetY());
            mHasRectangle = area->mIsRectangle;
            mHasPoint = area->mIsPoint;
            mKind->SetCurrentSelection(area->mUnknown5c);
            if (mHasRectangle) {
                form->GetBrush()->SetIsShown(true);
                form->FUN_0056dfe4(mRectangle);
                mLabel->SetDisplayMode(kDisplayHidden);
                mCenter->SetDisplayMode(kDisplayShown);
            } else if (mHasPoint) {
                form->GetBrush()->SetIsShown(true);
                form->FUN_0056dfe4(GERectangle(mPoint, mPoint));
                mLabel->SetDisplayMode(kDisplayHidden);
                mCenter->SetDisplayMode(kDisplayShown);
            } else {
                form->GetBrush()->SetIsShown(false);
                mLabel->SetDisplayMode(kDisplayShown);
                mCenter->SetDisplayMode(kDisplayHidden);
            }
        }
    }
    SCENARIO->mObjects.size(), SCENARIO->mObjects.size(), SCENARIO->mObjects.size(), SCENARIO->mObjects.size(), SCENARIO->mObjects.size(), SCENARIO->mObjects.size(), SCENARIO->mObjects.size(), SCENARIO->mObjects.size(), SCENARIO->mObjects.size(), SCENARIO->mObjects.size(), SCENARIO->mObjects.size(), SCENARIO->mObjects.size(), SCENARIO->mObjects.size(), SCENARIO->mObjects.size(), SCENARIO->mObjects.size(), SCENARIO->mObjects.size(), SCENARIO->mObjects.size(), SCENARIO->mObjects.size(), SCENARIO->mObjects.size(), SCENARIO->mObjects.size(), SCENARIO->mObjects.size(), SCENARIO->mObjects.size(), SCENARIO->mObjects.size(), SCENARIO->mObjects.size(), SCENARIO->mObjects.size(), SCENARIO->mObjects.size(), SCENARIO->mObjects.size(), SCENARIO->mObjects.size(), SCENARIO->mObjects.size(), SCENARIO->mObjects.size(), SCENARIO->mObjects.size(), SCENARIO->mObjects.size();
}

void EESETSArea::FUN_0056dbe0()
{
    SCENARIO->FUN_005a0543();
}

void EESETSArea::FUN_0056dbeb(bool isRectangle)
{
    EEUIFScenarioEditor *form = (EEUIFScenarioEditor *)mCenter->GetForm();

    mIsRectangle = isRectangle;
    if (mIsRectangle) {
        if (mHasRectangle) {
            form->GetBrush()->SetIsShown(true);
            form->FUN_0056dfe4(mRectangle);
            if (!form->mUnknown2b5) {
                mLabel->SetDisplayMode(kDisplayHidden);
                mCenter->SetDisplayMode(kDisplayShown);
            }
        } else {
            form->GetBrush()->SetIsShown(false);
            if (!form->mUnknown2b5) {
                mLabel->SetDisplayMode(kDisplayShown);
                mCenter->SetDisplayMode(kDisplayHidden);
            }
        }
    } else {
        if (mHasPoint) {
            form->GetBrush()->SetIsShown(true);
            form->FUN_0056dfe4(GERectangle(mPoint, mPoint));
            if (!form->mUnknown2b5) {
                mLabel->SetDisplayMode(kDisplayHidden);
                mCenter->SetDisplayMode(kDisplayShown);
            }
        } else {
            form->GetBrush()->SetIsShown(false);
            if (!form->mUnknown2b5) {
                mLabel->SetDisplayMode(kDisplayShown);
                mCenter->SetDisplayMode(kDisplayHidden);
            }
        }
    }
}

void EESETSArea::FUN_0056dc8d()
{
    if (!mHasRectangle && !mHasPoint) {
        mLabel->SetDisplayMode(kDisplayShown);
        mCenter->SetDisplayMode(kDisplayHidden);
    } else {
        mLabel->SetDisplayMode(kDisplayHidden);
        mCenter->SetDisplayMode(kDisplayShown);
    }
    mKind->SetDisplayMode(kDisplayShown);
}

void EESETSArea::FUN_0056dccf(const GE2DPoint &mouse)
{
    U32 x;
    U32 y;
    float z;
    GE3DPoint ground;
    GE3DLine line;
    RTSTile *tile;
    EEUIFScenarioEditor *form;

    if (!DAT_00919470.GetViewRectangle().Contains(mouse))
        return;
    tile = EEWorld::DAT_00918300.GetMap()->FUN_00512344(mouse, x, y, true);
    if (mIsRectangle) {
        if (mPaint != NULL) {
            if (UIManager::GetLMouseButton()->GetValue() > 0) {
                if (tile == NULL) {
                    tile = EEWorld::DAT_00918300.GetMap()->FUN_00511f4d(mouse, (S32 &)x, (S32 &)y);
                    EEWorld::DAT_00918300.GetMap()->FUN_00512075(mouse, line);
                    line.SolveForZ(tile->GetHeight(), z, ground);
                    x = (U32)ground.GetX();
                    y = (U32)ground.GetY();
                }
                mPaint->FUN_005980f4(x, y);
            } else if (UIManager::GetLMouseButton()->JustUnpressed()) {
                form = (EEUIFScenarioEditor *)mCenter->GetForm();
                gMouse->SetBounds(GERectangle(0.0f, 0.0f, (float)DAT_009197a4->GetWidth(), (float)DAT_009197a4->GetHeight()));
                form->mScroll->SetRectangle(GERectangle(0.0f, 0.0f, (float)DAT_009197a4->GetWidth() - 1.0f,
                                                        (float)DAT_009197a4->GetHeight() - 1.0f));
                mHasRectangle = true;
                mRectangle = mPaint->mArea;
                mPaint->Dereference();
                mPaint = NULL;
            }
        } else if (UIManager::GetLMouseButton()->JustPressed() && tile != NULL) {
            form = (EEUIFScenarioEditor *)mCenter->GetForm();
            mPaint = new EESEAPaintArea(x, y);
            gMouse->SetBounds(DAT_00919470.GetViewRectangle());
            form->mScroll->mRectangle = GERectangle(DAT_00919470.GetViewRectangle().GetLeft(), DAT_00919470.GetViewRectangle().GetTop(),
                                                    DAT_00919470.GetViewRectangle().GetRight() - 1.0f,
                                                    DAT_00919470.GetViewRectangle().GetBottom() - 1.0f);
            form->GetBrush()->SetIsShown(true);
            if (!form->mUnknown2b5) {
                mLabel->SetDisplayMode(kDisplayHidden);
                mCenter->SetDisplayMode(kDisplayShown);
            }
        }
    } else if (UIManager::GetLMouseButton()->JustUnpressed() && tile != NULL) {
        mHasPoint = true;
        mPoint = GE2DPoint((S32)x, (S32)y);
        form = (EEUIFScenarioEditor *)mCenter->GetForm();
        form->FUN_0056dfe4(GERectangle(mPoint, mPoint));
        form->GetBrush()->SetIsShown(true);
        if (!form->mUnknown2b5) {
            mLabel->SetDisplayMode(kDisplayHidden);
            mCenter->SetDisplayMode(kDisplayShown);
        }
    }
}
