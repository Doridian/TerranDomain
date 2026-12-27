// EEFleeFromLocationScreen...: whether a place will do for a unit that gets
// away from something. The names are the RTTI's.
#ifndef EE_EEFLEEFROMLOCATIONSCREEN_H
#define EE_EEFLEEFROMLOCATIONSCREEN_H

#include "../common/Types.h"

class GE3DPoint;

class EEFleeFromLocationScreenBase {
public:
    virtual ~EEFleeFromLocationScreenBase() {}
    virtual bool FUN_00463114(const GE3DPoint &location) = 0;
};

class EEFleeFromLocationScreenCheckPathAreaID : public EEFleeFromLocationScreenBase {
public:
    EEFleeFromLocationScreenCheckPathAreaID(U16 area, bool isOnLand) : mArea(area), mIsOnLand(isOnLand) {}
    virtual bool FUN_00463114(const GE3DPoint &location);       // whether it's in the same area

    U16 mArea;                          // 4    (our names)
    bool mIsOnLand;                     // 6
};

#endif
