// EEUICPing: how fast the connection to a player is, as a bar (from RTTI). It isn't decompiled yet: this is only what
// others need of it.
#ifndef EE_EEUICPING_H
#define EE_EEUICPING_H

#include "../common/StaticAssert.h"
#include "../lle/UIControl.h"

class EEUICPing : public UIControl {
public:
    virtual ~EEUICPing();

    void FUN_00641f37(float ping);          // the time to show

private:
    GERhombus mUnknowna0;
    unsigned char mUnknownb8[0x48];
    GERhombus mUnknown100;
    S32 mShown;                             // 118 five times that (our name)
};

ASSERT_SIZE(EEUICPing, 0x11c);

#endif
