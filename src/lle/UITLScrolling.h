// UITLScrolling: a text that scrolls by itself (lle's exports). It isn't decompiled yet: this is only what
// ee needs of it.
#ifndef LLE_UITLSCROLLING_H
#define LLE_UITLSCROLLING_H

#include "UITextLabel.h"

class LLE_API UITLScrolling : public UITextLabel {
public:
    virtual ~UITLScrolling();

    void PauseScrolling();
    void ResumeScrolling();
    void ScrollText(U32 time, U32 delay);           // in milliseconds (our names)
    void StopScrolling();

private:
    unsigned char mUnknown124[0x4c];
};

ASSERT_SIZE(UITLScrolling, 0x170);

#endif
