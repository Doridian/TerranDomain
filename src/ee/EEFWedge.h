// EEFWedge: the units stand in wedges, one behind the other, their points ahead.
#ifndef EE_EEFWEDGE_H
#define EE_EEFWEDGE_H

#include "EEFormation.h"

class EEFWedge : public EEFormation {
public:
    EEFWedge(EEFormationKind kind, float spacing, float angle, U32 perWedge);
    virtual ~EEFWedge();
    virtual void FUN_004d7235(std::vector<EEComplexUnit *> &units, std::vector<EEFormationSlot> &slots);

    GEVector mLeft;                     // 60  from one unit to the next on the left side
    GEVector mRight;                    // 6c
    float mSpacing;                     // 78  in units' sizes
    float mDepth;                       // 7c  from one wedge to the next
    U32 mPerWedge;                      // 80
};

ASSERT_SIZE(EEFWedge, 0x84);

class EEFDeepWedge : public EEFWedge {
public:
    EEFDeepWedge();
    virtual ~EEFDeepWedge();
};

class EEFShallowWedge : public EEFWedge {
public:
    EEFShallowWedge();
    virtual ~EEFShallowWedge();
};

#endif
