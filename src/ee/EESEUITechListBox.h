// EESEUITechListBox: one of the scenario editor's two lists of technologies, of
// those a player has and those not (from RTTI). It isn't decompiled yet.
#ifndef EE_EESEUITECHLISTBOX_H
#define EE_EESEUITECHLISTBOX_H

#include "../common/Types.h"

enum {      // the two controls (our names)
    kTechnologiesAvailable = 0x154,
    kTechnologiesUnavailable = 0x155
};

class EESEUITechListBox {
public:
    void FUN_00587781(U32 first, U32 last);         // moves those to the other list
};

#endif
