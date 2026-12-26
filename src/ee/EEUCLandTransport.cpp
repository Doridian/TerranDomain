#define U2DPOINT_INLINE

#include "EEUCLandTransport.h"

#include "../lle/UMath.h"
#include "EEAIContinentManager.h"
#include "EEComplexUnit.h"
#include "EEWheel.h"

void EEUCLandTransport::FUN_00608e30(std::vector<EEUnit *> *units, EEUnit *container, U2DPoint<S32> *containerAt,
                                     U2DPoint<S32> *unitsAt)
{
    std::vector<U2DPoint<S32> > tiles;
    U2DPoint<S32> from(container->mTileX, container->mTileY);
    U2DPoint<S32> to;
    U2DPoint<S32> meeting;
    EEUnit *nearest = (*units)[FUN_00608d6b(units, from, &to)];

    // they meet where both get to at the same time
    from.FUN_004ea51e(to, 1.0f, tiles);
    float speed = container->GetClass()->GetSpeed();
    float share = tiles.size() * speed / (nearest->GetClass()->GetSpeed() + speed);
    U32 index = UMFloorUnsigned(share);
    *containerAt = tiles[index];
    meeting = *containerAt;
    FUN_00608e7f(container, nearest, meeting, *containerAt);
    *unitsAt = *containerAt;
}

bool EEUCLandTransport::FUN_00609095(EEUnit *container, EEUnit *unit)
{
    bool result = false;
    S32 x = container->mTileX;

    if (x != kOffTheMap && unit->mTileX != kOffTheMap) {
        S32 y = container->mTileY;
        if (DAT_00917bc8.IsSameArea(x, y, unit->mTileX, unit->mTileY) && EEUCTransport::FUN_00609095(container, unit))
            result = true;
        else
            result = false;
    }
    return result;
}

bool EEUCLandTransport::FUN_0060a15b(EEUnit *container, U32 x, U32 y)
{
    return DAT_00917bc8.IsSameArea(x, y, container->GetTileX(), container->GetTileY())
        && EEUCTransport::FUN_0060a15b(container, x, y);
}

void EEUCLandTransport::FUN_006058a0(EEUnit *unit)
{
    std::vector<EEComplexUnit *> passengers;
    EEComplexUnit *container = unit->mComplexUnit;
    U32 count = container->FUN_0042e347();
    EEComplexUnit *passenger;

    for (U32 i = 0; i < count; i++) {
        passenger = container->GetPassenger(i);
        if (passenger != NULL)
            passengers.push_back(passenger);
    }
    U32 found = passengers.size();
    for (U32 j = 0; j < found; j++)
        container->FUN_005eeeb8(passengers[j]);
}

void EEUCLandTransport::FUN_0060a2ed(EEComplexUnit *container, S32 x, S32 y)
{
    EEUCTransport::FUN_0060a2ed(container, x, y);
}

void EEUCLandTransport::FUN_00604e69(EEComplexUnit *unit)
{
    EEUCTransport::FUN_00604e69(unit);
    unit->FUN_006054ad();
}

bool EEUCLandTransport::FUN_00601e40(EEUnit *container, EEUnit *unit)
{
    return true;
}

bool EEUCLandTransport::FUN_0060a00f(EEComplexUnit *unit, EEComplexUnit *container, GE3DPoint &middle,
                                     GE3DPoint &location)
{
    return EEUCTransport::FUN_0060a00f(unit, container, middle, location);
}
