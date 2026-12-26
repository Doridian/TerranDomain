// EEAIAStarPathSectorGoal: finds the tiles of a subsector: those of one path area in one
// sector that hang together.
// docs/PATHFINDING.md.
#ifndef EE_EEAIASTARPATHSECTORGOAL_H
#define EE_EEAIASTARPATHSECTORGOAL_H

#include "../lle/U2DRectangle.h"
#include "EEAIAStarGoalBase.h"
#include "EEAIAStarPathAreaStorage.h"
#include "EEAIAStarPathSectorStorage.h"
#include "EEAIPathSector.h"
#include "EEAIPathSubSector.h"
#include "EEMap.h"

#include <map>
#include <vector>

class RTSTile;

class EEAIAStarPathSectorGoal : public EEAIAStarGoalBase<EEAIAStarPathSectorStorage, EEMap> {
public:
    enum { kIsUniform = true };

    EEAIAStarPathSectorGoal();
    virtual ~EEAIAStarPathSectorGoal();

    void FUN_0041e8ec();                                        // after a search: notes which tiles it found
    void FUN_0041e990();                                        // makes a subsector of them
    bool FUN_0041d4a0(S32 x, S32 y, bool isEnd);                // whether a tile belongs to it; the first one decides the area
    // the same for a sector that changed, when the tiles' path areas are out of date
    bool FUN_0041ec45(RTSTile *tile, S32 x, S32 y, bool isEnd);

    void SetBounds(const U2DRectangle<S32> &bounds) { mBounds = bounds; }      // (our names)
    void SetSector(EEAIPathSector *sector)
    {
        mSector = sector;
        mSectorBounds = sector->mTiles;
    }

    std::map<U16, EEAIPathSubSector *> mSubSectors; // 30  those found, by their ids
    std::vector<U2DPoint<S32> > mChangedTiles;      // 3c  whose path area is another now
    std::vector<U16> mUnknown4c;                    // 4c
    std::vector<U2DPoint<S32> > mTiles;             // 5c  of the present one
    U2DRectangle<S32> mSectorBounds;                // 6c
    U2DRectangle<S32> mBounds;                      // 7c
    EEAIPathSector *mSector;                        // 8c
    EEAIAStarPathAreaStorage *mAreas;               // 90  the path area of each tile, unless mIsUpdate
    S32 mCount;                                     // 94  how many tiles it will be
    S32 mUnitID;                                    // 98  the building's, or -1
    U32 mPlayerNumber;                              // 9c  whose wall or gate it is
    U16 mUnknowna0;                                 // a0  mUnknowna2 for a forest
    U16 mUnknowna2;                                 // a2  always 0
    S32 mAreaKind;                                  // a4  kPathAreaLand and so on, if mIsUpdate
    U16 mContinent;                                 // a8  the number of its continent, or 0
    unsigned char mContinentKind;                   // aa  kContinentLand and so on, or 0
    U16 mArea;                                      // ac  the id of its path area, or 0
    U16 mID;                                        // ae  the present one's
    S32 mOldAreaKind;                               // b0  its path area's, unless mIsUpdate
    bool mIsUpdate;                                 // b4  the sector changed
};

ASSERT_SIZE(EEAIAStarPathSectorGoal, 0xb8);

#endif
