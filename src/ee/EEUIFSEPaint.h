// EEUIFSEPaint: the part of the screen with the world, for painting the ground in the scenario editor (from RTTI).
#ifndef EE_EEUIFSEPAINT_H
#define EE_EEUIFSEPAINT_H

#include "../common/StaticAssert.h"
#include "../lle/UIControl.h"

class Class_005900bb;
class EEAScroll;
class EESEAPaint;

class EEUIFSEPaint : public UIControl {
public:
    EEUIFSEPaint(EEAScroll *scroll, Class_005900bb *brush, U32 id, const GE2DPoint &location, U32 width, U32 height,
                 UIForm *form, U32 index);
    virtual ~EEUIFSEPaint();

    virtual S32 CopyData();

protected:
    virtual S32 MouseLButtonDown();
    virtual S32 MouseLButtonUp();
    virtual S32 MouseMove(const GE2DPoint &location);
    virtual S32 MouseRButtonDown() { return 0; }
    virtual S32 MouseRButtonUp() { return 0; }
    virtual void TabbedTo() {}
    virtual void TabbedFrom() {}

public:
    virtual S32 UpdateKeyboard() { return 0; }

    void FUN_00593d9d();                        // looks again at which tile the mouse is

protected:
    virtual EESEAPaint *FUN_0059428d() = 0;     // a new action for what is to be painted

    Class_005900bb *mBrush;                     // a0 (these are our names)
    EEAScroll *mScroll;                         // a4
    U32 mSize;                                  // a8 the brush's when it began
    EESEAPaint *mAction;                        // ac while the button is down
    U32 mTileX;                                 // b0 the last one
    U32 mTileY;                                 // b4
    bool mIsBetween;                            // b8 between the tiles: corners are meant
};

ASSERT_SIZE(EEUIFSEPaint, 0xbc);

#endif
