// EEFCircle: the units stand in a circle, facing its middle or away from it.
#ifndef EE_EEFCIRCLE_H
#define EE_EEFCIRCLE_H

#include "EEFormation.h"

enum EEFCircleFacing {
    kFacingFormation,                   // all as the formation says
    kFacingInward,
    kFacingOutward
};

class EEFCircle : public EEFormation {
public:
    EEFCircle(EEFCircleFacing facing, EEFormationKind kind);
    virtual ~EEFCircle();
    virtual void FUN_004d7235(std::vector<EEComplexUnit *> &units, std::vector<EEFormationSlot> &slots);

    float GetLeastRadius() const { return mLeastRadius; }
    void SetLeastRadius(float radius) { mLeastRadius = radius; }

    float mHalfTurn;                    // 60  pi
    float mUnknown64;                   // 64  0.5
    float mUnknown68;                   // 68  0.5
    float mLeastRadius;                 // 6c
    EEFCircleFacing mDirection;         // 70
    bool mUnknown74;                    // 74
};

ASSERT_SIZE(EEFCircle, 0x78);

class EEFInwardCircle : public EEFCircle {
public:
    EEFInwardCircle() : EEFCircle(kFacingInward, kFormationInwardCircle) {}
};

class EEFOutwardCircle : public EEFCircle {
public:
    EEFOutwardCircle() : EEFCircle(kFacingOutward, kFormationOutwardCircle) {}
};

#endif
