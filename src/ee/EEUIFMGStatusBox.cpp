#include "EEUIFMGStatusBox.h"

#include "../lle/ErrorSystem.h"
#include "../lle/GEBitmap.h"
#include "../lle/GERasterizer.h"
#include "../lle/GETexture.h"
#include "../lle/GETextureManager.h"
#include "../lle/UIBackground.h"
#include "../lle/UIForm.h"
#include "../lle/UIStatusBar.h"
#include "../lle/UITextLabel.h"
#include "../lle/UResourceFile.h"
#include "Class_0052aa81.h"
#include "EEComplexUnit.h"
#include "EEPlayer.h"
#include "EEUICPortrait.h"
#include "EEUIFMGAttribute.h"
#include "EEUIFMGStatusBar.h"
#include "EEUIFMainGame.h"
#include "EEUIManager.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#ifdef PORT
#include "../common/Edition.h"
#include "UnitClassRows.h"
#endif

const S32 kStringGate33c = 0x7c7c;              // (our names)
const S32 kStringGateNot33c = 0x7c7d;
const U32 kStringTransport = 0x7547;
const S32 kMilliseconds = 1000;

// The bars' colours
static const GEColor DAT_00943298(0.0f, 0.0f, 1.0f);    // power
static const GEColor DAT_00943288(1.0f, 1.0f, 0.0f);    // field_338
static const GEColor DAT_00943278(0.0f, 1.0f, 0.5f);    // flight time

// The attributes' pictures, each with the one for the pressed button behind it (our names)
enum {
    kPictureAttack = 0,
    kPictureRange = 2,
    kPictureSpeed = 4,
    kPictureAreaEffect = 6,
    kPictureShock = 8,
    kPicturePierce = 10,
    kPictureArrow = 12,
    kPictureGun = 14,
    kPictureMissile = 16,
    kPictureLaser = 18,
    kPictureRepair = 20,
    kPictureHitPoints = 24,
    kPictureFlightTime = 26,
    kPictureResource4 = 28,                     // what a unit carries, by the kind of resource
    kPictureResource5 = 30,
    kPictureResource3 = 32,
    kPictureResource2 = 34,
    kPictureResource6 = 36,
    kPicturePower = 42,
    kPicture338 = 44,
    kPicture1b0 = 46
#ifdef PORT
    , kPictureCarbon = 48                     // The Art of Conquest's Mars has it for wood
#endif
};

Picture_00942eb8 EEUIFMGStatusBox::DAT_00942eb8[kPictureCount];

// Where each picture is
struct PictureSource {
    PictureSource(U32 index, const GE2DPoint &topLeft, const GE2DPoint &bottomRight, U32 width, U32 height, bool isKnown)
        : mIndex(index), mTopLeft(topLeft), mBottomRight(bottomRight)
    {
        mWidth = width;
        mHeight = height;
        mIsKnown = isKnown;
    }

    U32 mIndex;                                 // 0
    GE2DPoint mTopLeft;                         // 4
    GE2DPoint mBottomRight;                     // c
    U32 mWidth;                                 // 14
    U32 mHeight;                                // 18
    bool mIsKnown;                              // 1c without, it's on the first texture
};

ASSERT_SIZE(PictureSource, 0x20);

static PictureSource DAT_009428b0[kPictureCount] = {
    PictureSource(0, GE2DPoint(1.0f, 1.0f), GE2DPoint(80.0f, 80.0f), 80, 80, true),
    PictureSource(1, GE2DPoint(0.0f, 0.0f), GE2DPoint(79.0f, 79.0f), 80, 80, true),
    PictureSource(2, GE2DPoint(161.0f, 1.0f), GE2DPoint(240.0f, 80.0f), 80, 80, true),
    PictureSource(3, GE2DPoint(160.0f, 0.0f), GE2DPoint(239.0f, 79.0f), 80, 80, true),
    PictureSource(4, GE2DPoint(81.0f, 1.0f), GE2DPoint(160.0f, 80.0f), 80, 80, true),
    PictureSource(5, GE2DPoint(80.0f, 0.0f), GE2DPoint(159.0f, 79.0f), 80, 80, true),
    PictureSource(6, GE2DPoint(161.0f, 161.0f), GE2DPoint(240.0f, 240.0f), 80, 80, true),
    PictureSource(7, GE2DPoint(160.0f, 160.0f), GE2DPoint(239.0f, 239.0f), 80, 80, true),
    PictureSource(8, GE2DPoint(1.0f, 81.0f), GE2DPoint(80.0f, 160.0f), 80, 80, true),
    PictureSource(9, GE2DPoint(0.0f, 80.0f), GE2DPoint(79.0f, 159.0f), 80, 80, true),
    PictureSource(10, GE2DPoint(161.0f, 81.0f), GE2DPoint(240.0f, 160.0f), 80, 80, true),
    PictureSource(11, GE2DPoint(160.0f, 80.0f), GE2DPoint(239.0f, 159.0f), 80, 80, true),
    PictureSource(12, GE2DPoint(81.0f, 81.0f), GE2DPoint(160.0f, 160.0f), 80, 80, true),
    PictureSource(13, GE2DPoint(80.0f, 80.0f), GE2DPoint(159.0f, 159.0f), 80, 80, true),
    PictureSource(14, GE2DPoint(1.0f, 161.0f), GE2DPoint(80.0f, 240.0f), 80, 80, true),
    PictureSource(15, GE2DPoint(0.0f, 160.0f), GE2DPoint(79.0f, 239.0f), 80, 80, true),
    PictureSource(16, GE2DPoint(0.0f, 40.0f), GE2DPoint(35.0f, 57.0f), 35, 17, true),
    PictureSource(17, GE2DPoint(35.0f, 40.0f), GE2DPoint(70.0f, 57.0f), 35, 17, true),
    PictureSource(18, GE2DPoint(81.0f, 161.0f), GE2DPoint(160.0f, 240.0f), 80, 80, true),
    PictureSource(19, GE2DPoint(80.0f, 160.0f), GE2DPoint(159.0f, 239.0f), 80, 80, true),
    PictureSource(20, GE2DPoint(96.0f, 0.0f), GE2DPoint(131.0f, 17.0f), 35, 17, true),
    PictureSource(21, GE2DPoint(131.0f, 0.0f), GE2DPoint(166.0f, 17.0f), 35, 17, true),
    PictureSource(22, GE2DPoint(96.0f, 0.0f), GE2DPoint(131.0f, 17.0f), 35, 17, true),
    PictureSource(23, GE2DPoint(131.0f, 0.0f), GE2DPoint(166.0f, 17.0f), 35, 17, true),
    PictureSource(24, GE2DPoint(1.0f, 81.0f), GE2DPoint(63.0f, 143.0f), 63, 63, true),
    PictureSource(25, GE2DPoint(0.0f, 80.0f), GE2DPoint(62.0f, 142.0f), 63, 63, true),
    PictureSource(26, GE2DPoint(1.0f, 144.0f), GE2DPoint(63.0f, 206.0f), 63, 63, true),
    PictureSource(27, GE2DPoint(0.0f, 143.0f), GE2DPoint(62.0f, 205.0f), 63, 63, true),
    PictureSource(28, GE2DPoint(160.0f, 1.0f), GE2DPoint(239.0f, 80.0f), 80, 80, true),
    PictureSource(29, GE2DPoint(160.0f, 1.0f), GE2DPoint(239.0f, 80.0f), 80, 80, true),
    PictureSource(30, GE2DPoint(1.0f, 80.0f), GE2DPoint(80.0f, 159.0f), 80, 80, true),
    PictureSource(31, GE2DPoint(1.0f, 80.0f), GE2DPoint(80.0f, 159.0f), 80, 80, true),
    PictureSource(32, GE2DPoint(81.0f, 1.0f), GE2DPoint(160.0f, 80.0f), 80, 80, true),
    PictureSource(33, GE2DPoint(81.0f, 1.0f), GE2DPoint(160.0f, 80.0f), 80, 80, true),
    PictureSource(34, GE2DPoint(1.0f, 1.0f), GE2DPoint(80.0f, 80.0f), 80, 80, true),
    PictureSource(35, GE2DPoint(1.0f, 1.0f), GE2DPoint(80.0f, 80.0f), 80, 80, true),
    PictureSource(36, GE2DPoint(81.0f, 80.0f), GE2DPoint(160.0f, 159.0f), 80, 80, true),
    PictureSource(37, GE2DPoint(81.0f, 80.0f), GE2DPoint(160.0f, 159.0f), 80, 80, true),
    PictureSource(38, GE2DPoint(196.0f, 143.0f), GE2DPoint(218.0f, 160.0f), 22, 17, true),
    PictureSource(39, GE2DPoint(196.0f, 143.0f), GE2DPoint(218.0f, 160.0f), 22, 17, true),
    PictureSource(40, GE2DPoint(196.0f, 41.0f), GE2DPoint(218.0f, 58.0f), 22, 17, true),
    PictureSource(41, GE2DPoint(196.0f, 41.0f), GE2DPoint(218.0f, 58.0f), 22, 17, true),
    PictureSource(42, GE2DPoint(81.0f, 1.0f), GE2DPoint(160.0f, 81.0f), 80, 80, true),
    PictureSource(43, GE2DPoint(80.0f, 0.0f), GE2DPoint(159.0f, 80.0f), 80, 80, true),
    PictureSource(44, GE2DPoint(1.0f, 1.0f), GE2DPoint(80.0f, 81.0f), 80, 80, true),
    PictureSource(45, GE2DPoint(0.0f, 0.0f), GE2DPoint(79.0f, 80.0f), 80, 80, true),
    PictureSource(46, GE2DPoint(1.0f, 1.0f), GE2DPoint(80.0f, 81.0f), 80, 80, true),
    PictureSource(47, GE2DPoint(0.0f, 0.0f), GE2DPoint(79.0f, 80.0f), 80, 80, true)
#ifdef PORT
    // the original's are at (160, 80) of "unit upgrades_03", where nothing is: this is the panel's
    , PictureSource(48, GE2DPoint(202.0f, 0.0f), GE2DPoint(238.0f, 34.0f), 36, 34, true),
    PictureSource(49, GE2DPoint(202.0f, 0.0f), GE2DPoint(238.0f, 34.0f), 36, 34, true)
#endif
};

bool DAT_009432a4;                              // the pictures are there

// the next of the unit's attributes, whose number among them goes to place
#define SHOW_ATTRIBUTE(count, place, picture, improvement) \
    mPlaces[place] = count; \
    DAT_00942eb8[picture].mBitmap->ComputeStretchedCoordsAndScale(mAttributes[mAttributeCount]->FUN_00651218(), \
        mAttributes[mAttributeCount]->FUN_00651218(), DAT_00942eb8[picture].mRectangle, mAttributes[count]->GetScreenIndex()); \
    DAT_00942eb8[picture + 1].mBitmap->ComputeStretchedCoordsAndScale(mAttributes[mAttributeCount]->FUN_00651218(), \
        mAttributes[mAttributeCount]->FUN_00651218(), DAT_00942eb8[picture + 1].mRectangle, \
        mAttributes[count]->GetScreenIndex()); \
    mAttributes[count]->SetNormalBitmap(DAT_00942eb8[picture].mBitmap); \
    mAttributes[count]->SetPressedBitmap(DAT_00942eb8[picture + 1].mBitmap); \
    mAttributes[count]->SetImprovement(improvement); \
    mAttributes[count]->SetCount(0); \
    mAttributes[count]->SetDisplayMode(kDisplayShown); \
    mAttributes[count]->SetLabel(mLabels[count]); \
    count++

// the picture of the resource that the unit carries, behind its attributes
#define SHOW_RESOURCE(picture) \
    DAT_00942eb8[picture].mBitmap->ComputeStretchedCoordsAndScale(mAttributes[mAttributeCount]->FUN_00651218(), \
        mAttributes[mAttributeCount]->FUN_00651218(), DAT_00942eb8[picture].mRectangle, \
        mAttributes[mAttributeCount]->GetScreenIndex()); \
    DAT_00942eb8[picture + 1].mBitmap->ComputeStretchedCoordsAndScale(mAttributes[mAttributeCount]->FUN_00651218(), \
        mAttributes[mAttributeCount]->FUN_00651218(), DAT_00942eb8[picture + 1].mRectangle, \
        mAttributes[mAttributeCount]->GetScreenIndex()); \
    if (mAttributes[mAttributeCount]->GetNormalBitmap() != DAT_00942eb8[picture].mBitmap) \
        mAttributes[mAttributeCount]->SetNormalBitmap(DAT_00942eb8[picture].mBitmap); \
    if (mAttributes[mAttributeCount]->GetPressedBitmap() != DAT_00942eb8[picture + 1].mBitmap) \
        mAttributes[mAttributeCount]->SetPressedBitmap(DAT_00942eb8[picture + 1].mBitmap)

#define SET_VISIBILITY(id, isVisible) \
    background = gUIManager->GetUnknown12c()->GetBackgroundByID(id); \
    if (background != NULL) \
        background->SetVisibility(isVisible)

// a tiny bit more, or less when it has become worse, so that it isn't rounded to the next number (our name)
#define NUDGE(value, base) ((value) < (base) ? -0.0001f : 0.0001f)

// what there is of an improvement, but nothing for less than nothing (our name)
#define ROUNDED(value) ((KEPT)(value) >= 0.0f ? (S32)((KEPT)(value) + 0.5f) : 0)

EEUIFMGStatusBox::EEUIFMGStatusBox(UIForm *form)
{
    U32 i;

    mForm = form;
    mAttributeCount = 0;
    mArmorAttributeCount = 0;
    mUnknowna4 = false;
    for (i = 0; i < kMaxAttributes; i++) {
        mAttributes[i] = NULL;
        mLabels[i] = NULL;
    }
    mHitPoints = NULL;
    mPower = NULL;
    mPortrait = NULL;
    mOwner = NULL;
    mName = NULL;
#ifdef PORT
    mSmallPower = NULL;
    mMiddlePower = NULL;
#endif
    for (i = 0; i < kStatusCount; i++)
        mPlaces[i] = -1;
}

void EEUIFMGStatusBox::FUN_00654244(EEUnit *unit)
{
    mArmorAttributeCount = mAttributeCount;
    if (unit != NULL) {
        EEUnitClass *unitClass = unit->mClass;

        if (unitClass->mField_1b6) {
            SHOW_ATTRIBUTE(mArmorAttributeCount, kStatusShock, kPictureShock, kUpgradeShock);
        } else
            mPlaces[kStatusShock] = -1;
        if (unitClass->mField_1b7) {
            SHOW_ATTRIBUTE(mArmorAttributeCount, kStatusPierce, kPicturePierce, kUpgradePierce);
        } else
            mPlaces[kStatusPierce] = -1;
        if (unitClass->mField_1b8) {
            SHOW_ATTRIBUTE(mArmorAttributeCount, kStatusArrow, kPictureArrow, kUpgradeArrow);
        } else
            mPlaces[kStatusArrow] = -1;
        if (unitClass->mField_1ba) {
            SHOW_ATTRIBUTE(mArmorAttributeCount, kStatusGun, kPictureGun, kUpgradeGun);
        } else
            mPlaces[kStatusGun] = -1;
        if (unitClass->mField_1bb) {
            SHOW_ATTRIBUTE(mArmorAttributeCount, kStatusMissile, kPictureMissile, kUpgradeMissile);
        } else
            mPlaces[kStatusMissile] = -1;
        if (unitClass->mField_1b9) {
            SHOW_ATTRIBUTE(mArmorAttributeCount, kStatusLaser, kPictureLaser, kUpgradeLaser);
        } else
            mPlaces[kStatusLaser] = -1;
    }
    mAttributeCount = mArmorAttributeCount;
    if (!(mArmorAttributeCount <= kMaxAttributes))
        ESVerify("C:\\sssi development\\Empire Earth\\User Interface Thread\\EEUIFMGStatusBox.cpp", 351,
            "this->mArmorAttributeCount <= keeuifmgsbMaxAttributes");
}

void EEUIFMGStatusBox::FUN_006549c1(EEUnit *unit)
{
    UWideString name(256);
    UWideString part;
    UIBackground *background;

    mAttributeCount = 0;
    mUnknowna4 = false;
    mHitPoints->SetDisplayMode(kDisplayHidden);
    mHitPoints->SetCount(0);
    mPower->SetDisplayMode(kDisplayHidden);
    mPower->SetCount(0);
#ifdef PORT
    if (mSmallPower != NULL) {
        mSmallPower->SetDisplayMode(kDisplayHidden);
        mSmallPower->SetCount(0);
    }
    if (mMiddlePower != NULL) {
        mMiddlePower->SetDisplayMode(kDisplayHidden);
        mMiddlePower->SetCount(0);
    }
#endif
    mPortrait->SetDisplayMode(kDisplayHidden);
    mName->SetDisplayMode(kDisplayHidden);
    if (mOwner != NULL)
        mOwner->SetDisplayMode(kDisplayHidden);
    mUnknown98->SetDisplayMode(kDisplayHidden);
    for (U32 i = 0; i < kMaxAttributes; i++) {
        mAttributes[i]->SetDisplayMode(kDisplayHidden);
        mLabels[i]->SetDisplayMode(kDisplayHidden);
    }
    if (unit != NULL) {
        EEUnitClass *unitClass = unit->mClass;
        EEUnitClassUpgrade *upgrade = unit->mUpgrade;
        EEComplexUnit *complexUnit;

        if (upgrade->GetName() == "")
            gResource->GetString(unitClass->mNameString, name);
        else
            name = unit->mUpgrade->GetName();
        if (unit->mClass->mClassType == kClassGate) {
            if (unit->mComplexUnit->mUnknown33c)
                gResource->GetString(kStringGate33c, part);
            else
                gResource->GetString(kStringGateNot33c, part);
            name += part;
        }
        mName->SetText(name);
        mName->SetDisplayMode(kDisplayShown);
        if (mOwner != NULL) {
            name = unit->GetPlayer()->mUnknown468.mName;
            mOwner->SetText(name);
            mOwner->SetDisplayMode(kDisplayShown);
        }
        if (unitClass->mHitPoints > 0 && unitClass->mClassType != kClassResource) {
            mHitPoints->FUN_00656fb3(DAT_00942eb8[kPictureHitPoints].mBitmap, DAT_00942eb8[kPictureHitPoints].mRectangle);
            mHitPoints->GetBar()->SetRange(0, upgrade->mHitPoints);
            mHitPoints->GetBar()->SetCurrentRangeValue(unit->mHitPoints);
            mHitPoints->SetDirty(true);
            mHitPoints->SetImprovement(kUpgradeHitPoints);
            mHitPoints->SetDisplayMode(kDisplayShown);
        }
        if (unitClass->mAttack > 0 && unitClass->mClassType != kClassNavalCitizen) {
            SHOW_ATTRIBUTE(mAttributeCount, kStatusAttack, kPictureAttack, kUpgradeAttack);
        } else
            mPlaces[kStatusAttack] = -1;
        if (unitClass->mField_1bc == true) {
            SHOW_ATTRIBUTE(mAttributeCount, kStatusRange, kPictureRange, kUpgradeRange);
        } else
            mPlaces[kStatusRange] = -1;
        if (unitClass->mSpeed > 0.0f) {
            SHOW_ATTRIBUTE(mAttributeCount, kStatusSpeed, kPictureSpeed, kUpgradeSpeed);
        } else
            mPlaces[kStatusSpeed] = -1;
        if (unitClass->mField_1b4) {
            SHOW_ATTRIBUTE(mAttributeCount, kStatusAreaEffect, kPictureAreaEffect, kUpgradeAreaEffect);
        } else
            mPlaces[kStatusAreaEffect] = -1;
        if (unitClass->mField_1b5) {
            SHOW_ATTRIBUTE(mAttributeCount, kStatusRepair, kPictureRepair, kUpgradeRepair);
        } else
            mPlaces[kStatusRepair] = -1;
        mPlaces[kStatus11] = -1;
        FUN_00654244(unit);
        if (unitClass->mField_1b0 > 0 && !unit->GetPlayer()->IsEnemy(EEWorld::DAT_00918300.GetOwnPlayer())) {
            SHOW_ATTRIBUTE(mAttributeCount, kStatus1b0, kPicture1b0, kUpgradeTransport);
        } else
            mPlaces[kStatus1b0] = -1;
        mPortrait->SetDisplayMode(kDisplayShown);
        mPortrait->FUN_006428d7(unit);
        complexUnit = unit->mComplexUnit;
        if (complexUnit != NULL) {
            if (unitClass->mFlightTime > 0 && unitClass->mClassType != kClassAirAnimal) {
                mPower->FUN_00656fb3(DAT_00942eb8[kPictureFlightTime].mBitmap, DAT_00942eb8[kPictureFlightTime].mRectangle);
                mPower->GetBar()->SetStatusBarColor(DAT_00943278);
                mPower->GetBar()->SetRange(0, upgrade->mFlightTime / kMilliseconds);
                mPower->GetBar()->SetCurrentRangeValue(complexUnit->mFlightTime / kMilliseconds);
                mPower->SetImprovement(kUpgradeFlightTime);
                mPower->SetDisplayMode(kDisplayShown);
                mPower->SetCanImprove(true);
            } else if (unitClass->mField_338 > 0 && !unit->GetPlayer()->IsEnemy(EEWorld::DAT_00918300.GetOwnPlayer())) {
                mPower->FUN_00656fb3(DAT_00942eb8[kPicture338].mBitmap, DAT_00942eb8[kPicture338].mRectangle);
                mPower->GetBar()->SetStatusBarColor(DAT_00943288);
                mPower->GetBar()->SetRange(0, unitClass->mField_338);
                mPower->GetBar()->SetCurrentRangeValue(complexUnit->mUnknown284);
                mPower->SetImprovement(kUpgradeTransport);
                mPower->SetDisplayMode(kDisplayShown);
                mPower->SetCanImprove(false);
                mPower->SetStringTableID(kStringTransport);
#ifdef PORT
            }
            // its power has a bar of its own, where mPower may be for the passengers (aoc:0066b593)
            if (IsConquest() ? upgrade->mPower > 0 && (unitClass->mFlightTime <= 0 || unitClass->mClassType == kClassAirAnimal)
                             : unitClass->mPower > 0 && mPower->GetDisplayMode() == kDisplayHidden) {
                EEUIFMGStatusBar *bar = GetPowerBar(unit);

                bar->FUN_00656fb3(DAT_00942eb8[kPicturePower].mBitmap, DAT_00942eb8[kPicturePower].mRectangle);
                bar->GetBar()->SetStatusBarColor(DAT_00943298);
                bar->GetBar()->SetRange(0, upgrade->mPower);
                bar->GetBar()->SetCurrentRangeValue(complexUnit->mPower);
                bar->SetImprovement(kUpgradeFlightTime);
                bar->SetDisplayMode(kDisplayShown);
                bar->SetCanImprove(true);
                bar->SetStringTableID(kStringTransport);
            }
#else
            } else if (unitClass->mPower > 0) {
                mPower->FUN_00656fb3(DAT_00942eb8[kPicturePower].mBitmap, DAT_00942eb8[kPicturePower].mRectangle);
                mPower->GetBar()->SetStatusBarColor(DAT_00943298);
                mPower->GetBar()->SetRange(0, upgrade->mPower);
                mPower->GetBar()->SetCurrentRangeValue(complexUnit->mPower);
                mPower->SetImprovement(kUpgradeFlightTime);
                mPower->SetDisplayMode(kDisplayShown);
                mPower->SetCanImprove(true);
                mPower->SetStringTableID(kStringTransport);
            }
#endif
        }
        if (!(mAttributeCount <= kMaxAttributes))
            ESVerify("C:\\sssi development\\Empire Earth\\User Interface Thread\\EEUIFMGStatusBox.cpp", 639,
                "this->mAttributeCount <= keeuifmgsbMaxAttributes");
        for (U32 j = mAttributeCount; j < 5; j++) {
            mAttributes[j]->SetDisplayMode(kDisplayHidden);
            mLabels[j]->SetDisplayMode(kDisplayHidden);
            mAttributes[j]->SetLabel(NULL);
        }
        FUN_00655e96(unit);
    }
    if (!EEWorld::DAT_00918300.mUnknownba0) {
        if (unit == NULL) {
            SET_VISIBILITY(100, false);
            SET_VISIBILITY(111, false);
            SET_VISIBILITY(112, false);
            SET_VISIBILITY(113, false);
            SET_VISIBILITY(124, true);
            mPortrait->FUN_006428d7(NULL);
        } else {
            SET_VISIBILITY(100, true);
            SET_VISIBILITY(111, true);
            SET_VISIBILITY(112, true);
            SET_VISIBILITY(113, true);
            SET_VISIBILITY(124, true);
        }
    }
}

void EEUIFMGStatusBox::FUN_006557a2()
{
    UIBackground *background;

    SET_VISIBILITY(100, false);
    SET_VISIBILITY(111, false);
    SET_VISIBILITY(112, false);
    SET_VISIBILITY(113, false);
    SET_VISIBILITY(124, true);
}

#define SETUP_TEXTURE(texture) \
    texture->SetStageAlphaMode(kStageModulate, kAllStages); \
    texture->SetStageColorMode(kStageModulate, kAllStages); \
    texture->SetStageMinFilterMode(1, kAllStages); \
    texture->SetStageMagFilterMode(1, kAllStages); \
    texture->SetStageMipFilterMode(1, kAllStages); \
    texture->SetStageMipMapBias(-0.75f, kAllStages); \
    texture->SetStageTextureAddressingMode(kAddressingClamp, kAllStages)

void EEUIFMGStatusBox::FUN_00655830()
{
    GETextureDescription description;
    GETextureCoordinate leftTop;
    GETextureCoordinate rightTop;
    GETextureCoordinate leftBottom;
    GETextureCoordinate rightBottom;
    GETexture *improvements1;
    GETexture *improvements2;
    GETexture *upgrades3;
#ifdef PORT
    GETexture *carbon;
#endif
    S32 i;

    description.mPixelDepth = 16;
    description.mMipLevelsToDrop = 0;
    description.mVolatility = 1;
    description.mFrameFormat = 0;
    description.mIs3DRenderable = false;
    description.mIsTransparencyEnabled = false;
    description.mHasAlpha = true;
    description.mCreateMIPMaps = true;
    for (i = 0; i < (S32)kPictureCount; i++)
        DAT_00942eb8[i].mBitmap = new GEBitmap;
    description.mPixelDepth = DAT_00918ea8.mValues.mTextureBitDepth;
    description.mCreateMIPMaps = false;
    description.mHasAlpha = true;
    description.mMipLevelsToDrop = DAT_00919794->GetPrimarySurface(DAT_00918ea8.mValues.mScreenID)->GetWidth() <= 800 ? 1 : 0;
    improvements1 = gTextureManager->LoadTexture(UString("textures\\unit improvements_01"), description);
    SETUP_TEXTURE(improvements1);
    improvements2 = gTextureManager->LoadTexture(UString("textures\\unit improvements_02"), description);
    SETUP_TEXTURE(improvements2);
    upgrades3 = gTextureManager->LoadTexture(UString("textures\\unit upgrades_03"), description);
    SETUP_TEXTURE(upgrades3);
#ifdef PORT
    carbon = upgrades3;
    if (IsConquest()) {
        carbon = gTextureManager->LoadTexture(UString("textures\\ingamebackground_05a-carbon"), description);
        SETUP_TEXTURE(carbon);
    }
#endif
    for (i = 0; i < (S32)kPictureCount; i++) {
        U32 index = DAT_009428b0[i].mIndex;
        GEBitmap *bitmap = DAT_00942eb8[index].mBitmap;
        GETexture *texture;
        float width;
        float height;

        DAT_00942eb8[index].mRectangle = GERectangle(DAT_009428b0[i].mTopLeft, DAT_009428b0[i].mBottomRight);
        if (DAT_009428b0[i].mIsKnown) {
            switch (i) {
            case 38:
            case 39:
            case 40:
            case 41:
            default:
                texture = improvements1;
                break;
            case 24:
            case 25:
            case 26:
            case 27:
            case 42:
            case 43:
            case 44:
            case 45:
            case 46:
            case 47:
                texture = improvements2;
                break;
            case 28:
            case 29:
            case 30:
            case 31:
            case 32:
            case 33:
            case 34:
            case 35:
            case 36:
            case 37:
                texture = upgrades3;
                break;
#ifdef PORT
            case kPictureCarbon:
            case kPictureCarbon + 1:
                texture = carbon;
                break;
#endif
            }
        } else
            texture = improvements1;
        width = (KEPT)texture->GetWidth();
        height = (KEPT)texture->GetHeight();
        leftTop.SetU(DAT_009428b0[i].mTopLeft.GetX() / width);
        leftTop.SetV(DAT_009428b0[i].mTopLeft.GetY() / height);
        rightBottom.SetU(DAT_009428b0[i].mBottomRight.GetX() / width);
        rightBottom.SetV(DAT_009428b0[i].mBottomRight.GetY() / height);
        leftBottom = leftTop;
        leftBottom.SetV(rightBottom.GetV());
        rightTop = rightBottom;
        rightTop.SetV(leftTop.GetV());
        bitmap->SetTexture(texture, DAT_00918ea8.mValues.mScreenID);
        bitmap->SetTextureCoordinates(leftTop, rightTop, leftBottom, rightBottom);
        bitmap->SetXYScale((KEPT)DAT_009428b0[i].mWidth / width, (KEPT)DAT_009428b0[i].mHeight / height);
    }
    DAT_009432a4 = true;
}

void EEUIFMGStatusBox::FUN_00655c06()
{
    for (S32 i = 0; i < (S32)kPictureCount; i++) {
        if (DAT_00942eb8[i].mBitmap != NULL) {
            DAT_00942eb8[i].mBitmap->Dereference();
            DAT_00942eb8[i].mBitmap = NULL;
        }
    }
    DAT_009432a4 = false;
}

// one kind of armor: the class's number, and what the player's improvements have added
#define SHOW_ARMOR(place, kind) \
    index = mPlaces[place]; \
    if (index != -1) { \
        gain = NUDGE(upgrade->mArmor[kind], unitClass->mArmor[kind]); \
        gain += upgrade->mArmor[kind] - upgrade->GetUnitClass()->mArmor[kind]; \
        FUN_00656f38(unitClass->mArmor[kind], gain, text); \
        mAttributes[index]->FUN_00640aa3(text); \
    }

void EEUIFMGStatusBox::FUN_00655c2f(EEUnit *unit)
{
    UWideString text;
    EEUnitClass *unitClass = unit->mClass;
    EEUnitClassUpgrade *upgrade = unit->mUpgrade;
    S32 index;
    KEPT gain;

    SHOW_ARMOR(kStatusShock, kArmorShock)
    SHOW_ARMOR(kStatusPierce, kArmorPierce)
    SHOW_ARMOR(kStatusArrow, kArmorArrow)
    SHOW_ARMOR(kStatusGun, kArmorGun)
    SHOW_ARMOR(kStatusMissile, kArmorMissile)
    SHOW_ARMOR(kStatusLaser, kArmorLaser)
}

#ifdef PORT
EEUIFMGStatusBar *EEUIFMGStatusBox::GetPowerBar(EEUnit *unit)
{
    if (mSmallPower == NULL || mMiddlePower == NULL)
        return mPower;
    switch (unit->mClass->mIndex) {
    case kFlamingSimpleBowman:
    case kFlamingCompositeBow:
    case kFlamingLongBow:
    case kRoyalCuirassier:
        return mMiddlePower;
    }
    if (unit->mClass->mField_338 > 0 && !unit->GetPlayer()->IsEnemy(EEWorld::DAT_00918300.GetOwnPlayer()))
        return mSmallPower;
    return mPower;
}
#endif

void EEUIFMGStatusBox::FUN_00655e96(EEUnit *unit)
{
    UWideString text;
    UWideString part;
    EEUnitClass *unitClass = unit->mClass;
    EEUnitClassUpgrade *upgrade = unit->mUpgrade;
    EEComplexUnit *complexUnit;
    S32 index;
    KEPT gain;

    if (upgrade->GetName() == "")
        gResource->GetString(unitClass->mNameString, text);
    else
        text = unit->mUpgrade->GetName();
    if (unit->mClass->mClassType == kClassGate) {
        if (unit->mComplexUnit->mUnknown33c)
            gResource->GetString(kStringGate33c, part);
        else
            gResource->GetString(kStringGateNot33c, part);
        text += part;
    }
    if (!(mName->GetText(0) == text))
        mName->SetText(text);
    if (mOwner != NULL) {
        text = unit->GetPlayer()->mUnknown468.mName;
        if (!(mOwner->GetText(0) == text))
            mOwner->SetText(text);
    }
    FUN_00655c2f(unit);
    if (unitClass->mHitPoints > 0) {
        sprintf(text, "%d/%d", (S32)(unit->mHitPoints + 0.5f), (S32)(upgrade->mHitPoints + 0.5f));
        if (text != mHitPoints->FUN_00656f95()) {
            mHitPoints->GetValue()->SetText(text);
            mHitPoints->GetBar()->SetCurrentRangeValue(unit->mHitPoints);
        }
        sprintf(text, "+ %d", ROUNDED(upgrade->mHitPoints - upgrade->GetUnitClass()->mHitPoints));
        if (text != mHitPoints->FUN_00656fa4()) {
            mHitPoints->GetUnknown138()->SetText(text);
            mHitPoints->GetBar()->SetRange(0, upgrade->mHitPoints);
            mHitPoints->GetBar()->SetCurrentRangeValue(unit->mHitPoints);
        }
        mHitPoints->FUN_00640aa3(text);
    }
    index = mPlaces[kStatusAttack];
    if (index != -1) {
        gain = NUDGE(upgrade->mAttack, unitClass->mAttack);
        gain += upgrade->mAttack - upgrade->GetUnitClass()->mAttack;
        FUN_00656f38(unitClass->mAttack, gain, text);
        mAttributes[index]->FUN_00640aa3(text);
    }
    index = mPlaces[kStatusRange];
    if (index != -1) {
        gain = NUDGE(upgrade->GetRange(), unitClass->GetRange());
        gain += upgrade->mRange - upgrade->GetUnitClass()->GetRange();
        FUN_00656f38(unitClass->GetRange(), gain, text);
        mAttributes[index]->FUN_00640aa3(text);
    }
    index = mPlaces[kStatusSpeed];
    if (index != -1) {
        gain = NUDGE(upgrade->GetSpeed(), unitClass->GetSpeed());
        gain += (upgrade->mSpeed - upgrade->GetUnitClass()->GetSpeed()) * 20.0f;
        FUN_00656f38(unitClass->GetSpeed() * 20.0f + 0.0001f, gain, text);
        mAttributes[index]->FUN_00640aa3(text);
    }
    index = mPlaces[kStatusAreaEffect];
    if (index != -1) {
        gain = NUDGE(upgrade->GetAreaEffect(), unitClass->GetAreaEffect());
        gain += (upgrade->mAreaEffect - upgrade->GetUnitClass()->GetAreaEffect()) * 10.0f;
        FUN_00656f38(unitClass->GetAreaEffect() * 10.0f + 0.0001f, gain, text);
        mAttributes[index]->FUN_00640aa3(text);
    }
    index = mPlaces[kStatusRepair];
    if (index != -1) {
        FUN_00656f38(unitClass->mRepairRate, upgrade->mRepairRate - upgrade->GetUnitClass()->mRepairRate, text);
        mAttributes[index]->FUN_00640aa3(text);
    }
    mPortrait->FUN_0064297d();
    complexUnit = unit->mComplexUnit;
    if (complexUnit != NULL) {
        index = mPlaces[kStatus1b0];
        if (index != -1) {
            sprintf(text, "%d/%d", (S32)((U32)(complexUnit->mClass->mField_1b0 - complexUnit->mUnknown2a4) + 0.5f),
                (S32)(unitClass->mField_1b0 + 0.5f));
            mAttributes[index]->FUN_00640aa3(text);
        }
        if (unitClass->mFlightTime > 0) {
            sprintf(text, "%d/%d", (S32)(complexUnit->mFlightTime / kMilliseconds + 0.5f),
                (S32)(upgrade->mFlightTime / kMilliseconds + 0.5f));
            if (text != mPower->FUN_00656f95()) {
                mPower->GetValue()->SetText(text);
                mPower->GetBar()->SetCurrentRangeValue(complexUnit->mFlightTime / kMilliseconds);
            }
            sprintf(text, "+ %d", ROUNDED((upgrade->mFlightTime - upgrade->GetUnitClass()->mFlightTime) / kMilliseconds));
            if (text != mPower->FUN_00656fa4()) {
                mPower->GetUnknown138()->SetText(text);
                mPower->GetBar()->SetRange(0, upgrade->mFlightTime / kMilliseconds);
                mPower->GetBar()->SetCurrentRangeValue(complexUnit->mFlightTime / kMilliseconds);
            }
            mPower->FUN_00640aa3(text);
        } else if (unitClass->mField_338 > 0) {
            sprintf(text, "%d/%d", (S32)(complexUnit->mUnknown284 + 0.5f), (S32)(complexUnit->mClass->mField_338 + 0.5f));
            if (text != mPower->FUN_00656f95()) {
                mPower->GetValue()->SetText(text);
                mPower->GetBar()->SetCurrentRangeValue(complexUnit->mUnknown284);
            }
            text = "";
            if (text != mPower->FUN_00656fa4()) {
                mPower->GetUnknown138()->SetText(text);
                mPower->GetBar()->SetRange(0, complexUnit->mClass->mField_338);
                mPower->GetBar()->SetCurrentRangeValue(complexUnit->mUnknown284);
            }
            mPower->FUN_00640aa3(text);
#ifdef PORT
        }
        if (unitClass->mFlightTime <= 0 && upgrade->mPower > 0 && (IsConquest() || unitClass->mField_338 <= 0)) {
            EEUIFMGStatusBar *bar = GetPowerBar(unit);

            sprintf(text, "%d/%d", (S32)(complexUnit->mPower + 0.5f), (S32)(upgrade->mPower + 0.5f));
            if (text != bar->FUN_00656f95()) {
                bar->GetValue()->SetText(text);
                bar->GetBar()->SetCurrentRangeValue(complexUnit->mPower);
            }
            sprintf(text, "+ %d", ROUNDED(upgrade->mPower - upgrade->GetUnitClass()->mPower));
            if (text != bar->FUN_00656fa4()) {
                bar->GetUnknown138()->SetText(text);
                bar->GetBar()->SetRange(0, upgrade->mPower);
                bar->GetBar()->SetCurrentRangeValue(complexUnit->mPower);
            }
            bar->FUN_00640aa3(text);
        }
#else
        } else if (upgrade->mPower > 0) {
            sprintf(text, "%d/%d", (S32)(complexUnit->mPower + 0.5f), (S32)(upgrade->mPower + 0.5f));
            if (text != mPower->FUN_00656f95()) {
                mPower->GetValue()->SetText(text);
                mPower->GetBar()->SetCurrentRangeValue(complexUnit->mPower);
            }
            sprintf(text, "+ %d", ROUNDED(upgrade->mPower - upgrade->GetUnitClass()->mPower));
            if (text != mPower->FUN_00656fa4()) {
                mPower->GetUnknown138()->SetText(text);
                mPower->GetBar()->SetRange(0, upgrade->mPower);
                mPower->GetBar()->SetCurrentRangeValue(complexUnit->mPower);
            }
            mPower->FUN_00640aa3(text);
        }
#endif
    }
    if (unit->mResource != 0 && unit->mResource != 1 && unit->mResourceAmount > 0) {
        if (!mUnknowna4) {
            mAttributes[mAttributeCount]->SetImprovement(kUpgradeTransport);
            mAttributes[mAttributeCount]->SetLabel(mLabels[mAttributeCount]);
            mAttributes[mAttributeCount]->SetDisplayMode(kDisplayShown);
            mLabels[mAttributeCount]->SetDisplayMode(kDisplayShown);
            mUnknowna4 = true;
        }
        switch (unit->mResource) {
        case 6:
            SHOW_RESOURCE(kPictureResource6);
            break;
        case 5:
            SHOW_RESOURCE(kPictureResource5);
            break;
        case 4:
            SHOW_RESOURCE(kPictureResource4);
            break;
        case 3:
#ifdef PORT
            if (EEWorld::DAT_00918300.mUsesCarbon) {
                SHOW_RESOURCE(kPictureCarbon);
                break;
            }
#endif
            SHOW_RESOURCE(kPictureResource3);
            break;
        case 2:
            SHOW_RESOURCE(kPictureResource2);
            break;
        }
        if (unit->mClass->mClassType == kClassLandCitizen || unit->mClass->mClassType == kClassNavalCitizen)
            sprintf(text, "%d/%d", (S32)(unit->mResourceAmount + 0.5f), (S32)(upgrade->mCarryAmount + 0.5f));
        else
            sprintf(text, "%d", unit->mResourceAmount);
        mAttributes[mAttributeCount]->FUN_00640aa3(text);
    } else if (mUnknowna4) {
        mAttributes[mAttributeCount]->SetDisplayMode(kDisplayHidden);
        mLabels[mAttributeCount]->SetDisplayMode(kDisplayHidden);
        mUnknowna4 = false;
    }
}

void EEUIFMGStatusBox::FUN_00656cf2(EEComplexUnit *unit, U32)
{
    U32 unitClass = unit->mClass->GetIndex();
    U32 i;

    if (mHitPoints->GetDisplayMode() != kDisplayHidden)
        mHitPoints->SetCount(unit->GetPlayer()->FUN_00556bb4(unitClass, mHitPoints->GetImprovement()));
    if (mPower->GetDisplayMode() != kDisplayHidden)
        mPower->SetCount(unit->GetPlayer()->FUN_00556bb4(unitClass, mPower->GetImprovement()));
#ifdef PORT
    if (mSmallPower != NULL && mSmallPower->GetDisplayMode() != kDisplayHidden)
        mSmallPower->SetCount(unit->GetPlayer()->FUN_00556bb4(unitClass, mSmallPower->GetImprovement()));
    if (mMiddlePower != NULL && mMiddlePower->GetDisplayMode() != kDisplayHidden)
        mMiddlePower->SetCount(unit->GetPlayer()->FUN_00556bb4(unitClass, mMiddlePower->GetImprovement()));
#endif
    for (i = 0; i < mAttributeCount; i++) {
        if (mAttributes[i]->GetDisplayMode() != kDisplayHidden)
            mAttributes[i]->SetCount(unit->GetPlayer()->FUN_00556bb4(unitClass, mAttributes[i]->GetImprovement()));
    }
    for (i = 5; i < mArmorAttributeCount; i++) {
        if (mAttributes[i]->GetDisplayMode() != kDisplayHidden)
            mAttributes[i]->SetCount(unit->GetPlayer()->FUN_00556bb4(unitClass, mAttributes[i]->GetImprovement()));
    }
}

S32 EEUIFMGStatusBox::FUN_00656e5a()
{
    GETextureDescription description;
    S32 result;

    description.mMipLevelsToDrop = 0;
    description.mVolatility = 1;
    description.mFrameFormat = 0;
    description.mIs3DRenderable = false;
    description.mIsTransparencyEnabled = false;
    description.mHasAlpha = true;
    description.mCreateMIPMaps = false;
    description.mPixelDepth = DAT_00918ea8.mValues.mTextureBitDepth;
    description.mMipLevelsToDrop = DAT_00919794->GetPrimarySurface(DAT_00918ea8.mValues.mScreenID)->GetWidth() <= 800 ? 1 : 0;
    result = gTextureManager->ReloadTexture(UString("textures\\unit improvements_01"), description);
    if (result == 0) {
        result = gTextureManager->ReloadTexture(UString("textures\\unit improvements_02"), description);
        if (result == 0)
            result = gTextureManager->ReloadTexture(UString("textures\\unit upgrades_03"), description);
#ifdef PORT
        if (result == 0 && IsConquest())
            result = gTextureManager->ReloadTexture(UString("textures\\ingamebackground_05a-carbon"), description);
#endif
    }
    return result;
}

void EEUIFMGStatusBox::FUN_00656f38(float base, float more, UWideString &text)
{
    S32 added = more >= 0.0f ? (S32)(more + 0.5f) : 0;
    S32 number = more >= 0.0f ? (S32)(base + 0.5f) : (S32)(base + more + 0.5f);

    sprintf(text, "%d+%d", number, added);
}

EEUIFMGStatusBox::~EEUIFMGStatusBox()
{
}
