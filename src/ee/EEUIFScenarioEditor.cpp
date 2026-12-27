#include "EEUIFScenarioEditor.h"

#include "../lle/GERasterizer.h"
#include "../lle/GEScreen.h"
#include "../lle/GETextureManager.h"
#include "../lle/GEWindow.h"
#include "../lle/TMTimer.h"
#include "../lle/UIButton.h"
#include "../lle/UResourceFile.h"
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
#include "EESEAQuickSaveLoad.h"
#include "EESEEExitScenario.h"
#include "EESEELoadScenario.h"
#include "EESEEQuickLoad.h"
#include "EESEEQuickSave.h"
#include "EESEESaveScenario.h"
#include "EESEETestScenario.h"
#include "EESEInstructions.h"
#include "EESELoadThread.h"
#include "EESEPlayerScreen.h"
#include "EESETriggerScreen.h"
#include "EESEUnit.h"
#include "EEUIEScenarioEditorEvents.h"
#include "EEUIFSEElevation.h"
#include "EEUIFSEMainButton.h"
#include "EEUIFSEMap.h"
#include "EEUIFSERedo.h"
#include "EEUIFSETerrain.h"
#include "EEUIFSEUndo.h"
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

void EEUIFScenarioEditor::FUN_0058e400()
{
    GETextureDescription description;
    description.mPixelDepth = 16;
    description.mMipLevelsToDrop = 0;
    description.mVolatility = 1;
    description.mFrameFormat = 0;
    description.mIs3DRenderable = false;
    description.mIsTransparencyEnabled = false;
    description.mHasAlpha = false;
    description.mCreateMIPMaps = true;
    mSelection.size(), mSelection.size();
    GERasterizer *rasterizer = GERasterizer::GetActiveRasterizer();
    GEScreen *screen = NULL;

    for (U32 i = 0; i < rasterizer->GetScreenCount(); i++) {
        if (rasterizer->GetIsScreenActivated(i)) {
            mSelection.size();
            screen = rasterizer->GetScreen(i);
            break;
        }
    }
    GETextureManager *manager = screen->GetTextureManager();
    GETexture *texture = manager->LoadTexture("textures\\scenpart", description);
    texture->SetFrame(0);
    texture->SetStageAlphaMode(kStageTexture, kAllStages);
    texture->SetStageColorMode(kStageTexture, kAllStages);
    texture->SetStageMinFilterMode(kFilterPoint, kAllStages);
    texture->SetStageMagFilterMode(kFilterPoint, kAllStages);
    texture->SetStageMipFilterMode(kFilterPoint, kAllStages);
    texture->SetStageMipMapBias(-1.0f, kAllStages);
    texture->SetStageTextureAddressingMode(2, kAllStages);
    mBackground = new GEBitmap;
    mBackground->SetTexture(texture, DAT_00919428);
    mBackgroundRectangle = GERectangle(0.0f, 438.0f, 799.0f, 599.0f);
    mFullBackground = new UIFullBackground("textures\\Scenfull", 4, 3, this, 800, 600);
}

void EEUIFScenarioEditor::FUN_0058e79a(U32 &index)
{
    GERectangle place;
    GERectangle part;
    GEBitmap *normal;
    GEBitmap *pressed;
    UIEvent *event;

    GERasterizer *rasterizer = GERasterizer::GetActiveRasterizer();
    GEScreen *screen = NULL;

    for (U32 at = 0; at < rasterizer->GetScreenCount(); at++) {
        if (rasterizer->GetIsScreenActivated(at)) {
            screen = rasterizer->GetScreen(at);
            break;
        }
    }
    mPageButtons = new EEUIFSEMainButton *[kPageCount];
    for (U32 i = 0; i < kPageCount; i++) {
        mPageButtons[i] = new EEUIFSEMainButton(
            0xdc + i, DAT_008adfc0[i].mEntityGroup, mButtonTexture, GE2DPoint(DAT_008adfc0[i].mTextureX, DAT_008adfc0[i].mTextureY),
            GE2DPoint(DAT_008adfc0[i].mPressedTextureX, DAT_008adfc0[i].mPressedTextureY),
            GE2DPoint(DAT_008adfc0[i].mPlace * 44.0f, 567.0f), this, i, index, i == 0);
        mPageButtons[i]->SetStringTableID(DAT_008adfc0[i].mStringID);
        index++;
        AddControl(mPageButtons[i], 0);
    }
    mEntityGroup = DAT_008adfc0[0].mEntityGroup;
    mPage = mPageButtons[0]->GetPage();
    normal = new GEBitmap;
    pressed = new GEBitmap;
    normal->SetTexture(mButtonTexture, GetManager()->GetScreen());
    pressed->SetTexture(mButtonTexture, GetManager()->GetScreen());
    part.SetTop(116.0f);
    part.SetLeft(192.0f);
    part.SetBottom(148.0f);
    part.SetRight(224.0f);
    float left = mPageButtons[kPageCount - 1]->GetRectangle().GetRight() + 12.0f;
    place.SetTop(567.0f);
    place.SetBottom(567.0f + 32.0f - 1.0f);
    place.SetLeft(left);
    place.SetRight(left + 32.0f - 1.0f);
    normal->ComputeStretchedCoordsAndScale(place, place, part, GetManager()->GetScreen());
    part.SetTop(116.0f);
    part.SetLeft(224.0f);
    part.SetBottom(148.0f);
    part.SetRight(256.0f);
    pressed->ComputeStretchedCoordsAndScale(place, place, part, GetManager()->GetScreen());
    mUnknown26c = new UIButton(0x11, normal, NULL, pressed, place, this, index, 0);
    normal->Dereference();
    pressed->Dereference();
    mUnknown26c->SetStringTableID(0x2159);
    event = new EEUIEOpenCivBuilder;
    mUnknown26c->SetTriggerEvent(kTriggerButtonUp, event);
    event->Dereference();
    AddControl(mUnknown26c, 0);
    index++;
}

void EEUIFScenarioEditor::FUN_0058e5ec(U32 &index)
{
    UWideString text;
    GE2DPoint location(5.0f, 448.0f);
    GEText *label;

    mBrush = new Class_005900bb(index, location, this, gFontArial10);
    location.SetXY(5.0f, 550.0f);
    mUndoButton = new EEUIFSEUndo(0, NULL, NULL, NULL, location, 65, 25, this, index);
    index++;
    gResource->GetString(0x501a, text);
    mUndoButton->SetText(text, gFontArial10);
    label = mUndoButton->GetGEText();
    label->SetFgColor(GEColor(1.0f, 1.0f, 1.0f));
    label->SetIsTransparent(true);
    location.SetXY(75.0f, 550.0f);
    mRedoButton = new EEUIFSERedo(1, NULL, NULL, NULL, location, 65, 25, this, index);
    index++;
    gResource->GetString(0x501b, text);
    mRedoButton->SetText(text, gFontArial10);
    label = mRedoButton->GetGEText();
    label->SetFgColor(GEColor(1.0f, 1.0f, 1.0f));
    label->SetIsTransparent(true);
    mGroups.resize(kPageCount, NULL);
    for (U32 i = 0; i < kPageCount; i++)
        mGroups[DAT_008adfc0[i].mGroup] = FUN_0058eb4b(DAT_008adfc0[i].mGroup, index);
}

EEUIFSEMainGroup *EEUIFScenarioEditor::FUN_0058eb4b(U32 group, U32 &index)
{
    switch (group) {
    case kPageMap:
        return new EEUIFSEMap(index, this, gFontArial10);
    case kPageElevation:
        return new EEUIFSEElevation(mScroll, mBrush, index, this, gFontArial10);
    case kPageTerrain:
        return new EEUIFSETerrain(mScroll, mBrush, index, this, gFontArial10);
    case kPageUnits:
        return new EESEUnit(index, this, gFontArial14, mPlayers);
    case kPageTriggers:
        return new EESETriggerScreen(index, this, gFontArial14);
    case kPagePlayers:
        return new EESEPlayerScreen(index, this, gFontArial14, mPlayers);
    case kPageInstructions:
        return new EESEInstructions(index, this, gFontArial14);
    }
    return NULL;
}

void EEUIFScenarioEditor::FUN_0058eca2(U32 &index)
{
    GERectangle place;
    GERectangle part;
    U32 screen = GetManager()->GetScreen();
    EESEAQuickSaveLoad *action = new EESEAQuickSaveLoad(DAT_00919718);

    for (U32 i = 0; i < kButtonCount; i++) {
        GEBitmap *normal = new GEBitmap;
        GEBitmap *pressed = new GEBitmap;
        UIButton *button;
        UIEvent *event;

        normal->SetTexture(mButtonTexture, screen);
        pressed->SetTexture(mButtonTexture, screen);
        place.SetLeft((float)DAT_008ae0a0[i].mX);
        place.SetRight((float)(DAT_008ae0a0[i].mX + 31));
        place.SetTop((float)DAT_008ae0a0[i].mY);
        place.SetBottom((float)(DAT_008ae0a0[i].mY + 31));
        part.SetLeft((float)DAT_008ae0a0[i].mTextureX);
        part.SetRight((float)(DAT_008ae0a0[i].mTextureX + 32));
        part.SetTop((float)DAT_008ae0a0[i].mTextureY);
        part.SetBottom((float)(DAT_008ae0a0[i].mTextureY + 32));
        normal->ComputeStretchedCoordsAndScale(place, place, part, screen);
        part.SetLeft((float)DAT_008ae0a0[i].mPressedTextureX);
        part.SetRight((float)(DAT_008ae0a0[i].mPressedTextureX + 32));
        part.SetTop((float)DAT_008ae0a0[i].mPressedTextureY);
        part.SetBottom((float)(DAT_008ae0a0[i].mPressedTextureY + 32));
        pressed->ComputeStretchedCoordsAndScale(place, place, part, screen);
        button = new UIButton(DAT_008ae0a0[i].mID, normal, NULL, pressed,
                              GERectangle(GE2DPoint(place.GetLeft(), place.GetTop()), 32.0f, 32.0f), this, index, 0);
        button->SetStringTableID(DAT_008ae0a0[i].mHelpID);
        index++;
        AddControl(button, 0);
        switch (DAT_008ae0a0[i].mID) {
        case kLoadButton:
            event = new EESEELoadScenario;
            mLoadButton = button;
            break;
        case kSaveButton:
            event = new EESEESaveScenario;
            mSaveButton = button;
            break;
        case kQuickLoadButton:
            mQuickLoadButton = button;
            event = new EESEEQuickLoad(*action);
            break;
        case kQuickSaveButton:
            event = new EESEEQuickSave(*action);
            mQuickSaveButton = button;
            break;
        case kTestButton:
            event = new EESEETestScenario;
            mTestButton = button;
            break;
        case kExitButton:
            event = new EESEEExitScenario;
            mExitButton = button;
            break;
        default:
            event = NULL;
            break;
        }
        button->SetTriggerEvent(kTriggerButtonUp, event);
        event->Dereference();
        normal->Dereference();
        pressed->Dereference();
    }
    action->Dereference();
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
