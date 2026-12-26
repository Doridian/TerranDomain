// EEAIForest: trees that stand beside each other. docs/PATHFINDING.md.
#ifndef EE_EEAIFOREST_H
#define EE_EEAIFOREST_H

#include "EEAIArea.h"

class EEUnitClass;
class RTSTile;

class EEAIForest : public EEAIArea {
public:
    EEAIForest();
    virtual ~EEAIForest() {}
    virtual bool FUN_004116bc(const U2DPoint<S32> &tile);           // takes a tile away, and its tree

    U16 GetNumber() const { return mNumber; }                       // (our names)
    U16 GetContinent() const { return mContinent; }
    bool FUN_0042c935(const U2DPoint<S32> &tile, S32 distance, S32 count);  // marks some of its trees near a tile
    void FUN_0042ca9d();                                            // finds mTreeKind

    S32 mTreeKind;                              // 68  1 to 3, of which it has the most (our name)
    S32 mTreeCounts[3];                         // 6c  how many of each kind (our name)
    U32 mUnknown78;                             // 78
    U32 mUnknown7c;                             // 7c  a time
    U16 mContinent;                             // 80  its number
    U16 mNumber;                                // 82
};

ASSERT_SIZE(EEAIForest, 0x84);

S32 FUN_0042ca21(RTSTile *tile);                // the kind of the tree on a tile, or 0
S32 FUN_0042ca4f(EEUnitClass *unitClass);       // the kind of a class of trees, 1 to 3, or 0

#endif
