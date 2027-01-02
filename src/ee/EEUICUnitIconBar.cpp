#define GERECTANGLE_ASSIGN_IMPORTED
// EEUICUnitIconBar: the bar of small pictures below the selected units' data.
#include "EEUICUnitIconBar.h"

#include "../lle/GEBitmap.h"
#include "../lle/GELine.h"
#include "../lle/GERasterizer.h"
#include "../lle/NESynchronousCommunications.h"
#include "../lle/SESoundManager.h"
#include "../lle/UIControlsTable.h"
#include "../lle/UIForm.h"
#include "Class_0052aa81.h"
#include "EEButtonObject.h"
#include "EEComplexUnit.h"
#include "EEMessages.h"
#include "EEPlayer.h"
#include "EESelectedGroup.h"
#include "EESoundObject.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "MinMax.h"
#ifdef PORT
#include "../aoc/Paratroopers.h"
#include "../common/Edition.h"
#include "UnitClassRows.h"
#endif

#include <algorithm>

// (our names)
const U32 kMostPictures = 35;
const U32 kNoPicture = 100;
const float kPlaces = 25.0f;                    // that wide a picture is: so many fill the bar
const float kMargin = 0.1f;                     // parts of the bar's height, and of a picture's width
const float kBarsHeight = 0.18f;
const float kHitPointsTop = 0.09f;

static U32 DAT_009425b0;                        // sounds
static U32 DAT_009425ac;

EEUICUnitIconBar::EEUICUnitIconBar(UIControlsTable &table, const GERectangle &rectangle, UIForm *form)
    : UIControl(0, table.GetID(), rectangle, form, table.GetFormIndex(), 0)
    , mPicture(new GEBitmap)
{
    mButtons.clear();
    mDrawnButtons.clear();
    mHitPoints.clear();
    mDrawnHitPoints.clear();
    mPlace.SetLeft(0.0f);
    mPlace.SetRight((mRectangle.GetWidth() - kPlaces + 1.0f) * 0.04f);
    mPlace.SetTop(0.0f);
    mPlace.SetBottom(mRectangle.GetHeight());
    mFrame = table.CreateNormalBitmap(form->GetManager(), mPlace);

    EESoundObject *sound = EESoundObject::FUN_00405a58(0x207);
    if (sound != NULL) {
        sound->FUN_004d49a6();
        DAT_009425b0 = sound->GetSound();
    }
    sound = EESoundObject::FUN_00405a58(0x208);
    if (sound != NULL) {
        sound->FUN_004d49a6();
        DAT_009425ac = sound->GetSound();
    }
    mIsCargo = false;
    mIsChoosing = false;
    mStep = 0.0f;
    mDrawnStep = 0.0f;
}

EEUICUnitIconBar::~EEUICUnitIconBar()
{
    EESoundObject *sound = EESoundObject::FUN_00405a58(0x207);
    if (sound != NULL)
        sound->FUN_004d4aee();
    sound = EESoundObject::FUN_00405a58(0x208);
    if (sound != NULL)
        sound->FUN_004d4aee();
    mPicture->Dereference();
    mFrame->Dereference();
    for (std::vector<EEButtonObject *>::iterator button = mDrawnButtons.begin(); button != mDrawnButtons.end(); ++button)
        (*button)->FUN_004d031c();
}

S32 EEUICUnitIconBar::CopyData()
{
    for (std::vector<EEButtonObject *>::iterator old = mDrawnButtons.begin(); old != mDrawnButtons.end(); ++old)
        (*old)->FUN_004d031c();
    mDrawnButtons.clear();
    mDrawnHitPoints.clear();
    mDrawnChosen.clear();
    for (std::vector<EEButtonObject *>::iterator button = mButtons.begin(); button != mButtons.end(); ++button) {
        mDrawnButtons.push_back(*button);
        (*button)->FUN_004cfdcd();
    }
    for (std::vector<float>::iterator hitPoints = mHitPoints.begin(); hitPoints != mHitPoints.end(); ++hitPoints)
        mDrawnHitPoints.push_back(*hitPoints);
    for (std::vector<U32>::iterator chosen = mChosen.begin(); chosen != mChosen.end(); ++chosen)
        mDrawnChosen.push_back(*chosen);
    mDrawnStep = mStep;
    mDrawnPlace = mPlace;
    return UIControl::CopyData();
}

S32 EEUICUnitIconBar::DrawPolygons()
{
    U32 i;
    GERectangle picturePlace;
    GERectangle lostPlace;
    GERectangle leftPlace;
    GERectangle blackPlace;
    GE2DPoint location;
    GERhombus rhombus;
    GELine line;
    S32 result = UIControl::DrawPolygons();
    KEPT theMargin = mCopiedDrawRectangle.GetHeight() * kMargin;
    float margin = theMargin;
    float step = mDrawnPlace.GetWidth() * mDrawnStep;

    location.SetX(mCopiedDrawRectangle.GetLeft());
    location.SetY(mCopiedDrawRectangle.GetTop());

    GE2DPoint pictureLocation;

    pictureLocation = location;
    pictureLocation.SetY(location.GetY() + mCopiedDrawRectangle.GetHeight() * kBarsHeight + margin);
    picturePlace.SetLeft(0.0f);
    picturePlace.SetTop(pictureLocation.GetY());
    picturePlace.SetRight(mDrawnPlace.GetWidth());
    picturePlace.SetBottom(picturePlace.GetTop() + mDrawnPlace.GetHeight()
                           - (mCopiedDrawRectangle.GetHeight() * kBarsHeight + margin));
    blackPlace.SetLeft(location.GetX());
    blackPlace.SetTop(location.GetY());
    blackPlace.SetRight(blackPlace.GetLeft() + mDrawnPlace.GetWidth());
    blackPlace.SetBottom(blackPlace.GetTop() + mCopiedDrawRectangle.GetHeight() * kBarsHeight + margin);
    lostPlace.SetTop(location.GetY() + mCopiedDrawRectangle.GetHeight() * kHitPointsTop);
    lostPlace.SetBottom(lostPlace.GetTop() + margin);
    leftPlace.SetTop(location.GetY() + mCopiedDrawRectangle.GetHeight() * kHitPointsTop);
    leftPlace.SetBottom(leftPlace.GetTop() + margin);
    for (i = 0; i < mDrawnButtons.size() && i < kMostPictures; ++i) {
        blackPlace.SetLeft(location.GetX());
        blackPlace.SetRight(blackPlace.GetLeft() + mDrawnPlace.GetWidth());
        leftPlace.SetLeft(mDrawnPlace.GetWidth() * 0.1f + location.GetX());
        leftPlace.SetRight(leftPlace.GetLeft() + mDrawnHitPoints[i] * (mDrawnPlace.GetWidth() * 0.8f));
        lostPlace.SetLeft(leftPlace.GetRight());
        lostPlace.SetRight(mDrawnPlace.GetWidth() * 0.9f + location.GetX());

        mPicture->SetTexture(mDrawnButtons[i]->GetTexture(), GetScreenIndex());

        U32 textureScreen = DAT_00918ea8.mValues.mScreenID;

        mDrawnButtons[i]->FUN_004cff8b(mPicture, &picturePlace, textureScreen);
        mPicture->SetLocation(pictureLocation);
        GetRasterizer()->Draw(mPicture, GetScreenIndex());
        rhombus.SetColor(GEColor(0.0f, 0.0f, 0.0f));
        rhombus.SetRectangle(blackPlace);
        GetRasterizer()->Draw(&rhombus, GetScreenIndex());
        rhombus.SetColor(GEColor(1.0f, 0.0f, 0.0f));
        rhombus.SetRectangle(lostPlace);
        GetRasterizer()->Draw(&rhombus, GetScreenIndex());
        rhombus.SetColor(GEColor(0.0f, 1.0f, 0.0f));
        rhombus.SetRectangle(leftPlace);
        GetRasterizer()->Draw(&rhombus, GetScreenIndex());
        mFrame->SetLocation(location);
        result = GetRasterizer()->Draw(mFrame, GetScreenIndex());

        std::vector<U32>::iterator chosen = std::find(mDrawnChosen.begin(), mDrawnChosen.end(), i);

        if (chosen != mDrawnChosen.end()) {

            line.SetStartPoint(location);
            line.SetEndPoint(GE2DPoint(mDrawnPlace.GetWidth() + location.GetX(), location.GetY()));
            line.SetColor(GEColor(1.0f, 0.0f, 0.0f));
            U32 screen = GetScreenIndex();
            DAT_00919794->Draw(&line, 1, screen);
            line.SetEndPoint(GE2DPoint(location.GetX(), location.GetY() + mDrawnPlace.GetHeight()));
            screen = GetScreenIndex();
            DAT_00919794->Draw(&line, 1, screen);
            line.SetStartPoint(GE2DPoint(mDrawnPlace.GetWidth() + location.GetX(), location.GetY() + mDrawnPlace.GetHeight()));
            screen = GetScreenIndex();
            DAT_00919794->Draw(&line, 1, screen);
            line.SetEndPoint(GE2DPoint(mDrawnPlace.GetWidth() + location.GetX(), location.GetY()));
            screen = GetScreenIndex();
            result = DAT_00919794->Draw(&line, 1, screen);
        }
        location.SetX(location.GetX() + step + 1.0f);
        location.SetY(location.GetY());
        pictureLocation = location;
        pictureLocation.SetY(location.GetY() + mCopiedDrawRectangle.GetHeight() * kBarsHeight + margin);
    }
    return result;
}

EEUnit *EEUICUnitIconBar::FUN_006442a4(U32 index) const
{
    EEUnit *unit = NULL;
    EEPlayer *player = EEWorld::DAT_00918300.GetOwnPlayer();
    EESelectedGroup *selection = player->mPredictedSelection;

    if (index != kNoPicture && selection != NULL && selection->FUN_0055d82a() > 0) {
        EEComplexUnit *first = selection->FUN_0055d81b(0);

        if (mIsCargo && index < first->FUN_0042e347())
            unit = first->GetPassenger(index);
        else if (index < selection->FUN_0055d82a())
            unit = player->mPredictedSelection->FUN_0055d81b(index);
    }
    return unit;
}

U32 EEUICUnitIconBar::FUN_00644332() const
{
    U32 index = kNoPicture;

    if (mButtons.size() > 0) {
        GE2DPoint offset;

        offset.SetX(GetMouseLocation().GetX() - mRectangle.GetLeft());
        offset.SetY(GetMouseLocation().GetY() - mRectangle.GetTop());   // not used
        index = (U32)(offset.GetX() / (mPlace.GetWidth() * mStep + 1.0f));
    }
    return index;
}

void EEUICUnitIconBar::FUN_00644393(U32 unitClass, std::vector<U32> &units) const
{
    for (U32 i = 0; i < mButtons.size(); i++) {
        EEUnit *unit = FUN_006442a4(i);

        if (unit != NULL && unit->GetClass()->GetIndex() == unitClass)
            units.push_back(unit->GetUnitID());
    }
}

static inline bool IsAirfield(U32 unitClass)    // (our name)
{
#ifdef PORT
    return EEUnitClass::FUN_005e7c16(unitClass)->HoldsPlanes();
#else
    return unitClass == kUnitAirport || unitClass == 126 || unitClass == 127;       // the carriers
#endif
}

S32 EEUICUnitIconBar::MouseLButtonUp()
{
    std::vector<U32> units;
    EEPlayer *player = EEWorld::DAT_00918300.GetOwnPlayer();

    if (mRectangle.Contains(GetMouseLocation())) {
        EESelectedGroup *selection = player->mPredictedSelection;
        U32 index = FUN_00644332();
        EEUnit *unit = FUN_006442a4(index);

        if (unit != NULL) {
            EEComplexUnit *first = selection->FUN_0055d81b(0);
            NEMessage *message;

            if (!mIsCargo) {
                if (ControlKeyPressed()) {
                    FUN_00644393(unit->GetClass()->GetIndex(), units);
                    message = new EEMSelectTheseUnits(units);
                    gSoundManager->Play(DAT_009425b0, 1.0f, 0.0f, 1.0f, false, NULL);
                    DAT_0091984c->ProcessLocalUserInput(message, 0xff);
                } else if (mIsChoosing || ShiftKeyPressed()) {
                    mIsChoosing = true;
                    mChosenUnits.push_back(unit->GetUnitID());
                    mChosen.push_back(index);
                    gSoundManager->Play(DAT_009425ac, 1.0f, 0.0f, 1.0f, false, NULL);
                    SetDirty(true);
                } else {
                    message = new EEMSelectUnit(unit->GetUnitID());
                    gSoundManager->Play(DAT_009425b0, 1.0f, 0.0f, 1.0f, false, NULL);
                    DAT_0091984c->ProcessLocalUserInput(message, 0xff);
                }
            } else if (first->GetClass()->FUN_00404b37()) {
                message = new EEMImmediateCargoUnload(first->GetUnitID(), unit->GetUnitID(), false);
                gSoundManager->Play(DAT_009425b0, 1.0f, 0.0f, 1.0f, false, NULL);
                DAT_0091984c->ProcessLocalUserInput(message, 0xff);
            } else if (IsAirfield(first->GetClass()->GetIndex())) {
                bool isBusy = false;

#ifdef PORT
                if (unit->GetClass()->mFamily == 5 || (IsConquest() && unit->GetClass()->mFamily == kFamilySpaceFighter)) {
#else
                if (unit->GetClass()->mFamily == 5) {
#endif
                    if (first->FUN_005e154f(1) != NULL)
                        isBusy = true;
#ifdef PORT
                } else if (IsParatrooperPlane(unit->GetClass())) {
                    isBusy = first->FUN_005e154f(kParatrooperQueue) != NULL;
#endif
                } else if (unit->GetClass()->mFamily == 20) {
                    if (first->FUN_005e154f(2) != NULL)
                        isBusy = true;
                } else if (unit->GetClass()->mFamily == 42) {
                    if (first->FUN_005e154f(3) != NULL)
                        isBusy = true;
                }

                EEComplexUnit *aircraft = (EEComplexUnit *)unit;

                if (!isBusy
                    && !(aircraft->FUN_005f3473(1).size() > 0 && aircraft->mGoalQueues[1].FUN_005f3434() != NULL)) {
                    message = new EEMScrambleAircraft(unit->GetUnitID(), first->GetTileX(), first->GetTileY());
                    gSoundManager->Play(DAT_009425b0, 1.0f, 0.0f, 1.0f, false, NULL);
                    DAT_0091984c->ProcessLocalUserInput(message, 0xff);
                }
            }
        }
    }
    ReleaseCapturedMouse();
    return 0;
}

S32 EEUICUnitIconBar::MouseRButtonUp()
{
    if (mRectangle.Contains(GetMouseLocation())) {
        EEUnit *unit = FUN_006442a4(FUN_00644332());

        if (unit != NULL && !mIsCargo) {
            DAT_0091984c->ProcessLocalUserInput(new EEMRemoveUnitFromSelectedGroup(unit->GetUnitID()), 0xff);
            gSoundManager->Play(DAT_009425b0, 1.0f, 0.0f, 1.0f, false, NULL);
        } else if (mIsCargo && unit != NULL) {
            EEComplexUnit *first = EEWorld::DAT_00918300.GetOwnPlayer()->mPredictedSelection->FUN_0055d81b(0);

            if (first != NULL && first->GetClass()->FUN_00404b37()) {
                DAT_0091984c->ProcessLocalUserInput(
                    new EEMImmediateCargoUnload(first->GetUnitID(), unit->GetUnitID(), false), 0xff);
                gSoundManager->Play(DAT_009425b0, 1.0f, 0.0f, 1.0f, false, NULL);
            }
        }
    }
    ReleaseCapturedMouse();
    return 0;
}

S32 EEUICUnitIconBar::MouseMove(const GE2DPoint &)
{
    if (mIsChoosing) {
        mIsChoosing = ShiftKeyPressed();
        if (!mIsChoosing) {
            DAT_0091984c->ProcessLocalUserInput(new EEMSelectTheseUnits(mChosenUnits), 0xff);
            mChosenUnits.clear();
            mChosen.clear();
        }
    }
    return 0;
}

void EEUICUnitIconBar::FUN_00644844()
{
    EESelectedGroup *selection = EEWorld::DAT_00918300.GetOwnPlayer()->mPredictedSelection;
    EEComplexUnit *first = selection->FUN_0055d82a() > 0 ? selection->FUN_0055d81b(0) : NULL;
    U32 count;

    if (selection->FUN_0055d82a() == 1 && first != NULL && first->GetCargo().size() > 0)
        count = first->GetCargo().size() < kMostPictures ? first->GetCargo().size() : kMostPictures;
    else
        count = selection->FUN_0055d82a() < kMostPictures ? selection->FUN_0055d82a() : kMostPictures;
    mStep = EE_MIN(1.0f, ((mRectangle.GetWidth() - mPlace.GetWidth() - kPlaces + 1.0f) / mPlace.GetWidth() - 1.0f)
                             / (count - 1.0f));
    mButtons.clear();
    mHitPoints.clear();
    mChosenUnits.clear();
    mChosen.clear();
    mIsCargo = false;
    for (U32 i = 0; i < selection->FUN_0055d82a(); i++) {
        EEComplexUnit *unit = selection->FUN_0055d81b(i);

        if (selection->FUN_0055d82a() == 1 && unit->FUN_0042e347() != 0) {
            for (U32 j = 0; j < unit->FUN_0042e347(); j++) {
                EEComplexUnit *cargo = unit->GetPassenger(j);

                mButtons.push_back(cargo->GetUpgrade()->GetButton());

                KEPT hitPoints = (KEPT)cargo->GetHitPoints() / cargo->GetUpgrade()->mHitPoints;

                mHitPoints.push_back(EE_MAX(EE_MIN(hitPoints, 1.0f), 0.0f));
                mIsCargo = true;
            }
        } else {
            mButtons.push_back(unit->GetUpgrade()->GetButton());
            mHitPoints.push_back((KEPT)unit->GetHitPoints() / (KEPT)unit->GetUpgrade()->mHitPoints);
        }
    }
    SetDirty(true);
}

#ifdef PORT
void EEUICUnitIconBar::StretchPictures(float, float y)
{
    float width = mPlace.GetWidth();

    mPlace.SetRight((mRectangle.GetWidth() - kPlaces + 1.0f) * 0.04f);      // as the constructor
    mPlace.SetBottom(mRectangle.GetHeight());
    mFrame->Stretch((mPlace.GetWidth() + 1.0f) / (width + 1.0f), y);
}
#endif
