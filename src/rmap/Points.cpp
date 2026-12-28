#include "Points.h"

#include <float.h>

#include "Rounding.h"
#include "../common/Spend.h"
#include "../lle/GETransformation.h"

static inline float Square(float value) { return value * value; }

float FUN_1000ad52(PointList &points, const RandomMapRing &ring, float step, float distance, U32 maxLoops)
{
    float least = 0.0f;

    for (U32 i = 0; least <= distance && i < maxLoops; i++) {
        GE2DPoint *first;
        GE2DPoint *second;
        FUN_1000b1f0(points, ring, step);
        least = FUN_1000af40(points, first, second);
    }
    return least;
}

float FUN_1000ad9b(PointList &points, PointList &fixed, const RandomMapRing &ring, float step, float distance,
                   U32 maxLoops)
{
    float least = 0.0f;

    for (U32 i = 0; least <= distance && i < maxLoops; i++) {
        GE2DPoint *first;
        GE2DPoint *second;
        FUN_1000b419(points, fixed, ring, step);
        least = FUN_1000afa8(points, fixed, first, second);
    }
    return least;
}

float FUN_1000adea(PointList &points, const GE2DPoint &point, GE2DPoint *&nearest)
{
    float least = FLT_MAX;

    for (PointList::iterator i = points.begin(); i != points.end(); ++i) {
        float distance = point.DistanceToSquared(*i);
        if (distance < least) {
            nearest = &*i;
            least = distance;
        }
    }
    return least;
}

float FUN_1000ae2c(PointList &points, const RandomMapRing &ring, float step, float samples, float threshold,
                   U32 maxLoops)
{
    float mean = 0.0f;

    for (U32 i = 0; i < maxLoops; i++) {
        float last = mean;
        float sum = 0.0f;
        for (U32 j = 0; (float)j < samples; j++) {
            GE2DPoint *first;
            GE2DPoint *second;
            FUN_1000b1f0(points, ring, step);
            sum += FUN_1000af40(points, first, second);
        }
        mean = sum / samples;
        if (Abs(mean - last) < threshold)
            break;
    }
    return mean;
}

float FUN_1000aeb3(PointList &points, PointList &fixed, const RandomMapRing &ring, float step, float samples,
                   float threshold, U32 maxLoops)
{
    float mean = 0.0f;

    for (U32 i = 0; i < maxLoops; i++) {
        float last = mean;
        float sum = 0.0f;
        for (U32 j = 0; (float)j < samples; j++) {
            GE2DPoint *first;
            GE2DPoint *second;
            FUN_1000b419(points, fixed, ring, step);
            sum += FUN_1000afa8(points, fixed, first, second);
        }
        mean = sum / samples;
        if (Abs(mean - last) < threshold)
            break;
    }
    return mean;
}

float FUN_1000af40(PointList &points, GE2DPoint *&first, GE2DPoint *&second)
{
    float least = FLT_MAX;

    for (PointList::iterator i = points.begin(); i != points.end(); ++i)
        for (PointList::iterator j = i + 1; j != points.end(); ++j) {
            float distance = i->DistanceToSquared(*j);
            if (distance < least) {
                first = &*i;
                second = &*j;
                least = distance;
            }
        }
    return least;
}

float FUN_1000afa8(PointList &points, PointList &fixed, GE2DPoint *&first, GE2DPoint *&second)
{
    PointList::iterator i = points.begin();
    float least = FLT_MAX;

    for (; i != points.end(); ++i) {
        for (PointList::iterator j = i + 1; j != points.end(); ++j) {
            float distance = i->DistanceToSquared(*j);
            if (distance < least) {
                first = &*i;
                second = &*j;
                least = distance;
            }
        }
        for (PointList::iterator k = fixed.begin(); k != fixed.end(); ++k) {
            float distance = i->DistanceToSquared(*k);
            if (distance < least) {
                first = &*i;
                second = &*k;
                least = distance;
            }
        }
    }
    return least;
}

static const float kAngleStep = 0.0175f;

void FUN_1000b045(URandom &random, const RandomMapRing &ring, GE2DPoint &point, float &angle)
{
    GETransformation turn(false);
    GEVector offset;
    GEVector turned;

    float part = random.Generate();
    offset.SetY(part * (ring.outer - ring.inner) + ring.inner);
    turn.SetOrientationYPR(angle, 0.0f, 0.0f);
    turn.SetPosition(0.0f, 0.0f, 0.0f);
    turn.SetElement(3, 0, 0.0f);
    turn.SetElement(3, 1, 0.0f);
    turn.SetElement(3, 2, 0.0f);
    turn.SetElement(3, 3, 1.0f);
    turn.Apply(offset, turned);
    point.SetX(ring.center.GetX() + turned.GetX());
    point.SetY(ring.center.GetY() + turned.GetY());
    angle += kAngleStep;
}

void FUN_1000b0fc(URandom &random, const RandomMapRing &ring, PointList &points)
{
    GETransformation turn(false);
    GEVector offset;
    GEVector turned;

    turn.SetPosition(0.0f, 0.0f, 0.0f);
    turn.SetElement(3, 0, 0.0f);
    turn.SetElement(3, 1, 0.0f);
    turn.SetElement(3, 2, 0.0f);
    turn.SetElement(3, 3, 1.0f);
    SPEND(3, points.begin());  // the inliner leaves the second Generate alone
    for (PointList::iterator i = points.begin(); i != points.end(); ++i) {
        float distance = random.Generate() * (ring.outer - ring.inner) + ring.inner;
        float angle = random.Generate() * 6.2831855f;
        offset.SetY(distance);
        turn.SetOrientationYPR(angle, 0.0f, 0.0f);
        turn.Apply(offset, turned);
        i->SetX(ring.center.GetX() + turned.GetX());
        i->SetY(ring.center.GetY() + turned.GetY());
    }
}

void FUN_1000b1f0(PointList &points, const RandomMapRing &ring, float step)
{
    GE2DPoint moved;
    GEVector away;
    GEVector radius;
    GE2DPoint *first;
    GE2DPoint *second;
    U32 innerSquared = RoundUnsigned(Square(ring.inner));
    U32 outerSquared = RoundUnsigned(Square(ring.outer));

    FUN_1000af40(points, first, second);
    // the brackets that mean nothing decide in which order the coordinates are loaded
    away.SetX(((first->GetX() - second->GetX())));
    away.SetY((first->GetY()) - second->GetY());
    away.Normalize();

    float x = away.GetX() * step;
    float y = away.GetY() * step;
    moved.SetX(first->GetX() + x);
    moved.SetY((first->GetY()) + y);
    if (moved.DistanceToSquared(ring.center) > (float)outerSquared) {
        radius.SetX(moved.GetX() - ring.center.GetX());
        radius.SetY(moved.GetY() - ring.center.GetY());
        radius.Normalize();
        radius.Scale(ring.outer, radius);
        moved.SetX(ring.center.GetX() + radius.GetX());
        moved.SetY(ring.center.GetY() + radius.GetY());
    } else if (moved.DistanceToSquared(ring.center) < (float)innerSquared) {
        radius.SetX(moved.GetX() - ring.center.GetX());
        radius.SetY(moved.GetY() - ring.center.GetY());
        radius.Normalize();
        radius.Scale(ring.inner, radius);
        moved.SetX(ring.center.GetX() + radius.GetX());
        moved.SetY(ring.center.GetY() + radius.GetY());
    }
    *first = moved;

    moved.SetX(second->GetX() - away.GetX() * step);
    moved.SetY(second->GetY() - away.GetY() * step);
    if (moved.DistanceToSquared(ring.center) > (float)outerSquared) {
        radius.SetX(moved.GetX() - ring.center.GetX());
        radius.SetY(moved.GetY() - ring.center.GetY());
        radius.Normalize();
        radius.Scale(ring.outer, radius);
        moved.SetX(ring.center.GetX() + radius.GetX());
        moved.SetY(ring.center.GetY() + radius.GetY());
    } else if (moved.DistanceToSquared(ring.center) < (float)innerSquared) {
        radius.SetX(moved.GetX() - ring.center.GetX());
        radius.SetY(moved.GetY() - ring.center.GetY());
        radius.Normalize();
        radius.Scale(ring.inner, radius);
        moved.SetX(ring.center.GetX() + radius.GetX());
        moved.SetY(ring.center.GetY() + radius.GetY());
    }
    *second = moved;
}

void FUN_1000b419(PointList &points, PointList &fixed, const RandomMapRing &ring, float step)
{
    GE2DPoint moved;
    PointList::iterator at = fixed.begin();
    GEVector away;
    GEVector radius;
    GE2DPoint *first;
    GE2DPoint *second;
    U32 innerSquared = RoundUnsigned(Square(ring.inner));
    U32 outerSquared = RoundUnsigned(Square(ring.outer));
    bool isFixed = false;

    FUN_1000afa8(points, fixed, first, second);
    away.SetX(first->GetX() - second->GetX());
    away.SetY(first->GetY() - second->GetY());
    away.Normalize();

    float x = away.GetX() * step;
    float y = away.GetY() * step;
    moved.SetX(first->GetX() + x);
    moved.SetY(first->GetY() + y);
    if (moved.DistanceToSquared(ring.center) > (float)outerSquared) {
        radius.SetX(moved.GetX() - ring.center.GetX());
        radius.SetY(moved.GetY() - ring.center.GetY());
        radius.Normalize();
        radius.Scale(ring.outer, radius);
        moved.SetX(ring.center.GetX() + radius.GetX());
        moved.SetY(ring.center.GetY() + radius.GetY());
    } else if (moved.DistanceToSquared(ring.center) < (float)innerSquared) {
        radius.SetX(moved.GetX() - ring.center.GetX());
        radius.SetY(moved.GetY() - ring.center.GetY());
        radius.Normalize();
        radius.Scale(ring.inner, radius);
        moved.SetX(ring.center.GetX() + radius.GetX());
        moved.SetY(ring.center.GetY() + radius.GetY());
    }
    *first = moved;

    while (!isFixed && at != fixed.end()) {
        isFixed = &*at == second;
        ++at;
    }
    if (isFixed)
        return;
    moved.SetX(second->GetX() - away.GetX() * step);
    moved.SetY(second->GetY() - away.GetY() * step);
    if (moved.DistanceToSquared(ring.center) > (float)outerSquared) {
        radius.SetX(moved.GetX() - ring.center.GetX());
        radius.SetY(moved.GetY() - ring.center.GetY());
        radius.Normalize();
        radius.Scale(ring.outer, radius);
        moved.SetX(ring.center.GetX() + radius.GetX());
        moved.SetY(ring.center.GetY() + radius.GetY());
    } else if (moved.DistanceToSquared(ring.center) < (float)innerSquared) {
        radius.SetX(moved.GetX() - ring.center.GetX());
        radius.SetY(moved.GetY() - ring.center.GetY());
        radius.Normalize();
        radius.Scale(ring.inner, radius);
        moved.SetX(ring.center.GetX() + radius.GetX());
        moved.SetY(ring.center.GetY() + radius.GetY());
    }
    *second = moved;
}
