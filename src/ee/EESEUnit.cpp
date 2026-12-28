// U2DPoint's constructor is inline here
#define U2DPOINT_INLINE
#include "EESEUnit.h"

#include "../lle/GEBitmap.h"
#include "../lle/GEFont.h"
#include "../lle/GESurface.h"
#include "../lle/GEText.h"
#include "../lle/GETexture.h"
#include "../lle/GETextureManager.h"
#include "../lle/ISEntity.h"
#include "../lle/ISKeyboard.h"
#include "../lle/InputSystem.h"
#include "../lle/TSLocks.h"
#include "../lle/UIComboBox.h"
#include "../lle/UIEvent.h"
#include "../lle/UIManager.h"
#include "../lle/UITextLabel.h"
#include "../lle/UResourceFile.h"
#include "Class_00594c3f.h"
#include "EEComplexUnit.h"
#include "EEGhostUnit.h"
#include "EEMessages.h"
#include "EEMiniMap.h"
#include "EEMouse.h"
#include "EEPlayer.h"
#include "EESEADeleteUnit.h"
#include "EESEALasso.h"
#include "EESEAMouseClick.h"
#include "EESEAMoveUnit.h"
#include "EESEAPlaceGate.h"
#include "EESEAPlaceUnit.h"
#include "EESEAPlaceWall.h"
#include "EESELoadThread.h"
#include "EESEUICCommandUnits.h"
#include "EESEUnitControls.h"
#include "EETechTree.h"
#include "EEUCGate.h"
#include "EEUICCommandUnits.h"
#include "EEUICSelectUnits.h"
#include "EEUIFScenarioEditor.h"
#include "EEUIManager.h"
#include "EEUnit.h"
#include "EEUnitClass.h"
#include "EEUnitPicker.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "UnitFunctions.h"

// The compiler inlines so much in a function, and no more: the original has something that is gone
// but counts (docs/GAMECODE.md)
#define SPEND4(items) (items).size(), (items).size(), (items).size(), (items).size()
#define SPEND16(items) SPEND4(items), SPEND4(items), SPEND4(items), SPEND4(items)

#define TEXT_COLOR GEColor(254.0f / 255.0f, 247.0f / 255.0f, 32.0f / 255.0f)

const S32 kUnitSet27 = 27;              // field_224: heroes and the like go with those of kClassLandMilitaryHero

void EESEUIBuildGate::FUN_0063fb12(const GE2DPoint &, S32)
{
    gUIManager->GetScenarioEditor()->FUN_00405a81()->FUN_0058bc86();
}

void EESEUIBuildGate::FUN_0063fb2d()
{
    EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(mPlayer);

    gUIManager->GetScenarioEditor()->FUN_00405a81()->FUN_0058bcd0();
    player->FUN_0055c0a2(mClass->mIndex);
}

void EESEUIBuildWall::FUN_0063fdb4()
{
    gUIManager->GetScenarioEditor()->FUN_00405a81()->FUN_0058b97f();
}

void EESEUIBuildWall::FUN_0063fb2d()
{
    EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(mPlayer);

    gUIManager->GetScenarioEditor()->FUN_00405a81()->FUN_0058b9d7();
    S32 technology = mTechnology;
    player->FUN_0055c0a2(player->GetTechTree()->FUN_004019a1(technology)->GetMadeObject());
}

// The pictures of a kind of units (our names)
#define TYPE_WIDTH 35.0f
#define TYPE_HEIGHT 25.0f

struct UnitTypePicture {
    S32 mType;
    float mNormalX;
    float mNormalY;
    float mPressedX;
    float mPressedY;
    U32 mHelp;                          // the text's number
};

static UnitTypePicture DAT_008add50[6] = {
    { 0, 0.0f, 146.0f, 37.0f, 146.0f, 8501 },
    { 1, 74.0f, 146.0f, 111.0f, 146.0f, 8505 },
    { 2, 148.0f, 146.0f, 185.0f, 146.0f, 8502 },
    { 3, 0.0f, 171.0f, 37.0f, 171.0f, 8504 },
    { 4, 74.0f, 171.0f, 111.0f, 171.0f, 8503 },
    { 5, 148.0f, 171.0f, 185.0f, 171.0f, 8500 }
};

EESEUnit::EESEUnit(U32 &index, UIForm *form, GEFont *font, UIComboBox *players)
    : mIsPlacing(false)
{
    GETextureDescription description;
    description.mPixelDepth = DAT_00919434;
    description.mMipLevelsToDrop = 0;
    description.mVolatility = 1;
    description.mFrameFormat = 0;
    description.mIs3DRenderable = false;
    description.mIsTransparencyEnabled = false;
    description.mHasAlpha = true;
    description.mCreateMIPMaps = true;

    GETexture *buttons = ((EEUIFScenarioEditor *)form)->mButtonTexture;
    GETextureCoordinate leftTop;
    GETextureCoordinate rightBottom;
    GE2DPoint location;
    UWideString text;
    GEText *label;
    GETexture *texture;
    U32 i;
    U32 id;

    U32 size = buttons->GetSurface()->GetWidth();
    mSortEvent = new EEUIFSEESortUnitList;
    mPlayers = players;
    mRhombus.SetColor(GEColor(0.0f, 0.0f, 0.0f));

    gResource->GetString(0x503c, text);
    location.SetXY(260.0f, 445.0f);
    mCargoLabel = new UITextLabel(text, font, kUnitCargoLabel, GERectangle(location, 225.0f, (float)font->GetHeight()), form,
        kLabelSingleLine, index, 0);
    mCargoLabel->SetAlignment(0);
    mCargoLabel->SetBgOpacity(0.4f);
    label = mCargoLabel->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mCargoLabel, 6);
    index++;

    gResource->GetString(0x5049, text);
    location.SetXY(0.0f, 30.0f);
    mWorldButton = new UIRadioButton(kUnitWorld, text, font, GERectangle(location, 140.0f, (float)font->GetHeight()), form, index, 0,
        false, false, false);
    mWorldButton->SetBgOpacity(0.4f);
    label = mWorldButton->GetTextLabel()->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mWorldButton, 6);
    index++;
    mWorldButton->SetTriggerEvent(kTriggerChecked, mSortEvent);

    gResource->GetString(0x5026, text);
    location.SetY(mWorldButton->GetRectangle().GetBottom() + 2.0f);
    mPlayerButton = new UIRadioButton(kUnitPlayer, text, font, GERectangle(location, 140.0f, (float)font->GetHeight()), form, index, 0,
        false, true, false);
    mPlayerButton->SetBgOpacity(0.4f);
    label = mPlayerButton->GetTextLabel()->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mPlayerButton, 6);
    index++;
    mPlayerButton->SetTriggerEvent(kTriggerChecked, mSortEvent);

    gResource->GetString(0x503d, text);
    location.SetXY(145.0f, 30.0f);
    mSortLabel = new UITextLabel(text, font, kUnitSortLabel, GERectangle(location, 67.0f, (float)font->GetHeight()), form,
        kLabelSingleLine, index, 0);
    mSortLabel->SetBgOpacity(0.4f);
    mSortLabel->SetAlignment(0);
    label = mSortLabel->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mSortLabel, 6);
    index++;

    location.SetY(0.0f);
    for (i = 0; i < 6; i++)
        mUnitTypes[i] = NULL;
    float xScale = TYPE_WIDTH / size;
    float yScale = TYPE_HEIGHT / size;
    for (i = 0; i < 6; i++) {
        location.SetX((float)(i * 35));
        S32 type = DAT_008add50[i].mType;
        GEBitmap *normal = new GEBitmap;
        GEBitmap *pressed = new GEBitmap;

        normal->SetTexture(buttons, form->GetManager()->GetScreen());
        pressed->SetTexture(buttons, form->GetManager()->GetScreen());
        leftTop.SetU(DAT_008add50[i].mNormalX / size);
        leftTop.SetV(DAT_008add50[i].mNormalY / size);
        rightBottom.SetU((DAT_008add50[i].mNormalX + TYPE_WIDTH) / size);
        rightBottom.SetV((DAT_008add50[i].mNormalY + TYPE_HEIGHT) / size);
        normal->SetTextureCoordinates(leftTop, GETextureCoordinate(rightBottom.GetU(), leftTop.GetV()),
                                      GETextureCoordinate(leftTop.GetU(), rightBottom.GetV()), rightBottom);
        leftTop.SetU(DAT_008add50[i].mPressedX / size);
        leftTop.SetV(DAT_008add50[i].mPressedY / size);
        rightBottom.SetU((DAT_008add50[i].mPressedX + TYPE_WIDTH) / size);
        rightBottom.SetV((DAT_008add50[i].mPressedY + TYPE_HEIGHT) / size);
        pressed->SetTextureCoordinates(leftTop, GETextureCoordinate(rightBottom.GetU(), leftTop.GetV()),
                                       GETextureCoordinate(leftTop.GetU(), rightBottom.GetV()), rightBottom);
        normal->SetScale(xScale, yScale);
        pressed->SetScale(xScale, yScale);
        mTypeBitmaps[type * 2] = normal;
        mTypeBitmaps[type * 2 + 1] = pressed;
        mUnitTypes[type] = new EEUIFSEBUnitType(kUnitTypeFirst + type, normal, NULL, pressed, location, 35, 25, form,
            index, 0, type == 0);
        mUnitTypes[type]->SetTriggerEvent(kTriggerButtonUp, mSortEvent);
        mUnitTypes[type]->SetStringTableID(DAT_008add50[i].mHelp);
        form->AddControl(mUnitTypes[type], 6);
        index++;
    }

    location.SetXY(0.0f, 125.0f);
    mUnitList = new EEUIFSELBUnitList(kUnitList, std::vector<UWideString>(), gFontArial10, false, location, 212, 313,
        form, index, 3);
    mUnitList->SetBgOpacity(0.4f);
    mUnitList->SetScrollBarBgOpacity(0.4f);
    label = mUnitList->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    mUnitList->GetSelectedBackground()->SetColor(GEColor(0.0f, 0.0f, 1.0f));
    form->AddControl(mUnitList, 6);
    index++;

    gResource->GetString(0x5038, text);
    location.SetX(145.0f);
    location.SetY(mSortLabel->GetRectangle().GetBottom() + 2.0f);
    mSortButtons[0] = new UIRadioButton(kUnitSortFirst, text, font, GERectangle(location, 67.0f, (float)font->GetHeight()), form, index, 0,
        false, true, false);
    mSortButtons[0]->GetTextLabel()->SetBgOpacity(0.4f);
    label = mSortButtons[0]->GetTextLabel()->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mSortButtons[0], 6);
    index++;
    mSortButtons[0]->SetTriggerEvent(kTriggerChecked, mSortEvent);

    gResource->GetString(0x5039, text);
    location.SetX(145.0f);
    location.SetY(mSortButtons[0]->GetRectangle().GetBottom() + 2.0f);
    mSortButtons[1] = new UIRadioButton(kUnitSortFirst + 1, text, font, GERectangle(location, 67.0f, (float)font->GetHeight()), form, index, 0,
        false, false, false);
    mSortButtons[1]->GetTextLabel()->SetBgOpacity(0.4f);
    label = mSortButtons[1]->GetTextLabel()->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mSortButtons[1], 6);
    index++;
    mSortButtons[1]->SetTriggerEvent(kTriggerChecked, mSortEvent);

    gResource->GetString(0x503a, text);
    location.SetX(145.0f);
    location.SetY(mSortButtons[1]->GetRectangle().GetBottom() + 2.0f);
    mSortButtons[2] = new UIRadioButton(kUnitSortFirst + 2, text, font, GERectangle(location, 67.0f, (float)font->GetHeight()), form, index, 0,
        false, false, false);
    mSortButtons[2]->GetTextLabel()->SetBgOpacity(0.4f);
    label = mSortButtons[2]->GetTextLabel()->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    form->AddControl(mSortButtons[2], 6);
    index++;
    mSortButtons[2]->SetTriggerEvent(kTriggerChecked, mSortEvent);

    location.SetXY(260.0f, 465.0f);
    mCargoList = new EEUIFSELBCargoList(kUnitCargoList, std::vector<UWideString>(), font, false, location, 225, 99,
        form, index, 3);
    mCargoList->SetBgOpacity(0.4f);
    label = mCargoList->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    mCargoList->GetSelectedBackground()->SetColor(GEColor(0.0f, 0.0f, 1.0f));
    form->AddControl(mCargoList, 6);
    index++;

    gResource->GetString(0x503b, text);
    location.SetXY(mCargoList->GetRectangle().GetRight() + 2.0f, 539.0f);
    mRemoveCargo = new EEUIFSEBRemoveCargo(kUnitRemoveCargo, NULL, NULL, NULL, location, 100, 25, form, index, 2);
    mRemoveCargo->SetText(text, font);
    mRemoveCargo->SetBgOpacity(1.0f);
    label = mRemoveCargo->GetGEText();
    label->SetFgColor(GEColor(1.0f, 1.0f, 1.0f));
    label->SetIsTransparent(true);
    form->AddControl(mRemoveCargo, 6);
    index++;

    location.SetXY(500.0f, 465.0f);
    mRotation = new EEUIFSEBRotation(kUnitRotation, NULL, NULL, NULL, location, 50, 50, form, index, 0);
    mRotation->SetStringTableID(0x2144);
    form->AddControl(mRotation, 6);
    index++;

    mClick = new EESEAMouseClick;
    mLasso = new EESEALasso;
    mPlaceUnit = new EESEAPlaceUnit;
    mPlaceGate = new EESEAPlaceGate;
    mPlaceWall = new EESEAPlaceWall;
    mMoveUnit = new EESEAMoveUnit;
    mSelectUnits = new EEUICSelectUnits(form, kUnitSelectUnits, index, mClick, mLasso);
    form->AddControl(mSelectUnits, 0);
    index++;
    mCommandUnits = new EESEUICCommandUnits(form, kUnitCommandUnits, index, mClick);
    form->AddControl(mCommandUnits, 0);
    index++;

    description.mHasAlpha = false;
    texture = gTextureManager->LoadTexture("textures\\scenunit", description);
    texture->SetFrame(0);
    texture->SetStageAlphaMode(kStageTexture, kAllStages);
    texture->SetStageColorMode(kStageTexture, kAllStages);
    texture->SetStageMinFilterMode(0, kAllStages);
    texture->SetStageMagFilterMode(0, kAllStages);
    texture->SetStageMipFilterMode(0, kAllStages);
    texture->SetStageMipMapBias(-1.0f, kAllStages);
    texture->SetStageTextureAddressingMode(2, kAllStages);
    mListBackground = new GEBitmap;
    mListBackground->SetTexture(texture, DAT_00919428);

    mUnitUnderMouse = -1;
    mIsPlacingWall = false;
    mIsPlacing = false;
    mIsPlacingGate = false;
    mIsMovingGate = false;
    mShownOwner = kOwnerNone;
    mShownSorting = 3;
    mShownType = 6;
    FUN_0058bdeb(false);
    id = kUnitInfoFirst;
    mUnitInfo = new Class_00594c3f(id, index, form);
}

S32 EEUIFSEESortUnitList::ProcessEvent(UIForm *form, UIEntity *)
{
    ((EEUIFScenarioEditor *)form)->FUN_00405a81()->FUN_0058c2f5();
    return 0;
}

EESEUnit::~EESEUnit()
{
    U32 i;

    delete mWorldButton;
    delete mPlayerButton;
    delete mSortLabel;
    delete mCargoLabel;
    for (i = 0; i < 6; i++)
        delete mUnitTypes[i];
    delete mSortButtons[0];
    delete mSortButtons[1];
    delete mSortButtons[2];
    delete mUnitList;
    delete mCargoList;
    delete mRemoveCargo;
    delete mRotation;
    delete mSelectUnits;
    delete mCommandUnits;
    mClick->Dereference();
    mLasso->Dereference();
    mPlaceUnit->Dereference();
    mPlaceGate->Dereference();
    mPlaceWall->Dereference();
    mMoveUnit->Dereference();
    for (i = 0; i < 12; i++)
        mTypeBitmaps[i]->Dereference();
    mListBackground->Dereference();
    mSortEvent->Dereference();
    delete mUnitInfo;
}

void EESEUnit::FUN_0058b97f()
{
    GE2DPoint start(mWall.mStart);
    GE2DPoint end(mWall.mEnd);

    mPlaceWall->FUN_0059a050(start, end, mWorldButton->GetIsChecked() ? 0 : mPlayers->GetSelection() + 1,
                             mWall.mTechnology);
}

void EESEUnit::FUN_0058b9d7()
{
    EEWorld::DAT_00918300.FUN_0052e1ad();
    mIsPlacingWall = false;
    mIsPlacing = false;
}

void EESEUnit::FUN_0058b9f4()
{
    if (mIsPlacing || mMoveUnit != NULL) {
        if (!mIsPlacingWall && !mIsPlacingGate)
            FUN_005f4dda(gMouse->GetLocation());
        else if (mIsPlacingWall) {
            std::vector<U2DPoint<S32> > tiles;
            std::vector<GE2DPoint> points;
            GE2DPoint point;
            RTSTile *tile;
            S32 x;
            S32 y;

            FUN_0066322b(gMouse->GetLocation(), tile, x, y, true);
            point.SetX(x);
            point.SetY(y);
            if (mWall.mState == EEUIBuildWall::kAwaitsStart) {
                point.SetX(point.GetX() + 0.5f);
                point.SetY(point.GetY() + 0.5f);
                tiles.clear();
                tiles.push_back(U2DPoint<S32>(point));
                EEWorld::DAT_00918300.mUnknownb18->Enter();
                FUN_00629d75(tiles, mWall.mTechnology, mWall.mPlayer);
                EEWorld::DAT_00918300.mUnknownb18->Leave();
            }
            if (mWall.mState == EEUIBuildWall::kAwaitsEnd) {
                point.SetX(point.GetX() + 0.5f);
                point.SetY(point.GetY() + 0.5f);
                tiles.clear();
                mWall.mStart.InterpolateTo(point, 1.0f, points);
                for (U32 i = 0; i < points.size(); i++)
                    tiles.push_back(U2DPoint<S32>(points[i]));
                EEWorld::DAT_00918300.mUnknownb18->Enter();
                FUN_00629d75(tiles, mWall.mTechnology, mWall.mPlayer);
                EEWorld::DAT_00918300.mUnknownb18->Leave();
            }
        } else if (mIsPlacingGate) {
            RTSTile *tile;
            S32 x;
            S32 y;
            U32 direction;

            FUN_0066322b(gMouse->GetLocation(), tile, x, y, true);
            direction = mGate.mDirection;
            if (FUN_00603069(U2DPoint<S32>(x, y), direction)) {
                FUN_005f47f4(0.0f, mGate.mClass, EEWorld::DAT_00918300.GetPlayer(mGate.mPlayer));
                FUN_005f5224(gMouse->GetLocation(), (S32 &)direction);
                mGate.mDirection = direction;
            } else {
                EEWorld::DAT_00918300.mUnknownb18->Enter();
                EEWorld::DAT_00918300.FUN_0052e1ad();
                EEWorld::DAT_00918300.mUnknownb18->Leave();
            }
        }
    }
}

void EESEUnit::FUN_0058bc86()
{
    mPlaceGate->FUN_00598f3d(U2DPoint<S32>(mGate.mX, mGate.mY),
                             mWorldButton->GetIsChecked() ? 0 : mPlayers->GetSelection() + 1, mGate.mTechnology,
                             mGate.mDirection);
}

void EESEUnit::FUN_0058bcd0()
{
    EEWorld::DAT_00918300.FUN_0052e1ad();
    mIsPlacingGate = false;
    mIsPlacing = false;
    mIsMovingGate = false;
    U32 &unitSet = mGate.mUnitSet;
    FUN_00603135(EEWorld::DAT_00918300.GetPlayer(mGate.mPlayer), unitSet);
}

void EESEUnit::FUN_0058bd07()
{
    if (mIsPlacing)
        FUN_0058c025(mRotation->GetForm()->GetMouseLocation());
}

void EESEUnit::FUN_0058bd25()
{
    GERectangle rectangle(0.0f, 0.0f, 800.0f, 438.0f);
    EEUIFScenarioEditor *editor = (EEUIFScenarioEditor *)mPlayers->GetForm();

    FUN_005351e8(rectangle);
    DAT_009128ca = false;
    DAT_009128cb = false;
    DAT_009128cc = false;
    if (DAT_009428a8 != NULL)
        DAT_009428a8->FUN_00514160();
    gUIManager->RedrawAll();
    gUIManager->GetCurrentForm()->SetAllControlsDirty();
    mPlayers->SetDisplayMode(kDisplayHidden);
    editor->GetManager()->RedrawAll();
    editor->FUN_0058f623();
    mUnitUnderMouse = kNoUnit;
    if (mMoveUnit->mIsMoving)
        mMoveUnit->FUN_00597a17();
    mIsPlacing = false;
    EEWorld::DAT_00918300.FUN_0052e1ad();
}

void EESEUnit::FUN_0058bdeb(bool isShown)
{
    if (isShown) {
        if (mCargoList->GetDisplayMode() == kDisplayHidden) {
            mCargoList->SetDisplayMode(kDisplayShown);
            mCargoLabel->SetDisplayMode(kDisplayShown);
            mRemoveCargo->SetDisplayMode(kDisplayShown);
        }
    } else if (mCargoList->GetDisplayMode() == kDisplayShown) {
        mCargoList->SetDisplayMode(kDisplayHidden);
        mCargoLabel->SetDisplayMode(kDisplayHidden);
        mRemoveCargo->SetDisplayMode(kDisplayHidden);
    }
}

void EESEUnit::FUN_0058be4b(EEUnit *unit)
{
    mUnitInfo->FUN_005952c4(unit);
}

void EESEUnit::FUN_0058be5d(const GERectangle &rectangle)
{
    GERectangle part;

    if (mListRectangle.And(rectangle, part))
        mCargoList->GetForm()->DrawBackground(mListBackground, part, GERectangle(0.0f, 0.0f, 255.0f, 255.0f),
                                              mListRectangle);
}

U32 EESEUnit::FUN_0058becb() const
{
    U32 owner = kOwnerWorld;

    if (!mWorldButton->GetIsChecked())
        owner = mPlayerButton->GetIsChecked() ? kOwnerPlayer : kOwnerNone;
    return owner;
}

float EESEUnit::FUN_0058bef0()
{
    return mRotation->FUN_0058a3a7();
}

U32 EESEUnit::FUN_0058befb() const
{
    U32 sorting = EEUIFSELBUnitList::kSortByName;

    if (!mSortButtons[0]->GetIsChecked()) {
        if (mSortButtons[1]->GetIsChecked())
            sorting = EEUIFSELBUnitList::kSortByEpoch;
        else
            sorting = mSortButtons[2]->GetIsChecked() ? EEUIFSELBUnitList::kSortByFamily : 3;
    }
    return sorting;
}

U32 EESEUnit::FUN_0058bf31() const
{
    return DAT_00919e68;
}

void EESEUnit::FUN_0058bf37()
{
    GE2DPoint location(0.0f, mPlayerButton->GetRectangle().GetBottom() + 2.0f);
    GERectangle rectangle(225.0f, 0.0f, 800.0f, 438.0f);

    FUN_005351e8(rectangle);
    DAT_009128ca = false;
    DAT_009128cb = false;
    DAT_009128cc = false;
    if (DAT_009428a8 != NULL)
        DAT_009428a8->FUN_00514160();
    gUIManager->RedrawAll();
    gUIManager->GetCurrentForm()->SetAllControlsDirty();
    mPlayers->SetLocation(location);
    if (mPlayerButton->GetIsChecked())
        mPlayers->SetDisplayMode(kDisplayShown);
    mListRectangle.SetLeft(0.0f);
    mListRectangle.SetTop(0.0f);
    mListRectangle.SetRight(224.0f);
    mListRectangle.SetBottom(437.0f);
    mPlayers->GetForm()->GetManager()->AddDirtyRectangle(mListRectangle, mPlayers->GetForm());
    FUN_0058c2f5();
}

void EESEUnit::FUN_0058c025(const GE2DPoint &)
{
    EEUIFScenarioEditor *editor = (EEUIFScenarioEditor *)mCargoLabel->GetForm();
    U32 selected;

    if (mUnitList->GetCurrentSelection(selected) != 0)
        return;
    if (mIsPlacingGate)
        mGate.FUN_0063fb2d();
    if (mIsPlacingWall)
        mWall.FUN_0063fb2d();
    EEWorld::DAT_00918300.FUN_0052e1ad();

    EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(
        mWorldButton->GetIsChecked() ? 0 : mPlayers->GetSelection() + 1);
    EETechTreeNode *node
        = player->GetTechTree()->FUN_004019a1(EEUnitClass::GetTechOf(mUnitList->GetClasses()[selected]));
    EEUnitClass *unitClass = EEUnitClass::DAT_009418a0[mUnitList->GetClasses()[selected]];
    if ((player->GetPlayerNumber() == 0 && unitClass->mField_245)
        || (player->GetPlayerNumber() > 0 && unitClass->mField_244)) {
        mIsPlacingWall = false;
        mIsPlacingGate = false;
        mIsPlacing = true;
        if (node != NULL && node->mData->mKind == kTechWall) {
            mIsPlacingWall = true;
            mIsPlacing = true;
            mWall.SetTechnology(node->mData->mId);
            mWall.FUN_0063fdcd(player->GetPlayerNumber());
        } else if (unitClass != NULL && unitClass->mClassType == kClassGate) {
            mIsMovingGate = false;
            mIsPlacingGate = true;
            mIsPlacing = true;
            mGate.SetTechnology(node->mData->mId);
            mGate.SetUnitSet(node->FUN_0042e31f(0));
            mGate.SetClass(unitClass);
            mGate.FUN_0063fb76(player->GetPlayerNumber());
        }
        editor->mUnknown200->FUN_0056313a(mUnitList->GetClasses()[selected], player->GetPlayerNumber());
    }
}

void EESEUnit::FUN_0058c1df()
{
    EEUIFScenarioEditor *editor = (EEUIFScenarioEditor *)mCargoList->GetForm();
    U32 selected;

    SPEND4(editor->mSelection), SPEND4(editor->mSelection);
    if (mCargoList->GetCurrentSelection(selected) != 0)
        selected = 0;
    mCargoList->RemoveAll();
    U32 count = editor->FUN_005604a1();
    for (U32 i = 0; i < count; i++) {
        EEComplexUnit *unit = editor->GetSelected(i)->GetComplexUnit();
        if (unit != NULL && unit->FUN_0042e347() > 0)
            for (U32 j = 0; j < unit->FUN_0042e347(); j++)
                mCargoList->FUN_00589d3e(unit->GetPassenger(j));
    }
    if (mCargoList->GetLineCount() > 0) {
        if (selected < mCargoList->GetLineCount())
            mCargoList->ChangeSelectionIndex(selected, true, false);
        else
            mCargoList->ChangeSelectionIndex(mCargoList->GetLineCount() - 1, true, false);
    }
}

void EESEUnit::FUN_0058c2f5()
{
    UWideString name;
    U32 type = FUN_0058bf31();
    U32 sorting = FUN_0058befb();
    U32 owner = FUN_0058becb();

    if (type != mShownType || sorting != mShownSorting || owner != mShownOwner) {
        if (mIsPlacingGate)
            mGate.FUN_0063fb2d();
        if (mIsPlacingWall)
            mWall.FUN_0063fb2d();
        EEWorld::DAT_00918300.mUnknownb18->Enter();
        EEWorld::DAT_00918300.FUN_0052e1ad();
        EEWorld::DAT_00918300.mUnknownb18->Leave();
        if (owner == kOwnerWorld)
            mPlayers->SetDisplayMode(kDisplayHidden);
        else
            mPlayers->SetDisplayMode(kDisplayShown);
        mUnitList->FUN_00589b13(sorting);
        mUnitList->RemoveAll();
        for (U32 i = 0; i < kUnitClassCount; i++) {
            EEUnitClass *unitClass = EEUnitClass::DAT_009418a0[i];
            if (unitClass != NULL && unitClass->mField_318
                && ((owner == kOwnerWorld && unitClass->mField_245)
                    || (owner == kOwnerPlayer && unitClass->mField_244))) {
                if (unitClass->mField_224 == kUnitSet27) {
                    if (type == 4)
                        mUnitList->FUN_005899bc(unitClass->mIndex);
                } else if (unitClass->mClassType == kClassLandMilitaryHero) {
                    if (type == 4)
                        mUnitList->FUN_005899bc(unitClass->mIndex);
                } else if (unitClass->mTerrain & kUnitInAir) {
                    if (type == 1)
                        mUnitList->FUN_005899bc(unitClass->mIndex);
                } else if (unitClass->Slot54()) {
                    if (type == 3)
                        mUnitList->FUN_005899bc(unitClass->mIndex);
                } else if (unitClass->mTerrain & kUnitOnLand) {
                    if (type == 0)
                        mUnitList->FUN_005899bc(unitClass->mIndex);
                } else if (unitClass->mTerrain & kUnitOnWater) {
                    if (type == 2)
                        mUnitList->FUN_005899bc(unitClass->mIndex);
                } else if (type == 5)
                    mUnitList->FUN_005899bc(unitClass->mIndex);
            }
        }
        if (mUnitList->GetLineCount() != 0) {
            if (mUnitList->ScrollBarExists())
                mUnitList->SetScrollBarCurrentRange(0);
            mUnitList->ChangeSelectionIndex(0, true, false);
        }
        mShownOwner = owner;
        mShownSorting = sorting;
        mShownType = type;
    }
}

void EESEUnit::FUN_0058c4f1(const GE2DPoint &mouse)
{
    if (!mIsPlacing && !mMoveUnit->mIsMoving) {
        if (DAT_00919470.GetViewRectangle().Contains(mouse)) {
            if (UIManager::GetLMouseButton()->JustDoublePressed()) {
                EEUnit *unit = EEUnitPicker::DAT_009125d8.FUN_0050ec37(mouse, false);
                if (unit != NULL) {
                    if (unit->mClass->mClassType != kClassGate)
                        mMoveUnit->FUN_005977a3(unit->mUnitID);
                    else {
                        mIsPlacingGate = true;
                        mIsPlacing = true;
                        mIsMovingGate = true;
                        mGate.SetTechnology(unit->mClass->mTech);
                        mGate.SetUnitSet(unit->FUN_0040dce7()->FUN_0042e31f(0));
                        mGate.SetClass(unit->mClass);
                        unit->FUN_00616c31(false, false, false);
                        mGate.FUN_0063fb76(unit->mPlayer->GetPlayerNumber());
                    }
                    unit->FUN_004fcad3();
                }
            } else if (UIManager::GetLMouseButton()->JustPressed())
                mSelectUnits->FUN_00643852(mouse);
            else if (UIManager::GetRMouseButton()->JustPressed())
                mCommandUnits->FUN_00641c7f(mouse);
        }
    } else if (!mIsPlacingWall && !mIsPlacingGate) {
        EEWorld::DAT_00918300.mUnknownb18->Enter();
        EEUnit *unit = EEUnitPicker::DAT_009125d8.FUN_0050ec37(mouse, false);
        if (unit != NULL) {
            mUnitUnderMouse = unit->mUnitID;
            unit->FUN_004fcad3();
        } else
            mUnitUnderMouse = kNoUnit;
        if (DAT_00919470.GetViewRectangle().Contains(mouse)) {
            if (UIManager::GetLMouseButton()->JustPressed()) {
                U32 player = mWorldButton->GetIsChecked() ? 0 : mPlayers->GetSelection() + 1;
                if (mIsPlacing)
                    mPlaceUnit->FUN_0059972a(player);
                else {
                    mMoveUnit->FUN_00597826();
                    mUnitUnderMouse = kNoUnit;
                }
            } else if (UIManager::GetRMouseButton()->JustUnpressed()) {
                EEWorld::DAT_00918300.FUN_0052e1ad();
                mUnitUnderMouse = kNoUnit;
                mIsPlacing = false;
                mMoveUnit->FUN_00597a17();
            }
        }
        EEWorld::DAT_00918300.mUnknownb18->Leave();
    } else if (mIsPlacingWall)
        mWall.FUN_0063fe56(mouse);
    else if (mIsPlacingGate) {
        if (!mIsMovingGate)
            mGate.FUN_0063fbf4(mouse);
        else if (!UIManager::GetLMouseButton()->JustUnpressed() && UIManager::GetLMouseButton()->GetValue() == 0
                 && !UIManager::GetLMouseButton()->JustPressed())
            mIsMovingGate = false;
    }
}

void EESEUnit::FUN_0058c780()
{
    EEUIFScenarioEditor *editor = (EEUIFScenarioEditor *)mRotation->GetForm();
    EEPlayer *player = EEWorld::DAT_00918300.GetOwnPlayer();
    ISEntity *key;

    if (editor->FUN_005604a1() > 0) {
        gISKeyboard->GetEntity(0xd3, key);      // delete
        if (key->JustPressed()) {
            EESEADeleteUnit *action;
            gISKeyboard->GetEntity(ISKeyboard::kShiftKey, key);
            if (key->GetValue() != 0)
                action = new EESEADeleteUnit(player->GetPlayerNumber(), true);
            else
                action = new EESEADeleteUnit(player->GetPlayerNumber(), false);
            action->Dereference();
        }
    }
    mRotation->UpdateKeyboard();
}
