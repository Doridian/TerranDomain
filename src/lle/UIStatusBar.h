// UIStatusBar: a bar that shows how far something is. It isn't decompiled yet:
// this is only what ee needs of it.
#ifndef LLE_UISTATUSBAR_H
#define LLE_UISTATUSBAR_H

#include "UIControl.h"

class LLE_API UIStatusBar : public UIControl {
public:
    virtual ~UIStatusBar();

    void SetCurrentRangeValue(S32 value);
};

#endif
