// EESEPlayerScreen: the scenario editor's page of the players (from RTTI). It isn't decompiled
// yet: this is only what others need of it.
#ifndef EE_EESEPLAYERSCREEN_H
#define EE_EESEPLAYERSCREEN_H

#include "EEUIFSEMainGroup.h"

class EESEPlayerScreen : public EEUIFSEMainGroup {
public:
    U32 FUN_005660de() const;                   // how many players there are
    void FUN_005660fd();                        // it shows what the world has
};

#endif
