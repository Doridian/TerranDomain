#include "EEE3DDestructionSmoke.h"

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

UString EEE3DDestructionSmoke::DAT_008d23c8("EEE3DDestructionSmoke");

EEE3DDestructionSmoke::EEE3DDestructionSmoke(EEUnit *unit, EEGraphicEffect *effect)
    : EEE3DSmokeGenerator(unit->GetComplexUnit()->mModel.GetLocation().GetPosition(), effect, kEffectDestructionSmoke)
{
    mReach = unit->GetClass()->mField_e8 * 0.5f;
}

S32 EEE3DDestructionSmoke::Slot30()
{
    GE3DLine line;
    GETransformation transformation;
    float reach = mReach;
    GE3DPoint offset;
    GE3DPoint turned;
    float speed = mEffect->GetField_b0();
    S32 result = keseOK;
    U32 count = URound(reach / mEffect->GetField_ac() * mEffect->GetField_90());
    GE3DPoint location(mTransformation.GetX(), mTransformation.GetY(), mTransformation.GetZ());
    float x = location.GetX();
    float y = location.GetY();
    float z = location.GetZ();

    for (; count > 0; count--) {
        float distance = FUN_004f8c9c();

        distance = (1.0f - FUN_004f8c9c() * distance) * reach;
        transformation.SetOrientationYPR(FUN_004f8c9c() * kTwoPi, 0.0f, 0.0f);
        offset.SetX(distance);
        transformation.Apply(offset, turned);

        GE3DPoint start(turned.GetX() + x, turned.GetY() + y, z);
        GEVector direction(turned.GetX() * speed, turned.GetY() * speed, 0.0f);

        line.SetStart(start);
        line.SetDirection(direction);
        result = EEWorld::DAT_00918300.GetEffects()->FUN_004fbb82(line, mEffect->GetField_9c(), NULL);
    }
    return result;
}

S32 EEE3DDestructionSmoke::FUN_004f8d38(U32 major, U32 minor, FSFile *file)
{
    EEE3DSmokeGenerator::FUN_004f8d38(major, minor, file);
    return file->Read(mReach);
}

S32 EEE3DDestructionSmoke::FUN_004f97bc(U32 major, U32 minor, FSFile *file)
{
    EEE3DSmokeGenerator::FUN_004f97bc(major, minor, file);
    return file->Write(mReach);
}
