// EEGhostUnit: the picture of a building that a player is placing: under the
// mouse, green where it can stand and red where it can't, each tile below it by
// itself. An airport and its runway, a farm at a granary and a gate are several
// of them, all in EEWorld::mUnknown9c0. docs/OBJECTS.md has more.
#ifndef EE_EEGHOSTUNIT_H
#define EE_EEGHOSTUNIT_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/GETransformation.h"
#include "../lle/U2DPoint.h"

#include <vector>

class EEGraphicObject;
class EEPlayer;
class EEUnitClass;
class ESChecksum;
class FSFile;
class GE2DPoint;

const S32 kGhostTiles = 12;             // the most that one covers, both ways

class EEGhostUnit {
public:
    EEGhostUnit(U32 unitClass, EEPlayer *player, bool isLoaded);
    virtual ~EEGhostUnit();
    virtual void GetChecksum(ESChecksum &checksum) const;       // 005f4c14
    virtual S32 Load(U32 majorVersion, U32 minorVersion, FSFile *file); // 005f4ce0, the numbers instead of the pointers
    virtual S32 Save(U32 majorVersion, U32 minorVersion, FSFile *file); // 005f4d68

    void FUN_005f3e48();                // whether a dock can be there: on water, with land beside it
    void FUN_005f4064();                // whether a part of another building can: only on one that takes it
    void FUN_005f4189();                // whether it can be there
    void FUN_005f436f();                // whether a volcano can
#ifdef PORT
    void CheckAtSpace();                // whether a building at the edge of space can, which it turns to space (our name)
#endif
    void FUN_005f459c();                // clears it
    KEPT FUN_005f4c8b() const;         // half its size, rounded up
    void FUN_005f4db7(S32 animation);   // looks as at the start of an animation
    EEGraphicObject *FUN_00506208() const;      // its player's graphic of the class
    EEUnitClass *&GetClass() { return mClass; }    // (our name)
    KEPT FUN_00506227() const;                 // and its player's scale of it

    GETransformation mLocation;                 // 4
    // the ground's height at the corners of its tiles, by x and then y
    float mHeights[kGhostTiles][kGhostTiles];   // 44
    S32 mTileX;                                 // 284 the middle one
    S32 mTileY;                                 // 288
    S32 mFrame;                                 // 28c
    S32 mAnimation;                             // 290 a gate's or a wall's piece
    EEPlayer *mPlayer;                          // 294
    EEUnitClass *mClass;                        // 298
    S32 mUnitSet;                               // 29c of what it goes on, for a class of type 24
    bool mIsFree[kGhostTiles][kGhostTiles];     // 2a0 each tile
    bool mCanBeThere;                           // 330 all of it
    bool mIsLoaded;                             // 331 its graphic is loaded without it
};

ASSERT_SIZE(EEGhostUnit, 0x334);

// those that replace all that there are
void FUN_005f4608(const GE2DPoint &, U32 unitClass, EEPlayer *player, float angle, bool isAlone);     // for a building, a farm at its granary too
void FUN_005f47f4(float angle, EEUnitClass *unitClass, EEPlayer *player);               // for a gate
// for a wall: a part at each tile
void FUN_005f4a1c(std::vector<U2DPoint<S32> > &tiles, std::vector<S32> &models, S32 technology, EEPlayer *player, float angle);
void FUN_00629d75(std::vector<U2DPoint<S32> > &tiles, S32 technology, U32 player);     // chooses the parts, too

void FUN_005f4d1c(EEGhostUnit *ghost, U32 index);           // moves a farm to its place around the granary
void FUN_005f4dda(const GE2DPoint &mouse);                  // moves a building's
void FUN_005f5224(const GE2DPoint &mouse, S32 &direction);  // moves a gate's; it takes the direction of a wall

#endif
