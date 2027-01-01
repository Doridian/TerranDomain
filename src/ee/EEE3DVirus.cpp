#include "EEE3DVirus.h"

#include "../common/Spend.h"
#include "../lle/FSFile.h"
#include "../lle/GEMaterial.h"
#include "../lle/GEModel.h"
#include "../lle/GERasterizer.h"
#include "../lle/GEVertexArray.h"
#include "../lle/SESMInstanceNode.h"
#include "../lle/SESoundManager.h"
#include "../lle/UFloat.h"
#include "../lle/UMath.h"
#include "Class_0052aa81.h"
#include "EEComplexUnit.h"
#include "EEEffectManager.h"
#include "EEGraphicEffect.h"
#include "EEGraphicObject.h"
#include "EEMap.h"
#include "EEOrbital.h"
#include "EEPhysics.h"
#include "EERenderObject.h"
#include "EESoundObject.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "ModelPoints.h"
#include "UnitAIWords.h"

UString EEE3DVirus::DAT_008d25a0("EEE3DVirus-Data");

EEE3DVirus::EEE3DVirus(EEUnit *unit, EEGraphicEffect *effect) : EEEffect3D(unit, effect, kEffectVirus, false)
{
    mSound = NULL;
    mGraphic = NULL;
}

EEE3DVirus::EEE3DVirus() : EEEffect3D(kEffectVirus)
{
    mSound = NULL;
}

EEE3DVirus::~EEE3DVirus()
{
    FUN_004e868e();
    if (mGraphic != NULL)
        mGraphic->FUN_004d343b();
    for (S32 i = 0; i < mOrbitalCount; i++)
        delete mOrbitals[i];
}

void EEE3DVirus::FUN_004ef319()
{
    GE3DPoint location;
    GETransformation unitTransformation(mUnit->GetComplexUnit()->mModel.GetLocation());
    EEComplexUnit *unit = mUnit->GetComplexUnit();
    float scale = unit->mModel.GetScale();
    U32 frame = unit->mModel.GetFrame();
    ModelPoints_00570597 *points = unit->FUN_006178fb()->FUN_004d291f(unit->GetAnimation(), 18);

    if (points != NULL && points->GetCount() != 0) {
        points->FUN_004daa16(unitTransformation, scale);
        points->GetConstPoint(0)->FUN_004d4ec4(frame, unitTransformation, location);

        GETransformation transformation(false);

        transformation = unitTransformation;
        transformation.SetPosition(location);
        SetTransformation(transformation);
    } else {
        SetTransformation(unitTransformation);
    }
}

S32 EEE3DVirus::FUN_004f8512(List *lists)
{
    SPEND(10, EEGraphicEffect::DAT_008d1d40.size());
    S32 result = EEEffect3D::FUN_004f8512(lists);

    if (result == keseOK) {
        mDrawnFrame = mFrame;
        mDrawnAge = mAge;
        mDrawnOffset = mOffset;
        mTransformation.GetPosition(mDrawnLocation);
        for (S32 i = 0; i < mOrbitalCount; i++)
            mDrawnAngles[i] = mOrbitals[i]->GetAngle();

        GETexture *texture = mEffect->GetTexture(DAT_00918ea8.mValues.mScreenID);

        lists[kEffectsWithUnits][texture].push_back(this);
    }
    return result;
}

S32 EEE3DVirus::Slot30()
{
    mGraphic = FUN_004f8ca7();

    S32 result = mGraphic->FUN_004d29bc();

    U32 firstFrame = mGraphic->mFirstFrames[13];

    mTime = 0.0f;
    mFrame = firstFrame;
    mAge = 0.0f;
    mOrbitalCount = mGraphic->FUN_00575324();
    mDrawnAngles.resize(mOrbitalCount, 0.0f);
    for (S32 i = 0; i < mOrbitalCount; i++)
        mOrbitals.push_back(new EEOrbital(*mGraphic->GetOrbital(i)));
    FUN_004ef319();
    mRadius = mEffect->GetField_7c();
    return result;
}

S32 EEE3DVirus::Slot14()
{
    float column;
    std::vector<float> columns;
    GETransformation transformation;
    GETransformation orbital;
    GETextureCoordinate coordinate;
    U32 screen = DAT_00918ea8.mValues.mScreenID;
    GEModel *model = mGraphic->mModel;
    float size = mEffect->GetField_7c();

    if (mEffect->mGraphic != NULL)
        DAT_00919794->SetAlphaTestingRefValue(mEffect->mGraphic->mField_2a0, screen);
    else
        DAT_00919794->SetAlphaTestingRefValue(0.0f, screen);
    DAT_00919794->SetZBuffer(kZBufferWrite | kZBufferTest, screen);
    DAT_00919794->SetBlending(kBlendSourceAlpha, kBlendInverseSourceAlpha, screen);
    EERenderObject::FUN_00504ba4();
    transformation.SetPosition(mDrawnLocation);
    model->SetGraphicsPostModelTransform(transformation);
    model->SetGraphicsCurrentFrame(mDrawnFrame);
    model->SetGraphicsScale(size);

    U32 j;

    for (j = 0; j < model->GetVertexArray(0)->GetSize(); j++) {
        model->GetVertexArray(0)->GetTextureCoordinate(coordinate, j);

        column = coordinate.GetU();

        columns.push_back(column);
        column += mDrawnOffset;
        coordinate.SetU(column);
        model->GetVertexArray(0)->SetTextureCoordinate(coordinate, j);
    }
    for (S32 i = 0; i < mOrbitalCount; i++) {
        orbital.SetOrientationYPR(mDrawnAngles[i], 0.0f, 0.0f);
        mOrbitals[i]->GetModel()->SetGraphicsPreModelTransform(orbital);
    }
    model->PrepareTransforms();
    model->SetTexture(mGraphic->mTextures[0], screen);

    S32 result;

    if (mDrawnAge >= 0.9f) {
        model->SetOpacity((1.0f - mDrawnAge) * 10.0f);

        bool isOrthographic = DAT_00918ea8.mValues.mUnknown5b5;

        result = DAT_00919794->Draw(model, screen, 1.0f, isOrthographic);
        model->SetOpacity(1.0f);
    } else {
        bool isOrthographic = DAT_00918ea8.mValues.mUnknown5b5;

        result = DAT_00919794->Draw(model, screen, 1.0f, isOrthographic);
    }
    for (j = 0; j < model->GetVertexArray(0)->GetSize(); j++) {
        model->GetVertexArray(0)->GetTextureCoordinate(coordinate, j);
        coordinate.SetU(columns[j]);
        model->GetVertexArray(0)->SetTextureCoordinate(coordinate, j);
    }
    return result;
}

S32 EEE3DVirus::FUN_004f8d38(U32 major, U32 minor, FSFile *file)
{
    EEEffect3D::FUN_004f8d38(major, minor, file);
    mGraphic = FUN_004f8ca7();
    mGraphic->FUN_004d29bc();
    mOrbitalCount = mGraphic->FUN_00575324();
    mDrawnAngles.resize(mOrbitalCount, 0.0f);
    for (S32 i = 0; i < mOrbitalCount; i++)
        mOrbitals.push_back(new EEOrbital(*mGraphic->GetOrbital(i)));

    S32 result = file->Read(mTime);
    if (result == keseOK) {
        result = file->Read(mFrame);
        if (result == keseOK) {
            result = file->Read(mAge);
            if (result == keseOK)
                result = file->Read(mOffset);
        }
    }
    return result;
}

S32 EEE3DVirus::FUN_004f97bc(U32 major, U32 minor, FSFile *file)
{
    EEEffect3D::FUN_004f97bc(major, minor, file);

    S32 result = file->Write(mTime);

    if (result == keseOK) {
        result = file->Write(mFrame);
        if (result == keseOK) {
            result = file->Write(mAge);
            if (result == keseOK)
                result = file->Write(mOffset);
        }
    }
    return result;
}

S32 EEE3DVirus::Slot4c()
{
    S32 result = keseOK;
    GE3DPoint location;
    KEPT time = mTime;
    U32 frameTime = mGraphic->mField_84[13];
    U32 frameCount = mGraphic->mFrameCounts[13];
    U32 frame = mFrame;
    U32 newFrame = frame;
    bool isAtStart;

#ifdef PORT
    if (frame == mGraphic->mFirstFrames[13] && time == 0.0f)
#else
    if (frame == mGraphic->mFirstFrames[0] && time == 0.0f)
#endif
        isAtStart = true;
    else
        isAtStart = false;
    if (mUnit->mHitPoints > 0) {
        float age = gPhysicsThread->GetTickTime() / mEffect->GetField_8c() + mAge;
        mAge = age;
        if (age <= 1.0f) {
            KEPT offset = gPhysicsThread->GetTickTime() * mEffect->GetField_ac() + mOffset;
            mOffset = offset;
            if (offset > 1.0f)
                mOffset = offset - 1.0f;
            if (mOffset < 0.0f)
                mOffset += 1.0f;
            FUN_004ef319();
            time += gPhysicsThread->GetTickTime();
            if (time >= frameTime) {
                U32 frames = URound(time / frameTime);

                time = (float)time - frames * frameTime;
#ifdef PORT
                U32 first = mGraphic->mFirstFrames[13];

                newFrame = first + (frames + frame - first) % frameCount;
#else
                newFrame = (frames + frame) % frameCount;
#endif
            }
            mTime = time;
            mFrame = newFrame;
            for (S32 i = 0; i < mOrbitalCount; i++)
                mOrbitals[i]->FUN_005f8fcc();

            bool isNew = isAtStart || newFrame != frame;

#ifdef PORT
            mTransformation.GetPosition(location);  // the original plays it at 0, 0, 0
#endif
            FUN_004e86dd(FUN_0053bfa4(location, mGraphic, 0, mSound, newFrame, isNew));
            if (mSound != NULL)
                mSound->Dereference();
        } else {
            result = kEffectIsOver;
        }
    } else {
        result = kEffectIsOver;
    }
    return result;
}

void EEE3DVirus::FUN_004e868e()
{
    if (mSound != NULL) {
        gSoundManager->Stop(mSound, false);
        FUN_004e86b3();
    }
}

void EEE3DVirus::FUN_004e86b3()
{
    if (mSound != NULL)
        mSound->Dereference();
    mSound = NULL;
}

void EEE3DVirus::FUN_004e86dd(SESMInstanceNode *sound)
{
    if (sound != mSound) {
        FUN_004e86b3();
        mSound = sound;
        if (mSound != NULL)
            mSound->Reference();
    }
}
