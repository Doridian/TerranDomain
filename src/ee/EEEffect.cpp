#include "EEEffect.h"

#include "../lle/GERasterizer.h"
#include "EERenderObject.h"
#include "EmpireEarth.h"

void FUN_0050fb71(const GE3DPoint &point, U32 fog, float &left)
{
    GERFogAttributes attributes;
    U32 screen = DAT_00919428;

    if (fog == 1) {
        DAT_00919794->GetFogAttributes(attributes, screen);
        DAT_00919794->SetFog(0, screen);

        const GETransformation &camera = EERenderObject::DAT_008d2768.GetCameraInverse();
        // the way in front of the camera
        float distance = point.GetX() * camera.GetElement(1, 0) + point.GetY() * camera.GetElement(1, 1)
            + point.GetZ() * camera.GetElement(1, 2) + camera.GetElement(1, 3);

        if (distance <= attributes.mStart)
            left = 1.0f;
        else if (distance <= attributes.mEnd)
            left = 1.0f - (distance - attributes.mStart) * attributes.mInverseRange;
        else
            left = 0.0f;
    } else {
        left = 1.0f;
    }
}
