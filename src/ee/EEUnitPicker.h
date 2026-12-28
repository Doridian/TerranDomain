// EEUnitPicker: which units are at a place of the screen. The graphics thread
// puts in what it draws, with its model; the other threads ask what is under the
// mouse or in a rectangle.
#ifndef EE_EEUNITPICKER_H
#define EE_EEUNITPICKER_H

#include "../common/Types.h"
#include "../lle/GE3DPlane.h"
#include "../lle/GEPhysicalModel.h"
#include "../lle/GEViewport.h"
#include "../lle/TSLocks.h"

#include <vector>

class EEComplexUnit;
class EEPlayer;
class EEUnit;
class GE2DPoint;
class GERectangle;

class EEUnitPicker {
public:
    // Pick::mPriority: of two that are equally far, the greater is taken
    enum {
        kPickOther,
        kPickBuilding,                          // or a wall
        kPickTree,
        kPickMine,
        kPickFriend,
        kPickGathered,                          // a resource, when gatherers are asked for
        kPickEnemy
    };

    EEUnitPicker(U32 size);
    virtual ~EEUnitPicker();

    bool FUN_0050e57f(EEUnit *unit) const;      // whether it's there already
    // those in a rectangle, of a player and a class if they aren't 0: either the
    // units or, if there are none, one of the buildings; with a class, both. Male
    // and female citizens count as one class
    void FUN_0050f589(const GERectangle &rectangle, EEPlayer *player, U32 unitClass, std::vector<U32> &unitIDs);
    // the same for the editor: also what isn't a unit that lives, and always all
    void FUN_0050f45a(const GERectangle &rectangle, U32 unitClass, std::vector<U32> &unitIDs);
    // the one under the mouse, with a reference more
    EEUnit *FUN_0050ec37(const GE2DPoint &mouse, bool isGathering);

    // the unit is drawn there, for what's under the mouse
    void FUN_0050f6e2(EEUnit *unit, const GETransformation &place, float opacity);
    void FUN_0050f5ef();                        // empties it
    void FUN_0050f663();                        // the same, and takes over how the camera stands
    // while a frame's units are put in it (our names)
    void Begin()
    {
        mLock->Enter();
        FUN_0050f663();
    }
    void End() { mLock->Leave(); }

    // (our names)
    struct Entry {
        GEPhysicalModel mModel;
        EEUnit *mUnit;
    };
    struct Pick {
        float mDistance;                        // 0 at the front of what is seen, 1 at the rear
        U32 mPriority;                          // FUN_0050e34b's
        U32 mPlainPriority;                     // the same without gathering
        U32 mIndex;                             // of mEntries
        bool mIsHit;                            // the mouse is on a triangle of it
        bool mIsNearMiss;                       // it's not, and it's big enough to be aimed at
    };

    std::vector<EEComplexUnit *> mParts;        // 4  the other parts of units that are there
    GEViewport mViewport;                       // 14
    TSCriticalSection *mLock;                   // 29c the original's name (its check at 0050e403's constructor)
    Entry *mEntries;                            // 2a0
    U32 mSize;                                  // 2a4
    U32 mCount;                                 // 2a8
    U32 mTransparency;                          // 2ac  DAT_00918ea8.mValues.mUnknown59c of the frame
    bool mIsOrthographic;                       // 2b0

    static EEUnitPicker DAT_009125d8;

private:
    static U32 FUN_0050e34b(EEUnit *unit, bool isGathering);        // which one goes first
    void FUN_0050e5ba(const GERectangle &rectangle, EEPlayer *player, U32 unitClass, std::vector<U32> &unitIDs);
    static bool FUN_0050e813(const GEPhysicalModel &model, const std::vector<GE3DPlane> &planes);
    static bool FUN_0050e9e9(GEModel *model, const GETransformation &location, U32 frame, U32 lod,
                             const std::vector<GE3DPlane> &planes);
    void FUN_0050f691(EEComplexUnit *unit);     // keeps the other parts of a unit
};

ASSERT_SIZE(EEUnitPicker, 0x2b4);

#endif
