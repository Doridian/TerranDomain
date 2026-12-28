#include "EEROEffects.h"

#include "../lle/GERasterizer.h"
#include "Class_0052aa81.h"
#include "EmpireEarth.h"

EEROEffects::EEROEffects()
{
}

EEROEffects::~EEROEffects()
{
}

void EEROEffects::FUN_00506fb9()
{
    FUN_005010a9();
}

void EEROEffects::FUN_005067d4()
{
    GERectangle rectangle = DAT_008d2768.GetViewRectangle();

    DAT_00919794->ClearZBuffer(1.0f, rectangle, DAT_00918ea8.mValues.mScreenID);
}

void EEROEffects::FUN_00508390()
{
}

void EEROEffects::FUN_0050dc3a()
{
}
