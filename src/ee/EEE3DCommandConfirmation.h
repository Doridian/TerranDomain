// EEE3DCommandConfirmation: the mark that shrinks where a unit was sent, or around what it
// was told to attack. Its color says what the order was. In spite of its name it is an EEEffect2D, one square that
// lies on the ground. "Empire Earth\\Graphics Thread\\".
#ifndef EE_EEE3DCOMMANDCONFIRMATION_H
#define EE_EEE3DCOMMANDCONFIRMATION_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/GEColor.h"
#include "EEComplexUnit.h"
#include "EEEffect2D.h"
#include "EEUnitClass.h"

// what the mark is for: its effect's mField_90 (our names)
enum EConfirmation {
    kConfirmationMove = 0,                          // at the place where the unit's order leads
    kConfirmationRed = 1,
    kConfirmationYellow = 2,                        // at its unit
    kConfirmationGreen = 3,                          // at its unit
    kConfirmationUnit = 4                           // at its unit: red for an enemy, yellow for others
};

const U32 kEffectCommandConfirmation = 65;          // the mKind of these (our name)

class EEE3DCommandConfirmation : public EEEffect2D {
public:
    EEE3DCommandConfirmation(EEUnit *unit, EEGraphicEffect *effect, U32 queue, U32 kind);
    EEE3DCommandConfirmation(EEUnit *unit, const GE3DPoint &location, EEGraphicEffect *effect, U32 queue, U32 kind);
    virtual ~EEE3DCommandConfirmation();
    virtual S32 Slot08() { return keseOK; }
    virtual S32 Slot10();
    virtual S32 Slot14() { return keseOK; }
    virtual S32 Slot18() { return keseOK; }
    virtual S32 FUN_004f8512(List *lists);
    virtual void Slot2c() {}
    virtual S32 Slot30();
    virtual S32 FUN_004f8d38(U32 major, U32 minor, FSFile *file);       // these aren't saved
    virtual S32 FUN_004f9733() { return keseOK; }
    virtual S32 FUN_004f97bc(U32 major, U32 minor, FSFile *file);
    virtual S32 Slot4c();

    static const GEColor DAT_008d2360;              // the color of each kind: purple,
    static const GEColor DAT_008d2370;              // blue, used by none,
    static const GEColor DAT_008d2380;              // yellow,
    static const GEColor DAT_008d2390;              // red,
    static const GEColor DAT_008d23a0;              // orange,
    static const GEColor DAT_008d23b0;              // and green

    static const float DAT_00827588;                // how much larger it is than its unit

private:
    float GetUnitSize() const { return mUnit->mClass->GetField_1f4() * DAT_00827588; }     // (our name)
    // what the unit is to do, by queue (our name)
    EEGoalQueueContainer &GetQueue() { return mUnit->mComplexUnit->mGoalQueues[mQueue]; }

    GEColor mColor;                                 // 54
    EEGraphicObject *mGraphic;                      // 60 referenced
    U32 mConfirmation;                              // 64 an EConfirmation
    U32 mDrawnConfirmation;                         // 68 as the last tick left them, for the graphics thread
    float mAge;                                     // 6c in ms
    float mDrawnAge;                                // 70
    float mStartSize;                               // 74
    float mEndSize;                                 // 78
    float mTime;                                    // 7c since its frame began, in ms
    U32 mFrame;                                     // 80
    U32 mDrawnFrame;                                // 84
    U32 mQueue;                                     // 88 of the unit's goals: 0 is what it does now
};

ASSERT_SIZE(EEE3DCommandConfirmation, 0x8c);

#endif
