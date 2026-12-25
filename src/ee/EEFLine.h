// EEFLine: the units stand in rows, one behind the other. The four kinds
// differ in how long the rows are and how far apart the units.
#ifndef EE_EEFLINE_H
#define EE_EEFLINE_H

#include "EEFormation.h"

class EEFLine : public EEFormation {
public:
    EEFLine(EEFormationKind kind, float spacing, float stagger, S32 perRow, S32 rowsTogether);
    virtual ~EEFLine();
    virtual void FUN_004d7235(std::vector<EEComplexUnit *> &units, std::vector<EEFormationSlot> &slots);

    float *mOffsets;                    // 60  of a row's units to the side, from the middle out
    float mSpacing;                     // 64  in units' sizes
    float mStagger;                     // 68  how far every other row stands to the side
    S32 mPerRow;                        // 6c
    S32 mGapAfter;                      // 70  every so many rows one is left out
};

ASSERT_SIZE(EEFLine, 0x74);

class EEFShortLine : public EEFLine {
public:
    EEFShortLine();
    virtual ~EEFShortLine();
};

class EEFLongLine : public EEFLine {
public:
    EEFLongLine();
    virtual ~EEFLongLine();
};

class EEFLooseLine : public EEFLine {
public:
    EEFLooseLine();
    virtual ~EEFLooseLine();
};

class EEFStaggeredLine : public EEFLine {
public:
    EEFStaggeredLine();
    virtual ~EEFStaggeredLine();
};

#endif
