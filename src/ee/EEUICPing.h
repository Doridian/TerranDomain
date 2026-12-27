// EEUICPing: how fast the connection to a player is, as a bar of up to five pieces (from RTTI).
#ifndef EE_EEUICPING_H
#define EE_EEUICPING_H

#include "../common/StaticAssert.h"
#include "../lle/UIControl.h"

const U32 kPingPieces = 5;                  // (our name)

class EEUICPing : public UIControl {
public:
    EEUICPing(U32 id, const GE2DPoint &location, UIForm *form, U32 index);
    virtual ~EEUICPing() {}

    virtual S32 DrawPolygons();

protected:
    virtual S32 MouseLButtonDown() { return 0; }
    virtual S32 MouseLButtonUp() { return 0; }
    virtual S32 MouseMove(const GE2DPoint &location);
    virtual S32 MouseRButtonDown() { return 0; }
    virtual S32 MouseRButtonUp() { return 0; }
    virtual void TabbedTo() {}
    virtual void TabbedFrom() {}

public:
    virtual S32 UpdateKeyboard() { return 0; }

    void FUN_00641f37(float ping);          // the time to show

private:
    // the names are ours
    GERhombus mPieces[kPingPieces];         // a0
    S32 mShown;                             // 118 five times that: one piece more than this is shown
};

ASSERT_SIZE(EEUICPing, 0x11c);

#endif
