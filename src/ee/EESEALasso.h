// EESEALasso: what is in a rectangle is selected in the scenario editor (from RTTI). EEALasso's
// message isn't sent there: only the editor has the selection.
#ifndef EE_EESEALASSO_H
#define EE_EESEALASSO_H

#include "EEALasso.h"

class EESEALasso : public EEALasso {
public:
    virtual ~EESEALasso() {}

    virtual void FUN_0040164c();
    virtual void FUN_005972b9(const GERectangle &rectangle, U32);   // what is there isn't any more

private:
    // selects what is there, or takes it out of the selection if it was in it (unselects)
    void FUN_005971b6(const GERectangle &rectangle, U32 family, bool unselects, bool onlyUnselects);
};

ASSERT_SIZE(EESEALasso, 0x10);

#endif
