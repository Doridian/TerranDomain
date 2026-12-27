#include "EEE3DMultiEffect.h"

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

EEE3DMultiEffect::EEE3DMultiEffect(const GE3DPoint &location, EEGraphicEffect *effect, U32 kind) : EEEffect3D(NULL, effect, kind, false)
{
    EEWorld::DAT_00918300.GetEffects()->FUN_004fb842(location, mEffect->GetField_9c(), NULL);
    EEWorld::DAT_00918300.GetEffects()->FUN_004fb842(location, mEffect->GetField_a0(), NULL);
}

EEE3DMultiEffect::EEE3DMultiEffect(const GE3DLine &line, EEGraphicEffect *effect, U32 kind) : EEEffect3D(NULL, effect, kind, false)
{
    EEWorld::DAT_00918300.GetEffects()->FUN_004fbb82(line, mEffect->GetField_9c(), NULL);
    EEWorld::DAT_00918300.GetEffects()->FUN_004fbb82(line, mEffect->GetField_a0(), NULL);
}

EEE3DMultiEffect::EEE3DMultiEffect(EEUnit *unit, EEGraphicEffect *effect, U32 kind) : EEEffect3D(NULL, effect, kind, false)
{
    EEWorld::DAT_00918300.GetEffects()->FUN_004fae07(unit, mEffect->GetField_9c(), NULL, 0, 0, 0);
    EEWorld::DAT_00918300.GetEffects()->FUN_004fae07(unit, mEffect->GetField_a0(), NULL, 0, 0, 0);
}

EEE3DMultiEffect::~EEE3DMultiEffect()
{
}
