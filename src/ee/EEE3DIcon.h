// EEE3DIcon: a model that stands on a place, as a flag. It isn't decompiled
// yet: this is only what EEGraphicalGoal needs of it.
#ifndef EE_EEE3DICON_H
#define EE_EEE3DICON_H

#include "EEEffect3D.h"

class EEE3DIcon : public EEEffect3D {
public:
    virtual void FUN_004e8c34(const GE3DPoint &location);
};

#endif
