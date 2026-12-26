// EEAIChokePoint: where land is narrow. docs/PATHFINDING.md.
#ifndef EE_EEAICHOKEPOINT_H
#define EE_EEAICHOKEPOINT_H

#include "EEAIArea.h"

class EEAIChokePoint : public EEAIArea {
public:
    EEAIChokePoint();
    virtual ~EEAIChokePoint();

    void FUN_00420522(const std::vector<S32> &owners);          // adds these to its list

    std::vector<S32> mUnknown68;                // 68  in order, each once
    S32 mNumber;                                // 78
    U16 mContinent;                             // 7c  its number
};

ASSERT_SIZE(EEAIChokePoint, 0x80);

#endif
