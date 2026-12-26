// EEAIPathSubSector: a node of the path finding's graph: tiles that hang together
// within a square of the map (EEAIPathSector). docs/PATHFINDING.md.
#ifndef EE_EEAIPATHSUBSECTOR_H
#define EE_EEAIPATHSUBSECTOR_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/U2DPoint.h"
#include "../lle/U2DSparseArray.h"

#include <algorithm>
#include <map>
#include <vector>

class EEAIPathSector;
class EEAIPathSubSector;
class EEComplexUnit;

class AStarGraphableObjectBase {
public:
    virtual ~AStarGraphableObjectBase() {}
};

// Two subsectors of another square that go to the same one; which is which isn't known.
typedef std::pair<EEAIPathSubSector *, EEAIPathSubSector *> SubSectorPair;     // (our name)

class EEAIPathSubSector : public AStarGraphableObjectBase {
public:
    EEAIPathSubSector();
    virtual ~EEAIPathSubSector();

    bool Contains(const U2DPoint<S32> &tile) const { return mTiles.Contains(tile); }    // (our name)

    // whether it's a neighbour
    bool FUN_0041e7c3(EEAIPathSubSector *other) const
    {
        return std::find(mNeighbours.begin(), mNeighbours.end(), other) != mNeighbours.end();
    }
    U32 FUN_004a65a9() const { return mNeighbours.size(); }
    EEComplexUnit *FUN_0042e814();                  // the building that it's under, for some kinds
    // what lies between it and a diagonal neighbour, by its id; always false
    bool FUN_0042e988(U16 id, std::vector<SubSectorPair> &between);
    bool FUN_0042e9de(U32 player);                  // whether a gate there lets a player through

    std::multimap<U16, SubSectorPair> mBetween;     // 4   by the diagonal neighbour
    U2DSparseArrayPointContainer mTiles;            // 10
    std::vector<EEAIPathSubSector *> mNeighbours;   // 2c
    U2DPoint<S32> mCenter;                          // 3c  one of its tiles
    EEAIPathSector *mSector;                        // 44
    S32 mTileCount;                                 // 48
    U16 mContinent;                                 // 4c  its number
    U16 mArea;                                      // 4e  the id of its path area
    U16 mID;                                        // 50
    U32 mKind;                                      // 54
    U32 mPlayer;                                    // 58  whose building it's under
    bool mUnknown5c;                                // 5c
};

ASSERT_SIZE(EEAIPathSubSector, 0x60);

#endif
