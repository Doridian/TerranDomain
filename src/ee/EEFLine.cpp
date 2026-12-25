#include "EEFLine.h"

#include "EEComplexUnit.h"
#include "EEUnitClass.h"

EEFLine::EEFLine(EEFormationKind kind, float spacing, float stagger, S32 perRow, S32 rowsTogether)
    : EEFormation(kind)
{
    float offset;
    S32 left;
    S32 right;
    S32 i;

    mSpacing = spacing;
    mStagger = stagger;
    mPerRow = perRow;
    mGapAfter = rowsTogether + 1;
    mOffsets = new float[perRow];
    if (perRow % 2 == 0) {
        offset = spacing * -0.5f;
        right = perRow / 2;
        left = right - 1;
        i = 0;
    } else {
        offset = 0.0f;
        mOffsets[0] = 0.0f;
        right = perRow / 2;
        left = right - 1;
        right++;
        i = 1;
    }
    while (left >= 0 && right < perRow) {
        offset += spacing;
        if (left >= 0) {
            mOffsets[i++] = -offset;
            left--;
        }
        mOffsets[i++] = offset;
        right++;
    }
}

EEFLine::~EEFLine()
{
    delete[] mOffsets;
}

void EEFLine::FUN_004d7235(std::vector<EEComplexUnit *> &units, std::vector<EEFormationSlot> &slots)
{
    GEVector offset;
    GE3DPoint location = mLocation;
    GEVector turned;
    EEFormationSlot slot;
    S32 last = mPerRow - 1;
    S32 row = 1;
    S32 count = units.size();
    float size;
    S32 depth;
    S32 i;

    slots.clear();
    size = 0.0f;
    for (i = 0; i < count; i++)
        size = units[i]->mClass->GetOuterCollisionSphere() > size ? units[i]->mClass->GetOuterCollisionSphere() : size;
    depth = 0;
    for (i = 0; i < count; i++) {
        EEComplexUnit *unit = units[i];
        S32 column = i % mPerRow;
        offset.SetX(row % 2 == 1 ? mOffsets[column] * size : mOffsets[column] * size + mStagger);
        float back = depth * mSpacing;
        offset.SetY(-(back * size));
        offset.SetZ(0.0f);
        mOrientation.Apply(offset, turned);
        slot.mUnit = unit;
        slot.mLocation.SetX(location.GetX() + turned.GetX());
        slot.mLocation.SetY(location.GetY() + turned.GetY());
        slot.mLocation.SetZ(location.GetZ() + turned.GetZ());
        slot.mFacing = GetFacing();
        slots.push_back(slot);
        if (i % mPerRow == last) {
            row++;
            depth++;
            if (mGapAfter != 0 && row % mGapAfter == 0) {
                row++;
                depth++;
            }
        }
    }
}
