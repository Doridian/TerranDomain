#include "EEFWedge.h"

#include "../lle/UMath.h"
#include "EEComplexUnit.h"
#include "EEUnitClass.h"

EEFWedge::EEFWedge(EEFormationKind kind, float spacing, float angle, U32 perWedge)
    : EEFormation(kind)
{
    float x;
    float y;

    mSpacing = spacing;
    mPerWedge = perWedge;
    mDepth = perWedge * spacing * 0.5f;
    if (angle != 0.0f) {
        float depth = spacing / UMTan(angle * 0.5f);
        if (depth < mDepth)
            mDepth = depth;
    }
    angle *= 0.5f;
    x = UMCos(kUMHalfPi - angle) * spacing;
    y = UMCos(angle) * spacing;
    mLeft.SetX(-x);
    mLeft.SetY(-y);
    mRight.SetX(x);
    mRight.SetY(-y);
}

EEFWedge::~EEFWedge()
{
}

void EEFWedge::FUN_004d7235(std::vector<EEComplexUnit *> &units, std::vector<EEFormationSlot> &slots)
{
    GE3DPoint left;
    GE3DPoint point = mLocation;
    GE3DPoint right;
    GEVector back;
    GEVector turnedBack;
    GEVector turnedLeft;
    GEVector turnedRight;
    EEFormationSlot slot;
    S32 count = units.size();
    float size;
    S32 i;

    slots.clear();
    size = 0.0f;
    for (i = 0; i < count; i++)
        size = units[i]->mClass->GetOuterCollisionSphere() > size ? units[i]->mClass->GetOuterCollisionSphere() : size;
    mLeft.SetX(mLeft.GetX() * size);
    mLeft.SetY(mLeft.GetY() * size);
    mRight.SetX(mRight.GetX() * size);
    mRight.SetY(mRight.GetY() * size);
    mOrientation.Apply(mLeft, turnedLeft);
    mOrientation.Apply(mRight, turnedRight);
    for (i = 0; i < count; i++) {
        if (i % mPerWedge == 0) {
            if (i != 0) {
                back.SetX(0.0f);
                back.SetY(-(mDepth * size));
                back.SetZ(0.0f);
                mOrientation.Apply(back, turnedBack);
                point += turnedBack;
            }
            slot.mLocation = point;
            slot.mUnit = units[i];
            slot.mFacing = GetFacing();
            slots.push_back(slot);
            left = point;
            right = point;
        } else {
            left += turnedLeft;
            right += turnedRight;
            slot.mLocation = left;
            slot.mUnit = units[i];
            slot.mFacing = GetFacing();
            slots.push_back(slot);
            if (i + 1 < count) {
                i++;
                slot.mLocation = right;
                slot.mUnit = units[i];
                slot.mFacing = GetFacing();
                slots.push_back(slot);
            }
        }
    }
    mLeft.SetX(mLeft.GetX() / size);
    mLeft.SetY(mLeft.GetY() / size);
    mRight.SetX(mRight.GetX() / size);
    mRight.SetY(mRight.GetY() / size);
}
