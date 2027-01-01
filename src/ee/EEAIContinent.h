// EEAIContinent: land, or water, that hangs together, and what's in it.
// docs/PATHFINDING.md.
#ifndef EE_EEAICONTINENT_H
#define EE_EEAICONTINENT_H

#include "EEAIArea.h"

class EEAIPathArea;

// what a continent is (our names)
enum {
    kContinentLand = 1,
    kContinentWater = 2,
    kContinentCliff = 3,
    kContinentOutside = 4,              // beyond the map's edge
#ifdef PORT
    kContinentSpace = 5                 // (The Art of Conquest has it as 4, and the edge as 5)
#endif
};

class EEAIContinent : public EEAIArea {
public:
    EEAIContinent();
    virtual ~EEAIContinent();
    // the same between its shore and another's, if both have one
    virtual bool FUN_0041143b(EEAIArea *other, U2DPoint<S32> &tile, U2DPoint<S32> &othersTile);
    // the tiles of its shore from where there's a way to a path area, or all for 0
    virtual void FUN_004218cb(U16 area, std::vector<U2DPoint<S32> > &tiles);
    // the tiles of its shore that are in reach of ships of one of these areas, or all if there's a 0 among them
#ifdef PORT
    virtual void FUN_004220cb(U16 area, std::vector<U2DPoint<S32> > &tiles, S32 which = 1);     // FUN_00425f9f's
#else
    virtual void FUN_004220cb(U16 area, std::vector<U2DPoint<S32> > &tiles);
#endif
#ifdef PORT
    virtual void FUN_00421946(std::vector<U16> &areas, std::vector<U2DPoint<S32> > &tiles, S32 which = 1);
#else
    virtual void FUN_00421946(std::vector<U16> &areas, std::vector<U2DPoint<S32> > &tiles);
#endif

    U16 GetNumber() const { return mNumber; }                   // (our name)

    void FUN_00421657(U16 area);                                // one more path area
    EEAIPathArea *FUN_0042186b(const U2DPoint<S32> &tile);      // its path area that a tile is in, or NULL
    void FUN_0042210b(U16 area);                                // one less
    void FUN_0042217c(bool isUnique);                           // sorts its shore
    void FUN_0042c31b(U32 chokePoint);                          // one more choke point
    void FUN_0042c361(U16 forest);                              // and forest
    void FUN_0042c3aa(U16 hill);                                // and hill
    void FUN_0042c3f3(U16 forest);                              // one forest less
    void FUN_0041c402(U16 area);                                // one more land area, if it's new
    void FUN_0041c463(U16 area);                                // and ship area

    std::vector<U2DPoint<S32> > mShore;         // 68  its tiles beside another continent (our name)
    std::vector<U32> mChokePoints;              // 78  these are numbers in EEAIContinentManager's lists, in order (our names)
    U32 GetHillCount() const { return mHills.size(); }                   // (our name) ee:0047a519

    std::vector<U16> mForests;                  // 88
    std::vector<U16> mAreas;                    // 98
    std::vector<U16> mHills;                    // a8
    std::vector<U16> mShipAreas;                // b8  the EEAIPathArea::mShipArea of its path areas (our names)
    std::vector<U16> mLandAreas;                // c8  and mLandArea
    unsigned char mKind;                        // d8  kContinentLand and so on
    U16 mNumber;                                // da
};

ASSERT_SIZE(EEAIContinent, 0xdc);

#endif
