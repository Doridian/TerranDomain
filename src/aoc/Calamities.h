// The Art of Conquest's nine kinds of calamity. Most are what a unit does by order rather than a calamity: a special shot, an
// explosive, a jump. Each is an EECalamityClass, as the others are (src/ee/EECalamityClass.h).
#ifndef AOC_CALAMITIES_H
#define AOC_CALAMITIES_H

#include "../ee/EEAreaEffectFunctor.h"
#include "../ee/EECCAreaEffect.h"
#include "../ee/EECalamityClass.h"

class EEGraphicEffect;
class EESoundObject;

// The row's class_type, after the classes
enum {
    kCalamitySpecialAttack = 18,
    kCalamityMindControl = 19,
    kCalamityConscription = 20,
    kCalamityLogicBomb = 21,
    kCalamityDropObject = 22,
    kCalamityCloaking = 23,
    kCalamityMeteorStorm = 24,
    kCalamityLineOfSight = 25,
    kCalamitySpecialLocation = 26
};

// Why a unit can't do anything (EEComplexUnit::mConquest358): these two are row numbers of dbcalamity
enum {
    kHaltedByMindControl = 26,
    kHaltedByLogicBomb = 28
};

// The classes whose special shot isn't an arrow that burns
const S32 kFlamingArrowsCalamity = 23;      // dbcalamity
const S32 kLegionnaire = 732;
const S32 kCapitalShip = 730;
const S32 kYamato = 828;
const S32 kRadioMan = 751;
const S32 kDroppedBomb = 773;
const S32 kFlamingArrow = 725;              // this and a pilum hit only what they're shot at
const S32 kPilum = 740;
const S32 kSpecialShipWeapon = 777;

EECalamityClass *MakeConquestCalamity(S32 classType);       // NULL if it isn't one of them

bool IsCapitalShip(const EEUnitClass *unitClass);
bool HasSpecialShot(const EEUnitClass *unitClass);          // one of its own, that isn't a flaming arrow
// what the unit shoots: its class's, or a flaming arrow if its next shot is special. That is over then.
EEUnitClass *TakeSpecialShot(EEUnitClass *unitClass, EEComplexUnit *unit, EEUnit *target);
void FireSpecialShot(EEUnitClass *unitClass, EEComplexUnit *unit, EEUnit *target, const GE3DPoint &location);
void Ignite(EEComplexUnit *arrow, EEUnit *target);          // a flaming arrow has hit
const float kSpecialArc = 0.5235988f;                       // how far to the side a capital ship's goes, in all
bool IsPilum(const EEComplexUnit *unit);                    // whether its next shot is a legionnaire's pilum
bool IsHiddenFrom(EEComplexUnit *unit, EEUnit *target);     // an enemy that it can't aim at any more
bool IsHacked(const EEComplexUnit *unit);                   // by mind control or a logic bomb: it can still be attacked

class EEPlayer;
bool CastsAtOnce(EEComplexUnit *unit, S32 technology);      // where it is, without going anywhere
// The units of the player's selection that can do a special attack do, and the others attack as usual
void CastSpecialAttack(EEPlayer *player, EEComplexUnit *source, EEUnit *target, S32 x, S32 y, S32 technology);

// What a special attack is: the next shot of the unit is another (EEComplexUnit::mConquest355)
class EECCSpecialAttack : public EEUnitCalamityClass {
public:
    EECCSpecialAttack();
    virtual bool Slot04(EECalamity *calamity) { return true; }
    virtual void Slot08(EECalamity *calamity) {}
    virtual void Slot20(const DbCalamityRow &row) { FUN_004a87b0(row); }
    virtual void Slot24(EECalamity *calamity) {}
    virtual S32 Slot38(EECalamity *calamity, float milliseconds);
    virtual S32 FUN_004a8952(EEComplexUnit *unit, UNCHANGED GE3DPoint &location, S32 x, S32 y, bool isCasting, EEUnit *target);
    virtual bool Slot4c(EEComplexUnit *unit, EEUnit *target);
};

// Units near a place can't do anything for a while, but can be attacked
class EECCAEMindControl : public EECCAreaEffect {
public:
    EECCAEMindControl();
    virtual bool Slot04(EECalamity *calamity);
    virtual void Slot08(EECalamity *calamity);
    virtual void Slot20(const DbCalamityRow &row);
    virtual void Slot24(EECalamity *calamity);
    virtual S32 Slot38(EECalamity *calamity, float milliseconds);

    U32 mCatchTime;                     // milliseconds: until mPlaceEffect is over, too
};

class EEAEMindControlFunctor : public EEAreaEffectFunctor {
public:
    EEAEMindControlFunctor(EEGraphicEffect *effect, S32 unitSet, S32 damageKind);
    virtual void Slot28(EEComplexUnit *unit, EECalamity *calamity);
    virtual void Slot2c(EEComplexUnit *unit, EECalamity *calamity);
    virtual void Slot30(EEComplexUnit *unit, float milliseconds, EECalamity *calamity) {}

    EEGraphicEffect *mEffect;           // at a unit that is caught
};

// A citizen becomes a soldier, for a price
class EECCConscription : public EEUnitCalamityClass {
public:
    virtual bool Slot04(EECalamity *calamity);
    virtual void Slot08(EECalamity *calamity) {}
    virtual void Slot20(const DbCalamityRow &row) { FUN_004a87b0(row); }
    virtual void Slot24(EECalamity *calamity) {}
    virtual S32 Slot38(EECalamity *calamity, float milliseconds) { return kCalamityIsOver; }
    virtual bool Slot4c(EEComplexUnit *unit, EEUnit *target);
};

// What the logic bomb and the explosives have in common: three effects and a sound (our class)
class UnitCalamityWithEffects : public EEUnitCalamityClass {
public:
    UnitCalamityWithEffects();
    virtual ~UnitCalamityWithEffects();
    virtual void Slot20(const DbCalamityRow &row);
    virtual void Slot28(EEPlayer *player, bool used);
    virtual void Slot34(EEPlayer *player);

    void PlaySound(EECalamity *calamity, const GE3DPoint &location);
    void StopEffect(EECalamity *calamity);          // and the sounds
    bool IsEnemysBuilding(EEComplexUnit *unit, EEUnit *target);    // one of the set that is built

    EEGraphicEffect *mBeginEffect;
    EEGraphicEffect *mPlaceEffect;
    EEGraphicEffect *mUnitEffect;
    EESoundObject *mSoundObject;
};

// A building does nothing for a while
class EECCLogicBomb : public UnitCalamityWithEffects {
public:
    EECCLogicBomb();
    virtual bool Slot04(EECalamity *calamity);
    virtual void Slot08(EECalamity *calamity);
    virtual void Slot20(const DbCalamityRow &row);
    virtual void Slot24(EECalamity *calamity);
    virtual S32 Slot38(EECalamity *calamity, float milliseconds);
    virtual bool Slot4c(EEComplexUnit *unit, EEUnit *target);

    U32 mWait;                          // milliseconds: as long as mBeginEffect
    U32 mCatchTime;                     // and mPlaceEffect with it
};

// The SAS commando's explosives
class EECCDropObject : public UnitCalamityWithEffects {
public:
    EECCDropObject();
    virtual bool Slot04(EECalamity *calamity);
    virtual void Slot08(EECalamity *calamity);
    virtual void Slot20(const DbCalamityRow &row);
    virtual void Slot24(EECalamity *calamity) {}
    virtual S32 Slot38(EECalamity *calamity, float milliseconds);
    virtual bool Slot4c(EEComplexUnit *unit, EEUnit *target);

    S32 mUnitClass;                     // what it leaves there
};

// A capitol hides what is near, and so do the player's other capitols near that one
class EECCCloaking : public EEGlobalCalamityClass {
public:
    EECCCloaking();
    virtual ~EECCCloaking();
    virtual bool Slot04(EECalamity *calamity);
    virtual void Slot08(EECalamity *calamity);
    virtual S32 Slot14() { return kCalamityOnNothing; }
    virtual void Slot20(const DbCalamityRow &row);
    virtual void Slot24(EECalamity *calamity) {}
    virtual void Slot28(EEPlayer *player, bool used);
    virtual void Slot2c(EECalamity *calamity);
    virtual void Slot34(EEPlayer *player);
    virtual S32 Slot38(EECalamity *calamity, float milliseconds);

    EEGraphicEffect *mEffect;
    EESoundObject *mSoundObject;
};

class EECCMeteorStorm : public EELocationCalamityClass {
public:
    EECCMeteorStorm();
    virtual bool Slot04(EECalamity *calamity) { return true; }
    virtual void Slot08(EECalamity *calamity) {}
    virtual void Slot20(const DbCalamityRow &row);
    virtual void Slot24(EECalamity *calamity);
    virtual void Slot28(EEPlayer *player, bool used);
    virtual void Slot2c(EECalamity *calamity);      // plays its sound
    virtual void Slot34(EEPlayer *player);
    virtual S32 Slot38(EECalamity *calamity, float milliseconds);
    virtual bool Slot4c(EEComplexUnit *unit, S32 x, S32 y);

    void DropMeteor(EECalamity *calamity);

    EESoundObject *mSoundObject;
    float mMinWait;                     // milliseconds between two meteors
    float mMaxWait;
    float mSpread;                      // tiles
    S32 mUnitClass;
};

// A unit sees farther for a while
class EECCLineOfSight : public EEGlobalCalamityClass {
public:
    EECCLineOfSight();
    virtual bool Slot04(EECalamity *calamity);
    virtual void Slot08(EECalamity *calamity);
    virtual S32 Slot14() { return kCalamityOnNothing; }
    virtual void Slot20(const DbCalamityRow &row);
    virtual void Slot24(EECalamity *calamity) {}
    virtual S32 Slot38(EECalamity *calamity, float milliseconds);

    float mDistance;
};

// A unit does something of its own at a place: the radio man calls paratroopers
class EECCSpecialLocation : public EELocationCalamityClass {
public:
    virtual bool Slot04(EECalamity *calamity) { return true; }
    virtual void Slot08(EECalamity *calamity) {}
    virtual void Slot20(const DbCalamityRow &row) { FUN_004a87b0(row); }
    virtual void Slot24(EECalamity *calamity) {}
    virtual S32 Slot38(EECalamity *calamity, float milliseconds);
    virtual bool Slot4c(EEComplexUnit *unit, S32 x, S32 y);
};

void ShowCloaking(EEComplexUnit *unit);          // a tick of a capitol

#endif
