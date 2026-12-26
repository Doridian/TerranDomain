// EEAIHill: high ground. docs/PATHFINDING.md.
#ifndef EE_EEAIHILL_H
#define EE_EEAIHILL_H

#include "EEAIArea.h"

class EEAIHill : public EEAIArea {
public:
    EEAIHill()
    {
        mContinent = 0;
        mNumber = 0;
    }
    virtual ~EEAIHill() {}

    U16 mContinent;                             // 68  its number
    U16 mNumber;                                // 6a
};

ASSERT_SIZE(EEAIHill, 0x6c);

#endif
