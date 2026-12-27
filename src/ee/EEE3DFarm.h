// EEE3DFarm: a farm's field. It is a model of the ground under it with the texture of a field, and
// from when the farm is built another of rows of corn, which sways. The physics thread changes the
// models and copies them for the graphics thread. A player who only remembers the farm sees it as it was.
// "Empire Earth\\Graphics Thread\\".
#ifndef EE_EEE3DFARM_H
#define EE_EEE3DFARM_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/GERectangle.h"
#include "EEEffect3D.h"

#include <vector>

const U32 kEffectFarm = 41;                         // the mKind of these (our name)

class EEE3DFarm : public EEEffect3D {
public:
    EEE3DFarm(EEUnit *unit, EEGraphicEffect *effect);
    EEE3DFarm();
    virtual ~EEE3DFarm();
    virtual S32 Slot08();
    virtual S32 Slot10() { return keseOK; }
    virtual S32 Slot14() { return keseOK; }
    virtual S32 Slot18() { return keseOK; }
    virtual S32 FUN_004f8512(List *lists);
    virtual void Slot2c() {}
    virtual S32 Slot30();
    virtual S32 FUN_004f8d38(U32 major, U32 minor, FSFile *file);
    virtual S32 FUN_004f9733();
    virtual S32 FUN_004f97bc(U32 major, U32 minor, FSFile *file);
    virtual S32 Slot4c();
    virtual void FUN_004d84ab(S32 left, S32 top, S32 right, S32 bottom);
    virtual bool FUN_004fac04(RTSTile *tile);

private:
    static void FUN_004e68aa(float size, float width);              // fills DAT_008d2408

    S32 FUN_004e4f45();
    S32 FUN_004e4f4a();                             // makes the ground
    S32 FUN_004e5ce1();                             // makes the corn
    void FUN_004e6926();                            // finds where it is
    void FUN_004e6bcd();                            // makes what is drawn, empty
    bool FUN_004e7180();                            // whether it is somewhere else now

    GERectangle mArea;                              // 74 the points of the ground at its corners
    GE3DPoint mCenter;                              // 84 where the farm was when the models were made
    EEGraphicObject *mGraphic;                      // 90 referenced: the textures
    GEModel *mModel;                                // 94 referenced: the ground, and the corn in it
    S32 mUnknown98;                                 // 98
    GEModel *mDrawnGround;                          // 9c referenced: these two are what is drawn
    GEModel *mDrawnCorn;                            // a0 referenced
    float mTime;                                    // a4 since the corn moved, a share of the time between
    S32 mOddSway;                                   // a8 where it is in DAT_008d2408, for every other point
    S32 mEvenSway;                                  // ac and the others
    S32 mPointCount;                                // b0 on a side
    bool mUnknownb4;                                // b4
    bool mNeedsCorn;                                // b5 it has not been made yet
    bool mHasCorn;                                  // b6 it is built
    bool mDrawnHasCorn;                             // b7 as the player knows it
    bool mIsRemembered;                             // b8 he does not see it now

    static std::vector<std::pair<float, float> > DAT_008d2408;     // the ways that the corn is moved, one after the other, in a circle
    static UString DAT_008d2420;
    static bool DAT_008d2430;                       // whether they are there
};

ASSERT_SIZE(EEE3DFarm, 0xbc);

#endif
