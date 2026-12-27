// The events that turn the camera with the mouse. The original has them in "UI Events\", but the file's name isn't
// known.
#include "../lle/GETransformation.h"
#include "../lle/ISEntity.h"
#include "../lle/ISMouse.h"
#include "../lle/InputSystem.h"
#include "EEMouse.h"
#include "EEUIEMainGameEvents.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

const float kRadiansPerCount = 0.008726646f;    // half a degree (our name)

// Both turn it only in the scenario editor's way of looking (our name)
static inline bool CanTurn() { return EEWorld::DAT_00918300.mCamera.mMode == 2 && DAT_0091986c; }

S32 EEUIEDisableMouseMove::ProcessEvent(UIForm *, UIEntity *)
{
    if (EEWorld::DAT_00918300.mCamera.mMode == 2)
        gMouse->mUnknowna4 = true;
    return 0;
}

S32 EEUIEEnableMouseMove::ProcessEvent(UIForm *, UIEntity *)
{
    if (EEWorld::DAT_00918300.mCamera.mMode == 2)
        gMouse->mUnknowna4 = false;
    return 0;
}

S32 EEUIERevolveCamera::ProcessEvent(UIForm *, UIEntity *)
{
    GETransformation unused;
    ISEntity *x;
    ISEntity *y;

    gISMouse->GetEntity(0, x);
    gISMouse->GetEntity(1, y);

    float yaw = -x->GetValue() * kRadiansPerCount;
    float pitch = -y->GetValue() * kRadiansPerCount;

    if (CanTurn())
        EEWorld::DAT_00918300.mCamera.FUN_0051db63(GE3DPoint(yaw, pitch, 0.0f));
    return 0;
}

S32 EEUIERotateCamera::ProcessEvent(UIForm *, UIEntity *)
{
    GETransformation unused;
    ISEntity *x;
    ISEntity *y;

    gISMouse->GetEntity(0, x);
    gISMouse->GetEntity(1, y);

    float yaw = x->GetValue() * kRadiansPerCount;
    float pitch = y->GetValue() * kRadiansPerCount;

    if (EEWorld::DAT_00918300.mCamera.mZoom == 0.0f) {
        yaw = -yaw;
        pitch = -pitch;
    }
    if (CanTurn())
        EEWorld::DAT_00918300.mCamera.FUN_0051dcbe(GE3DPoint(yaw, pitch, 0.0f));
    return 0;
}
