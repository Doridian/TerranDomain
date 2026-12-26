// EEE3DMarchingLine: signs that move on a line from place to place. It isn't
// decompiled yet: this is only what EEGraphicalGoal needs of it.
#ifndef EE_EEE3DMARCHINGLINE_H
#define EE_EEE3DMARCHINGLINE_H

#include "EEEffect3D.h"

class EEE3DMarchingLine : public EEEffect3D {
public:
    virtual bool FUN_004ea2dc(const GE3DPoint &from);   // false: it's at a unit
    virtual bool FUN_004ea305(const GE3DPoint &to);
};

#endif
