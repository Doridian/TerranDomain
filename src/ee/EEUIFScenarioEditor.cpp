#include "EEUIFScenarioEditor.h"

#include "../lle/GETextureManager.h"
#include "../lle/GEWindow.h"
#include "../lle/TMTimer.h"
#include "../lle/UIEntityGroup.h"
#include "../lle/UIFullBackground.h"
#include "../lle/UITextLabel.h"
#include "Class_0051ae6a.h"
#include "Class_005900bb.h"
#include "EEAScroll.h"
#include "EECameraControl.h"
#include "EEComplexUnit.h"
#include "EEGhostUnit.h"
#include "EEGraphics.h"
#include "EEMiniMap.h"
#include "EEMouse.h"
#include "EEMusicManager.h"
#include "EERenderObject.h"
#include "EEScenarioManager.h"
#include "EESEAExitScenario.h"
#include "EESELoadThread.h"
#include "EESEPlayerScreen.h"
#include "EESEUnit.h"
#include "EEUIFSEMainButton.h"
#include "EEUIManager.h"
#include "EEUserInterface.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "EEUIMiniMap.h"

#include <algorithm>

// The compiler inlines so much in a function, and no more: the original has something that is gone
// but counts
#define SPEND4(items) (items).size(), (items).size(), (items).size(), (items).size()

void EEUIFScenarioEditor::FUN_0056dfe4(const GERectangle &area)
{
    mBrush->mArea = area;
}

void EEUIFScenarioEditor::FUN_0058e1e7(EEUnit *unit)
{
    unit->Reference();
    mSelection.push_back(unit);
    unit->mUnknown29 = true;
    if (unit->mLink != NULL
        && (unit->mComplexUnit->mUnknown2a4 > 0 || unit->mComplexUnit->FUN_0042e347() > 0)) {
        mCarrierCount++;
        FUN_00405a81()->FUN_0058bdeb(true);
    }
    if (mSelection.size() == 1)
        FUN_00405a81()->FUN_0058be4b(unit);
}

void EEUIFScenarioEditor::Close()
{
    DAT_0091986c = false;
    EECameraControl &camera = EEWorld::DAT_00918300.mCamera;
    camera.FUN_0051ee01(DAT_009193c4);
    camera.FUN_0051ee1d();
    mFullBackground->UnloadBackground();
    gGraphicsThread->FUN_005103c5();
    gGraphicsThread->FUN_00510479(DAT_00943304);
    gMouse->FUN_0053a0ce(GERectangle(0.0f, 0.0f, (float)DAT_009197a4->GetWidth(), (float)DAT_009197a4->GetHeight()));
    DAT_009128c9 = false;
    UIForm::Close();
}

S32 EEUIFScenarioEditor::CopyData()
{
    GERectangle world = DAT_00919470.GetViewRectangle();
    if (!DAT_008adfc0[mPage].mHidesWorld) {
        world.SetRight(world.GetRight() - 1.0f);
        world.SetBottom(world.GetBottom() - 1.0f);
        GetManager()->AddDirtyRectangle(world, this);
    }
    if (mMiniMapPoll->Poll() != 0)
        mMiniMap->SetDirty(true);
    mUnknown2b6 = mUnknown2b5;
    FUN_005f4dda(gMouse->GetLocation());
    mGroups[DAT_008adfc0[mPage].mGroup]->FUN_0058b9f4();
    if (!DAT_008adfc0[mPage].mHidesWorld
        && (!GetIsMouseCaptured() || DAT_008adfc0[mPage].mGroup == kPageElevation
            || DAT_008adfc0[mPage].mGroup == kPageTerrain))
        mScroll->FUN_004051a0(gMouse->GetLocation());
    return UIForm::CopyData();
}

S32 EEUIFScenarioEditor::DrawBackground(const GERectangle &rectangle)
{
    GERectangle part;
    S32 result = 0;
    if (DAT_008adfc0[mPage].mHidesWorld)
        result = mFullBackground->DrawBackground(rectangle);
    else if (rectangle.And(mBackgroundRectangle, part))
        UIForm::DrawBackground(mBackground, part, GERectangle(0.0f, 0.0f, 256.0f, 256.0f), mBackgroundRectangle);
    mGroups[DAT_008adfc0[mPage].mGroup]->FUN_0058be5d(rectangle);
    return result;
}

S32 EEUIFScenarioEditor::DrawPolygons()
{
    return UIForm::DrawPolygons();
}

void EEUIFScenarioEditor::FUN_0058f188()
{
    mBrush->mIsShown = false;
    if (!mIsBusy)
        mGroups[DAT_008adfc0[mPage].mGroup]->FUN_0058bd25();
    if (mIsPageOpen) {
        mIsPageOpen = false;
        GetEntityGroup(mEntityGroup)->Disable();
    }
}

void EEUIFScenarioEditor::FUN_0058f1e4(unsigned char entityGroup, U32 page)
{
    if (DAT_008adfc0[mPage].mHidesWorld && !DAT_008adfc0[page].mHidesWorld)
        FUN_0058f960();
    else if (!DAT_008adfc0[mPage].mHidesWorld && DAT_008adfc0[page].mHidesWorld)
        FUN_0058f912();
    FUN_0058f188();
    mPage = page;
    GetEntityGroup(entityGroup)->Enable();
    mIsPageOpen = true;
    mEntityGroup = entityGroup;
    mGroups[DAT_008adfc0[mPage].mGroup]->FUN_0058bf37();
    mGroups[DAT_008adfc0[mPage].mGroup]->FUN_005662ca();
    if (DAT_008adfc0[mPage].mHasBrush)
        mBrush->mIsShown = true;
}

void EEUIFScenarioEditor::FUN_0058f2b8(bool isTested)
{
    mPageButtons[0]->FUN_0059162b();
    mIsBusy = true;
    if (isTested) {
        EEWorld::DAT_00918300.FUN_00530989();
        if (gUIManager->mUnknown13c == true)
            mUnknown200->FUN_00563085();
        else
            mUnknown200->FUN_00563155();
    } else {
        mUnknown200->FUN_0056309a();
    }
    mUnknown200 = NULL;
    mIsBusy = false;
    mIsWaiting = true;
}

void EEUIFScenarioEditor::FUN_0058f326()
{
    mIsWaiting = false;
    mGroups[DAT_008adfc0[mPage].mGroup]->FUN_005662ca();
}

void EEUIFScenarioEditor::FUN_0058f34a(UIEvent *event)
{
    mIsWaiting = true;
    mUnknown200->FUN_005630af(event);
}

void EEUIFScenarioEditor::Open()
{
    GETransformation orientation;
    GETextureDescription description;
    description.mPixelDepth = DAT_00919434;
    description.mMipLevelsToDrop = 0;
    description.mVolatility = 1;
    description.mFrameFormat = 0;
    description.mIs3DRenderable = false;
    description.mIsTransparencyEnabled = false;
    description.mHasAlpha = true;
    description.mCreateMIPMaps = true;

    mIsBusy = true;
    mIsWaiting = false;
    EECameraControl &camera = EEWorld::DAT_00918300.mCamera;
    camera.FUN_0051ee01(kCameraKeepsOrientation);
    EEWorld::DAT_00918300.FUN_00530bcd();
    DAT_008b0fa8 = false;
    orientation.SetOrientationYPR(0.785398185f, -0.610865235f, 0.0f);
    camera.FUN_0051eaf7(orientation, false);
    camera.FUN_0051ee1d();
    if (mUnknown200 == NULL)
        mUnknown200 = new EESELoadThread(this, 0);
    mFullBackground->LoadBackground(description);
    if (DAT_008adfc0[mPage].mHidesWorld)
        FUN_0058f912();
    else
        FUN_0058f960();
    gGraphicsThread->FUN_004ffda7(0);
    FUN_00589864()->FUN_005660fd();
    gMusicManager->FUN_0052721c();
    DAT_009174e0.FUN_0051aef8();
    DAT_009174e0.FUN_0051a9f0();
    mScroll->mRectangle = GERectangle(0.0f, 0.0f, (float)DAT_009197a4->GetWidth() - 1.0f, (float)DAT_009197a4->GetHeight() - 1.0f);
    DAT_0091986c = true;
    DAT_009128c9 = true;
    mWorldRectangle = DAT_00919470.GetViewRectangle();
    FUN_005351e8(GERectangle(0.0f, 0.0f, 800.0f, 438.0f));
    DAT_009128ca = false;
    DAT_009128cb = false;
    DAT_009128cc = false;
    if (DAT_009428a8 != NULL)
        DAT_009428a8->FUN_00514160();
    EEUIMiniMap::FUN_0065ec44(DAT_009428a8);
    mGroups[DAT_008adfc0[mPage].mGroup]->FUN_0058bf37();
    mGroups[DAT_008adfc0[mPage].mGroup]->FUN_005662ca();
    EEWorld::DAT_00918300.mScenarioManager->mUnknown235 = false;
    DAT_009428a8->FUN_005150f2();
    UIForm::Open();
    mUnknown274->SetDisplayMode(kDisplayHidden);
    SetHelpTextLabel(mUnknown274);
    mIsBusy = false;
    if (mUnknown2b7 == true) {
        EEAction *action = new EESEAExitScenario;
        gUserInterfaceThread->FUN_0066192f(action);
        action->Dereference();
        mUnknown2b7 = false;
    }
}

void EEUIFScenarioEditor::FUN_0058f60a(EEAQuickSaveLoad *action)
{
    mIsWaiting = true;
    mUnknown200->FUN_005630cc(action);
}

void EEUIFScenarioEditor::FUN_0058f623()
{
    while (!mSelection.empty()) {
        EEUnit *unit = mSelection.back();
        unit->mUnknown29 = false;
        unit->FUN_004fcad3();
        mSelection.pop_back();
    }
    mCarrierCount = 0;
    FUN_00405a81()->FUN_0058bdeb(false);
    FUN_00405a81()->FUN_0058be4b(NULL);
}

void EEUIFScenarioEditor::FUN_0058f688()
{
    if (!mSelection.empty()) {
        EEUnit *unit = mSelection.front();
        unit->mUnknown29 = false;
        mSelection.erase(mSelection.begin());
        if (unit->mLink != NULL
            && (unit->mComplexUnit->mUnknown2a4 > 0 || unit->mComplexUnit->FUN_0042e347() > 0)) {
            if (--mCarrierCount == 0)
                FUN_00405a81()->FUN_0058bdeb(false);
        }
        unit->FUN_004fcad3();
        if (mSelection.size() > 0)
            FUN_00405a81()->FUN_0058be4b(mSelection.front());
        else
            FUN_00405a81()->FUN_0058be4b(NULL);
    }
}

void EEUIFScenarioEditor::FUN_0058f753(EEUnit *unit)
{
    bool isFirst = false;
    std::vector<EEUnit *>::iterator found;
    found = std::find(mSelection.begin(), mSelection.end(), unit);
    SPEND4(mSelection);
    if (found != mSelection.end()) {
        EEUnit *selected = *found;
        selected->mUnknown29 = false;
        if (selected == mSelection[0])
            isFirst = true;
        if (selected->mLink != NULL
            && (selected->mComplexUnit->mUnknown2a4 > 0 || selected->mComplexUnit->FUN_0042e347() > 0)) {
            if (--mCarrierCount == 0)
                FUN_00405a81()->FUN_0058bdeb(false);
        }
        mSelection.erase(found);
        selected->FUN_004fcad3();
        if (isFirst == true) {
            if (mSelection.size() > 0)
                FUN_00405a81()->FUN_0058be4b(mSelection.front());
            else
                FUN_00405a81()->FUN_0058be4b(NULL);
        }
    }
}

void EEUIFScenarioEditor::FUN_0058f866()
{
    mGroups[DAT_008adfc0[mPage].mGroup]->FUN_0056643d();
}

void EEUIFScenarioEditor::FUN_0058f883(const GERectangle &rectangle, bool isBeginning)
{
    FUN_005351e8(rectangle);
    mUnknown2b5 = isBeginning;
    if (isBeginning == true)
        mGroups[DAT_008adfc0[mPage].mGroup]->FUN_0056cc5a();
    else
        mGroups[DAT_008adfc0[mPage].mGroup]->FUN_0056d0d7();
}

void EEUIFScenarioEditor::FUN_0058f8d8(const UWideString &text)
{
    if (text.GetLength() > 0) {
        mUnknown228->SetDisplayMode(kDisplayShown);
        mUnknown228->SetText(text);
    } else {
        mUnknown228->SetDisplayMode(kDisplayHidden);
    }
}

void EEUIFScenarioEditor::FUN_0058f912()
{
    gGraphicsThread->FUN_005103c5();
    gGraphicsThread->FUN_00510479(DAT_00943304);
    mMiniMap->SetDisplayMode(kDisplayHidden);
    gUIManager->RedrawAll();
    gUIManager->GetCurrentForm()->SetAllControlsDirty();
}

void EEUIFScenarioEditor::FUN_0058f960()
{
    EERenderObject::FUN_00504daf();
    mMiniMap->SetDisplayMode(kDisplayShown);
    gUIManager->RedrawAll();
    gUIManager->GetCurrentForm()->SetAllControlsDirty();
}

S32 EEUIFScenarioEditor::UpdateMouse()
{
    S32 result = 0;
    if (!mIsWaiting) {
        if (!GetIsMouseCaptured())
            mGroups[DAT_008adfc0[mPage].mGroup]->FUN_0058c4f1(GetMouseLocation());
        result = UIForm::UpdateMouse();
    }
    return result;
}
