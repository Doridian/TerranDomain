// EECalamityClass: a kind of calamity, of which a subclass each knows what it
// does. EECalamityManager has them and those that are going on. They aren't
// decompiled yet: this is only what orders need of them.
#ifndef EE_EECALAMITYCLASS_H
#define EE_EECALAMITYCLASS_H

#include "../common/Types.h"

class EECalamityClass;
class EEComplexUnit;
class EEUnit;
class GE3DPoint;

class EECalamityManager {
public:
    static EECalamityManager *FUN_0040cebd();                   // the only one, made when it's first needed

    bool FUN_004a8df4(S32 calamity, U32 sourceID, U32 player);  // starts one where the source is
    bool FUN_004a8e46(S32 calamity, U32 sourceID, S32 x, S32 y, U32 player);    // on a tile
    bool FUN_004a8f05(S32 calamity, U32 sourceID, U32 targetID, U32 player);    // on a unit
    EECalamityClass *FUN_004a8fb7(const U32 &calamity);         // NULL without
};

class EECalamityClass {
public:
    virtual ~EECalamityClass();
    virtual void Slot04() = 0;
    virtual void Slot08() = 0;
    virtual S32 Slot0c();
    virtual S32 FUN_004a8a22();                                 // the power it takes
    virtual S32 Slot14() = 0;                                   // what it's cast on: 1 nothing, 2 a tile, 3 a unit
    virtual void FUN_004a8a26(S32, S32, S32, S32);
    virtual U32 FUN_004a8a2c();
    virtual void Slot20() = 0;
    virtual void Slot24() = 0;
    virtual void Slot28(S32, S32);
    virtual void Slot2c(S32);
    virtual void Slot30(EEComplexUnit *unit, S32 x, S32 y);     // before it's cast
    virtual void Slot34(S32);
    virtual void Slot38() = 0;
    virtual S32 FUN_004a8952(EEComplexUnit *unit, GE3DPoint &location, S32 x, S32 y, bool, EEUnit *target);   // why it can't be cast, 0 if it can

    unsigned char mUnknown4[0x18];
    U32 mUnknown1c;                                             // 1c how far, in tiles
};

#endif
