#include "EEE3DSnow.h"

#include "../lle/FSFile.h"
#include "../lle/GEMaterial.h"
#include "../lle/GEModel.h"
#include "../lle/GEModelManager.h"
#include "../lle/GEPolygonArray.h"
#include "../lle/GERasterizer.h"
#include "../lle/GETexture.h"
#include "../lle/GETextureManager.h"
#include "../lle/GEVertexArray.h"
#include "../lle/UFloat.h"
#include "../lle/UMath.h"
#include "Class_0052aa81.h"
#include "EEEffectManager.h"
#include "EEGraphicEffect.h"
#include "EEGraphicObject.h"
#include "EEMap.h"
#include "EEPhysics.h"
#include "EERenderObject.h"
#include "EEUnit.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "MinMax.h"

#include <math.h>

const float EEE3DSnow::DAT_0082bd68 = 500.0f;
const float EEE3DSnow::DAT_0082bd6c = 0.2f;
const float EEE3DSnow::DAT_0082bd70 = 0.054f;
const float EEE3DSnow::DAT_0082bd74 = 0.047f;
const float EEE3DSnow::DAT_0082bd78 = 1.0f;

EEE3DSnow::EEE3DSnow(const std::vector<U2DPoint<S32> > &tiles, EEGraphicEffect *effect) : EEE3DStorm(kEffectSnow, tiles, effect)
{
    mAge = 0.0f;
    mUnknown74 = 0;
    mModel = NULL;
    mTiles = tiles;
    mSpeed = 0.0f;
    mMadeCount = 0;
    mIsLoaded = false;
    mHeight = 0.0f;
    mDuration = 5000;
}

EEE3DSnow::EEE3DSnow() : EEE3DStorm(kEffectSnow)
{
    mAge = 0.0f;
    mUnknown74 = 0;
    mModel = NULL;
    mSpeed = 0.0f;
    mMadeCount = 0;
    mIsLoaded = false;
    mHeight = 0.0f;
    mDuration = 5000;
}

S32 EEE3DSnow::FUN_004efdce()
{
    GE3DPoint location;
    const U2DPoint<S32> &tile = mTiles[FUN_004f8c62(0, mTiles.size() - 1)];
    KEPT offset = FUN_004f8c48(0.0f, 1.0f);
    float x = tile.GetX() + offset;

    offset = FUN_004f8c48(0.0f, 1.0f);
    S32 y = tile.GetY();

    location.SetX(x);
    location.SetY(y + offset);
    location.SetZ(mHeight);

    RTSTile *mapTile = EEWorld::DAT_00918300.GetMap()->GetTile(tile.GetX(), tile.GetY());
#ifdef PORT
    KEPT ground = mapTile == NULL || mapTile->GetIsFlat() ?
#else
    KEPT ground = mapTile->GetIsFlat() ?
#endif
        0.0f : EEWorld::DAT_00918300.GetMap()->GetTerrainMesh().GetZ(tile.GetX(), tile.GetY());

    KEPT turn = offset * kUMTwoPi;

    mFlakes.push_back(EEE3DSnowFlake(location, ground, turn));
    return keseOK;
}

S32 EEE3DSnow::FUN_004f8512(List *lists)
{
    S32 result = EEE3DStorm::FUN_004f8512(lists);

    if (result == keseOK) {
        mDrawnFlakes.clear();
        for (std::vector<EEE3DSnowFlake>::iterator i = mFlakes.begin(); i != mFlakes.end(); ++i) {
            DrawnFlake flake((*i).mLocation, (*i).mTurn);

            mDrawnFlakes.push_back(flake);
        }

        GETexture *texture = mEffect->GetTexture(DAT_00918ea8.mValues.mScreenID);

        lists[kEffectsWithWater][texture].push_back(this);
    }
    return result;
}

void EEE3DSnow::FUN_004f1aff()
{
    GETextureCoordinate coordinate0(0.0f, 0.0f);
    GETextureCoordinate coordinate1(1.0f, 0.0f);
    GETextureCoordinate coordinate3(0.0f, 1.0f);
    GETextureCoordinate coordinate2(1.0f, 1.0f);
    GETextureDescription description;
    EEGraphicEffect *effect = mEffect;

    description.mPixelDepth = 16;
    description.mMipLevelsToDrop = 0;
    description.mFrameFormat = 0;
    description.mIs3DRenderable = false;
    description.mIsTransparencyEnabled = false;
    description.mHasAlpha = true;
    description.mCreateMIPMaps = true;
    description.mVolatility = 1;
    mSpeed = effect->GetField_ac();
    mHeight = effect->GetField_b0();
    mDensity = effect->GetField_b4();
    mDuration = effect->GetField_8c();
    if (mModel == NULL) {
        GETexture *texture;

        {
            UString name("textures\\snowflake");

            texture = gTextureManager->LoadTexture(name, description);
        }

        texture->SetStageAlphaMode(2, (U32)-1);
        texture->SetStageColorMode(2, (U32)-1);
        texture->SetStageMinFilterMode(1, (U32)-1);
        texture->SetStageMagFilterMode(1, (U32)-1);
        texture->SetStageMipFilterMode(1, (U32)-1);
        texture->SetStageMipMapBias(-1.0f, (U32)-1);
        texture->SetStageTextureAddressingMode(0, (U32)-1);
        {
            UString name("EEE3DSnowFlakeModel");

            mModel = gModelManager->CreateModel(2, 4, 1, 0, 1, 0, name, kVertexArrayColored);
        }
        mModel->GetVertexArray(0)->SetPoint(GE3DPoint(DAT_0082bd70 * -0.5f, 0.0f, DAT_0082bd74), 0);
        mModel->GetVertexArray(0)->SetPoint(GE3DPoint(DAT_0082bd70 * 0.5f, 0.0f, DAT_0082bd74), 1);
        mModel->GetVertexArray(0)->SetPoint(GE3DPoint(DAT_0082bd70 * 0.5f, 0.0f, 0.0f), 2);
        mModel->GetVertexArray(0)->SetPoint(GE3DPoint(DAT_0082bd70 * -0.5f, 0.0f, 0.0f), 3);
        mModel->GetVertexArray(0)->SetTextureCoordinate(coordinate0, 0);
        mModel->GetVertexArray(0)->SetTextureCoordinate(coordinate1, 1);
        mModel->GetVertexArray(0)->SetTextureCoordinate(coordinate2, 2);
        mModel->GetVertexArray(0)->SetTextureCoordinate(coordinate3, 3);
        mModel->GetPolygonArray(0)->SetVertexIndex1(0, 0);
        mModel->GetPolygonArray(0)->SetVertexIndex2(0, 1);
        mModel->GetPolygonArray(0)->SetVertexIndex3(0, 2);
        mModel->GetPolygonArray(0)->SetVertexIndex1(1, 0);
        mModel->GetPolygonArray(0)->SetVertexIndex2(1, 2);
        mModel->GetPolygonArray(0)->SetVertexIndex3(1, 3);
        mModel->GetMaterial(0)->SetPolygonStartingIndex(0, 0);
        mModel->GetMaterial(0)->SetPolygonRangeLength(2, 0);
        mModel->GetMaterial(0)->SetVertexStartingIndex(0);
        mModel->GetMaterial(0)->SetVertexRangeLength(4);
        mModel->GetMaterial(0)->SetOpacity(0.8f);
        mModel->GetMaterial(0)->SetTexture(texture, DAT_00918ea8.mValues.mScreenID);
        mModel->ComputeModelNormals();
        mModel->ComputeBoundingVolumes();
    }
}

S32 EEE3DSnow::Slot18()
{
    GETransformation transformation;
    U32 screen = DAT_00918ea8.mValues.mScreenID;
    S32 result = keseOK;

    if (mEffect->mGraphic != NULL)
        DAT_00919794->SetAlphaTestingRefValue(mEffect->mGraphic->mField_2a0, screen);
    else
        DAT_00919794->SetAlphaTestingRefValue(0.0f, screen);
    DAT_00919794->SetZBuffer(kZBufferTest, screen);
    DAT_00919794->SetBlending(kBlendSourceAlpha, kBlendInverseSourceAlpha, screen);
    DAT_00919794->SetShadingColorSource(kShadingColorMaterial, screen);
    EERenderObject::FUN_00504915();
    EERenderObject::FUN_005047b2();
    for (std::vector<DrawnFlake>::iterator i = mDrawnFlakes.begin(); i != mDrawnFlakes.end() && result == keseOK; ++i) {
        transformation.SetX((*i).mLocation.GetX());
        transformation.SetY((*i).mLocation.GetY());
        transformation.SetZ((*i).mLocation.GetZ());
        KEPT yaw = EEWorld::DAT_00918300.mUnknownc4;

        transformation.SetOrientationYPR(yaw, 0.0f, (*i).mTurn);

        double distance = sqrt(EEWorld::DAT_00918300.mUnknown1c.DistanceSquaredTo(transformation));

        mModel->SetOpacity(distance < DAT_0082bd78 ? distance / DAT_0082bd78 : 1.0f);
        mModel->SetGraphicsPostModelTransform(transformation);
        mModel->PrepareTransforms();

        bool isOrthographic = DAT_00918ea8.mValues.mUnknown5b5;

        result = DAT_00919794->Draw(mModel, screen, 1.0f, isOrthographic);
    }
    return result;
}

S32 EEE3DSnow::FUN_004f8d38(U32 major, U32 minor, FSFile *file)
{
    GE3DPoint location;
    float radius = 0.0f;
    S32 result = EEE3DStorm::FUN_004f8d38(major, minor, file);

    if (result == keseOK) {
        result = file->Read(mMadeCount);
        if (result == keseOK) {
            result = location.Load(*file);
            if (result == keseOK) {
                result = file->Read(radius);
                if (result == keseOK) {
                    SetRadius(radius);
                    result = file->Read(mSavedCount);
                }
            }
        }
    }
    return result;
}

S32 EEE3DSnow::FUN_004f9733()
{
    S32 result = EEE3DStorm::FUN_004f9733();

    if (result == keseOK) {
        FUN_004f1aff();
        for (U32 i = 0; i < mSavedCount && result == keseOK; i++)
            result = FUN_004efdce();
        for (std::vector<EEE3DSnowFlake>::iterator flake = mFlakes.begin(); flake != mFlakes.end(); ++flake)
            (*flake).mLocation.SetZ(FUN_004f8c9c() * mHeight);
        mSavedCount = 0;
        mIsLoaded = true;
    }
    return result;
}

S32 EEE3DSnow::FUN_004f97bc(U32 major, U32 minor, FSFile *file)
{
    GE3DPoint location;
    S32 result = EEE3DStorm::FUN_004f97bc(minor, major, file);

    if (result == keseOK) {
        result = file->Write(mMadeCount);
        if (result == keseOK) {
            mTransformation.GetPosition(location);
            result = location.Save(*file);
            if (result == keseOK) {
                result = file->Write(float(GetRadius()));
                if (result == keseOK)
                    result = file->Write((U32)mFlakes.size());
            }
        }
    }
    return result;
}

S32 EEE3DSnow::Slot4c()
{
    S32 result = keseOK;

    FUN_004f082e();
    KEPT age = gPhysicsThread->GetTickTime() + mAge;
    mAge = age;
    if (age >= mDuration && mFlakes.size() == 0 && !mStays)
        result = kEffectIsOver;
    mIsLoaded = false;
    return result;
}

S32 EEE3DSnow::FUN_004f082e()
{
    float seconds = gPhysicsThread->GetTickTime() * 0.001f / EEWorld::DAT_00918300.GetGameSpeed();
    S32 result = keseOK;
    S32 later = 0;
    U32 count = 0;
    KEPT beginning = DAT_0082bd68;
    KEPT age = mAge;

    if (age < beginning)
        beginning = mAge;

    S32 wanted = URound(mTiles.size() * (beginning * 0.001f) * mDensity * DAT_0082bd6c);

    if (mAge > DAT_0082bd68) {
        later = URound(EE_MAX(mTiles.size() * (mDensity * ((mAge - DAT_0082bd68) * 0.001f)), 0.0f));
    }
    if (mDuration > mAge || mStays) {
        S32 missing = wanted - mMadeCount + later;

        count = missing < 0 ? -missing : missing;
    }
    count = URound(count * mAmount);
#ifdef PORT
    count = EE_MIN(count, 650);         // the original has a tenth of that, too few for a large storm
    if (mFlakes.size() > 14000)
#else
    count = EE_MIN(count, 65);
    if (mFlakes.size() > 1400)
#endif
        count = 0;
    for (U32 i = 0; i < count && result == keseOK; i++) {
        result = FUN_004efdce();
        if (result == keseOK)
            mMadeCount++;
    }
    for (std::vector<EEE3DSnowFlake>::iterator flake = mFlakes.begin(); flake != mFlakes.end();) {
        (*flake).mLocation.SetZ((*flake).mLocation.GetZ() + seconds * mSpeed);
        (*flake).mTurn += 0.043633234f;
        (*flake).FUN_004f0a46();
        KEPT ground = (*flake).mGround;

        if ((*flake).mLocation.GetZ() < ground) {
            flake = mFlakes.erase(flake);
        } else {
            ++flake;
        }
    }
    return result;
}

S32 EEE3DSnow::Slot30()
{
    GETransformation transformation;
    float radius = 0.0f;
    S32 sumX = 0;
    S32 sumY = 0;

    FUN_004f1aff();
    std::vector<U2DPoint<S32> >::iterator i = mTiles.begin();
    for (; i != mTiles.end(); ++i) {
        sumX += (*i).GetX();
        sumY += (*i).GetY();
    }

    float x = (KEPT)sumX / mTiles.size();
    float y = (KEPT)sumY / mTiles.size();
    KEPT z = EEWorld::DAT_00918300.GetMap()->GetTerrainMesh().GetZ(UMFloor(x), UMFloor(y));

    transformation.SetPosition(x, y, z);
    SetTransformation(transformation);
    for (i = mTiles.begin(); i != mTiles.end(); ++i) {
        KEPT distance = (KEPT)fabs((*i).GetX() - x);

        if (distance > radius)
            radius = distance;
        distance = (KEPT)fabs((*i).GetY() - y);
        if (distance > radius)
            radius = distance;
    }
    mRadius = radius;
    return keseOK;
}

EEE3DSnowFlake::EEE3DSnowFlake(const GE3DPoint &location, float ground, float turn) : mLocation(location), mGround(ground), mTurn(turn)
{
    mDrift.SetX(EEEffect::FUN_004f8c48(-1.0f, 1.0f));
    mDrift.SetY(EEEffect::FUN_004f8c48(-1.0f, 1.0f));
    mDrift.SetZ(0.0f);
}

S32 EEE3DSnowFlake::FUN_004f0a46()
{
    float x = mLocation.GetX();
    float y = mLocation.GetY();

    if (EEEffect::FUN_004f8c9c() < 0.05f) {
        mDrift.SetX(EEEffect::FUN_004f8c48(-1.0f, 1.0f));
        mDrift.SetY(EEEffect::FUN_004f8c48(-1.0f, 1.0f));
        mDrift.SetZ(0.0f);
    }
    mLocation.SetX(mDrift.GetX() * 0.005f + x);
    mLocation.SetY(mDrift.GetY() * 0.005f + y);
    return keseOK;
}
