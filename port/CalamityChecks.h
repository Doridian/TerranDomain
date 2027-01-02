// The word `calamities` of a recording: the first player has one of each unit of The Art of Conquest's that casts something, and
// each casts it. Its lines say how it went; tools/conquesttest.py reads them.
#ifndef PORT_CALAMITYCHECKS_H
#define PORT_CALAMITYCHECKS_H

#include "../src/common/Types.h"

void CheckCalamities(U32 tick, bool isLoaded);  // after each

#endif
