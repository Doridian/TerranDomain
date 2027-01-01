#include "EEE3DDamageSmoke.h"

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

EEE3DDamageSmoke::EEE3DDamageSmoke(EEUnit *unit, EEGraphicEffect *effect) : EEE3DSmokeGenerator(unit, effect, kEffectDamageSmoke)
{
}

EEE3DDamageSmoke::EEE3DDamageSmoke() : EEE3DSmokeGenerator(kEffectDamageSmoke)
{
}

EEE3DDamageSmoke::~EEE3DDamageSmoke()
{
}

S32 EEE3DDamageSmoke::Slot4c()
{
    GETransformation transformation(mUnit->GetComplexUnit()->mModel.GetLocation());
    GE3DPoint location;
    S32 result = keseOK;
    EEComplexUnit *unit = mUnit->GetComplexUnit();
    ModelPoints_00570597 *points = mUnit->FUN_006178fb()->FUN_004d291f(unit->GetAnimation(), 0);
    float scale = unit->mModel.GetScale();
    U32 frame = unit->mModel.GetFrame();
    KEPT health = (KEPT)mUnit->GetHitPoints() / mUnit->GetUpgrade()->GetHitPoints();

    mSinceLast += gPhysicsThread->GetTickTime();
    if (unit->GetState() == kStateDead || health >= mEffect->GetField_b0()) {
        result = kEffectIsOver;
    } else {
        U32 every = URound(health / mEffect->GetField_b0() * (U32)(mEffect->mField_88 - mEffect->mField_84) + (U32)mEffect->mField_84);
        float milliseconds = every;

        if (mSinceLast >= milliseconds) {
#ifdef PORT
            if (points != NULL)
#endif
            points->FUN_004daa16(transformation, scale);
            if (points != NULL) {
                for (U32 i = 0; i < points->GetCount(); i++) {
                    points->GetPoint(i)->FUN_004d4ec4(frame, transformation, location);
                    location.SetX(location.GetX() + (0.5f - FUN_004f8c9c()) * mEffect->GetField_ac());
                    location.SetY(location.GetY() + (0.5f - FUN_004f8c9c()) * mEffect->GetField_ac());
                    location.SetZ(location.GetZ() + (0.5f - FUN_004f8c9c()) * mEffect->GetField_ac());
                    result = EEWorld::DAT_00918300.GetEffects()->FUN_004fb842(location, mEffect->GetField_9c(), NULL);
                }
            } else {
                const GEPhysicalModel &model = unit->mModel;

                location.SetX(model.GetLocation().GetX());
                location.SetY(model.GetLocation().GetY());
                location.SetZ(model.GetLocation().GetZ());
                location.SetX(location.GetX() + (0.5f - FUN_004f8c9c()) * mEffect->GetField_ac());
                location.SetY(location.GetY() + (0.5f - FUN_004f8c9c()) * mEffect->GetField_ac());
                location.SetZ(location.GetZ() + (0.5f - FUN_004f8c9c()) * mEffect->GetField_ac());
                result = EEWorld::DAT_00918300.GetEffects()->FUN_004fb842(location, mEffect->GetField_9c(), NULL);
            }
            mSinceLast -= milliseconds;
        }
    }
    return result;
}
