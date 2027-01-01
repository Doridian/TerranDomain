#define GE3DPOINT_ADD_IMPORTED
#include "EEE2DMarchingIcons.h"

#include "../common/Spend.h"
#include "../lle/FSFile.h"
#include "../lle/GEMaterial.h"
#include "../lle/GERasterizer.h"
#include "../lle/SESMInstanceNode.h"
#include "../lle/SESoundManager.h"
#include "../lle/UFloat.h"
#include "../lle/UMath.h"
#include "Class_0052aa81.h"
#include "EEComplexUnit.h"
#include "EEGraphicEffect.h"
#include "EEGraphicObject.h"
#include "EEAEManager.h"
#include "EEAreaEffect.h"
#include "EEMap.h"
#include "EEPlayer.h"
#include "EESelectedGroup.h"
#include "EETile.h"
#include "EEUnitAreaEffectList.h"
#include "EEOrbital.h"
#include "EEPhysics.h"
#include "EERenderObject.h"
#include "EESoundObject.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "ModelPoints.h"

UString EEE2DMarchingIcons::DAT_008d21f8("MarchingIconsUnitIDStringID");
UString EEE2DMarchingIcons::DAT_008d21e0("MarchingIconsAngularOffsetStringID");
UString EEE2DMarchingIcons::DAT_008d21d0("MarchingIconsRotationSpeedStringID");
UString EEE2DMarchingIcons::DAT_008d21c0("MarchingIconsIconCountStringID");
UString EEE2DMarchingIcons::DAT_008d21b0("MarchingIconsAreaEffectTypeStringID");

EEE2DMarchingIcons::EEE2DMarchingIcons(U32 kind) : EEEffect2D(DAT_008d2668, kind, false)
{
    mCount = 0;
    mAngle = 0.0f;
    mAreaEffectKind = 0;
    mSpeed = 0.0f;
    mUnknown98 = 0;
    mAreaEffect = 1;
}

EEE2DMarchingIcons::EEE2DMarchingIcons(EEUnit *unit, EEGraphicEffect *effect, U32 kind)
    : EEEffect2D(unit, effect, DAT_008d2668, kind, false)
{
    mGraphic = NULL;
    mCount = effect->GetField_90();
    mAngle = 0.0f;
    mSpeed = kPi * (effect->mField_94 * (float)(1.0f / 180.0f));
    mAreaEffectKind = effect->mField_98;
    mIsShown = false;
    mUnknown98 = 0;
    mAreaEffect = 1;

    EEComplexUnit *complexUnit = mUnit->GetComplexUnit();
    std::vector<EEAreaEffect *>::iterator one = complexUnit->mUnknowne4.begin();
    std::vector<EEAreaEffect *>::iterator last = complexUnit->mUnknowne4.end();

    for (; one != last; ++one) {
        if ((*one)->mTemplate->mKind == mAreaEffectKind) {
            mAreaEffect = (*one)->mTemplate->mIndex;
            break;
        }
    }
}

EEE2DMarchingIcons::~EEE2DMarchingIcons()
{
    if (mGraphic != NULL) {
        mGraphic->FUN_004d343b();
        mGraphic = NULL;
    }
}

S32 EEE2DMarchingIcons::FUN_004f8512(List *lists)
{
    EEComplexUnit *unit = mUnit->GetComplexUnit();
    S32 result = EEEffect2D::FUN_004f8512(lists);

    mDrawnPoints.clear();
    if (result == keseOK) {
        if (mIsShown == true) {
            unit->mModel.GetLocation().GetPosition(mDrawnLocation);
            mDrawnPoints = mPoints;

            GETexture *texture = mEffect->GetTexture(DAT_00918ea8.mValues.mScreenID);

            lists[kEffectsWithWater][texture].push_back(this);
        } else {
            result = kEffectNotSeen;
        }
    }
    return result;
}

bool EEE2DMarchingIcons::FUN_004dcef6(const GE3DPoint &offset)
{
    U32 player = 0;
    bool result = false;
    float half = 0.0f;

    EEUnit *owner = mUnit;

    if (owner != NULL) {
        EEComplexUnit *unit = owner->GetComplexUnit();

        if (owner->mClass->Slot54())
            half = owner->mClass->mField_194 * 0.5f;
        if (FUN_004dcfe7(player)) {
            GE3DPoint at;

            KEPT x = unit->mModel.GetLocation().GetX() + half;
            KEPT y = unit->mModel.GetLocation().GetY() + half;

            at.SetX(x + offset.GetX());
            at.SetY(y + offset.GetY());

            if (mAreaEffectKind == 0 || !DAT_00917548.FUN_00663bc8(mAreaEffectKind, at.GetX(), at.GetY(), player, false, &unit->mUnknowne4))
                result = true;
        }
    }
    return result;
}

bool EEE2DMarchingIcons::FUN_004dcfa5()
{
    EEComplexUnit *unit = mUnit->GetComplexUnit();
    bool result;

    if (unit->mHitPoints <= 0) {
        result = true;
    } else if ((U32)unit->mUnknown2b0 > 0) {
        result = true;
        unit->mUnknown2b0--;
        if (unit->mUnknown2b0 == 0)
            unit->FUN_005248d4();
    } else {
        result = false;
    }
    return result;
}

S32 EEE2DMarchingIcons::FUN_004dcfe0() const
{
    return mCount;
}

bool EEE2DMarchingIcons::FUN_004dcfe7(U32 &player)
{
    bool result = false;

    if (mUnit != NULL && mUnit->GetPlayer() != NULL) {
        player = mUnit->GetPlayer()->GetPlayerNumber();
        result = true;
    }
    return result;
}

KEPT EEE2DMarchingIcons::FUN_004dd008() const
{
    return 0.05f;
}

S32 EEE2DMarchingIcons::Slot30()
{
    mGraphic = FUN_004f8ca7();
    return mGraphic->FUN_004d29bc();
}

S32 EEE2DMarchingIcons::FUN_004f8d38(U32 major, U32 minor, FSFile *file)
{
    S32 result;
    U32 kind;

    mAreaEffectKind = 0;
    EEEffect2D::FUN_004f8d38(major, minor, file);
    mGraphic = FUN_004f8ca7();
    result = mGraphic->FUN_004d29bc();
    if (result == keseOK) {
        result = file->Read(mAngle);
        if (result == keseOK) {
            result = file->Read(mSpeed);
            if (result == keseOK) {
                result = file->Read(mCount);
                if (result == keseOK) {
                    result = file->Read(kind);
                    if (result == keseOK)
                        mAreaEffectKind = kind;
                }
            }
        }
    }
    return result;
}

S32 EEE2DMarchingIcons::Slot18()
{
    SPEND(2, mLocation.GetX());
    GE3DPoint location;
    GE3DPoint ground;
    GETransformation transformation;
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    S32 result = keseOK;
    U32 screen = DAT_00918ea8.mValues.mScreenID;
    GEModel *model = mModel;
    GEMaterial *material = model->GetMaterial(0);
    float size = mEffect->GetField_7c();
    float left;
    GERasterizer *rasterizer = DAT_00919794;

    if (mEffect->mGraphic != NULL)
        rasterizer->SetAlphaTestingRefValue(mEffect->mGraphic->mField_2a0, screen);
    else
        rasterizer->SetAlphaTestingRefValue(0.0f, screen);

    U32 fog = DAT_00919794->GetFog(screen);

    if (size <= 0.0f)
        size = 1.0f;
    DAT_00919794->SetZBuffer(kZBufferTest, screen);
    DAT_00919794->SetBlending(kBlendOne, kBlendZero, screen);
    EERenderObject::FUN_0050496b();
    material->SetTexture(mGraphic->mTextures[0], screen);
    for (std::vector<GE3DPoint>::iterator point = mDrawnPoints.begin(); point != mDrawnPoints.end(); ++point) {
        transformation.SetOrientationYPR(EEWorld::DAT_00918300.GetUnknownc4() * 0.5f, 0.0f, 0.0f);
        location = mDrawnLocation;

        GE3DPoint offset = *point;

        location += offset;

        S32 y = UMFloor(location.GetY());
        S32 x = UMFloor(location.GetX());

        if (map->GetTile(x, y) != NULL) {
            map->FUN_004c0201(location, ground);
            ground.SetZ(FUN_004dd008() + ground.GetZ());
            FUN_0050fb71(ground, fog, left);
            DAT_00919794->SetAmbientColor(GEColor(left, left, left), screen);
            transformation.SetX(ground.GetX());
            transformation.SetY(ground.GetY());
            transformation.SetZ(ground.GetZ());
            model->SetGraphicsPostModelTransform(transformation);
            model->SetGraphicsScale(size);
            model->PrepareTransforms();

            bool isOrthographic = DAT_00918ea8.mValues.mUnknown5b5;

            result = DAT_00919794->Draw(model, screen, 1.0f, isOrthographic);
        }
    }
    DAT_00919794->SetFog(fog, screen);
    return result;
}

S32 EEE2DMarchingIcons::FUN_004f9733()
{
    S32 result = EEEffect::FUN_004f9733();

    mAreaEffect = 1;
    if (mUnit != NULL) {
        EEComplexUnit *complexUnit = mUnit->GetComplexUnit();
        std::vector<EEAreaEffect *>::iterator one = complexUnit->mUnknowne4.begin();
        std::vector<EEAreaEffect *>::iterator last = complexUnit->mUnknowne4.end();

        for (; one != last; ++one) {
            if ((*one)->mTemplate->mKind == mAreaEffectKind) {
                mAreaEffect = (*one)->mTemplate->mIndex;
                break;
            }
        }
    }
    return result;
}

S32 EEE2DMarchingIcons::FUN_004f97bc(U32 major, U32 minor, FSFile *file)
{
    S32 result = EEEffect2D::FUN_004f97bc(major, minor, file);

    if (result == keseOK) {
        result = file->Write(mAngle);
        if (result == keseOK) {
            result = file->Write(mSpeed);
            if (result == keseOK) {
                result = file->Write(mCount);
                if (result == keseOK) {
                    U32 kind = mAreaEffectKind;

                    result = file->Write(kind);
                }
            }
        }
    }
    return result;
}

S32 EEE2DMarchingIcons::Slot4c()
{
    S32 result = keseOK;
    EEComplexUnit *unit = mUnit->GetComplexUnit();
    U32 unitClass = unit->mClass->mIndex;
    EESelectedGroup *selection = unit->GetPlayer()->mSelection;
    bool isSelected;

    if (selection != NULL)
        isSelected = selection->FUN_004dd705(unitClass);
    else
        isSelected = false;
#ifdef PORT
    if (selection != NULL)
#endif
    if ((unitClass == 35 || unitClass == 41) && (selection->FUN_004dd705(35) || selection->FUN_004dd705(41)))
        isSelected = true;
    if (!FUN_004dcfa5()) {
        if (unit->GetPlayer() == EEWorld::DAT_00918300.GetOwnPlayer() && unit->GetUnknown340()
            && (isSelected == true || EEWorld::DAT_00918300.FUN_004dd727() > 0)) {
            FUN_004dd4d0();
            mIsShown = true;
        } else {
            mIsShown = false;
        }
    } else {
        result = kEffectIsOver;
        mIsShown = false;
    }
    return result;
}

void EEE2DMarchingIcons::FUN_004dd4d0()
{
    GE3DPoint location;
    float tick = gPhysicsThread->GetTickTime();
    EEComplexUnit *unit = mUnit->GetComplexUnit();

    mPoints.clear();
    Slot54(mAngle, mPoints);
    KEPT turn = tick * 0.001f;

    turn *= mSpeed;
    KEPT angle = turn + mAngle;
    mAngle = angle;
    if (angle > kTwoPi)
        mAngle = angle - kTwoPi;
    else if (angle < -kTwoPi)
        mAngle = angle + kTwoPi;

    const GEPhysicalModel &model = unit->mModel;

    location.SetX(model.GetLocation().GetX());
    location.SetY(model.GetLocation().GetY());
    location.SetZ(model.GetLocation().GetZ());
    FUN_004d8e4f(location);
    if (mUnknown98 == 0)
        FUN_005248d4();
}

void EEE2DMarchingIcons::FUN_005248d4()
{
}

