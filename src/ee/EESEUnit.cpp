// U2DPoint's constructor is inline here
#define U2DPOINT_INLINE
#include "EESEUnit.h"

#include "../lle/ISEntity.h"
#include "../lle/ISKeyboard.h"
#include "../lle/InputSystem.h"
#include "../lle/TSLocks.h"
#include "../lle/UIComboBox.h"
#include "../lle/UIEvent.h"
#include "../lle/UIManager.h"
#include "../lle/UITextLabel.h"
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
    FUN_00603135(EEWorld::DAT_00918300.GetPlayer(mGate.mPlayer), mGate.mUnitSet);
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

    SPEND16(editor->mSelection);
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
