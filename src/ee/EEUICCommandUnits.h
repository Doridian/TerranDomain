// EEUICCommandUnits: the view of the world as a control, for giving orders with the right button (from
// RTTI): dragged far enough, it says where the units are to look. It is hidden but while it's held.
#ifndef EE_EEUICCOMMANDUNITS_H
#define EE_EEUICCOMMANDUNITS_H

#include "../common/StaticAssert.h"
#include "../lle/GE2DPoint.h"
#include "../lle/GE3DPoint.h"
#include "../lle/UIControl.h"

class EEAMouseClick;
class GEModel;
class GETexture;

class EEUICCommandUnits : public UIControl {
public:
    EEUICCommandUnits(UIForm *form, U32 id, U32 index, EEAMouseClick *click);
    virtual ~EEUICCommandUnits();

    virtual S32 CopyData();
    virtual S32 DrawPolygons();
#ifdef PORT
    virtual void StretchPictures(float x, float y);
#endif
    virtual bool GetTabable() const { return false; }

protected:
    virtual S32 MouseLButtonDown() { return 0; }
    virtual S32 MouseLButtonUp() { return 0; }

public:
    virtual S32 MouseLButtonDoublePressed() { return 0; }

protected:
    virtual S32 MouseMove(const GE2DPoint &location);
    virtual S32 MouseRButtonDown() { return 0; }
    virtual S32 MouseRButtonUp();                       // gives the order
    virtual void TabbedTo() {}
    virtual void TabbedFrom() {}

public:
    virtual S32 UpdateKeyboard() { return 0; }
    virtual void FUN_00641c7f(const GE2DPoint &mouse);  // the right button was pressed there

    KEPT FUN_0064138b(const GE3DPoint &from, const GE3DPoint &to);     // the yaw from one to the other
    void FUN_006413e6();                                // makes the arrow's model
    void FUN_006418b1();                                // and its texture

    GE2DPoint mStart;               // a0  where the button was pressed, on the screen
    GE3DPoint mPlace;               // a8  and in the world
    float mYaw;                     // b4  where the units are to look
    bool mCanFace;                  // b8  one of them is of a class that can be told
    bool mShouldFace;               // b9  the mouse went far enough
    EEAMouseClick *mClick;          // bc
    GEModel *mArrow;                // c0
    GETexture *mArrowTexture;       // c4
    float mDrawnYaw;                // c8
    bool mIsArrowDrawn;             // cc
};

ASSERT_SIZE(EEUICCommandUnits, 0xd0);

#endif
