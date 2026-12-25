// EEActiveGroup: units that go together. It isn't decompiled yet: this is only
// what orders need of it.
#ifndef EE_EEACTIVEGROUP_H
#define EE_EEACTIVEGROUP_H

#include "../common/Types.h"

class EEComplexUnit;
class GE3DPoint;

class EEActiveGroup {
public:
    bool FUN_005df23d(GE3DPoint &location);
    void FUN_005df33d(EEComplexUnit *unit, GE3DPoint &location);    // where one of its units goes
};

#endif
