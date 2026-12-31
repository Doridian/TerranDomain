#include "EEROWater.h"

#include "../lle/GERasterizer.h"
#include "Class_0052aa81.h"
#include "EEMap.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#ifdef PORT
#include "../common/Look.h"
#include "EEROUnits.h"
#endif

EEROWater::EEROWater()
{
}

EEROWater::~EEROWater()
{
}

void EEROWater::FUN_00506fb9()
{
    EEWorld::DAT_00918300.GetMap()->GetTerrainMesh().UpdateWaterAnimation();
}

void EEROWater::FUN_005067d4()
{
}

void EEROWater::FUN_00508390()
{
    EEEffect::List::iterator list;
    std::deque<EEEffect *>::iterator effect;
    float alphaTestingRefValue = DAT_00919794->GetAlphaTestingRefValue(DAT_00918ea8.mValues.mScreenID);
    U32 screen = DAT_00918ea8.mValues.mScreenID;

    DAT_00919794->SetAlphaTestingRefValue(0.0f, DAT_00918ea8.mValues.mScreenID);
    DAT_00919794->SetBlending(kBlendSourceAlpha, kBlendInverseSourceAlpha, screen);
    DAT_00919794->SetZBuffer(kZBufferTest, screen);
    DAT_00919794->SetZCompare(2, screen);
    DAT_00919794->SetShadingColorSource(1, screen);
    DAT_00919794->SetCulling(kCullNone);
    FUN_00504881();
    FUN_005047b2();
#ifdef PORT
    if (gLook.mHasWaves && gLook.mSetSky != NULL) {
        float light = DAT_00912540.mSunIntensity * DAT_008a7f68;
        float direction[3] = { DAT_008d2a70.GetX(), DAT_008d2a70.GetY(), DAT_008d2a70.GetZ() };
        float sun[3] = { DAT_00912540.mSunColor.GetRed() * light, DAT_00912540.mSunColor.GetGreen() * light,
                         DAT_00912540.mSunColor.GetBlue() * light };
        float horizon[3] = { DAT_008d2a80.GetRed() * DAT_008a7f68, DAT_008d2a80.GetGreen() * DAT_008a7f68,
                             DAT_008d2a80.GetBlue() * DAT_008a7f68 };
        float top[3] = { gSkyColor.GetRed() * DAT_008a7f68, gSkyColor.GetGreen() * DAT_008a7f68,
                         gSkyColor.GetBlue() * DAT_008a7f68 };

        gLook.mSetSky(direction, sun, horizon, top);
    }
    EEROUnits::UseShadows(true);
#endif
    DAT_00919794->DrawWater(EEWorld::DAT_00918300.GetMap()->GetTerrainMesh(), DAT_00918ea8.mValues.mScreenID, DAT_00918ea8.mValues.mUnknown5b5);
#ifdef PORT
    EEROUnits::UseShadows(false);
#endif
    for (list = DAT_008d2c78[kEffectsWithWater].begin(); list != DAT_008d2c78[kEffectsWithWater].end(); ++list) {
        EEEffect::FUN_004f842f((*list).first);
        for (effect = (*list).second.begin(); effect != (*list).second.end(); ++effect)
            (*effect)->Slot18();
        EEEffect::FUN_004f9716();
        EEEffect::FUN_004f8c2b();
    }
    DAT_00919794->SetAlphaTestingRefValue(alphaTestingRefValue, DAT_00918ea8.mValues.mScreenID);
}

void EEROWater::FUN_0050dc3a()
{
}
