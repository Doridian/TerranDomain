#include <math.h>

#include "EEE2DMarchingIcons.h"

#include "../lle/UMath.h"
#include "EEGraphicEffect.h"

EEE2DSquareMarchingIcons::EEE2DSquareMarchingIcons() : EEE2DMarchingIcons(kEffectSquareMarchingIcons)
{
}

EEE2DSquareMarchingIcons::EEE2DSquareMarchingIcons(EEUnit *unit, EEGraphicEffect *effect) : EEE2DMarchingIcons(unit, effect, kEffectSquareMarchingIcons)
{
    KEPT size = effect->GetField_ac();

    SetRadius((KEPT)sqrt(size * size + size * size));
}

EEE2DSquareMarchingIcons::~EEE2DSquareMarchingIcons()
{
}

void EEE2DSquareMarchingIcons::FUN_004e05da(PASSED angle, std::vector<GE3DPoint> &points)
{
    GE3DPoint point;
    float radius = mEffect->GetField_ac();
    S32 sign;
    KEPT share;

    if (angle >= 0.0f)
        sign = 1;
    else
        sign = -1;
    while (sign * angle > kTwoPi)
        angle -= sign * kTwoPi;
    share = (KEPT)fabs(angle) * (float)(1.0f / kTwoPi);
    if (share <= 0.875f && share > 0.125f) {
        if (share <= 0.375f) {
            point.SetY(radius);
            point.SetX(-(((share - 0.125f) * 4.0f - 0.5f) * radius * 2.0f));
        } else if (share <= 0.625f) {
            point.SetX(-radius);
            point.SetY(-(((share - 0.375f) * 4.0f - 0.5f) * radius * 2.0f));
        } else {
            point.SetY(-radius);
            point.SetX(((share - 0.625f) * 4.0f - 0.5f) * radius * 2.0f);
        }
    } else {
        point.SetX(radius);
        share += 0.125f;
        if (share > 1.0f)
            share -= 1.0f;
        point.SetY(((share * 4.0f) - 0.5f) * radius * 2.0f);
    }
    if (FUN_004dcef6(point))
        points.push_back(point);
}

void EEE2DSquareMarchingIcons::Slot54(float angle, std::vector<GE3DPoint> &points)
{
    S32 count = FUN_004dcfe0();

    if (count > 0) {
        float step = kTwoPi / count;

        for (S32 i = 0; i < count; i++)
            FUN_004e05da(i * step + angle, points);
    }
}
