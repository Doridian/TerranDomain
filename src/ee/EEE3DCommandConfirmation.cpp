#include "EEE3DCommandConfirmation.h"

#include "../lle/GEMaterial.h"
#include "../lle/GEModel.h"
#include "../lle/GERasterizer.h"
#include "../lle/GETexture.h"
#include "../lle/GETransformation.h"
#include "../lle/UMath.h"
#include "../lle/UString.h"
#include "EEComplexUnit.h"
#include "EEGraphicEffect.h"
#include "EEGraphicObject.h"
#include "EEMap.h"
#include "EEPhysics.h"
#include "EEPlayer.h"
#include "EERenderObject.h"
#include "EEROUnits.h"
#include "EEUGLocation.h"
#include "EEUnitAction.h"
#include "EEUnitClass.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "RTSTile.h"
#include "UnitFunctions.h"

const GEColor EEE3DCommandConfirmation::DAT_008d23b0(0.37f, 1.0f, 0.37f);
const GEColor EEE3DCommandConfirmation::DAT_008d23a0(0.94f, 0.61f, 0.26f);
const GEColor EEE3DCommandConfirmation::DAT_008d2390(1.0f, 0.15f, 0.15f);
const GEColor EEE3DCommandConfirmation::DAT_008d2380(1.0f, 1.0f, 0.1f);
const GEColor EEE3DCommandConfirmation::DAT_008d2370(0.05f, 0.05f, 1.0f);
const GEColor EEE3DCommandConfirmation::DAT_008d2360(1.0f, 0.5f, 1.0f);

EEE3DCommandConfirmation::EEE3DCommandConfirmation(EEUnit *unit, EEGraphicEffect *effect, U32 queue, U32 kind)
    : EEEffect2D(unit, effect, DAT_008d2664, kind, false)
{
    mAge = 0.0f;
    mQueue = queue;
    mConfirmation = kConfirmationYellow;
    mStartSize = 0.0f;
    mEndSize = 0.0f;
}

EEE3DCommandConfirmation::EEE3DCommandConfirmation(EEUnit *unit, const GE3DPoint &location, EEGraphicEffect *effect,
                                                   U32 queue, U32 kind)
    : EEEffect2D(unit, effect, DAT_008d2664, kind, false)
{
    GETransformation transformation;

    transformation.SetPosition(location);

    GE3DPoint point(transformation);

    FUN_004d8e4f(point);
    mAge = 0.0f;
    mQueue = queue;
    mStartSize = 0.0f;
    mConfirmation = kConfirmationYellow;
    mEndSize = 0.0f;
}

EEE3DCommandConfirmation::~EEE3DCommandConfirmation()
{
    if (mGraphic != NULL) {
        mGraphic->FUN_004d343b();
        mGraphic = NULL;
    }
}

S32 EEE3DCommandConfirmation::FUN_004f8512(List *lists)
{
    S32 result = EEEffect::FUN_004f8512(lists);

    if (result == keseOK) {
        mDrawnAge = mAge;
        mDrawnFrame = mFrame;
        mDrawnConfirmation = mConfirmation;

        GETexture *texture = mEffect->GetTexture(DAT_00919428);

        lists[kEffectsWithTerrain][texture].push_back(this);
    }
    return result;
}

S32 EEE3DCommandConfirmation::Slot30()
{
    EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size();
    UString unused;
    U2DPoint<S32> tile;
    U32 confirmation = mEffect->mField_90;
    float size = mEffect->mField_7c;

    mStartSize = mEffect->GetField_78();
    mEndSize = mEffect->GetField_7c();
    mGraphic = mEffect->mGraphic;
    mGraphic->FUN_004d29bc();
    mConfirmation = confirmation;
    mRadius = size;
    switch (confirmation) {
    case kConfirmationMove:
        if (mUnit != NULL && mUnit->mComplexUnit != NULL) {
            EEUGLocation *goal = GetQueue().mGoals.size() == 0 ? NULL
                : dynamic_cast<EEUGLocation *>(GetQueue().mGoals.front());

            if (mQueue == 0) {
                {
                float size = GetUnitSize();

                mStartSize = size * mStartSize;
            }
                mEndSize = GetUnitSize();
            }
            if (goal != NULL) {
                S32 y = UMFloor(mLocation.GetY());
                S32 x = UMFloor(mLocation.GetX());

                tile.SetXY(x, y);

                RTSTile *there = EEWorld::DAT_00918300.GetMap()->FUN_004039ac(x, y);

                if (!FUN_0062c7c8(tile, mUnit->mComplexUnit) && there != NULL && there->FUN_00404a8a(mUnit->mPlayer))
                    mColor = DAT_008d2390;
                else if (goal->mIsForcedMove)
                    mColor = DAT_008d23b0;
                else
                    mColor = DAT_008d23a0;
                break;
            }
            if (mUnit->mComplexUnit->mUnknown1ec != NULL && mUnit->mComplexUnit->mUnknown1ec->mKind == kGoalUnloadTransport) {
                mColor = DAT_008d2380;
                break;
            }
        }
        mColor = DAT_008d2360;
        break;
    case kConfirmationRed:
        mColor = DAT_008d2390;
        if (mUnit != NULL) {
            {
                float size = GetUnitSize();

                mStartSize = size * mStartSize;
            }
            mEndSize = GetUnitSize();
        }
        break;
    case kConfirmationYellow:
        mColor = DAT_008d2380;
        if (mUnit != NULL) {
            {
                float size = GetUnitSize();

                mStartSize = size * mStartSize;
            }
            mEndSize = GetUnitSize();
        }
        break;
    case kConfirmationGreen:
        mColor = DAT_008d23b0;
        if (mUnit != NULL) {
            {
                float size = GetUnitSize();

                mStartSize = size * mStartSize;
            }
            mEndSize = GetUnitSize();
        }
        break;
    case kConfirmationUnit:
        mColor = DAT_008d2380;
        if (mUnit != NULL) {
            {
                float size = GetUnitSize();

                mStartSize = size * mStartSize;
            }
            mEndSize = GetUnitSize();

            EEPlayer *player = (EEPlayer *)mUnit->mPlayer;
            EEPlayer *own = EEWorld::DAT_00918300.GetOwnPlayer();

            if (player != own && own->mIsEnemy[player->GetPlayerNumber()] != 0 && player->GetPlayerNumber() != 0)
                mColor = DAT_008d2390;
        }
        break;
    }
    U32 firstFrame = mGraphic->mFirstFrames[0];

    mTime = 0.0f;
    mFrame = firstFrame;
    mDrawnFrame = 0;
    return keseOK;
}

S32 EEE3DCommandConfirmation::Slot10()
{
    U32 zCompare = 0;
    U32 duration = mEffect->mField_8c;
    U32 screen = DAT_00919428;
    S32 result = keseOK;
    GEModel *model = mModel;
    float share = UMCos(kPi / 2 - mDrawnAge / duration * kPi);

    if (share < 0.0f)
        share = 0.0f;
    else if (share > 1.0f)
        share = 1.0f;

    float size = (mEndSize - mStartSize) * share + mStartSize;

    if (size > 0.0f) {
        if (mEffect->mGraphic != NULL)
            DAT_00919794->SetAlphaTestingRefValue(mEffect->mGraphic->mField_2a0, screen);
        else
            DAT_00919794->SetAlphaTestingRefValue(0.0f, screen);

        U32 fog = DAT_00919794->GetFog(screen);
        U32 zBuffer = DAT_00919794->GetZBuffer(screen);

        zCompare = DAT_00919794->GetZCompare(screen);
        DAT_00919794->SetFog(0, screen);
        DAT_00919794->SetZBuffer(kZBufferTest, screen);
        DAT_00919794->SetZCompare(1, screen);
        DAT_00919794->SetBlending(kBlendSourceAlpha, kBlendInverseSourceAlpha, screen);
        DAT_00919794->SetShadingColorSource(kShadingColorMaterial, screen);
        EERenderObject::FUN_0050496b();

        GETransformation transformation(false);

        transformation.SetX(mLocation.GetX());
        transformation.SetY(mLocation.GetY());
        transformation.SetZ(mLocation.GetZ());
        transformation.SetOrientationYPR(EEWorld::DAT_00918300.GetUnknownc4() - 0.78539819f, 0.0f, 0.0f);
        transformation.SetElement(3, 0, 0.0f);
        transformation.SetElement(3, 1, 0.0f);
        transformation.SetElement(3, 2, 0.0f);
        transformation.SetElement(3, 3, 1.0f);
        model->GetMaterial(0)->SetColor(mColor);
        model->SetGraphicsPostModelTransform(transformation);
        model->SetGraphicsScale(size);
        model->SetOpacity(share);
        model->PrepareTransforms();
        if (mDrawnConfirmation == kConfirmationMove) {
            model->GetMaterial(0)->SetTexture(EEROUnits::DAT_00912d34, screen);
        } else if (mDrawnConfirmation == kConfirmationGreen) {
            EEROUnits::DAT_00912d38->SetFrame(mDrawnFrame);
            model->GetMaterial(0)->SetTexture(EEROUnits::DAT_00912d38, screen);
        } else {
            model->GetMaterial(0)->SetTexture(EEROUnits::DAT_00912d30, screen);
        }

        bool isOrthographic = DAT_00919461;

        result = DAT_00919794->Draw(model, screen, 1.0f, isOrthographic);
        DAT_00919794->SetFog(fog, screen);
        DAT_00919794->SetZBuffer(zBuffer, screen);
        DAT_00919794->SetZCompare(zCompare, screen);
    }
    return result;
}

S32 EEE3DCommandConfirmation::FUN_004f8d38(U32 major, U32 minor, FSFile *file)
{
    return keseOK;
}

S32 EEE3DCommandConfirmation::FUN_004f97bc(U32 major, U32 minor, FSFile *file)
{
    return keseOK;
}

S32 EEE3DCommandConfirmation::Slot4c()
{
    S32 result;
    GE3DPoint point;
    U32 firstFrame = mFrame;
    U32 frame = firstFrame;
    GE3DPoint location;
    U32 frameTime = mGraphic->mField_84[0];
    U32 lastFrame = mGraphic->mLastFrames[0];
    U32 start = mGraphic->mFirstFrames[0];

    mAge += gPhysicsThread->mInterval * 1000.0f;

    float time = mTime;

    time += gPhysicsThread->GetTickTime();
    U32 duration = mEffect->mField_8c;

    if (!(mAge > duration)) {
        result = keseOK;
        if (mConfirmation != kConfirmationMove && mUnit != NULL) {
            mUnit->FUN_00616b0c(location);
            if (mUnit->mClass->mUnknown619) {
                S32 id = mUnit->mUnitID;
                S32 size = mUnit->mClass->mField_194;

                location.SetX((id % 3 - 1) * size * 0.125f + size * 0.5f + mUnit->mTileX);
                location.SetY((id / 3 % 3 - 1) * size * 0.125f + mUnit->mClass->mField_194 * 0.5f + mUnit->mTileY);
                location.SetZ(EEWorld::DAT_00918300.GetMap()->GetTerrainMesh().GetMeshZ(location.GetX(), location.GetY()));
            } else if (mUnit->mHitPoints <= 0 && mUnit->mComplexUnit != NULL && mUnit->FUN_006178fb()->mModel != NULL) {
                point = mUnit->FUN_006178fb()->mLastAttackPoint;

                float scale = mUnit->mComplexUnit->mModel.GetScale();

                point.SetX(point.GetX() * scale);
                point.SetY(point.GetY() * scale);
                mUnit->mComplexUnit->GetLocation().Apply(point, location);
            }

            GETransformation transformation(false);

            transformation.MakeIdentity();
            transformation.SetPosition(location);

            GE3DPoint place(transformation);

            FUN_004d8e4f(place);
        }
        if (time >= frameTime) {
            U32 frames = URound(time / frameTime);

            frame = frames + firstFrame;
            time -= frames * frameTime;
            if (frame > lastFrame) {
                if (!mEffect->mField_dc) {
                    result = kEffectIsOver;
                    return result;
                }
                frame = start;
            }
        }
        mFrame = frame;
        mTime = time;
    } else {
        result = kEffectIsOver;
    }
    return result;
}

const float EEE3DCommandConfirmation::DAT_00827588 = 1.25f;
