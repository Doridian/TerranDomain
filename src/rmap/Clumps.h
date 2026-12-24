// EEClumps: grows clumps of tiles from their centers in a grid, a tile at a
// time and at random, each up to its size. What a tile may be and what is done
// with it is up to the classes below it: the land of a player or a neutral
// (EELandClumps, EEIslandClumps), its flat parts (EEFlatClumps) and forests
// (EETreeClumps). docs/RANDOMMAP.md has the steps and the draws.
//
// The classes' names are RTTI's, the virtual functions' ours.
#ifndef RMAP_CLUMPS_H
#define RMAP_CLUMPS_H

#include "../common/RandomMap.h"
#include "../lle/GEVector.h"

struct TilePosition {
    S32 x;
    S32 y;
};

class EEClumps {
public:
    EEClumps(RandomMap &map, BoolGrid &taken, float chaos, U32 count, U32 tiles, U32 tilesPerClump,
             std::vector<S32> &radii);
    virtual ~EEClumps();

    virtual void Start(const GE2DPoint &position);  // the first clump's center
    virtual bool IsAvailable(S32 x, S32 y);         // for this kind of clump
    virtual void ClearBorder();
    virtual bool StartClump(const GE2DPoint &center);
    virtual bool IsTaken(U32 x, U32 y);
    virtual bool IsFree(U32 x, U32 y);
    virtual bool FindNextCenter();
    virtual void AddTile(S32 x, S32 y, bool take);
    virtual void AddClump();                        // for the tiles the current one has no room for

    bool FUN_100073a5();                            // adds a tile; false: none left to grow from
    void FUN_1000779b();                            // grows them all
    bool FUN_1000788f();                            // one step of that; false: all done
    U32 FUN_10007783();                             // the tiles added

    U32 GetCount() { return mCount; }
    U32 GetAdded(U32 clump) { return mAdded[clump]; }
    const GE2DPoint &GetCenter(U32 clump) { return mCenters[clump]; }
    const std::vector<GE2DPoint> &GetTiles() { return mTiles; }

protected:
    bool FUN_10007a8d(U32 x, U32 y);
    bool FUN_10007b0d(U32 x, U32 y);                // on the map

    GEVector mDirection;                            // from one center to the next
    std::vector<GE2DPoint> mCenters;                // 10
    std::vector<GE2DPoint> mTiles;                  // 20
    std::vector<S32> mWanted;                       // 30 tiles for each clump
    std::vector<S32> mAdded;                        // 40
    std::vector<TilePosition> mBorder;              // 50 the clump's tiles with a free neighbour
    BoolGrid *mTaken;                               // 60
    BoolGrid *mValid;
    std::vector<S32> *mRadii;
    URandom *mRandom;
    URandomIntegers *mRandomIntegers;               // 70
    RandomMap *mMap;
    float mChaos;                                   // 0: the centers are on a line, 1: in any direction
    S32 mWidth;
    S32 mHeight;                                    // 80
    U32 mSize;
    U32 mCurrent;
    U32 mTilesPerClump;
    U32 mCount;                                     // 90
    U32 mMaxIterations;
    bool mIsStarted;

private:
    void FUN_100076ce(const GE2DPoint &position, bool take);
    void FUN_1000771b(S32 x, S32 y);                // out of the border
    void FUN_1000775d();
    void FUN_100079d6();
    bool FUN_10007a3a(S32 x, S32 y);                // has it a free neighbour
    bool FUN_10007b42(S32 x, S32 y);
    bool FUN_10007e4a();                            // a random next center
    void FUN_10008104(S32 x, S32 y);                // the neighbours that have none any more
};

#endif
