#include "EEFCircle.h"

#include "EEComplexUnit.h"
#include "EEUnitClass.h"
#include "UnitFunctions.h"

static const float kUnknown64 = 0.5f;
static const float kLeastRadius = 0.5f;
static const float kLeastSize = 0.5f;

EEFCircle::EEFCircle(EEFCircleFacing facing, EEFormationKind kind)
    : EEFormation(kind)
{
    mDirection = facing;
    mUnknown64 = kUnknown64;
    mUnknown68 = kLeastRadius;
    mUnknown74 = false;
    mLeastRadius = kLeastRadius;
    mHalfTurn = 3.1415927f;
}

EEFCircle::~EEFCircle()
{
}

void EEFCircle::FUN_004d7235(std::vector<EEComplexUnit *> &units, std::vector<EEFormationSlot> &slots)
{
    GETransformation turn;
    GEVector arm;
    GEVector turned;
    GE3DPoint location;
    float size = kLeastSize;
    bool isTurned = false;
    float radius;
    float step;
    float facing;
    S32 i;

    if (units.size() != 0) {
        if (units.size() > 1) {
            location = mLocation;
            for (i = units.size() - 1; i >= 0; i--)
                size = units[i]->mClass->GetOuterCollisionSphere() > size ? units[i]->mClass->GetOuterCollisionSphere() : size;
            radius = units.size() * size * (0.15915494f);
            if (radius <= GetLeastRadius())
                radius = GetLeastRadius();
            step = mHalfTurn / units.size() * 2.0f;
            turn.SetOrientationYPR(step, 0.0f, 0.0f);
            for (i = units.size() - 1; i >= 0; i--) {
                if (isTurned)
                    turn.Rotate(step, 0.0f, 0.0f);
                else
                    isTurned = true;
                arm.SetY(radius);
                turn.Apply(arm, turned);
                location = mLocation;
                location += turned;
                switch (mDirection) {
                case kFacingFormation:
                    facing = mFacing;
                    break;
                case kFacingInward:
                    facing = FUN_0062d528(location, mLocation);
                    break;
                case kFacingOutward:
                    facing = FUN_0062d528(mLocation, location);
                    break;
                default:
                    facing = 0.0f;
                }
                slots.push_back(EEFormationSlot(location, units[i], facing));
            }
        } else {
            slots.push_back(EEFormationSlot(mLocation, units.front(), 0.0f));
        }
    }
}
