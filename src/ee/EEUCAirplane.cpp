#define U2DPOINT_INLINE     // the inline constructor of U2DPoint
#include "EEUCAirplane.h"
#ifdef PORT
#include "EEAIContinentManager.h"
#endif

#include "../lle/GETransformation.h"
#include "../lle/SESoundManager.h"
#include "../lle/U2DPoint.h"
#include "../lle/UMath.h"
#include "EEAirTrafficControl.h"
#include "EEComplexUnit.h"
#include "EEGoalQueueContainer.h"
#include "EEGraphicObject.h"
#include "EEMap.h"
#include "EEOrbital.h"
#include "EEPhysics.h"
#include "EEPMAirplane.h"
#include "EEPlayer.h"
#include "EESoundObject.h"
#include "EEUGAttackGround.h"
#include "EEUGAttackUnit.h"
#include "EEUGExplore.h"
#include "EEUGLocation.h"
#include "EEUGPatrol.h"
#include "EEUnitBehavior.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "ModelPoints.h"
#include "RTSTile.h"
#include "UnitAIWords.h"
#include "UnitFunctions.h"
#ifdef PORT
#include "../aoc/Paratroopers.h"
#include "../aoc/Powers.h"
#include "../common/Edition.h"
#include "Class_0052aa81.h"
#include "EEGraphicEffect.h"
#include "UnitClassRows.h"
#endif

#include <math.h>

extern const float kNoFacing;               // for mUnknown214
const float kHighest = 12.0f;
const float kTurnMargin = 2.0f;             // how much wider than its turn what it looks at is
const float kSoundSlowness = 0.05f;         // one over the speed of sound, in tiles a second
const float kSoundSlownessSquared = 0.0025f;
#define kTurn 0.52359879f     // 30 degrees
#define kLanes 1.5f           // of the radius it turns with
#define kNear 2.5f
#define kRunway 7.0f          // from the middle of an airport to where it comes down
#define kOnRunway 0.1f

// Whether a number is about nothing (our name)
#define IS_NOTHING(number) ((number) >= kLeast && (number) <= kMost)
const float kLeast = -0.0001f;
const float kMost = 0.0001f;

// It turns to where it goes after takeoff, straight up from where it is
bool EEUCAirplane::FUN_005fa38d(EEComplexUnit *unit)
{
    GE3DPoint to(0.0f, 0.0f, 0.0f);
    GEOrientation orientation(0.0f, 0.0f, 0.0f);
    GETransformation location(unit->mModel.GetLocation());

    if (unit != NULL && unit->GetPlayer()->GetAirTrafficControl(unit->mClass->GetField_344()) != NULL) {
        unit->FUN_005e9770();
        location.Apply(GE3DPoint(0.0f, 3.0f, 0.0f), to);
        FUN_0061d72c(unit, to.GetX(), to.GetY(), unit->GetTile()->GetHeight(), true);
        location.Apply(GE3DPoint(0.0f, 7.0f, 0.0f), to);
        KEPT height = GetField_1d4() * 0.75f;
        if (unit->GetTile()->GetHeight() > height)
            height += unit->GetTile()->GetHeight();
        FUN_0061d72c(unit, to.GetX(), to.GetY(), height, true);
        to.SetZ(height);
        location.ConvertToOrientation(orientation);
        unit->SetUnknown188(orientation);
        FUN_005fb8e7(to, unit);
    }
    return true;
}

// The waypoints from the carrier's deck
void EEUCAirplane::FUN_005fb29a(EEComplexUnit *unit)
{
    GE3DPoint place(0.0f, 0.0f, 0.0f);
    EEComplexUnit *carrier = unit->mUnknown1d4;
    EEUnitClassUpgrade *upgrade = carrier->mUpgrade;
    EEGraphicObject *model = carrier->FUN_006178fb();
    ModelPoints_00570597 *mounts = model->mWeaponMounts[carrier->mAnimation];
    float x = carrier->mModel.GetLocation().GetX();
    float y = carrier->mModel.GetLocation().GetY();
    float scale = upgrade->mField_e8;
    GETransformation deck(true);

    UMCeil(unit->mUpgrade->GetSpeed() / unit->mUpgrade->GetMaxAngularVelocity());
    unit->FUN_005e9770();
    if (mounts != NULL && mounts->GetCount() != 0) {
        deck = carrier->mModel.GetLocation();
        mounts->FUN_004daa16(deck, scale);
        mounts->GetPoint(2)->FUN_004d4ec4(unit->mModel.GetFrame(), deck, place);
    } else {
        place.SetX(x);
        place.SetY(y);
        place.SetZ(1.0f);
    }
    FUN_0061d72c(unit, place.GetX(), place.GetY(), place.GetZ(), true);
}

// How high it flies on its way to a place: over all that's between, or where
// it turns
KEPT EEUCAirplane::FUN_00605655(EEComplexUnit *unit, GE3DPoint &point)
{
    GE3DPoint from(0.0f, 0.0f, 0.0f);
    GEVector side(0.0f, 0.0f, 0.0f);
    GEVector turned(0.0f, 0.0f, 0.0f);
    std::vector<U2DPoint<S32> > tiles;
    std::vector<U2DPoint<S32> >::iterator i;
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    EEUnitClassUpgrade *upgrade = unit->mUpgrade;
    float height;
    float above;
    float radius;

    unit->mModel.GetLocation().GetPosition(from);
    height = point.GetZ();
    RTSTile *tile = EEWorld::DAT_00918300.GetMap()->FUN_004039ac(UMFloor(point.GetX()), UMFloor(point.GetY()));
    if (tile != NULL && tile->GetHeight() >= 0.0f)
        above = height - tile->GetHeight();
    else
        above = height;
    U32 order = unit->mCurrentPhysicsOrder;
    if (order != 0 && order != 1)
        FUN_0063379d(UMFloor(from.GetX()), UMFloor(from.GetY()), UMFloor(point.GetX()), UMFloor(point.GetY()), tiles,
                     true, false);
    else {
        radius = upgrade->GetSpeed() / upgrade->GetMaxAngularVelocity();
        if (order != 0)
            side.SetX(-radius);
        else
            side.SetX(radius);
        unit->mModel.GetLocation().Apply(side, turned);
        from += turned;
        FUN_00635288(from, radius + kTurnMargin, tiles);
    }
    for (i = tiles.begin(); i != tiles.end(); ++i) {
        U32 x = i->GetX();
        U32 y = i->GetY();
        if (map->GetTile(x, y) != NULL) {
            GETerrainMesh &mesh = map->GetTerrainMesh();
            KEPT ground;
            ground = mesh.GetZ(x, y) + above;
            if (ground > height)
                height = ground;
            ground = mesh.GetZ(x + 1, y) + above;
            if (ground > height)
                height = ground;
            ground = mesh.GetZ(x, y + 1) + above;
            if (ground > height)
                height = ground;
            ground = mesh.GetZ(x + 1, y + 1) + above;
            if (ground > height)
                height = ground;
        }
    }
    if (height > kHighest)
        height = kHighest;
    return height;
}

// Higher as it comes and lower as it goes
void EEUCAirplane::FUN_0061e737(EEUnit *unit, EESoundObject *sound, float *volume, float *pan, float *pitch)
{
    GE3DPoint here(0.0f, 0.0f, 0.0f);
    GE3DPoint ears(EEWorld::DAT_00918300.mUnknown1c.GetPosition());
    EEComplexUnit *complexUnit = unit->mComplexUnit;
    float velocity = complexUnit->mVelocity;
    GEVector forward(0.0f, velocity, 0.0f);
    GEVector way(0.0f, 0.0f, 0.0f);
    GEVector toEars(0.0f, 0.0f, 0.0f);

    EEUnitClass::FUN_0061e737(unit, sound, volume, pan, pitch);
    if (*volume > 0.0f && velocity > 0.0f) {
        here.SetX(complexUnit->GetX());
        here.SetY(complexUnit->GetY());
        here.SetZ(complexUnit->mModel.GetLocation().GetZ());
        toEars.SetX(ears.GetX() - here.GetX());
        toEars.SetY(ears.GetY() - here.GetY());
        toEars.SetZ(ears.GetZ() - here.GetZ());
        if (IS_NOTHING(toEars.GetX()) && IS_NOTHING(toEars.GetY()) && IS_NOTHING(toEars.GetZ())) {
            toEars.SetX(0.0f);
            toEars.SetY(0.0f);
            toEars.SetZ(0.0f);
        } else
            toEars.Normalize();
        complexUnit->mModel.GetLocation().Apply(forward, way);
        here += way;
        if (IS_NOTHING(way.GetX()) && IS_NOTHING(way.GetY()) && IS_NOTHING(way.GetZ())) {
            way.SetX(0.0f);
            way.SetY(0.0f);
            way.SetZ(0.0f);
        } else
            way.Normalize();
        float along = toEars.DotProduct(way);
        float speed = forward.GetY() * kSoundSlowness;
        *pitch = (KEPT)sqrt(1.0f - forward.GetY() * forward.GetY() * kSoundSlownessSquared)
            / (1.0f - (speed + along) / (1.0f - speed * along) * speed);
    }
}

// The waypoints from a place to where its order leads it
void EEUCAirplane::FUN_005fb8e7(const GE3DPoint &from, EEComplexUnit *unit)
{
    GE3DPoint place(0.0f, 0.0f, 0.0f);
    EEUnitGoal *goal = unit->mCurrentGoal;
    EEUGLocation *location = dynamic_cast<EEUGLocation *>(goal);
    EEUGAttackUnit *attack = dynamic_cast<EEUGAttackUnit *>(goal);
    EEUGExplore *explore = dynamic_cast<EEUGExplore *>(goal);
    EEUGPatrol *patrol = dynamic_cast<EEUGPatrol *>(goal);
    EEUnit *target;
    EEUGAttackGround *attackGround = dynamic_cast<EEUGAttackGround *>(goal);

    if (location != NULL) {
        place.SetX(location->mLocation.GetX());
        place.SetY(location->mLocation.GetY());
    } else if (patrol != NULL) {
        place.SetX(patrol->mCurrentPatrolPoint->GetTileX() + 0.5f);
        place.SetY(patrol->mCurrentPatrolPoint->GetTileY() + 0.5f);
    } else if (explore != NULL) {
        explore->FUN_0060f318(place);
        if (place.GetX() <= 0.5f && place.GetY() <= 0.5f) {
            unit->FUN_005efcf0(kStateFindUnexploredArea);
            explore->FUN_0060ab08(unit);
            explore->FUN_0060f318(place);
            if (!IsCarrierKind(unit->mClass->mField_344))
                unit->FUN_005efcf0(kStateTakeoff);
            else
                unit->FUN_005efcf0(kStateContinueToTaxi);
        }
    } else if (attackGround != NULL) {
        place.SetX(attackGround->mLocation.GetX());
        place.SetY(attackGround->mLocation.GetY());
#ifdef PORT
    } else if (attack == NULL || attack->mTargetUnit == NULL) {
        place.SetX(from.GetX());
        place.SetY(from.GetY());
#endif
    } else {
        target = attack->mTargetUnit;
        EEComplexUnit *targetComplex = target->mComplexUnit;
        if (unit->mClass->mField_dc != NULL)
            FUN_00633413(unit, target, place, NULL);
        else if (targetComplex != NULL) {
            place.SetX(targetComplex->GetX());
            place.SetY(targetComplex->GetY());
        } else {
            place.SetX(target->mTileX + target->mClass->mField_194 * 0.5f);
            place.SetY(target->GetTileY() + target->mClass->GetField_194() * 0.5f);
        }
    }
    place.SetZ(mField_1d4);
    FUN_00621277(unit, from, place, true);
}

// The ground under a point, the sea if that's higher
void EEUCAirplane::FUN_005fbac2(const GE3DPoint &point, float &ground)
{
    S32 x;
    S32 y;
    RTSTile *tile = EEWorld::DAT_00918300.GetMap()->GetTile(UMFloor(point.GetX()), UMFloor(point.GetY()));

    if (tile == NULL)
        tile = EEWorld::DAT_00918300.GetMap()->FUN_005185ca(point, x, y);
    ground = tile->mHeight;
    if (ground < 0.0f)
        ground = 0.0f;
}

// Its next waypoint and how much higher that is: 0, or 7 without one
S32 EEUCAirplane::FUN_005fbb59(EEComplexUnit *unit, GE3DPoint &waypoint, float &rise)
{
    GE3DPoint here(0.0f, 0.0f, 0.0f);

    unit->FUN_00616b0c(here);
    S32 result = unit->FUN_005ec69d(waypoint);
    if (result == 0)
        rise = waypoint.GetZ() - here.GetZ();
    return result;
}

#ifdef PORT
// Which way a plane can circle and stay over its planet, if only one will do
static bool FindSideOverPlanet(EEComplexUnit *unit, S32 *side)
{
    const GETransformation &at = unit->mModel.GetLocation();
    GEVector ahead(0.0f, 1.0f, 0.0f);
    GEVector way;
    at.Apply(ahead, way);
    float length = UMFastMath::Sqrt(way.GetX() * way.GetX() + way.GetY() * way.GetY());
    if (length == 0.0f || unit->mUpgrade->GetMaxAngularVelocity() == 0.0f)
        return false;
    float radius = unit->mUpgrade->GetSpeed() / unit->mUpgrade->GetMaxAngularVelocity();
    for (S32 i = 2; i > 0; i--) {                       // all of the circle, or half
        float x = way.GetX() / length * radius * i;
        float y = way.GetY() / length * radius * i;
        bool right = DAT_00917bc8.FUN_004256be(unit, UMFloor(at.GetX() + y), UMFloor(at.GetY() - x));
        bool left = DAT_00917bc8.FUN_004256be(unit, UMFloor(at.GetX() - y), UMFloor(at.GetY() + x));
        if (right != left) {
            *side = right ? 0 : 1;
            return true;
        }
    }
    return false;
}
#endif

void EEUCAirplane::FUN_0061ad41(EEComplexUnit *unit)
{
    GE3DPoint location(0.0f, 0.0f, 0.0f);
    GE3DPoint from(unit->GetX(), unit->GetY(), unit->mModel.GetLocation().GetZ());
    GEOrientation velocity(0.0f, 0.0f, 0.0f);
    S32 kind = unit->mClass->mField_344;
    EEAirTrafficControl *control = unit->GetPlayer()->GetAirTrafficControl(kind);
    EEUnitGoal *goal = unit->mCurrentGoal;
    EEUnit *target;
    EEComplexUnit *airport;
    float volume;
    float pan;
    float pitch;

#ifdef PORT
    S32 side;
    if (IsConquest() && (unit->GetState() == kStateFly || unit->GetState() == kStateContinueToFly)
        && !unit->mWaypoints.empty() && (!IsParatrooperPlane(unit->mClass) || unit->FUN_0042e347() > 0))
        DAT_00917bc8.KeepOnPlanet(unit, unit->mWaypoints.front().mLocation);
#endif
    switch (unit->GetState()) {
#ifdef PORT
    case kStateSendParatrooperPlaneOffMap:
        LeaveMap(unit);
        break;
#endif
    case kStateBrake:
#ifdef PORT
        if (IsCarrierKind(kind) && unit->mUnknown1d4 == NULL) {
            unit->FUN_005efcf0(kStateRequestLanding);
            FUN_0061ad41(unit);
            break;
        }
#endif
        if (IsCarrierKind(kind))
            FUN_005fcaa8(unit, false);
        // fall through
    case kStateTaxi:
    case kStateClimb:
    case kStateFly:
    case kStateDescend:
        unit->SetPhysicsAction(0);
        unit->SetPhysicsOrder(5);
        unit->SetUnknown33f(false);
        unit->SetUnknown220(0.0f);
        break;
    case kStateCircle:
        unit->SetPhysicsAction(0);
        unit->SetUnknown33f(false);
        unit->SetUnknown220(0.0f);
        if (goal != NULL && goal->mKind != kGoalExplore)
            unit->FUN_005eae25(0);
#ifdef PORT
        if (IsConquest() && FindSideOverPlanet(unit, &side))
            unit->SetPhysicsOrder(side);
        else
#endif
        if (gPhysicsThread->FUN_004446a5() < 0.5f)
            unit->SetPhysicsOrder(0);
        else
            unit->SetPhysicsOrder(1);
        unit->SetCruiseAltitude(FUN_00605655(unit, from));
        unit->FUN_005e7c38();
        break;
    case kStateBoardTransport:
        unit->SetPhysicsAction(6);
        airport = unit->mUnknown1d4;
        if (airport != NULL) {
            control->FUN_00543b07(airport, unit);
            airport->FUN_005e8715(unit, true);
            unit->FUN_005f0755(NULL);
            unit->SetUnknown335(true);
            unit->SetCruiseAltitude(0.0f);
        }
        break;
    case kStateCircleAirtrafficController:
        unit->SetPhysicsAction(0);
        unit->SetPhysicsOrder(0);
        unit->SetUnknown33f(false);
        unit->SetUnknown220(0.0f);
        break;
    case kStateContinueToTaxi:
        if (IsCarrierKind(kind) && unit->mClearanceGranted == true) {
            FUN_005fcec6(unit);
            unit->SetPhysicsAction(0);
            unit->SetPhysicsOrder(5);
            unit->SetUnknown33f(false);
            unit->SetUnknown220(0.0f);
            break;
        }
        // fall through
    case kStateContinueToClimb:
    case kStateContinueToFly:
    case kStateContinueToDescend:
    case kStateContinueToBrake:
    case kStateContinueToWaitForLandingClearance:
        unit->SetPhysicsOrder(5);
        unit->FUN_005edcf4();
        break;
    case kStateEmergencyTakeoff:
        unit->SetPhysicsAction(0);
        airport = control->FUN_00543f92(unit);
        if ((S32)unit->mWaypoints.size() > 3 && airport != NULL) {
            unit->FUN_005f0755(airport);
            unit->FUN_005efcf0(kStateRequestLanding);
            FUN_0061ad41(unit);
        } else
            unit->FUN_00616c31(true, false, false);
        break;
    case kStateHoldingPattern:
        unit->SetPhysicsAction(0);
        if (unit->mUnknown1d4 == NULL) {
            if (control->FUN_005fe9c0() > 0)
                unit->FUN_005f0755(control->FUN_005fe9ae(0));
            else
                unit->FUN_00616c31(true, false, false);
            if (unit->mUnknown1d4 == NULL)
                break;
        }
        unit->FUN_005e9770();
        location.SetX(unit->mUnknown1d4->GetTileX() + 1.5f);
        location.SetY(unit->mUnknown1d4->GetTileY() + 1.5f);
        location.SetZ(mField_1d4);
        FUN_00621277(unit, from, location, true);
        if (gPhysicsThread->mRandom.Generate() < 0.5f)
            unit->SetPhysicsOrder(0);
        else
            unit->SetPhysicsOrder(1);
        unit->SetUnknown335(false);
        if (unit->FUN_005ec69d(from) == 0)
            unit->SetCruiseAltitude(FUN_00605655(unit, from));
        break;
    case kStateLand:
    case kStateRecalculateLanding:
#ifdef PORT
        if (unit->mUnknown1d4 == NULL) {        // the airport has fallen: another, if there is one
            unit->FUN_005efcf0(kStateRequestLanding);
            FUN_0061ad41(unit);
            break;
        }
#endif
        if (IsAirportKind(kind)) {
            switch (unit->mUnknown1d4->mUnknown26c) {
            case 0:
                FUN_005fd69d(unit);
                break;
            case 1:
                FUN_005fd966(unit);
                break;
            case 2:
                FUN_005fd3d6(unit);
                break;
            default:
                FUN_005fdc2e(unit);
                break;
            }
        } else
            FUN_005fcaa8(unit, unit->GetState() == kStateLand);
        unit->SetPhysicsAction(0);
        unit->SetPhysicsOrder(5);
        unit->FUN_005efd6d(13, -1, false);
        if (unit->FUN_005ec69d(from) == 0)
            unit->SetCruiseAltitude(FUN_00605655(unit, from));
        break;
    case kStateSearchForSecondaryTarget: {
        unit->SetPhysicsAction(6);
        EEUGAttackUnit *attack = dynamic_cast<EEUGAttackUnit *>(goal);
        if (attack != NULL) {
            S32 x;
            S32 y;
            target = attack->mTargetUnit;
            if (target != NULL) {
                if (target->mTileX != kOffTheMap) {
                    x = target->mTileX;
                    y = target->mTileY;
                } else {
                    x = unit->mTileX;
                    y = unit->mTileY;
                }
                target = FUN_0062ebee(unit, x, y, 3.0f);
                if (target != NULL && unit->mBehavior->mField_6e) {
                    attack->FUN_0060b544(target);
                    break;
                }
                if (attack->mTargetUnit->mTileX != kOffTheMap) {
                    EEUGLocation *next =
                        new EEUGLocation(attack->mTargetUnit->GetTileX() + 0.5f, attack->mTargetUnit->GetTileY() + 0.5f,
                                         GetField_1d4(), attack->GetUnknown1c(), true, false, 0.0f, false, false);
                    unit->FUN_005f05bd(next, false, 0);
                    unit->FUN_005efcf0(next->FUN_004c2099());
                    FUN_0061ad41(unit);
                    break;
                }
            }
            unit->FUN_005eae25(0);
        }
        break;
    }
    case kStateTakeoff:
        unit->SetPhysicsOrder(5);
        if (unit->mUnknown1d4 == NULL) {
            if (control->FUN_005fe9c0() > 0) {
                if (unit->mUnknown1d8 != NULL) {
                    for (U32 i = 0; i < control->FUN_005fe9c0(); i++) {
                        if (unit->mUnknown1d8 == control->mAirports[i].mAirport)
                            unit->FUN_005f0755(control->mAirports[i].mAirport);
                    }
                } else
                    unit->FUN_005f0755(control->mAirports[0].mAirport);
                FUN_005fa38d(unit);
            } else
                unit->FUN_00616c31(true, false, false);
        } else if (IsAirportKind(unit->mClass->mField_344)) {
            switch (unit->mUnknown1d4->mUnknown26c) {
            case 0:
                FUN_005fdfb4(unit);
                break;
            case 1:
                FUN_005fe072(unit);
                break;
            case 2:
                FUN_005fdef6(unit);
                break;
            default:
                FUN_005fe130(unit);
                break;
            }
        } else
            FUN_005fcec6(unit);
        if (unit->mUnknown1d4 != NULL) {
            unit->SetFlightTime(unit->mUpgrade->mFlightTime);
#ifdef PORT
            if (!IsParatrooperPlane(this))
#endif
            unit->SetAmmunition(mAmmunition);
            unit->FUN_005efd6d(13, -1, false);
            if (unit->FUN_005ec69d(from) == 0)
                unit->SetCruiseAltitude(FUN_00605655(unit, from));
        }
        break;
    case kStateRequestLanding: {
        S32 result = unit->mUnknown1d4 != NULL ? control->FUN_005428fb(unit->mUnknown1d4, unit, 1) : 9;
        if (result != 0) {
            airport = control->FUN_00543f92(unit);
            if (airport != NULL) {
                unit->FUN_005f0755(airport);
                unit->FUN_005efcf0(kStateRequestLanding);
                FUN_0061ad41(unit);
            } else
                unit->FUN_00616c31(true, false, false);
        }
        unit->FUN_005e7c38();
        break;
    }
    case kStateWaitForLandingClearance:
        unit->SetPhysicsAction(0);
        unit->SetUnknown33f(false);
        unit->SetUnknown220(0.0f);
        break;
    case kStateAttackEnemyUnit:
        if (mField_dc != NULL && mField_dc->mClassType == kClassBomb) {
            unit->SetUnknown335(false);
            if (goal != NULL && goal->mKind != kGoalAttackGround) {
                FUN_00633413(unit, target, location, NULL);
                unit->FUN_005f05bd(new EEUGAttackGround(location, goal->GetUnknown1c()), false, 0);
            }
        }
        // fall through
    case kStateFaceEnemyUnit:
        unit->SetPhysicsOrder(5);
        EEUnitClass::FUN_0061ad41(unit);
        break;
    case kStateRunFromAttacker:
        if (mField_dc != NULL && mField_dc->mClassType == kClassBomb && !unit->mUnknown335 && unit->mFlightTime != 0)
            unit->mUnknown335 = true;
        EEUnitClass::FUN_0061ad41(unit);
        break;
    case kStateInitialAttackState:
        if (GetField_1d4() > unit->GetCruiseAltitude())
            unit->SetCruiseAltitude(mField_1d4);
        EEUnitClass::FUN_0061ad41(unit);
        break;
    case kStateCheckRange:
        if (unit->mUnknown214 == kNoFacing) {
            unit->FUN_005fe8e6(from);
            unit->SetUnknown214(0.0f);
        }
        break;
    case kStateShouldIFollowEnemyUnit:
        if (unit->mUnknown214 == kNoFacing) {
            unit->FUN_005fe8e6(from);
            unit->SetUnknown214(0.0f);
        }
        break;
    case kStatePrepareToMove:
        unit->SetPhysicsAction(0);
        unit->SetPhysicsOrder(5);
        unit->FUN_005e9770();
        if (unit->mUnknown214 == kNoFacing) {
            unit->FUN_005fe8e6(from);
            unit->SetUnknown214(0.0f);
        }
        if (goal->mKind == kGoalAttackUnit) {
            FUN_00633413(unit, target, location, NULL);
#ifdef PORT
            if (target != NULL)
#endif
            if (target->GetComplexUnit() != NULL && !IS_NOTHING(target->GetComplexUnit()->mVelocity)
                && FUN_00633541(unit, target) > unit->mUpgrade->GetRange() * unit->mUpgrade->GetRange())
                goal->FUN_006283f8(unit, location);
        } else {
            goal->FUN_006283f8(unit, location);
            if (goal->mKind == kGoalExplore)
                location.SetZ(mField_1d4);
        }
        FUN_00621277(unit, from, location, true);
        unit->FUN_005efd6d(13, -1, false);
        if (unit->FUN_005ec69d(from) == 0)
            unit->SetCruiseAltitude(FUN_00605655(unit, from));
        break;
    case kStateDying: {
        EESoundObject *sound = unit->mUpgrade->mField_164;
        if (sound != NULL) {
            FUN_0061e737(unit, sound, &volume, &pan, &pitch);
            gSoundManager->Play(sound->GetSound(), volume, pan, pitch, sound->IsLooping(), NULL);
        }
        unit->SetPhysicsAction(2);
        unit->FUN_005efd6d(4, -1, false);
        unit->FUN_005e9770();
        EEPhysicsModel *physics = mPhysicsModel;
        EEPMAirplane *model = dynamic_cast<EEPMAirplane *>(physics);
        const GEOrientation &angular = unit->mAngularVelocity;
        unit->SetUnknown220(model->FUN_0055108f(unit, angular.GetYaw()));
        velocity.SetYaw(angular.GetYaw());
        velocity.SetPitch(angular.GetPitch());
        velocity.SetRoll(velocity.GetYaw());
        unit->SetAngularVelocity(velocity);
        break;
    }
    case kStateResourcesRotting:
        EEUnitClass::FUN_0061ad41(unit);
        break;
    default:
        EEUnitClass::FUN_0061ad41(unit);
        break;
    }
}

void EEUCAirplane::FUN_0062113b(EEComplexUnit *unit)
{
    EEUnitClass::FUN_0062113b(unit);
    unit->GetPlayer()->GetAirTrafficControl(unit->mClass->GetField_344())->mUnknown1c += unit->mClass->mField_1ac;
    unit->SetCruiseAltitude(0.0f);
}

// Whether a bomb that it drops now hits its target
bool EEUCAirplane::FUN_005fc749(EEComplexUnit *unit)
{
    GETransformation location(unit->mModel.GetLocation());
    EEUnitClassUpgrade *upgrade = unit->mUpgrade;
    GE3DPoint muzzle(0.0f, 0.0f, 0.0f);
    GE3DPoint targetAt(0.0f, 0.0f, 0.0f);
    GE3DPoint start(0.0f, 0.0f, 0.0f);
    GEVector forward(0.0f, 0.0f, 0.0f);
    GEVector way(0.0f, 0.0f, 0.0f);
    EEGraphicObject *model = unit->FUN_006178fb();
    ModelPoints_00570597 *mounts = model->mWeaponMounts[unit->mAnimation];
    EEUnitGoal *current = unit->mCurrentGoal;
    EEUGAttackUnit *goal = dynamic_cast<EEUGAttackUnit *>(current);
    float gravity = mField_dc->mAcceleration;
    float speed = upgrade->mUnknownc0;
    EEUnit *target;

    if (goal != NULL) {
        if (mounts != NULL && mounts->GetCount() != 0)
            mounts->GetPoint(unit->mUnknown2e8)->FUN_004d4d8e(unit->mModel.GetFrame(), muzzle);
        else {
            muzzle.SetX(0.0f);
            muzzle.SetY(0.0f);
            muzzle.SetZ(0.5f);
        }
        muzzle.SetX(upgrade->GetField_e8() * muzzle.GetX());
        muzzle.SetY(upgrade->GetField_e8() * muzzle.GetY());
        muzzle.SetZ(upgrade->GetField_e8() * muzzle.GetZ());
        location.Apply(muzzle, start);
        location.SetX(start.GetX());
        location.SetY(start.GetY());
        location.SetZ(start.GetZ());
        FUN_00633413(unit, target, targetAt, NULL);
        float reach = unit->GetUpgrade()->GetAreaEffect();
        if (target != NULL && target->mComplexUnit != NULL && !IS_NOTHING(target->mComplexUnit->mVelocity)
            && reach > 0.5f) {
            if (unit->mAmmunition == 1)
                reach *= 0.5f;
            else if (reach == 0.0f)
                reach = 0.25f;
        } else if (unit->mAmmunition == 1 || reach == 0.0f)
            reach = 0.25f;
        forward.SetY(1.0f);
        location.Apply(forward, way);
        if (way.GetZ() > 0.0f)
            way.SetZ(0.0f);
        float half = gravity * 0.5f;
        KEPT fall = -(way.GetZ() * speed);
        KEPT square = fall * fall - (targetAt.GetZ() - start.GetZ()) * half * 4.0f;
        if (square >= 0.0f) {
            float root = (KEPT)sqrt(square);
            half += half;
            KEPT first = (root - (float)fall) / half;
            float second = (-(float)fall - root) / half;
            float time = first > second ? first : second;
            float yaw = UMArcTan2(-way.GetX(), way.GetY());
            forward.SetY(UMCos(UMArcCos(-way.GetZ()) - kUMHalfPi) * time * speed);
            forward.SetZ(way.GetZ() * time * speed - time * time * gravity * 0.5f);
            location.SetOrientationYPR(yaw, 0.0f, 0.0f);
            location.Apply(forward, way);
            start += way;
            if (start.DistanceToSquared(targetAt) <= reach * reach)
                return true;
        }
    }
    return false;
}

// It lands on a carrier, or brakes there
void EEUCAirplane::FUN_005fcaa8(EEComplexUnit *unit, bool isNew)
{
    GEOrientation orientation(0.0f, 0.0f, 0.0f);
    EEComplexUnit *carrier = unit->mUnknown1d4;
    GE3DPoint from(0.0f, 0.0f, 0.0f);
    GE3DPoint place(0.0f, 0.0f, 0.0f);
    GE3DPoint point(0.0f, 0.0f, 0.0f);
    GE3DPoint behind(0.0f, 0.0f, 0.0f);
    EEUnitClassUpgrade *upgrade = carrier->mUpgrade;
    EEGraphicObject *model = carrier->FUN_006178fb();
    ModelPoints_00570597 *mounts = model->mWeaponMounts[carrier->GetAnimation()];
    float scale = upgrade->mField_e8;
    GETransformation deck(true);

    unit->FUN_00616b0c(from);
    float altitude = from.GetZ();
    unit->FUN_005e9770();
    if (mounts != NULL && mounts->GetCount() != 0) {
        deck = carrier->mModel.GetLocation();
        mounts->FUN_004daa16(deck, scale);
        if (unit->GetState() != kStateBrake) {
            mounts->GetPoint(0)->FUN_004d4ec4(unit->mModel.GetFrame(), deck, point);
            deck = carrier->mModel.GetLocation();
            deck.SetPosition(point);
            float radius = unit->mUpgrade->GetSpeed() / unit->mUpgrade->GetMaxAngularVelocity();
            radius = (KEPT)UMCeil(radius);
            float x = point.GetX();
            float y = point.GetY();
            float lane = radius * kLanes;
            float turn = (float)(radius * kLanes) / UMTan(kTurn) + lane;
            KEPT dx = from.GetX() - (x - turn);
            KEPT dy = from.GetY() - y;
#ifdef PORT
            {       // where the carrier's way down begins
                behind.SetY(-turn);
                deck.Apply(behind, place);
                dx = from.GetX() - place.GetX();
                dy = from.GetY() - place.GetY();
            }
#endif
            if (dx * dx + dy * dy <= radius * kNear) {
                place.SetX(x);
                place.SetY(y);
                place.SetZ(GetField_1d4() * 0.7f);
                FUN_00621277(unit, from, place, true);
                from = place;
            }
            if (isNew || GetField_1d4() <= altitude) {
                behind.SetY(-turn);
                deck.Apply(behind, place);
                place.SetZ(mField_1d4);
                FUN_00621277(unit, from, place, true);
            }
            if (isNew || altitude >= (GetField_1d4() - point.GetZ()) * 0.3f + point.GetZ()) {
                behind.SetY(-lane);
                deck.Apply(behind, place);
                place.SetZ((GetField_1d4() - point.GetZ()) * 0.3f + point.GetZ());
                FUN_0061d72c(unit, place.GetX(), place.GetY(), place.GetZ(), true);
            }
            FUN_0061d72c(unit, point.GetX(), point.GetY(), point.GetZ(), true);
            FUN_0061d72c(unit, carrier->GetX(), carrier->GetY(), carrier->mModel.GetLocation().GetZ(), true);
        } else {
            mounts->mPoints[2]->FUN_004d4ec4(unit->mModel.GetFrame(), deck, point);
            FUN_0061d72c(unit, point.GetX(), point.GetY(), point.GetZ(), true);
            carrier->mModel.GetLocation().ConvertToOrientation(orientation);
            unit->SetUnknown188(orientation);
        }
        if (unit->mCurrentGoal != NULL && dynamic_cast<EEUGLocation *>(unit->mCurrentGoal) != NULL)
            ((EEUGLocation *)unit->mCurrentGoal)->mLocation = point;
        else {
            EEUGLocation *goal = new EEUGLocation(point, false, true, false, 0.0f, false, false);
            unit->FUN_005e9664(0);
            unit->FUN_005f05bd(goal, false, 0);
        }
    }
}

// It takes off from a carrier
void EEUCAirplane::FUN_005fcec6(EEComplexUnit *unit)
{
    GETransformation location(unit->mModel.GetLocation());
    EEComplexUnit *carrier = unit->mUnknown1d4;
    GE3DPoint point(0.0f, 0.0f, 0.0f);
    GE3DPoint end(0.0f, 0.0f, 0.0f);
    GE3DPoint place(0.0f, 0.0f, 0.0f);
    EEUnitClassUpgrade *upgrade = carrier->mUpgrade;
    EEGraphicObject *model = carrier->FUN_006178fb();
    ModelPoints_00570597 *mounts = model->mWeaponMounts[carrier->mAnimation];
    float x = carrier->mModel.GetLocation().GetX();
    float y = carrier->mModel.GetLocation().GetY();
    float scale = upgrade->mField_e8;
    GETransformation deck(true);

    unit->FUN_005e9770();
    if (mounts != NULL && mounts->GetCount() != 0) {
        deck = carrier->mModel.GetLocation();
        mounts->FUN_004daa16(deck, scale);
        mounts->GetPoint(0)->FUN_004d4ec4(unit->mModel.GetFrame(), deck, point);
        mounts->GetPoint(2)->FUN_004d4ec4(unit->mModel.GetFrame(), deck, end);
    } else {
        point.SetX(x);
        point.SetY(y);
        point.SetZ(1.0f);
        end.SetX(x);
        end.SetY(y);
        end.SetZ(1.0f);
    }
    if (unit->GetState() == kStateTakeoff) {
        location.SetPosition(point);
        unit->FUN_005f043b(location, true);
        if (point.GetZ() >= GetField_1d4())
            unit->mModel.SetScale(unit->GetUpgrade()->GetField_e8());
        else
            unit->mModel.SetScale(unit->GetUpgrade()->GetField_e8() * ((KEPT)(point.GetZ() / GetField_1d4() * 0.5f) + 0.5f));
        UMCeil(unit->mUpgrade->GetSpeed() / unit->mUpgrade->GetMaxAngularVelocity());
        FUN_005fb29a(unit);
    } else {
        deck = carrier->mModel.GetLocation();
        deck.SetX(end.GetX());
        deck.SetY(end.GetY());
        deck.SetZ(end.GetZ());
        point.SetX(0.0f);
        point.SetY(10.0f);
#ifdef PORT
        if (mClassType == kClassSpaceFighter)
            point.SetY(3.0f);
#endif
        point.SetZ(0.0f);
        deck.Apply(point, place);
        FUN_0061d72c(unit, place.GetX(), place.GetY(), GetField_1d4() * 0.7f, true);
        FUN_005fb8e7(place, unit);
    }
}

// Which way it turns next: 5 straight on, 0 and 1 to a side, as what's in the
// circle that it can't turn to directly needs a detour
U32 EEUCAirplane::FUN_005fd12f(EEComplexUnit *unit)
{
    const GETransformation &location = unit->mModel.GetLocation();
    EEUnitGoal *goal = unit->mCurrentGoal;
    U32 order = 5;
    GE3DPoint left(0.0f, 0.0f, 0.0f);
    GE3DPoint right(0.0f, 0.0f, 0.0f);
    GE3DPoint behind(0.0f, 0.0f, 0.0f);
    GE3DPoint inside(0.0f, 0.0f, 0.0f);
    GE3DPoint place(0.0f, 0.0f, 0.0f);
    GETransformation inverse(true);
    bool isLeft;
    bool isRight;
    bool isBehind;
    KEPT radius = unit->mUpgrade->GetSpeed() / unit->mUpgrade->GetMaxAngularVelocity();
    float square = radius * radius;

    if ((S32)unit->mWaypoints.size() > 0)
        unit->FUN_005ec69d(place);
    else {
        if (goal == NULL)
            goto done;
        switch (goal->mKind) {
        case kGoalLocation:
        case kGoalAttackGround:
            place = ((EEUGLocation *)goal)->mLocation;
            break;
        case kGoalAttackUnit: {
            EEUnit *target = ((EEUGAttackUnit *)goal)->mTargetUnit;
            if (target == NULL)
                goto done;
            if (target->mComplexUnit != NULL)
                target->mComplexUnit->mModel.GetLocation().GetPosition(place);
            else {
                place.SetX(target->GetTileX() + 0.5f);
                place.SetY(target->GetTileY() + 0.5f);
                place.SetZ(target->mTile->GetHeight());
            }
            break;
        }
        case kGoalPatrol:
            ((EEUGPatrol *)goal)->mCurrentPatrolPoint->mModel.GetLocation().GetPosition(place);
            break;
        case kGoalExplore:
            ((EEUGExplore *)goal)->FUN_0060f318(place);
            break;
        default:
            goto done;
        }
    }
    location.MakeInverse(inverse);
    inverse.Apply(place, inside);
    inside.SetZ(0.0f);
    left.SetX(-radius);
    right.SetX(radius);
    behind.SetY(-radius);
    isLeft = left.DistanceToSquared(inside) <= square;
    isRight = right.DistanceToSquared(inside) <= square;
    isBehind = behind.DistanceToSquared(inside) <= square;
    if (isLeft || isRight || isBehind)
        order = inside.GetX() < 0.0f ? 0 : 1;
done:
    return order;
}

// Whether it's at its waypoint
bool EEUCAirplane::FUN_006213d8(EEComplexUnit *unit, float distance)
{
    GE3DPoint waypoint(0.0f, 0.0f, 0.0f);
    U32 count = unit->mWaypoints.size();
    GE3DPoint here(unit->GetX(), unit->GetY(), 0.0f);

    unit->FUN_005ec69d(waypoint);
    waypoint.SetZ(0.0f);
    if (unit->GetState() == kStateBrake && count <= 1 && !IsCarrierKind(mField_344))
        return distance <= 0.05f;
    return waypoint.DistanceToSquared(here) <= 0.25f;
}

// It lands on an airport, from each of the four sides by how that stands
void EEUCAirplane::FUN_005fd3d6(EEComplexUnit *unit)
{
    GE3DPoint place(0.0f, 0.0f, 0.0f);
    GE3DPoint from(unit->GetX(), unit->GetY(), unit->mModel.GetLocation().GetZ());
    float x = unit->mUnknown1d4->mModel.GetLocation().GetX();
    float y = unit->mUnknown1d4->mModel.GetLocation().GetY();
    float radius;
    float start;
    float lane;
    EEUGLocation *goal;

    unit->FUN_005e9770();
    radius = unit->mUpgrade->GetSpeed() / unit->mUpgrade->GetMaxAngularVelocity();
    radius = (KEPT)UMCeil(radius);
    start = x + kRunway;
    lane = radius * kLanes;
    float width = (float)(radius * kLanes) / UMTan(kTurn) + lane;
    KEPT along = from.GetX() - (float)(start - width);
#ifdef PORT
    along = from.GetX() - (float)(start + width);
#endif
    KEPT across = from.GetY() - y;
    if (along * along + across * across <= radius * kNear) {
        place.SetX(start);
        place.SetY(y);
        place.SetZ(mField_1d4);
        FUN_00621277(unit, from, place, true);
        from = place;
    }
    place.SetX(width + start);
    place.SetY(y);
    place.SetZ(mField_1d4);
    FUN_00621277(unit, from, place, true);
    FUN_0061d72c(unit, lane + start, y, GetField_1d4() * 0.5f, false);
    FUN_0061d72c(unit, start, y, GetField_1d4() * 0.15f, false);
    FUN_0061d72c(unit, x + 3.0f, y, kOnRunway, false);
    FUN_0061d72c(unit, x + 1.0f, y, kOnRunway, false);
    FUN_0061d72c(unit, x, y, kOnRunway, false);
    place.SetX(x);
    place.SetY(y);
#ifdef PORT
    if (EEWorld::DAT_00918300.GetMap()->GetTile(UMFloor(x), UMFloor(y)) != NULL)
#endif
    place.SetZ(EEWorld::DAT_00918300.GetMap()->GetTile(UMFloor(x), UMFloor(y))->GetHeight());
    goal = new EEUGLocation(place, false, true, false, 0.0f, false, false);
    if (unit->mCurrentGoal != NULL && unit->mCurrentGoal->mKind == kGoalExplore)
        unit->FUN_005f05bd(goal, true, 0);
    else {
        unit->FUN_005e9664(0);
        unit->FUN_005f05bd(goal, false, 0);
    }
}

void EEUCAirplane::FUN_005fd69d(EEComplexUnit *unit)
{
    GE3DPoint place(0.0f, 0.0f, 0.0f);
    GE3DPoint from(unit->GetX(), unit->GetY(), unit->mModel.GetLocation().GetZ());
    float x = unit->mUnknown1d4->mModel.GetLocation().GetX();
    float y = unit->mUnknown1d4->mModel.GetLocation().GetY();
    float radius;
    float start;
    float lane;
    EEUGLocation *goal;

    unit->FUN_005e9770();
    radius = unit->mUpgrade->GetSpeed() / unit->mUpgrade->GetMaxAngularVelocity();
    radius = (KEPT)UMCeil(radius);
    start = y + kRunway;
    lane = radius * kLanes;
    float width = (float)(radius * kLanes) / UMTan(kTurn) + lane;
    KEPT along = from.GetY() - (float)(start - width);
#ifdef PORT
    along = from.GetY() - (float)(start + width);
#endif
    KEPT across = from.GetX() - x;
    if (along * along + across * across <= radius * kNear) {
        place.SetX(x);
        place.SetY(start);
        place.SetZ(mField_1d4);
        FUN_00621277(unit, from, place, true);
        from = place;
    }
    place.SetX(x);
    place.SetY(width + start);
    place.SetZ(mField_1d4);
    FUN_00621277(unit, from, place, true);
    FUN_0061d72c(unit, x, lane + start, GetField_1d4() * 0.5f, false);
    FUN_0061d72c(unit, x, start, GetField_1d4() * 0.15f, false);
    FUN_0061d72c(unit, x, y + 3.0f, kOnRunway, false);
    FUN_0061d72c(unit, x, y + 1.0f, kOnRunway, false);
    FUN_0061d72c(unit, x, y, kOnRunway, false);
    place.SetX(x);
    place.SetY(y);
#ifdef PORT
    if (EEWorld::DAT_00918300.GetMap()->GetTile(UMFloor(x), UMFloor(y)) != NULL)
#endif
    place.SetZ(EEWorld::DAT_00918300.GetMap()->GetTile(UMFloor(x), UMFloor(y))->GetHeight());
    goal = new EEUGLocation(place, false, true, false, 0.0f, false, false);
    if (unit->mCurrentGoal != NULL && unit->mCurrentGoal->mKind == kGoalExplore)
        unit->FUN_005f05bd(goal, true, 0);
    else {
        unit->FUN_005e9664(0);
        unit->FUN_005f05bd(goal, false, 0);
    }
}

void EEUCAirplane::FUN_005fd966(EEComplexUnit *unit)
{
    GE3DPoint place(0.0f, 0.0f, 0.0f);
    GE3DPoint from(unit->GetX(), unit->GetY(), unit->mModel.GetLocation().GetZ());
    float x = unit->mUnknown1d4->mModel.GetLocation().GetX();
    float y = unit->mUnknown1d4->mModel.GetLocation().GetY();
    float radius;
    float start;
    float lane;
    EEUGLocation *goal;

    unit->FUN_005e9770();
    radius = unit->mUpgrade->GetSpeed() / unit->mUpgrade->GetMaxAngularVelocity();
    radius = (KEPT)UMCeil(radius);
    start = y - kRunway;
    lane = radius * kLanes;
    KEPT width = (float)(radius * kLanes) / UMTan(kTurn) + lane;
    KEPT along = from.GetY() - (float)(start - width);
    KEPT across = from.GetX() - x;
    if (along * along + across * across <= radius * kNear) {
        place.SetX(x);
        place.SetY(start);
        place.SetZ(mField_1d4);
        FUN_00621277(unit, from, place, true);
        from = place;
    }
    place.SetX(x);
    place.SetY(start - width);
    place.SetZ(mField_1d4);
    FUN_00621277(unit, from, place, true);
    FUN_0061d72c(unit, x, start - lane, GetField_1d4() * 0.5f, false);
    FUN_0061d72c(unit, x, start, GetField_1d4() * 0.15f, false);
    FUN_0061d72c(unit, x, y - 3.0f, kOnRunway, false);
    FUN_0061d72c(unit, x, y - 1.0f, kOnRunway, false);
    FUN_0061d72c(unit, x, y, kOnRunway, false);
    place.SetX(x);
    place.SetY(y);
#ifdef PORT
    if (EEWorld::DAT_00918300.GetMap()->GetTile(UMFloor(x), UMFloor(y)) != NULL)
#endif
    place.SetZ(EEWorld::DAT_00918300.GetMap()->GetTile(UMFloor(x), UMFloor(y))->GetHeight());
    goal = new EEUGLocation(place, false, true, false, 0.0f, false, false);
    if (unit->mCurrentGoal != NULL && unit->mCurrentGoal->mKind == kGoalExplore)
        unit->FUN_005f05bd(goal, true, 0);
    else {
        unit->FUN_005e9664(0);
        unit->FUN_005f05bd(goal, false, 0);
    }
}

void EEUCAirplane::FUN_005fdc2e(EEComplexUnit *unit)
{
    GE3DPoint place(0.0f, 0.0f, 0.0f);
    GE3DPoint from(unit->GetX(), unit->GetY(), unit->mModel.GetLocation().GetZ());
    float x = unit->mUnknown1d4->mModel.GetLocation().GetX();
    float y = unit->mUnknown1d4->mModel.GetLocation().GetY();
    float radius;
    float start;
    float lane;
    EEUGLocation *goal;

    unit->FUN_005e9770();
    radius = unit->mUpgrade->GetSpeed() / unit->mUpgrade->GetMaxAngularVelocity();
    radius = (KEPT)UMCeil(radius);
    start = x - kRunway;
    lane = radius * kLanes;
    KEPT width = (float)(radius * kLanes) / UMTan(kTurn) + lane;
    KEPT along = from.GetX() - (float)(start - width);
    KEPT across = from.GetY() - y;
    if (along * along + across * across <= radius * kNear) {
        place.SetX(start);
        place.SetY(y);
        place.SetZ(mField_1d4);
        FUN_00621277(unit, from, place, true);
        from = place;
    }
    place.SetX(start - width);
    place.SetY(y);
    place.SetZ(mField_1d4);
    FUN_00621277(unit, from, place, true);
    FUN_0061d72c(unit, start - lane, y, GetField_1d4() * 0.5f, false);
    FUN_0061d72c(unit, start, y, GetField_1d4() * 0.15f, false);
    FUN_0061d72c(unit, x - 3.0f, y, kOnRunway, false);
    FUN_0061d72c(unit, x - 1.0f, y, kOnRunway, false);
    FUN_0061d72c(unit, x, y, kOnRunway, false);
    place.SetX(x);
    place.SetY(y);
#ifdef PORT
    if (EEWorld::DAT_00918300.GetMap()->GetTile(UMFloor(x), UMFloor(y)) != NULL)
#endif
    place.SetZ(EEWorld::DAT_00918300.GetMap()->GetTile(UMFloor(x), UMFloor(y))->GetHeight());
    goal = new EEUGLocation(place, false, true, false, 0.0f, false, false);
    if (unit->mCurrentGoal != NULL && unit->mCurrentGoal->mKind == kGoalExplore)
        unit->FUN_005f05bd(goal, true, 0);
    else {
        unit->FUN_005e9664(0);
        unit->FUN_005f05bd(goal, false, 0);
    }
}

// And takes off
void EEUCAirplane::FUN_005fdef6(EEComplexUnit *unit)
{
    GE3DPoint place(0.0f, 0.0f, 0.0f);
    float x = unit->mModel.GetLocation().GetX();
    float y = unit->mModel.GetLocation().GetY();

    unit->FUN_005e9770();
    FUN_0061d72c(unit, x + 3.0f, y, kOnRunway, false);
    float start = x + kRunway;
    FUN_0061d72c(unit, start, y, GetField_1d4() * 0.75f, false);
    place.SetX(start);
    place.SetY(y);
    place.SetZ(GetField_1d4() * 0.75f);
    FUN_005fb8e7(place, unit);
}

void EEUCAirplane::FUN_005fdfb4(EEComplexUnit *unit)
{
    GE3DPoint place(0.0f, 0.0f, 0.0f);
    float x = unit->mModel.GetLocation().GetX();
    float y = unit->mModel.GetLocation().GetY();

    unit->FUN_005e9770();
    FUN_0061d72c(unit, x, y + 3.0f, kOnRunway, false);
    float start = y + kRunway;
    FUN_0061d72c(unit, x, start, GetField_1d4() * 0.75f, false);
    place.SetX(x);
    place.SetY(start);
    place.SetZ(GetField_1d4() * 0.75f);
    FUN_005fb8e7(place, unit);
}

void EEUCAirplane::FUN_005fe072(EEComplexUnit *unit)
{
    GE3DPoint place(0.0f, 0.0f, 0.0f);
    float x = unit->mModel.GetLocation().GetX();
    float y = unit->mModel.GetLocation().GetY();

    unit->FUN_005e9770();
    FUN_0061d72c(unit, x, y - 3.0f, kOnRunway, false);
    float start = y - kRunway;
    FUN_0061d72c(unit, x, start, GetField_1d4() * 0.75f, false);
    place.SetX(x);
    place.SetY(start);
    place.SetZ(GetField_1d4() * 0.75f);
    FUN_005fb8e7(place, unit);
}

void EEUCAirplane::FUN_005fe130(EEComplexUnit *unit)
{
    GE3DPoint place(0.0f, 0.0f, 0.0f);
    float x = unit->mModel.GetLocation().GetX();
    float y = unit->mModel.GetLocation().GetY();

    unit->FUN_005e9770();
    FUN_0061d72c(unit, x - 3.0f, y, kOnRunway, false);
    float start = x - kRunway;
    FUN_0061d72c(unit, start, y, GetField_1d4() * 0.75f, false);
    place.SetX(start);
    place.SetY(y);
    place.SetZ(GetField_1d4() * 0.75f);
    FUN_005fb8e7(place, unit);
}

// Whether the carrier isn't where it was when the plane set out to land
bool EEUCAirplane::FUN_005fe1ee(EEComplexUnit *unit)
{
    GETransformation deck(unit->mUnknown1d4->mModel.GetLocation());
    GE3DPoint point(0.0f, 0.0f, 0.0f);
    EEComplexUnit *carrier = unit->mUnknown1d4;
    EEUnitClassUpgrade *upgrade = carrier->mUpgrade;
    EEGraphicObject *model = carrier->FUN_006178fb();
    ModelPoints_00570597 *mounts = model->mWeaponMounts[carrier->mAnimation];

    if (mounts != NULL && mounts->GetCount() != 0) {
        mounts->FUN_004daa16(deck, upgrade->mField_e8);
        mounts->GetPoint(0)->FUN_004d4ec4(unit->mModel.GetFrame(), deck, point);
    } else {
        point.SetX(deck.GetX());
        point.SetY(deck.GetY());
        point.SetZ(1.0f);
    }
    return point.DistanceToSquared(((EEUGLocation *)unit->GetCurrentGoal())->mLocation) > 1.0f;
}

S32 EEUCAirplane::FUN_0061b677(EEComplexUnit *unit, U32 trigger)
{
    GE3DPoint waypoint(0.0f, 0.0f, 0.0f);
    S32 result = 0;
    bool isTrue = false;
    float rise;
    float ground;

    switch (trigger) {
    case kTriggerRequestStillValid: {
        isTrue = unit->GetPlayer()->GetAirTrafficControl(unit->mClass->GetField_344())->FUN_00543472(unit, 1) >= 0
            || unit->GetPlayer()->GetAirTrafficControl(unit->mClass->GetField_344())->FUN_00543472(unit, 0) >= 0;
        break;
    }
    case kTriggerAirtrafficControllerMoved: {
        EEComplexUnit *airport = unit->mUnknown1d4;
        EEUnitGoal *goal = unit->mCurrentGoal;
#ifdef PORT
        if (airport != NULL && airport->mClass->HoldsPlanes() && airport->mClass->mClassType != kClassBuilding
            && dynamic_cast<EEUGLocation *>(goal) != NULL)
#else
        if (airport != NULL && IsCarrierKind(airport->mClass->mField_344) && dynamic_cast<EEUGLocation *>(goal) != NULL)
#endif
            isTrue = FUN_005fe1ee(unit);
        break;
    }
    case kTriggerSecondaryTargetFound: {
        EEUnitGoal *current = unit->mCurrentGoal;
        EEUGAttackUnit *goal = dynamic_cast<EEUGAttackUnit *>(current);
        isTrue = goal != NULL && goal->mTargetUnit != NULL && goal->mTargetUnit->mHitPoints > 0;
        break;
    }
    case kTriggerAirportDestroyed:
        isTrue = unit->mUnknown1d4 == NULL || unit->mUnknown1d4->mHitPoints == 0;
        break;
    case kTriggerLandingClearanceGranted:
        isTrue = unit->mClearanceGranted;
        break;
    case kTriggerHoldingPatternComputed:
        isTrue = true;
        break;
    case kTriggerFlightTimeAlarm:
        isTrue = unit->mModel.GetLocation().GetZ() != unit->GetTile()->GetHeight() && unit->mFlightTime == 0;
        break;
    case kTriggerUnitInWeaponRange:
        if (mField_dc != NULL && mField_dc->mClassType == kClassBomb)
            isTrue = unit->mAmmunition < mAmmunition || FUN_005fc749(unit);
        else
            result = EEUnitClass::FUN_0061b677(unit, trigger);
        break;
    default:
        result = EEUnitClass::FUN_0061b677(unit, trigger);
        break;
    case kTriggerWaypointIsLowerElevation:
        if (FUN_005fbb59(unit, waypoint, rise) == 0) {
            U32 count = unit->mWaypoints.size();
            if (!IsCarrierKind(unit->mClass->mField_344))
                isTrue = unit->mUnknown33f && count > 0 && rise < 0.0f;
            else
                isTrue = count > 0;
        } else
            isTrue = false;
        break;
    case kTriggerWaypointIsSameElevation:
        if (FUN_005fbb59(unit, waypoint, rise) == 0) {
            U32 count = unit->mWaypoints.size();
            if (!IsCarrierKind(unit->mClass->mField_344))
                isTrue = unit->mUnknown33f && count > 0 && rise == 0.0f;
            else
                isTrue = count <= 1;
        } else
            isTrue = false;
        break;
    case kTriggerWaypointIsHigherElevation:
        if (FUN_005fbb59(unit, waypoint, rise) == 0)
            isTrue = unit->mUnknown33f && unit->mWaypoints.size() > 0 && rise > 0.0f;
        break;
    case kTriggerWaypointInAir:
        if (FUN_005fbb59(unit, waypoint, rise) == 0) {
            FUN_005fbac2(waypoint, ground);
            isTrue = unit->mUnknown33f && unit->mWaypoints.size() > 0 && waypoint.GetZ() > ground;
        }
        break;
    case kTriggerWaypointOnGround:
        if (FUN_005fbb59(unit, waypoint, rise) == 0) {
            FUN_005fbac2(waypoint, ground);
            isTrue = unit->mUnknown33f && unit->mWaypoints.size() > 0 && waypoint.GetZ() == ground;
        }
        break;
    case kTriggerMovePreparationComplete:
        isTrue = (S32)unit->mWaypoints.size() > 0;
        break;
    case kTriggerDyingAnimationFinished:
        isTrue = unit->mVelocity == 0.0f;
        break;
    }
    if (isTrue)
        result = 1;
    return result;
}

#ifdef PORT
// A flying boat leaves a wake on the water, as ships do: aoc:0060b9b4
void EEUCAirplane::FUN_00606844(EEComplexUnit *unit)
{
    if (IsConquest() && mField_25c != NULL && mIndex == kFlyingBoat && unit->mHitPoints != 0
        && (U32)mField_25c->mField_e4 <= DAT_00918ea8.mValues.mEffectDetail)
        FUN_00624d47(unit);
}
#endif

void EEUCAirplane::FUN_00604e69(EEComplexUnit *unit)
{
    U32 state = unit->GetState();
    U32 frame = unit->mModel.GetFrame();

    if (state != kStateIdle) {
        S32 time = unit->mFlightTime;
        S32 left = time - gPhysicsThread->mTickMilliseconds;
        if (left < 0)
            left = 0;
        if (!EEWorld::DAT_00918300.mUnknownba0)
            unit->SetFlightTime(left);
        if (state != kStateCircle && state != kStateWaitForLandingClearance
            && state != kStateCircleAirtrafficController) {
            U32 order = unit->mCurrentPhysicsOrder;
            U32 next = FUN_005fd12f(unit);
            if (order == 5) {
                if (next != 5)
                    unit->SetPhysicsOrder(next);
            } else if (next == 5)
                unit->SetPhysicsOrder(5);
            else if (order != next && unit->GetState() != kStateFaceEnemyUnit
                     && (time / 1000 > left / 1000 || left / 1000 == 0))
                unit->SetPhysicsOrder(next);
        }
    }
    U32 count = unit->FUN_004446d3();
    for (U32 i = 0; i < count; i++) {
        if (unit->mGoalQueues[i].mUnknown24 && unit->mGoalQueues[i].mGoals.size() > 0) {
            unit->mGoalQueues[i].FUN_005f5aa2();
            unit->FUN_005efc7c();
            unit->FUN_005efc8e();
        }
    }
    if (mPhysicsModel != NULL && unit->mTileX != kOffTheMap)
        mPhysicsModel->FUN_00549f82(unit);
    unit->FUN_005fe930();
    unit->FUN_005fe95c();
    unit->FUN_005fe985();
    FUN_00625842(unit);
    S32 passed = FUN_0062462b(unit);
    FUN_00625904(unit);
    switch (unit->GetState()) {
    case kStateAttackEnemyUnit:
    case kStateAttackLocation:
    case kStateWaitForReload:
        FUN_0062405b(unit, passed, frame);
        break;
    case kStateUnitRotting: {
        S32 left = unit->mRottingAwayTime - gPhysicsThread->mTickMilliseconds;
        if (left < 0)
            left = 0;
        unit->SetRottingAwayTime(left);
        break;
    }
    }
    FUN_006048ab(unit);
#ifdef PORT
    FadeInSpace(unit);
#endif
}

void EEComplexUnit::FUN_005fe930()
{
    U32 count = mOrbitalCount;

    if (count != 0) {
        for (U32 i = 0; i < count; i++)
            mOrbitals[i]->FUN_005f8fcc();
    }
}

void EEComplexUnit::FUN_005fe95c()
{
    if (mReloadTime > 0) {
        S32 time = mReloadTime - gPhysicsThread->mTickMilliseconds;
        if (time < 0)
            time = 0;
        SetReloadTime(time);
    }
}

void EEComplexUnit::FUN_005fe985()
{
    if (mUnknown2ac > 0) {
        S32 time = mUnknown2ac - gPhysicsThread->mTickMilliseconds;
        if (time < 0)
            time = 0;
        SetUnknown2ac(time);
    }
#ifdef PORT
    PowerTicks(this);
#endif
}
// The linker keeps one of all the functions with the same code: these are others' too
bool EEUCAirplane::Slot10()
{
    return true;
}

void EEUCAirplane::FUN_00621259(EEUnit *unit)
{
    EEComplexUnit *complexUnit = unit->mComplexUnit;
    RTSTile *tile = EEWorld::DAT_00918300.GetMap()->GetTile(unit->mTileX, unit->mTileY);

    if (tile != NULL)
        tile->mFirstUnit = tile->FUN_00516bc1(complexUnit, tile->mFirstUnit);
}

void EEUCAirplane::FUN_006225d3(EEUnit *unit)
{
    EEComplexUnit *complexUnit = unit->mComplexUnit;
    RTSTile *tile = EEWorld::DAT_00918300.GetMap()->GetTile(unit->mTileX, unit->mTileY);

    if (tile != NULL)
        tile->FUN_00519fc1(complexUnit);
}

S32 EEUCAirplane::FUN_0062462b(EEComplexUnit *unit)
{
    return EEUnitClass::FUN_0062462b(unit);
}

const float kNoFacing = -10000.0f;
