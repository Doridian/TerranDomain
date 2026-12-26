// EEFormation: how a group of units stands and walks: a place for each of
// them around a point. The kinds derive from it, each named for its shape.
#ifndef EE_EEFORMATION_H
#define EE_EEFORMATION_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/GE3DPoint.h"
#include "../lle/GETransformation.h"
#include "../lle/UReferenceCounter.h"

#include <vector>

class EEComplexUnit;
class EEGroup;

// The kinds, in the order of the factory's switch.
enum EEFormationKind {
    kFormationShortLine,
    kFormationLongLine,
    kFormationLooseLine,
    kFormationStaggeredLine,
    kFormationDeepWedge,
    kFormationShallowWedge,
    kFormationInwardCircle,
    kFormationOutwardCircle,
    kFormationCount,                    // also: none
    kFormationForce32Bits = 0x7fffffff
};

// A unit's place.
struct EEFormationSlot {
    EEFormationSlot() { mUnit = NULL; mFacing = 0.0f; }
    EEFormationSlot(const GE3DPoint &location, EEComplexUnit *unit, float facing)
        : mLocation(location), mUnit(unit), mFacing(facing) {}

    GE3DPoint mLocation;
    EEComplexUnit *mUnit;               // c
    float mFacing;                      // 10
};

ASSERT_SIZE(EEFormationSlot, 0x14);

class EEFormation : public UReferenceCounter {
public:
    EEFormation(EEFormationKind kind)
    {
        mFacing = 0.0f;
        mKind = kind;
        mUnknown5c = true;
    }
    virtual ~EEFormation() {}
    // the places of a group's units, and of any units, in place of those that slots has
    virtual void FUN_004d7e0b(EEGroup *group, std::vector<EEFormationSlot> &slots);
    virtual void FUN_004d7235(std::vector<EEComplexUnit *> &units, std::vector<EEFormationSlot> &slots) = 0;

    static EEFormation *FUN_004d7cfc(EEFormationKind kind);     // makes one, or NULL

    void SetLocation(const GE3DPoint &location) { mLocation = location; }
    void SetFacing(float facing)
    {
        mFacing = facing;
        mOrientation.SetOrientationYPR(facing, 0.0f, 0.0f);
    }
    float GetFacing() const { return mFacing; }

    GETransformation mOrientation;      // 8   where its front is
    GE3DPoint mLocation;                // 48  its middle, or the middle of its first row
    float mFacing;                      // 54  the units'
    EEFormationKind mKind;              // 58
    bool mUnknown5c;                    // 5c  true
};

ASSERT_SIZE(EEFormation, 0x60);

#endif
