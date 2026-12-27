#include "EEE2DMarchingIcons.h"

#include "../lle/UMath.h"
#include "EEGraphicEffect.h"

EEE2DCircularMarchingIcons::EEE2DCircularMarchingIcons() : EEE2DMarchingIcons(kEffectSquareMarchingIcons)
{
}

EEE2DCircularMarchingIcons::EEE2DCircularMarchingIcons(EEUnit *unit, EEGraphicEffect *effect) : EEE2DMarchingIcons(unit, effect, kEffectCircularMarchingIcons)
{
    SetRadius(effect->mField_ac);
}

void EEE2DCircularMarchingIcons::FUN_004d83e8(float angle, std::vector<GE3DPoint> &points)
{
    GE3DPoint point;
    float radius = mRadius;

    point.SetX(UMCos(angle) * radius);
    point.SetY(UMSin(angle) * radius);
    if (FUN_004dcef6(point))
        points.push_back(point);
}

void EEE2DCircularMarchingIcons::Slot54(float angle, std::vector<GE3DPoint> &points)
{
    S32 count = FUN_004dcfe0();

    if (count > 0) {
        float step = kTwoPi / count;

        for (S32 i = 0; i < count; i++)
            FUN_004d83e8(i * step + angle, points);
    }
}
