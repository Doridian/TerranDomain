#include "EEPMMissile.h"

#include "../lle/GE3DPoint.h"
#include "../lle/GEQuaternion.h"
#include "../lle/GETransformation.h"
#include "../lle/GEVector.h"
#include "../lle/UMath.h"
#include "EEComplexUnit.h"
#include "EEUnitClassUpgrade.h"
#include "EEPhysics.h"
#include "UnitFunctions.h"

#define kPi 3.1415927f

static const float kSlowest = 0.25f;                // of its speed, while it turns

void EEPMMissile::FUN_0054d7ae(EEComplexUnit *unit)
{
    unit->SetUnknown118(unit->GetLocation().GetPosition());
    if (unit->mFlightTime > 0)
        FUN_0054e6ce(unit);
    else
        FUN_0054e790(unit);
}

void EEPMMissile::FUN_0054e6ce(EEComplexUnit *unit)
{
    GETransformation location(unit->GetLocation());
    GEVector ahead;
    GEVector offset;
    EEUnitClassUpgrade *upgrade = unit->mUpgrade;
    float time = gPhysicsThread->GetUnknown8c();
    S32 x;
    S32 y;

    float velocity = upgrade->GetAcceleration() * time + unit->GetVelocity();
    if (velocity > upgrade->GetSpeed())
        velocity = upgrade->GetSpeed();
    unit->FUN_0054a55b(velocity);
    ahead.SetY(velocity * time);
    location.Apply(ahead, offset);
    location.Translate(offset);
    FUN_0063854f(location, unit, x, y);
}

void EEPMMissile::FUN_0054e790(EEComplexUnit *unit)
{
    GE3DPoint target;
    GEQuaternion from(unit->GetLocation());
    GEQuaternion to;
    GEQuaternion turned;
    GETransformation newLocation(true);
    GETransformation direction(true);
    GEVector way;
    GEVector ahead(0.0f, 1.0f, 0.0f);
    GEVector offset;
    EEUnitClassUpgrade *upgrade = unit->mUpgrade;
    float time = gPhysicsThread->GetUnknown8c();
    float speed = upgrade->GetSpeed();
    float velocity = unit->GetVelocity();
    float mostTurn = upgrade->GetMaxAngularVelocity() * time;
    EEUnit *targetUnit;
    S32 x;
    S32 y;

    FUN_00633413(unit, targetUnit, target, NULL);
    way.SetX(target.GetX() - unit->GetX());
    way.SetY(target.GetY() - unit->GetY());
    way.SetZ(target.GetZ() - unit->GetLocation().GetZ());
    way.Normalize();
    float yaw = UMArcTan2(-way.GetX(), way.GetY());
    KEPT pitch = UMArcCos(-way.GetZ()) - kUMHalfPi;
    direction.SetOrientationYPR(yaw, pitch, 0.0f);
    direction.SetPosition(0.0f, 0.0f, 0.0f);
    direction.SetElement(3, 0, 0.0f);
    direction.SetElement(3, 1, 0.0f);
    direction.SetElement(3, 2, 0.0f);
    direction.SetElement(3, 3, 1.0f);
    to.ConvertFrom(direction);
    // the part of the way that it may turn now
    KEPT turn = UMAbs(to.GetX() - from.GetX());
    KEPT other = UMAbs(to.GetY() - from.GetY());
    if (other > turn)
        turn = (float)other;
    other = UMAbs(to.GetZ() - from.GetZ());
    if (other > turn)
        turn = (float)other;
    other = UMAbs(to.GetW() - from.GetW());
    if (other > turn)
        turn = (float)other;
    if (turn > mostTurn)
        turn = mostTurn / turn;
    else
        turn = 1.0f;
    from.Slerp(to, turn, turned);
    turned.ConvertTo(newLocation);
    newLocation.SetPosition(unit->GetX(), unit->GetY(), unit->GetLocation().GetZ());
    // the slower the more it has to turn
    newLocation.Apply(ahead, offset);
    KEPT cosine = offset.DotProduct(way);
    if (cosine > 1.0f)
        cosine = 1.0f;
    else if (cosine < -1.0f)
        cosine = -1.0f;
    KEPT part = UMArcCos(cosine) * (float)(1.0f / kPi);
    part = 1.0f - part * part;
    if (part < kSlowest)
        part = kSlowest;
    KEPT newSpeed = part * speed;
    if (velocity < newSpeed) {
        velocity += upgrade->GetAcceleration() * time;
        if (velocity > newSpeed)
            velocity = newSpeed;
    } else {
        velocity -= upgrade->GetAcceleration() * time;
        if (velocity < newSpeed)
            velocity = newSpeed;
    }
    unit->FUN_0054a55b(velocity);
    ahead.SetY(velocity * time);
    newLocation.Apply(ahead, offset);
    newLocation.Translate(offset);
    FUN_0063854f(newLocation, unit, x, y);
}
