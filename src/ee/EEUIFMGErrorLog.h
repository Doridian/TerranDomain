// EEUIFMGErrorLog: a list of texts on the main form, in white and with nothing behind it (from RTTI).
#ifndef EE_EEUIFMGERRORLOG_H
#define EE_EEUIFMGERRORLOG_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UILBString.h"

class EEUIFMGErrorLog : public UILBString {
public:
    EEUIFMGErrorLog(const GERectangle &rectangle, UIForm *form, GEFont *font, UNCHANGED std::vector<UWideString> &lines,
                    U32 index, U32 id);
    virtual ~EEUIFMGErrorLog() {}

protected:
    virtual S32 MouseLButtonDown();             // clicks are the map's, but for those on the scroll bar
};

ASSERT_SIZE(EEUIFMGErrorLog, 0x13c);

#endif
