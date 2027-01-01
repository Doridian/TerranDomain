// EEUICUnitIconBar: the small pictures of the selected units (from RTTI), or, with a single one that carries others, of
// what is in it. The narrower the bar is for them, the more they lie on each other.
#ifndef EE_EEUICUNITICONBAR_H
#define EE_EEUICUNITICONBAR_H

#include "../common/StaticAssert.h"
#include "../lle/GERectangle.h"
#include "../lle/UIControl.h"

#include <vector>

class EEButtonObject;
class EEUnit;
class GEBitmap;
class UIControlsTable;

class EEUICUnitIconBar : public UIControl {
public:
    EEUICUnitIconBar(UIControlsTable &table, const GERectangle &rectangle, UIForm *form);
    virtual ~EEUICUnitIconBar();

    virtual S32 CopyData();
    virtual S32 DrawPolygons();
#ifdef PORT
    virtual void StretchPictures(float x, float y);
#endif

protected:
    virtual S32 MouseLButtonDown() { CaptureMouse(); return 0; }
    // selects the unit, with control all of its class, with shift those clicked till it's let go; unloads it
    virtual S32 MouseLButtonUp();
    virtual S32 MouseMove(const GE2DPoint &location);
    virtual S32 MouseRButtonDown() { CaptureMouse(); return 0; }
    virtual S32 MouseRButtonUp();                   // takes it out of the selection, or out of the carrier
    virtual void TabbedTo() {}
    virtual void TabbedFrom() {}

public:
    virtual S32 UpdateKeyboard() { return 0; }

    EEUnit *FUN_006442a4(U32 index) const;          // one that's shown, or NULL
    U32 FUN_00644332() const;                       // which is under the mouse, 100 without any
    void FUN_00644393(U32 unitClass, std::vector<U32> &units) const;    // the numbers of all of a class
    void FUN_00644844();                            // fills it anew

    // the names are ours
    std::vector<EEButtonObject *> mButtons;         // a0
    std::vector<EEButtonObject *> mDrawnButtons;    // b0 with references
    std::vector<U32> mChosenUnits;                  // c0 clicked with shift
    std::vector<U32> mChosen;                       // d0 which these are
    std::vector<U32> mDrawnChosen;                  // e0
    std::vector<float> mHitPoints;                  // f0 the part of them that's left
    std::vector<float> mDrawnHitPoints;             // 100
    GERectangle mPlace;                             // 110 of one picture
    GERectangle mDrawnPlace;                        // 120
    GEBitmap *mPicture;                             // 130
    GEBitmap *mFrame;                               // 134
    float mStep;                                    // 138 from one to the next, in widths
    float mDrawnStep;                               // 13c
    bool mIsCargo;                                  // 140
    bool mIsChoosing;                               // 141
};

ASSERT_SIZE(EEUICUnitIconBar, 0x144);

#endif
