// EESEAPaint: something is painted on the ground in the scenario editor, a box of tiles for each place
// the brush was at (from RTTI). The actions of the brushes derive from it.
#ifndef EE_EESEAPAINT_H
#define EE_EESEAPAINT_H

#include "EEAction.h"

// Tiles, the edges included; the top is the greatest y (our names)
struct EEPaintBox {
    EEPaintBox() : mLeft(0), mTop(0), mRight(0), mBottom(0) {}

    S32 mLeft;
    S32 mTop;
    S32 mRight;
    S32 mBottom;
};

class EESEAPaint : public EEAction {
public:
    virtual void FUN_0056278e() {}
    virtual bool FUN_00598362(S32 left, S32 top, S32 right, S32 bottom) = 0;    // adds a box, if there's something to do in it
};

#endif
