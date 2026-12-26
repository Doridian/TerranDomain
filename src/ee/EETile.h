// EETile: the game's part of a tile: what kind of ground it is by its height, and
// what players remember of the units on it.
#ifndef EE_EETILE_H
#define EE_EETILE_H

#include "../lle/UMemoryPool.h"
#include "EEDoppelganger.h"
#include "RTSTile.h"

#include <vector>

class EETUnitList : public RTSTUnitList {
};

ASSERT_SIZE(EETUnitList, 0xc);

class EETile : public RTSTile {
public:
    EETile() : RTSTile(0.0f) {}
    virtual ~EETile();
    virtual U32 FUN_00519e7b(U32 playerCount);
    virtual S32 FUN_00519eb8(U32 major, U32 minor, FSFile *file, U32 playerCount);
    virtual void FUN_00519ef5(FILE *file, U32 playerCount);
    virtual S32 FUN_00519ff7(FSFile *file, U32 playerCount);
    // the kind that the terrain's texture stands for; under water the depth decides
    virtual void FUN_0051a04e(U32 terrainType, const U2DPoint<S32> &at, RTSMap *map);
    virtual RTSTUnitList *FUN_00516bc1(RTSUnit *unit, RTSTUnitList *next);
    virtual void FUN_00519e6a(RTSTUnitList *unit);

    static void FUN_00516bdf();                                     // the units' places: prints how many, and frees them
    static bool FUN_005170af(U32 itemsPerChunk, U32 maximumChunks); // makes room for them

    U32 FUN_00404c70() const { return mDoppelgangers.size(); }
    EEDoppelganger *GetDoppelganger(U32 index) const { return mDoppelgangers[index]; }
    EEDoppelganger *GetDoppelgangerAt(U32 index) { return mDoppelgangers[index]; }     // the same, not const (our name)
    void FUN_00516bb1(EEDoppelganger *doppelganger);                // adds one
    void FUN_00516d09(EEDoppelganger *doppelganger);                // takes it away

    std::vector<EEDoppelganger *> mDoppelgangers;   // 18  of the units on it, for those who don't see them

    static UMemoryPool<EETUnitList> DAT_00913038;
};

ASSERT_SIZE(EETile, 0x28);

#endif
