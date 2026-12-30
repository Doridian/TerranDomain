#include "EEE3DSmokeGenerator.h"

#include "../lle/FSFile.h"
#include "../lle/GEMaterial.h"
#include "../lle/GEModel.h"
#include "../lle/GERasterizer.h"
#include "../lle/GEVertexArray.h"
#include "../lle/SESMInstanceNode.h"
#include "../lle/SESoundManager.h"
#include "../lle/UFloat.h"
#include "../lle/UMath.h"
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

UString EEE3DSmokeGenerator::DAT_008d2548("EEE3DSmokeGeneratorData");

EEE3DSmokeGenerator::EEE3DSmokeGenerator(const GE3DPoint &location, EEGraphicEffect *effect, U32 kind)
    : EEEffect3D(NULL, effect, kind, false)
{
    GETransformation transformation;

    transformation.SetX(location.GetX());
    transformation.SetY(location.GetY());
    transformation.SetZ(location.GetZ());
    SetTransformation(transformation);
    mTime = 0.0f;
    mSinceLast = 0.0f;
}

EEE3DSmokeGenerator::EEE3DSmokeGenerator(EEUnit *unit, EEGraphicEffect *effect, U32 kind)
    : EEEffect3D(unit, effect, kind, false)
{
    mTime = 0.0f;
    mSinceLast = 0.0f;
}

EEE3DSmokeGenerator::EEE3DSmokeGenerator(U32 kind) : EEEffect3D(kind)
{
}

void EEE3DSmokeGenerator::FUN_004efab6(const GE3DPoint &location)
{
    EEWorld::DAT_00918300.GetEffects()->FUN_004fb842(location, mEffect->GetField_9c(), NULL);
}

S32 EEE3DSmokeGenerator::FUN_004f8d38(U32 major, U32 minor, FSFile *file)
{
    EEEffect3D::FUN_004f8d38(major, minor, file);

    S32 result = file->Read(mTime);

    if (result == keseOK)
        result = file->Read(mSinceLast);
    return result;
}

S32 EEE3DSmokeGenerator::FUN_004f97bc(U32 major, U32 minor, FSFile *file)
{
    EEEffect3D::FUN_004f97bc(major, minor, file);

    S32 result = file->Write(mTime);

    if (result == keseOK)
        result = file->Write(mSinceLast);
    return result;
}

S32 EEE3DSmokeGenerator::Slot4c()
{
    GE3DPoint location;
    S32 result = keseOK;
    KEPT tick = gPhysicsThread->GetUnknown8c() * 1000.0f;

    mTime += tick;
    KEPT sinceLast = tick + mSinceLast;
    mSinceLast = sinceLast;
    if (mUnit != NULL) {
        const GEPhysicalModel &model = mUnit->GetComplexUnit()->mModel;

        location.SetX(model.GetLocation().GetX());
        location.SetY(model.GetLocation().GetY());
        location.SetZ(model.GetLocation().GetZ());
        if (mUnit->GetComplexUnit()->GetState() == kStateDead)
            result = kEffectIsOver;
    } else {
        location.SetX(mTransformation.GetX());
        location.SetY(mTransformation.GetY());
        location.SetZ(mTransformation.GetZ());
        if (mTime > mEffect->GetField_8c())
            result = kEffectIsOver;
    }
    if (sinceLast >= mEffect->GetField_84()) {
        location.SetX(location.GetX() + (0.5f - FUN_004f8c9c()) * mEffect->GetField_ac());
        location.SetY(location.GetY() + (0.5f - FUN_004f8c9c()) * mEffect->GetField_ac());
        location.SetZ(location.GetZ() + (0.5f - FUN_004f8c9c()) * mEffect->GetField_ac());
        FUN_004efab6(location);
        mSinceLast -= mEffect->GetField_84();
    }
    return result;
}

EEE3DSmokeGenerator::~EEE3DSmokeGenerator()
{
}
