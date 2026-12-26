// EEAreaEffect: what a unit does to those around it, for as long as they are
// there: heals them, encourages them, hides them. Its template is what
// db\dbareaeffect.dat says of the kind; the subclasses EEAE* know what each
// kind does. A unit has a list of those it makes and one of those it stands in
// (EEUnitAreaEffectList), made anew every two seconds by EEAEManager.
#ifndef EE_EEAREAEFFECT_H
#define EE_EEAREAEFFECT_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/GE2DPoint.h"
#include "../lle/GEColor.h"
#include "../lle/UReferenceCounter.h"

#include <stdio.h>

class EEComplexUnit;
class EEGraphicEffect;
class EEGraphicObject;
class EEUnit;
struct DbAreaEffectRow;

// EEAreaEffectTemplate::mKind (our names, after the classes)
enum {
    kAreaEffectHealing = 1,
    kAreaEffectMorale = 2,
    kAreaEffectCalamityImmunity = 3,
    kAreaEffectConversionImmunity = 4,
    kAreaEffectMoraleFromBuildings = 5,
    kAreaEffectMoraleFromMilitaryHeroes = 6,
    kAreaEffectEconomyFromUnits = 7,
    kAreaEffectCloaking = 8
};

// what EEAreaEffect's value functions are asked for (our names)
enum {
    kAreaValueDamage = 1,               // less by a share for morale
    kAreaValueEconomy = 2,
    kAreaValueCloaking = 3
};

class EEAreaEffectTemplate : public UReferenceCounter {
public:
    EEAreaEffectTemplate();
    virtual ~EEAreaEffectTemplate();
    virtual void FUN_00664d93(bool used);                   // references its media
    virtual void FUN_00664dc6();                            // lets go of them

    float GetReach() const { return mRadius; }
    S32 GetField_88() const { return mField_88; }

    bool FUN_00664a89(S32 player, S32 other);               // whether it is for the other player's units
    bool FUN_00664af7(S32 player, S32 other);               // whether it is against them: the reverse, nearly
    // whether a player's effect at a place, larger by scale, gets to a unit
    bool FUN_00664b52(S32 player, EEComplexUnit *unit, const GE2DPoint &at, float scale);
    bool FUN_00664be9(const GE2DPoint &point, const GE2DPoint &at, float scale);    // or to a point
    bool FUN_00664c71(const DbAreaEffectRow &row);

    // what is drawn: the color of its ring, and the effects at units
    GEColor mColor;                     // 8
    EEGraphicEffect *mEffect;           // 14 at a unit that gets something of it
    EEGraphicEffect *mField_80;         // 18
    EEGraphicObject *mGraphic;          // 1c

    // what counts
    S32 mKind;                          // 20
    S32 mShape;                         // 24 1 a square, 2 a circle
    S32 mRelation;                      // 28 whose units: 1 the own, 2 friends too, 3 enemies, 4 all
    float mRadius;                      // 2c in tiles

    float mOpacity;                     // 30 of the ring: 0.15 (our name)
    S32 mIndex;                         // 34
    S32 mUnitSet;                       // 38 the units it is for
    S32 mField_88;                      // 3c
    S32 mField_8c;                      // 40
    S32 mField_90;                      // 44
    S32 mField_94;                      // 48
    S32 mField_98;                      // 4c

    // as in the row
    float mRed;                         // 50
    float mGreen;                       // 54
    float mBlue;                        // 58
    float mField_ac;                    // 5c
    float mField_b0;                    // 60
    bool mField_b4;                     // 64
    bool mField_b5;                     // 65
    bool mField_b6;                     // 66
    bool mField_b7;                     // 67
    bool mField_b8;                     // 68
};

ASSERT_SIZE(EEAreaEffectTemplate, 0x6c);

class EEAreaEffect : public UReferenceCounter {
public:
    EEAreaEffect(EEAreaEffectTemplate *areaEffect);
    virtual ~EEAreaEffect();
    virtual void FUN_0066353e(EEComplexUnit *unit) {}       // it affects a unit now
    virtual bool FUN_006648a8(S32 player, EEComplexUnit *unit, const GE2DPoint &at);    // whether it does
    virtual void FUN_006648cc(EEUnit *unit);                // shows its graphic effect at a unit
    virtual void FUN_006648ef(FILE *file);                  // all of it, for the out of sync dump
    virtual S32 FUN_0066494e();                             // its share of a checksum
    virtual U32 FUN_006635e6() { return 0; }                // how strong it is, to keep the stronger of two
    virtual float FUN_0066497b();                           // how far it reaches
    virtual bool Slot20() { return false; }                 // whether it stops enemies (00664af7)
    virtual void FUN_0066498f(EEComplexUnit *unit);         // mUnit
    virtual void FUN_006649a0(bool used);                   // references its template's media
    // these three change a value for who stands in it, and say whether they did
    virtual bool Slot2c(S32 kind, S32 before, S32 *value) { return false; }
    virtual bool FUN_0066354c(S32 kind, S32 before, S32 *value) { return false; }
    virtual bool Slot34(S32 kind, S32 before, S32 *value) { return false; }
    virtual void FUN_00663565(EEComplexUnit *unit) {}       // it doesn't affect a unit any more
    virtual void Slot3c() {}                                // the units around it have changed
    virtual void FUN_006649af();                            // lets go of the media
    virtual void Slot44(S32 height) {}                      // a tick for who makes it
    virtual void Slot48(EEComplexUnit *unit, float milliseconds) {}     // and for who is in it

    // how much larger than its template says it is
    float FUN_0066409a() const;

    GE2DPoint mLocation;                // 8
    EEAreaEffectTemplate *mTemplate;    // 10
    EEComplexUnit *mUnit;               // 14 whose it is
    S32 mPlayer;                        // 18 the number of whose player
};

ASSERT_SIZE(EEAreaEffect, 0x1c);

#endif
