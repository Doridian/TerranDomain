// EEDoppelganger: what a player remembers of a unit that is on a tile he
// doesn't see any more: a building, a tree or a deposit stays as he last saw it. The tiles
// it stands on have it in their list, and it keeps a reference to the unit, so
// that a unit that's gone lasts as long as somebody remembers it. This
// one is all there is for a simple unit, one tile in size; the others have an EEComplexDoppelganger.
// EEDoppelgangerManager makes them. docs/OBJECTS.md, "Doppelgangers".
#ifndef EE_EEDOPPELGANGER_H
#define EE_EEDOPPELGANGER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/FSRestorable.h"

#include <stddef.h>

class EEComplexDoppelganger;
class EEGraphicObject;
class EEPlayer;
class EEUnit;
class GETransformation;
class RTSPlayer;
class RTSTile;

class EEDoppelganger : public FSRestorable {
public:
    EEDoppelganger();
    virtual S32 Load(U32 majorVersion, U32 minorVersion, FSFile *file);
    virtual S32 RepairPointers(U32 majorVersion, U32 minorVersion);     // finds the unit, the player and the tiles
    virtual S32 Save(U32 majorVersion, U32 minorVersion, FSFile *file);
    virtual void FUN_005f3b60(EEUnit *unit, EEPlayer *player, RTSTile *tile);   // remembers a unit as it is now
    virtual void FUN_005f3b99(EEDoppelganger *other, EEPlayer *player, RTSTile *tile);   // what another player remembers
    virtual U32 FUN_00406a76() { return 0; }                            // its animation
    virtual EEComplexDoppelganger *FUN_00406a7a() { return NULL; }      // itself, if it's one
    virtual bool FUN_00406a7d() { return true; }                       // whether it was finished, not being built
    virtual U32 FUN_00406a8e() { return 0; }                            // the frame of its model
    virtual EEGraphicObject *FUN_00406a92();                            // what it looks like
    virtual bool FUN_00406a96() { return false; }                       // the unit's FUN_005f3487
    virtual bool Slot30() { return false; }                             // whether it's an EEComplexDoppelganger
    virtual void FUN_00406a9a(GETransformation &location) {}            // where it is
    virtual float FUN_00406aab();                                       // the scale of its model
    virtual S32 FUN_00406aaf();                                         // its hit points, or what's left of a resource; -1
    virtual RTSTile *FUN_00406a72() { return mTile; }
    virtual S32 FUN_005a9c00();                                         // its tile: -10000 for a simple one
    virtual S32 FUN_00406ab8();
    virtual ~EEDoppelganger();
    virtual void FUN_005f3b21();                                        // lets go of the unit

    void FUN_005f3b15();                                                // clears it
    bool FUN_005f3b52() const;                                          // whether the unit is still valid
    RTSPlayer *FUN_005f3b59() const;                                    // the unit's player
    EEUnit *GetUnit() const { return mUnit; }
    EEPlayer *GetPlayer() const { return mPlayer; }

    RTSTile *mTile;                     // 4  where the unit was
    EEUnit *mUnit;                      // 8  its id while loading
    EEPlayer *mPlayer;                  // c  who remembers it; the number while loading
};

ASSERT_SIZE(EEDoppelganger, 0x10);

#endif
