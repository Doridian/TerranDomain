// EECalamityClass: a kind of calamity, a row of db\dbcalamity.dat. A subclass
// each (EECC*) knows what it does. Three between them say what it's cast on:
// nothing, a place or a unit.
#ifndef EE_EECALAMITYCLASS_H
#define EE_EECALAMITYCLASS_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"

class EECalamity;
class EEComplexUnit;
class EEContagionFunctor;
class EEPlayer;
class EESoundObject;
class EEUnit;
class GE3DPoint;
class GETransformation;
struct DbCalamityRow;

// EECalamityClass::mClassEnum: the row's class_type (our names, after the classes, but for
// keectVolcano, which the condition of the check at 00600c6c names)
enum {
    kCalamityEarthquake = 3,
    kCalamityHurricane = 4,
    kCalamityPlague = 7,
    kCalamityLeprosy = 8,
    keectVolcano = 9,
    kCalamityFire = 10,
    kCalamityMorale = 13,
    kCalamityTimeWarp = 14,
    kCalamityTeleport = 15,
    kCalamityAreaEffect = 16,
    kCalamityExtraDamage = 17
};

// Slot14: what it's cast on (our names)
enum {
    kCalamityOnNothing = 1,
    kCalamityOnTile = 2,
    kCalamityOnUnit = 3
};

// EECalamity::mEffectHandle (our names; a struct, since the original compares it
// with a constant in memory)
struct EffectHandle {
    U32 mID;
};
static const EffectHandle kNoEffect = { 0 };
const S32 kCalamityIsOver = 7;          // Slot38, FUN_004a8815: the manager ends it (our name)

class EECalamityClass {
public:
    EECalamityClass();
    virtual ~EECalamityClass();
    virtual bool Slot04(EECalamity *calamity) = 0;              // begins one; whether it could
    virtual void Slot08(EECalamity *calamity) = 0;              // ends one
    virtual EEContagionFunctor *Slot0c() { return 0; }         // what it does to units: for a loaded game
    virtual S32 FUN_004a8a22() { return mPower; }               // the power it takes
    virtual S32 Slot14() = 0;                                   // what it's cast on
    // the ID of the unit under the mouse, or -1
    virtual S32 FUN_004a8a26(const GE3DPoint &location, S32 x, S32 y, bool isOnMap) { return -1; }
    virtual S32 FUN_004a8a2c() { return mField_e0; }
    virtual void Slot20(const DbCalamityRow &row) = 0;
    virtual void Slot24(EECalamity *calamity) = 0;              // a new one gets what only its class knows
    virtual void Slot28(EEPlayer *player, bool used) {}         // references its media
    virtual void Slot2c(EECalamity *calamity) {}                // it's loaded
    virtual void Slot30(EEComplexUnit *unit, S32 x, S32 y) {}   // before it's cast
    virtual void Slot34(EEPlayer *player) {}                    // lets go of the media
    virtual S32 Slot38(EECalamity *calamity, float milliseconds) = 0;   // a tick
    // why it can't be cast, 0 if it can: 1 not at all, 2 for an effect against it
    virtual S32 FUN_004a8952(EEComplexUnit *unit, UNCHANGED GE3DPoint &location, S32 x, S32 y, bool isCasting, EEUnit *target);
    virtual S32 FUN_004a8922(EEUnit *target, S32 x, S32 y, bool isCasting);     // the same without who casts it

    // the time it has been there; what it does to those it has caught has a tick, too
    virtual S32 FUN_004a8815(EECalamity *calamity, float milliseconds, S32 contagion);
    // a sound of it is as loud as the camera is near (volume 0 to 1, -1: as it is)
    virtual void FUN_004a8874(EECalamity *calamity, EESoundObject *sound, float volume, float reach, bool isFirst);

    void FUN_00474e82(EECalamity *calamity, float milliseconds);     // nothing
    void FUN_004a87b0(const DbCalamityRow &row);

    float mDuration;                                            // 4  milliseconds
    S32 mClassEnum;                                             // 8
    U32 mUnitStatus;                                            // c  the bits of mUnknown250 of a unit that has it
    S32 mField_e0;                                              // 10 these are as in the row
    // these are our names
    S32 GetNameString() const { return mNameString; }
    S32 GetIndex() const { return mIndex; }

    S32 mNameString;                                            // 14
    S32 mIndex;                                                 // 18 its row
    S32 mRange;                                                 // 1c how far, in tiles
    S32 mPower;                                                 // 20
    bool mField_e8;                                             // 24
    bool mField_d1;                                             // 25 there are area effects against it
};

ASSERT_SIZE(EECalamityClass, 0x28);

// makes a unit for a calamity: its player's (NULL without such a class)
EEUnit *FUN_004a9492(EECalamity *calamity, U32 unitClass, const GETransformation &location, S32 player);

// one that is where who casts it is
class EEGlobalCalamityClass : public EECalamityClass {
public:
    EECalamity *FUN_004a943a(EEComplexUnit *originatingUnit);   // a new one
};

// one that is at a place
class EELocationCalamityClass : public EECalamityClass {
public:
    virtual S32 Slot14() { return kCalamityOnTile; }
    virtual S32 FUN_004a8952(EEComplexUnit *unit, UNCHANGED GE3DPoint &location, S32 x, S32 y, bool isCasting, EEUnit *target);
    virtual bool Slot4c(EEComplexUnit *unit, S32 x, S32 y) = 0; // whether it can be there

    void FUN_004ab59a(EECalamity *calamity, GE3DPoint &location);   // where who casts it is, or it without

    EECalamity *FUN_004afb29(const GE3DPoint &location, EEComplexUnit *originatingUnit);    // a new one
};

// one that a unit has
class EEUnitCalamityClass : public EECalamityClass {
public:
    virtual S32 Slot14() { return kCalamityOnUnit; }
    virtual S32 FUN_004a8a26(const GE3DPoint &location, S32 x, S32 y, bool isOnMap);
    virtual S32 FUN_004a8952(EEComplexUnit *unit, UNCHANGED GE3DPoint &location, S32 x, S32 y, bool isCasting, EEUnit *target);
    virtual bool Slot4c(EEComplexUnit *unit, EEUnit *target) = 0;   // whether it can have it

    EECalamity *FUN_004afca6(EEUnit *target, EEComplexUnit *originatingUnit);               // a new one
};

#endif
