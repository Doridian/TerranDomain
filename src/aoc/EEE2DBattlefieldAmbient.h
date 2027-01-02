// EEE2DBattlefieldAmbient: what fighting leaves on the ground for a while: shell holes, scorch marks, blood. A class of
// EE-AOC.exe (its RTTI; the addresses are aoc's): the port's only.
#ifndef AOC_EEE2DBATTLEFIELDAMBIENT_H
#define AOC_EEE2DBATTLEFIELDAMBIENT_H

#include "../common/Types.h"
#include "../ee/EEEffect2D.h"
#include "../lle/GE3DPoint.h"
#include "../lle/GETransformation.h"

class EEComplexUnit;

const U32 kEffectBattlefieldAmbient = 50;           // the mKind of these (our name)

class EEE2DBattlefieldAmbient : public EEEffect2D {
public:
    EEE2DBattlefieldAmbient(const GE3DPoint &location, EEGraphicEffect *effect);   // aoc:004de74f
    EEE2DBattlefieldAmbient();                                      // aoc:004dea27, to be loaded
    virtual ~EEE2DBattlefieldAmbient();                             // aoc:004dea76
    virtual S32 Slot08();                                           // aoc:004debba
    virtual S32 FUN_004f8512(List *lists);                          // aoc:004deab2
    virtual void Slot2c() {}
    virtual S32 Slot30();                                           // aoc:004deb58
    virtual S32 FUN_004f8d38(U32 major, U32 minor, FSFile *file);   // aoc:004dec7f
    virtual S32 FUN_004f97bc(U32 major, U32 minor, FSFile *file);   // aoc:004ded67
    virtual S32 Slot4c();                                           // aoc:004dee2b

    bool IsNear(const GE3DPoint &location, S32 what) const;         // aoc:004de5ca
    void Renew() { mAge = 0.0f; }

private:
    enum { kCorners = 4 };

    S32 mWhat;                                      // 54 the effect's field_90: 0 shell holes, 1 scorch, 2 blood
    S32 mIsUneven;                                  // 58 the ground there: nothing is drawn
    GE3DPoint mPoint;                               // 5c
    GE3DPoint mCorners[kCorners];                   // 68
    GETransformation mTransformation;               // 98
    EEGraphicObject *mGraphic;                      // d8 referenced
    float mAge;                                     // dc 0 to 1
    float mDrawnAge;                                // e0 these two for the graphics thread
    float mYaw;                                     // e4
    float mSize;                                    // e8
    float mDrawnSize;                               // ec
};

// What a unit leaves where it hits the ground: its class's field_2b4. aoc:004de374
void LeaveMarks(EEComplexUnit *unit, const GE3DPoint &location);
// and where it rots: field_2bc. aoc:004de4a9
void LeaveBlood(EEComplexUnit *unit);

#endif
