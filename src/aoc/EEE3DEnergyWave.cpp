#include "EEE3DEnergyWave.h"

#include "Calamities.h"

#include "../ee/Class_0052aa81.h"
#include "../ee/EEComplexUnit.h"
#include "../ee/EEGraphicEffect.h"
#include "../ee/EEGraphicObject.h"
#include "../ee/EEPhysics.h"
#include "../ee/EEPlayer.h"
#include "../ee/EERenderObject.h"
#include "../ee/EEWorld.h"
#include "../ee/EmpireEarth.h"
#include "../ee/RTSMap.h"
#include "../lle/FSFile.h"
#include "../lle/GEColor.h"
#include "../lle/UMath.h"

namespace {
// the corners of the picture, in its order (aoc:008bd8c8)
const float kColumns[] = { -1.0f, 1.0f, 1.0f, -1.0f };
const float kRows[] = { 1.0f, 1.0f, -1.0f, -1.0f };
}

EEE3DEnergyWave::EEE3DEnergyWave(EEUnit *unit, EEGraphicEffect *effect)
    : EEEffect3D(unit, effect, kEffectEnergyWave, false), mGraphic(NULL), mAge(0.0f), mGrown(0.0f), mDrawnGrown(0.0f),
      mOpacities()
{
}

EEE3DEnergyWave::EEE3DEnergyWave()
    : EEEffect3D(kEffectEnergyWave), mGraphic(NULL), mAge(0.0f), mGrown(0.0f), mDrawnGrown(0.0f), mOpacities()
{
}

EEE3DEnergyWave::~EEE3DEnergyWave()
{
    if (mGraphic != NULL)
        mGraphic->FUN_004d343b();
}

S32 EEE3DEnergyWave::Slot30()
{
    GETransformation transformation;
    GE3DPoint location(0.0f, 0.0f, 0.0f);

    mUnit->FUN_00616b0c(location);
    transformation.SetPosition(location);
    SetTransformation(transformation);
    mRadius = mEffect->GetField_7c();
    mGraphic = FUN_004f8ca7();
    return mGraphic->FUN_004d29bc();
}

S32 EEE3DEnergyWave::FUN_004f8512(List *lists)
{
    S32 result = EEEffect3D::FUN_004f8512(lists);

    if (result == keseOK) {
        GETerrainMesh &mesh = EEWorld::DAT_00918300.GetMap()->GetTerrainMesh();

        mDrawnGrown = mGrown;
        for (U32 i = 0; i < kCorners; i++) {
            float size = mEffect->GetField_7c() * mDrawnGrown;
            U32 x = UMFloor(mTransformation.GetX() + size * kColumns[i]);
            U32 y = UMFloor(mTransformation.GetY() + size * kRows[i]);

            mOpacities[i] = mesh.GetIsSpaceTile(x, y) ? 0.0f : mEffect->GetField_b4();
        }
        lists[kEffectsWithWater][mEffect->GetTexture(DAT_00918ea8.mValues.mScreenID)].push_back(this);
    }
    return result;
}

S32 EEE3DEnergyWave::Slot18()
{
    EEComplexUnit *unit = mUnit->GetComplexUnit();
    EEPlayer *own = EEWorld::DAT_00918300.GetOwnPlayer();

    if (unit->IsHidden() && unit->GetPlayer() != own && own->mIsEnemy[unit->GetPlayer()->GetPlayerNumber()] != 0)
        return keseOK;

    GE3DPoint location(mTransformation);

    location.SetZ(location.GetZ() + mEffect->GetField_bc());
    AddFading(location, GEColor(1.0f, 1.0f, 1.0f), mEffect->GetField_7c() * mDrawnGrown * 2.0f, mOpacities,
              mEffect->GetField_b8(), mEffect->GetAlphaReference());
    return keseOK;
}

S32 EEE3DEnergyWave::FUN_004f8d38(U32 major, U32 minor, FSFile *file)
{
    S32 result = EEEffect3D::FUN_004f8d38(major, minor, file);

    mGraphic = FUN_004f8ca7();
    if (result == keseOK)
        result = mGraphic->FUN_004d29bc();
    if (result == keseOK)
        result = file->Read(mAge);
    if (result == keseOK)
        result = file->Read(mGrown);
    return result;
}

S32 EEE3DEnergyWave::FUN_004f97bc(U32 major, U32 minor, FSFile *file)
{
    S32 result = EEEffect3D::FUN_004f97bc(major, minor, file);

    if (result == keseOK)
        result = file->Write(mAge);
    if (result == keseOK)
        result = file->Write(mGrown);
    return result;
}

S32 EEE3DEnergyWave::Slot4c()
{
    float passed = gPhysicsThread->GetUnknown8c() * 1000.0f;

    mGrown += passed / mEffect->GetField_ac();
    while (mGrown >= 1.0f)
        mGrown -= 1.0f;
    mAge += passed / mEffect->mField_8c;
    return mAge >= 1.0f ? kEffectIsOver : keseOK;
}
