// EEAIAStarPathAreaGoal: finds the tiles of a path area: those of one continent and one kind
// that hang together. It's also for what ships reach, and what walks: areas of areas.
// docs/PATHFINDING.md.
#ifndef EE_EEAIASTARPATHAREAGOAL_H
#define EE_EEAIASTARPATHAREAGOAL_H

#include "../lle/U2DRectangle.h"
#include "EEAIAStarGoalBase.h"
#include "EEAIAStarPathAreaStorage.h"
#include "EEAIForest.h"
#include "EEAIPathArea.h"
#include "EEMap.h"

#include <map>
#include <vector>

class RTSTile;

class EEAIAStarPathAreaGoal : public EEAIAStarGoalBase<EEAIAStarPathAreaStorage, EEMap> {
public:
    enum { kIsUniform = true };
    // what it finds (our names)
    enum { kFindAreas = 0, kFindShipAreas = 1, kFindLandAreas = 2 };

    EEAIAStarPathAreaGoal();
    virtual ~EEAIAStarPathAreaGoal();

    void FUN_0041b3dc();                                        // after a search: notes which tiles it found
    void FUN_0041b470();                                        // makes an area of them, and a forest
    void FUN_0041b8a6();                                        // or gives the areas there their mShipArea or mLandArea
    bool FUN_0041d4a0(S32 x, S32 y, bool isEnd);                // whether a tile belongs to it; the first one decides the kind
    bool FUN_0041c26d(RTSTile *tile, S32 x, S32 y, bool isEnd);
    // whether a tile is of a continent's kind, for what moves; the first one decides it.
    // Shallow water is of the kind that the last argument says, a dock is water
    static bool FUN_0041b627(RTSTile *tile, EEMap *map, S32 x, S32 y, unsigned char *kind, bool isShallowWater);
    EEAIPathArea *FUN_0041c55f(U32 x, U32 y) const;             // the area of a tile, from mTileAreas

    std::map<U16, EEAIPathArea *> mAreas;           // 30  those found, by their ids
    std::map<U16, EEAIForest *> mForests;           // 3c  and by their numbers
    std::vector<U2DPoint<S32> > mTiles;             // 48  of the present one
    U2DRectangle<S32> mBounds;                      // 58
    EEAIPathArea **mTileAreas;                      // 68  of each tile, for the other two searches
    S32 mUnitID;                                    // 6c  the building's, or -1
    U32 mPlayerNumber;                              // 70  whose wall or gate it is
    U32 mWidth;                                     // 74  mTileAreas'
    S32 mCount;                                     // 78  how many tiles it will be
    S32 mTreeCount1;                                // 7c  how many trees of each kind
    S32 mTreeCount2;                                // 80
    S32 mTreeCount3;                                // 84
    U16 mContinent;                                 // 88  the number of its continent, or 0
    unsigned char mContinentKind;                   // 8a  kContinentLand and so on, or 0
    U16 mForest;                                    // 8c  the present one's number
    U16 mNextForest;                                // 8e
    U16 mNextArea;                                  // 90
    U32 mAreaKind;                                  // 94  kPathAreaLand and so on
    U32 mWhat;                                      // 98  kFindAreas and so on
    U16 mNumber;                                    // 9c  the last ship or land area
};

ASSERT_SIZE(EEAIAStarPathAreaGoal, 0xa0);

#endif
