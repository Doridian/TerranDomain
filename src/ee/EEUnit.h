// EEUnit: a unit of the game's: a person, a building, an animal, a tree or a
// rock. One that does nothing by itself, a tree or an ore deposit, is just
// this: a simple unit. The rest are EEComplexUnits. "Units\EEUnit.cpp".
//
// The player is the engine's in RTSUnit, but always the game's own: GetPlayer.
#ifndef EE_EEUNIT_H
#define EE_EEUNIT_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/U2DPoint.h"
#include "../lle/UString.h"
#include "RTSUnit.h"

#include <stdio.h>

class EETechTreeNode;
class EEComplexUnit;
class EEGraphicObject;
class EEPlayer;
class EETechTreeNode;
class EEUnitClass;
class EEUnitClassUpgrade;
class GE3DPoint;

class EEUnit : public RTSUnit {
public:
    EEUnit();
    virtual ~EEUnit();
    virtual void FUN_00628b8e();                                    // frees it: what it loaded and its lists
    virtual void FUN_006163f3(RTSUnit *other);
    virtual void FUN_005f3467();
    virtual void FUN_00628bf7(UWideString &text);
    virtual void FUN_00628c45(UWideString &text);
    virtual S32 FUN_00628d9e(U32 major, U32 minor, FSFile &file);
    virtual void FUN_00628f9a();
    virtual void FUN_005f34b5();
    virtual S32 FUN_00628e89(U32 major, U32 minor);
    virtual S32 FUN_00628e8e(U32 major, U32 minor, FSFile &file);
    virtual void FUN_00628bc6();
    virtual void FUN_00628d98();
    virtual void FUN_0061637d(bool isPreloading);                   // the same as FUN_00628b8e
    virtual void FUN_005ea210(S32 x, S32 y);                        // starts to see from there
    virtual bool FUN_0061648e();
    virtual void FUN_005eb579(FILE *file, S32);                     // all of it, for the out of sync dump
    bool FUN_0046efcf();                        // whether it only marks a place: 223 or 260
    virtual bool FUN_006167c7(EEUnit *other);                      // whether other may stand where it stands
    virtual S32 FUN_00616808(U32 parts);                           // a checksum of parts of it
    // a tile within distance of it that is on land if isLand (false finds none: no continent is of kind 0)
    virtual U2DPoint<S32> FUN_00616a49(bool isLand, S32 distance);
    virtual EEGraphicObject *FUN_006178fb();
    virtual bool FUN_005f3487();
    virtual void FUN_00616b0c(GE3DPoint &location);                 // the middle of its tile
    // it dies: with its sound and effect, and perhaps leaving nothing
    virtual void FUN_00616c31(bool isSeen, bool, bool);
    virtual void FUN_00616bf5(bool isPreloading);                   // loads its class's media
    virtual void FUN_005ef0e4(S32 x, S32 y);                        // stops seeing from there
    virtual S32 FUN_00616e4d(U32 major, U32 minor);                 // after loading its class
    virtual void FUN_006172bc(EEUnit *attacker, S32 damage, U32 player, S32 kind);
    virtual void FUN_006178f0(S32 x, S32 y, S32 newX, S32 newY);    // it goes to another tile

    static EEUnit *FUN_00616776(EEUnitClass *unitClass, S32 x, S32 y, EEPlayer *player);
    static EEUnit *FUN_006167ab();

    EETechTreeNode *FUN_0040dce7();                                 // the technology that makes it
    U2DPoint<S32> FUN_00409823() const;                             // its tile
    EEUnitClass *GetClass() const { return mClass; }
    EEUnitClass *FUN_005e7c22() const { return mClass; }            // the same, never inline
    EEUnitClassUpgrade *GetUpgrade() const { return mUpgrade; }
    S32 GetHitPoints() const { return mHitPoints; }                 // (our name)
    S32 GetResourceAmount() const { return mResourceAmount; }
    EEPlayer *GetPlayer() const { return (EEPlayer *)mPlayer; }
    EEComplexUnit *GetComplexUnit() const { return mComplexUnit; }
    U32 GetResource() const { return mResource; }
    void SetResource(U32 resource)                                  // (our name)
    {
        if (mResource != resource)
            mResource = resource;
    }
    void SetResourceAmount(S32 amount)
    {
        if (mResourceAmount != amount)
            mResourceAmount = amount;
    }

    bool FUN_0046efcf() const;                                      // whether it's just a waypoint or a point of a path
    void FUN_0061624b(S32 amount);                                  // gives it a resource
    // whether it can gather from another unit
    bool FUN_00616255(EEUnit *from, U32 x, U32 y, bool isKnown, bool evenIfEmpty);
    float FUN_00545a2a(EEUnit *other);                              // the square of how far they are apart
    float FUN_0061680d(EEUnit *other, S32 *x, S32 *y);              // the same, and the tile of other that's nearest
    void FUN_00616b33(EEUnitClass *unitClass, S32 x, S32 y, EEPlayer *player);  // starts a simple unit
    void FUN_00616b8a(EEUnitClass *unitClass, EEPlayer *player);    // starts a complex unit
    void FUN_00616bdd();
    void FUN_00616f30(S32 hitPoints);
    void FUN_00616f9d(S32 x, S32 y, bool isInWorld);                // puts it on a tile
    void FUN_0061724d(S32 amount);                                  // takes a resource from it
    void FUN_00617841(EEUnit *by);

    EEUnitClass *mClass;                // 2c
    EEComplexUnit *mComplexUnit;        // 30  itself, or NULL for a simple unit
    EEUnitClassUpgrade *mUpgrade;       // 34  its class as its player has it
    U32 mResource;                      // 38  the kind it has or carries, 0 for none
    S32 mHitPoints;                     // 3c
    S32 mResourceAmount;                // 40
    union {
        struct {
            unsigned char mUnknown44Turn : 2;   // 44  the second, of three, it looks around in
            unsigned char mUnknown44_2 : 2;
            unsigned char mUnknown44_4 : 1;     // it has been put on a tile
            unsigned char mUnknown44_5 : 1;     // something stands next to it
        };
        unsigned char mFlags;
    };

    // names of what is saved, used by none
    static UString DAT_00941828;
    static UString DAT_00941810;
};

ASSERT_SIZE(EEUnit, 0x48);

#endif
