#include "EEE3DRain.h"

#include "../common/Spend.h"
#include "../lle/FSFile.h"
#include "../lle/GEMaterial.h"
#include "../lle/GEModel.h"
#include "../lle/GEModelManager.h"
#include "../lle/GEPolygonArray.h"
#include "../lle/GERasterizer.h"
#include "../lle/GETexture.h"
#include "../lle/GETextureManager.h"
#include "../lle/GEVertexArray.h"
#include "../lle/SESMInstanceNode.h"
#include "../lle/SESoundManager.h"
#include "../lle/UFloat.h"
#include "../lle/UMath.h"
#include "Class_0052aa81.h"
#include "EEEffectManager.h"
#include "EEGraphicEffect.h"
#include "EEGraphicObject.h"
#include "EEMap.h"
#include "EEPhysics.h"
#include "EERenderObject.h"
#include "EESoundObject.h"
#include "EEUnit.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "MinMax.h"

#include <math.h>

const float EEE3DRain::DAT_0082bc14 = 6500.0f;
const float EEE3DRain::DAT_0082bc18 = 0.4f;
const float EEE3DRain::DAT_0082bc1c = 0.04f;
const float EEE3DRain::DAT_0082bc20 = 0.6f;

EEE3DRain::EEE3DRain(const std::vector<U2DPoint<S32> > &tiles, EEGraphicEffect *effect) : EEE3DStorm(kEffectRain, tiles, effect)
{
    mSoundIndex = 0;
    mThunderIndex = 0;
    mOtherThunderIndex = 0;
    mSound = NULL;
    mThunder = NULL;
    mMadeCount = 0;
    KEPT until = FUN_004f8c48(0.0f, 0.25f) * 9000.0f;

    mUntilThunder = until;
}

EEE3DRain::EEE3DRain() : EEE3DStorm(kEffectRain)
{
    mSoundIndex = 0;
    mThunderIndex = 0;
    mOtherThunderIndex = 0;
    mSound = NULL;
    mThunder = NULL;
    mMadeCount = 0;
}

EEE3DRain::~EEE3DRain()
{
    FUN_004eefea();
    FUN_004ef00f();

    EESoundObject *sound = EESoundObject::FUN_00405a58(mSoundIndex);

    if (sound != NULL)
        sound->FUN_004d4aee();
    sound = EESoundObject::FUN_00405a58(mThunderIndex);
    if (sound != NULL)
        sound->FUN_004d4aee();
    sound = EESoundObject::FUN_00405a58(mOtherThunderIndex);
    if (sound != NULL)
        sound->FUN_004d4aee();
}

S32 EEE3DRain::FUN_004ed963()
{
    SPEND(2, EEGraphicEffect::DAT_008d1d40.size());
    const U2DPoint<S32> &tile = mTiles[FUN_004f8c62(0, mTiles.size() - 1)];
    KEPT offset = FUN_004f8c48(0.0f, 1.0f);
    float x = tile.GetX() + offset;

    offset = FUN_004f8c48(0.0f, 1.0f);

    GE3DPoint location(x, tile.GetY() + offset, mHeight);

    RTSTile *mapTile = EEWorld::DAT_00918300.GetMap()->GetTile(tile.GetX(), tile.GetY());
#ifdef PORT
    KEPT ground = mapTile == NULL || mapTile->GetIsFlat() ?
#else
    KEPT ground = mapTile->GetIsFlat() ?
#endif
        0.0f : EEWorld::DAT_00918300.GetMap()->GetTerrainMesh().GetZ(tile.GetX(), tile.GetY());
    bool isOnWater = mapTile != NULL && mapTile->GetIsFlat();

    mDrops.push_back(Drop(location, ground, offset * kUMTwoPi, isOnWater));
    return keseOK;
}

S32 EEE3DRain::FUN_004f8512(List *lists)
{
    S32 result = EEE3DStorm::FUN_004f8512(lists);

    if (result == keseOK) {
        mDrawnDrops.clear();
        for (std::vector<Drop>::iterator i = mDrops.begin(); i != mDrops.end(); ++i) {
            DrawnDrop drop((*i).mLocation, (*i).mTurn, (*i).mIsOnWater);

            mDrawnDrops.push_back(drop);
        }

        GETexture *texture = mEffect->GetTexture(DAT_00918ea8.mValues.mScreenID);

        lists[kEffectsWithWater][texture].push_back(this);
    }
    return result;
}

void EEE3DRain::FUN_004f1aff()
{
    static const GEColor color(0.71f, 0.87f, 1.0f);
    GETextureCoordinate coordinate2(0.5f, 0.0f);
    GETextureCoordinate coordinate0(0.0f, 1.0f);
    GETextureCoordinate coordinate1(1.0f, 1.0f);
    GETextureDescription description;
    EEGraphicEffect *effect;
    EESoundObject *sound;

    description.mPixelDepth = 16;
    description.mMipLevelsToDrop = 0;
    description.mVolatility = 1;
    description.mFrameFormat = 0;
    description.mHasAlpha = true;
    description.mCreateMIPMaps = true;
    description.mIs3DRenderable = false;
    description.mIsTransparencyEnabled = false;
    effect = mEffect;
    EEE3DStorm::FUN_004f1aff();
    mSpeed = effect->GetField_ac();
    mHeight = effect->GetField_b0();
    mDensity = effect->GetField_b4();
    mSoundIndex = effect->GetField_90();
    mThunderIndex = effect->GetField_94();
    mOtherThunderIndex = effect->GetField_98();
    mDuration = effect->GetField_8c();
    sound = EESoundObject::FUN_00405a58(mSoundIndex);
    if (sound != NULL)
        sound->FUN_004d49a6();
    sound = EESoundObject::FUN_00405a58(mThunderIndex);
    if (sound != NULL)
        sound->FUN_004d49a6();
    sound = EESoundObject::FUN_00405a58(mOtherThunderIndex);
    if (sound != NULL)
        sound->FUN_004d49a6();
    if (mModel == NULL) {
        GETexture *texture;

        {
            UString name("textures\\raindrop");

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
            UString name("EEE3DRainDropModel");

            mModel = gModelManager->CreateModel(1, 3, 1, 0, 1, 0, name, kVertexArrayColored);
        }
        mModel->GetVertexArray(0)->SetPoint(GE3DPoint(DAT_0082bc1c * -0.5f, 0.0f, 0.0f), 0);
        mModel->GetVertexArray(0)->SetPoint(GE3DPoint(DAT_0082bc1c * 0.5f, 0.0f, 0.0f), 1);
        mModel->GetVertexArray(0)->SetPoint(GE3DPoint(0.0f, 0.0f, DAT_0082bc20), 2);
        mModel->GetVertexArray(0)->SetTextureCoordinate(coordinate0, 0);
        mModel->GetVertexArray(0)->SetTextureCoordinate(coordinate1, 1);
        mModel->GetVertexArray(0)->SetTextureCoordinate(coordinate2, 2);
        mModel->GetPolygonArray(0)->SetVertexIndex1(0, 0);
        mModel->GetPolygonArray(0)->SetVertexIndex2(0, 1);
        mModel->GetPolygonArray(0)->SetVertexIndex3(0, 2);
        mModel->GetMaterial(0)->SetPolygonStartingIndex(0, 0);
        mModel->GetMaterial(0)->SetPolygonRangeLength(1, 0);
        mModel->GetMaterial(0)->SetVertexStartingIndex(0);
        mModel->GetMaterial(0)->SetVertexRangeLength(3);
        mModel->GetMaterial(0)->SetOpacity(0.47f);
        mModel->GetMaterial(0)->SetColor(color);
        mModel->GetMaterial(0)->SetTexture(texture, DAT_00918ea8.mValues.mScreenID);
        mModel->ComputeModelNormals();
        mModel->ComputeBoundingVolumes();
    }
}

S32 EEE3DRain::Slot18()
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
    for (std::vector<DrawnDrop>::iterator i = mDrawnDrops.begin(); i != mDrawnDrops.end() && result == keseOK; ++i) {
        transformation.SetX((*i).mLocation.GetX());
        transformation.SetY((*i).mLocation.GetY());
        transformation.SetZ((*i).mLocation.GetZ());
        KEPT yaw = EEWorld::DAT_00918300.mUnknownc4;

        transformation.SetOrientationYPR(yaw, 0.0f, 0.0f);
        mModel->SetGraphicsPostModelTransform(transformation);
        mModel->PrepareTransforms();

        bool isOrthographic = DAT_00918ea8.mValues.mUnknown5b5;

        result = DAT_00919794->Draw(mModel, screen, 1.0f, isOrthographic);
    }
    return result;
}

S32 EEE3DRain::FUN_004f8d38(U32 major, U32 minor, FSFile *file)
{
    GE3DPoint location;
    float radius = 0.0f;
    S32 result = EEE3DStorm::FUN_004f8d38(major, minor, file);

    if (result == keseOK) {
        result = file->Read(mMadeCount);
        if (result == keseOK) {
            result = file->Read(mUntilThunder);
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
    }
    return result;
}

S32 EEE3DRain::FUN_004f9733()
{
    S32 result = EEE3DStorm::FUN_004f9733();

    if (result == keseOK) {
        FUN_004f1aff();
        for (U32 i = 0; i < mSavedCount && result == keseOK; i++)
            result = FUN_004ed963();
        for (std::vector<Drop>::iterator drop = mDrops.begin(); drop != mDrops.end(); ++drop)
            (*drop).mLocation.SetZ(FUN_004f8c9c() * mHeight);
        mSavedCount = 0;
        mIsLoaded = true;
    }
    return result;
}

S32 EEE3DRain::FUN_004f97bc(U32 major, U32 minor, FSFile *file)
{
    GE3DPoint location;
    S32 result = EEE3DStorm::FUN_004f97bc(minor, major, file);

    if (result == keseOK) {
        result = file->Write(mMadeCount);
        if (result == keseOK) {
            result = file->Write(mUntilThunder);
            if (result == keseOK) {
                mTransformation.GetPosition(location);
                result = location.Save(*file);
                if (result == keseOK) {
                    result = file->Write(float(GetRadius()));
                    if (result == keseOK)
                        result = file->Write((U32)mDrops.size());
                }
            }
        }
    }
    return result;
}

S32 EEE3DRain::Slot4c()
{
    S32 result = keseOK;

    FUN_004ee541();
    FUN_004ee24b();
    KEPT age = gPhysicsThread->GetTickTime() + mAge;
    mAge = age;
    if (age >= mDuration && !mStays)
        result = kEffectIsOver;
    mIsLoaded = false;
    return result;
}

S32 EEE3DRain::FUN_004ee24b()
{
    float seconds = gPhysicsThread->GetTickTime() * 0.001f;
    S32 result = keseOK;
    S32 later = 0;
    KEPT beginning = DAT_0082bc14;
    KEPT age = mAge;

    if (age < beginning)
        beginning = mAge;

    S32 wanted = URound(0.001f * (mDensity * (DAT_0082bc18 * (beginning * mTiles.size()))));
    U32 count;

    if (mAge > DAT_0082bc14) {
        later = URound(EE_MAX(mTiles.size() * (mDensity * ((mAge - DAT_0082bc14) * 0.001f)), 0.0f));
    }
    if (mDuration > mAge || mStays) {
        S32 missing = wanted - mMadeCount + later;

        count = missing < 0 ? -missing : missing;
    } else {
        count = 0;
    }
    count = URound(count * mAmount);
#ifdef PORT
    count = EE_MIN(count, 650);         // the original has a tenth of that, too few for a large storm
    if (mDrops.size() > 14000)
#else
    count = EE_MIN(count, 65);
    if (mDrops.size() > 1400)
#endif
        count = 0;
    for (U32 i = 0; i < count && result == keseOK; i++) {
        result = FUN_004ed963();
        if (result == keseOK)
            mMadeCount++;
    }
    for (std::vector<Drop>::iterator drop = mDrops.begin(); drop != mDrops.end();) {
        KEPT z = (*drop).mLocation.GetZ() + seconds * mSpeed;

        (*drop).mLocation.SetZ(z);
        KEPT ground = (*drop).mGround;

        if (z < ground) {
            if (FUN_004f8c62(0, 15) == 0 && (*drop).mIsOnWater) {
                GE3DPoint location((*drop).mLocation.GetX(), (*drop).mLocation.GetY(), 0.0f);

                EEWorld::DAT_00918300.GetEffects()->FUN_004fb842(location, EEGraphicEffect::FUN_00404c83(13), NULL);
            }
            drop = mDrops.erase(drop);
        } else {
            ++drop;
        }
    }
    return result;
}

S32 EEE3DRain::FUN_004ee494(SESMInstanceNode *sound, float volume)
{
    S32 result = keseOK;
    GE3DPoint location;

    if (sound != NULL) {
        float loudness;
        float pan;
        float pitch;

        mTransformation.GetPosition(location);
        FUN_0062ecd1(1.0f, location, &loudness, &pan, &pitch, mRadius * 5.0f);
        loudness *= volume;
        if (mAge < DAT_0082bc14)
            loudness *= DAT_0082bc18;
        result = gSoundManager->SetSoundParameters(sound, loudness, pan, pitch);
    }
    return result;
}

S32 EEE3DRain::FUN_004ee541()
{
    if (mAge == 0.0f || mIsLoaded) {
        EESoundObject *sound = EESoundObject::FUN_00405a58(mSoundIndex);

        if (sound != NULL) {
            FUN_004ef088(gSoundManager->PlayAndReturnReferencedNode(sound->GetSound(), sound->GetField_7c(), 0.0f, 1.0f, sound->IsLooping(), "3DRain"));
            if (mSound != NULL)
                mSound->Dereference();
        }
    }
    mUntilThunder -= gPhysicsThread->GetTickTime();
    if (mUntilThunder <= 0.0f) {
        EESoundObject *sound = EESoundObject::FUN_00405a58(FUN_004f8c62(0, 10) > 4 ? mThunderIndex : mOtherThunderIndex);

        if (sound != NULL) {
            FUN_004ef0af(gSoundManager->PlayAndReturnReferencedNode(sound->GetSound(), sound->GetField_7c(), 0.0f, 1.0f, sound->IsLooping(), "3D Rain Rumble"));
            if (mThunder != NULL)
                mThunder->Dereference();
        }
        mUntilThunder = (KEPT)(UMFloor(FUN_004f8c48(0.0f, 1.0f) * 9000.0f) + 5000);
    }
    FUN_004ee494(mSound, 0.5f);
    FUN_004ee494(mThunder, 1.0f);
    return keseOK;
}

S32 EEE3DRain::Slot30()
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

void EEE3DRain::FUN_004eefea()
{
    if (mSound != NULL) {
        gSoundManager->Stop(mSound, false);
        FUN_004ef034();
    }
}

void EEE3DRain::FUN_004ef00f()
{
    if (mThunder != NULL) {
        gSoundManager->Stop(mThunder, false);
        FUN_004ef05e();
    }
}

void EEE3DRain::FUN_004ef034()
{
    if (mSound != NULL)
        mSound->Dereference();
    mSound = NULL;
}

void EEE3DRain::FUN_004ef05e()
{
    if (mThunder != NULL)
        mThunder->Dereference();
    mThunder = NULL;
}

void EEE3DRain::FUN_004ef088(SESMInstanceNode *sound)
{
    if (sound != mSound) {
        FUN_004ef034();
        mSound = sound;
        if (sound != NULL)
            sound->Reference();
    }
}

void EEE3DRain::FUN_004ef0af(SESMInstanceNode *sound)
{
    if (sound != mThunder) {
        FUN_004ef05e();
        mThunder = sound;
        if (sound != NULL)
            sound->Reference();
    }
}
