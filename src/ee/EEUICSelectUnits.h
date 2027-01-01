// EEUICSelectUnits: the view of the world as a control, for selecting units with a click, a double
// click or a rectangle (from RTTI). It is hidden but while the left button is held.
#ifndef EE_EEUICSELECTUNITS_H
#define EE_EEUICSELECTUNITS_H

#include "../common/StaticAssert.h"
#include "../lle/GE2DPoint.h"
#include "../lle/GERectangle.h"
#include "../lle/UIControl.h"

class EEALasso;
class EEAMouseClick;
class GELine;

class EEUICSelectUnits : public UIControl {
public:
    EEUICSelectUnits(UIForm *form, U32 id, U32 index, EEAMouseClick *click, EEALasso *lasso);
    virtual ~EEUICSelectUnits();

    virtual S32 CopyData();
    virtual S32 DrawPolygons();
#ifdef PORT
    virtual void StretchPictures(float x, float y);
#endif

protected:
    virtual S32 MouseLButtonDown() { return 0; }
    virtual S32 MouseLButtonUp();                       // selects

public:
    virtual S32 MouseLButtonDoublePressed();            // selects all in sight of the unit's class

protected:
    virtual S32 MouseMove(const GE2DPoint &location);
    virtual S32 MouseRButtonDown() { return 0; }
    virtual S32 MouseRButtonUp() { return 0; }
    virtual void TabbedTo() {}
    virtual void TabbedFrom() {}

public:
    virtual S32 UpdateKeyboard() { return 0; }

    void FUN_00643852(const GE2DPoint &mouse);          // the left button was pressed there

    // what's drawn (our names)
    bool GetIsSelecting() const { return mIsRectangleDrawn; }
    const GERectangle &GetSelection() const { return mDrawnRectangle; }

    GERectangle mDrawnRectangle;    // a0
    GE2DPoint mStart;               // b0  where the button was pressed
    GE2DPoint mEnd;                 // b8  and where the mouse is
    GELine *mLines;                 // c0  eight: a black rectangle around a white one, or below it
    unsigned char mUnknownc4[4];
    EEAMouseClick *mClick;          // c8
    EEALasso *mLasso;               // cc
    bool mIsRectangle;              // d0  the mouse went far enough for one
    bool mIsRectangleDrawn;         // d1
};

ASSERT_SIZE(EEUICSelectUnits, 0xd4);

// The same in the scenario editor, for a trigger's units: with the right button they are no longer selected
class EESEUICTriggerSelectUnits : public EEUICSelectUnits {
public:
    EESEUICTriggerSelectUnits(UIForm *form, U32 id, U32 index, EEAMouseClick *click, EEALasso *lasso);
    virtual ~EESEUICTriggerSelectUnits();

protected:
    virtual S32 MouseLButtonUp();

public:
    virtual S32 MouseLButtonDoublePressed();

protected:
    virtual S32 MouseRButtonDown();
    virtual S32 MouseRButtonUp();

private:
    bool mIsRightButton;            // d4  (our name)
};

ASSERT_SIZE(EESEUICTriggerSelectUnits, 0xd8);

#endif
