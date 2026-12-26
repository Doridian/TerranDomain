// What the scenario's lists share: a reference to a thing by its place in a list.
#ifndef EE_EESMPLACES_H
#define EE_EESMPLACES_H

#include "../common/Types.h"

#include <map>

// Its place after the list was put in another order, 0 if it isn't there any more
inline void FUN_005a9d1b(U32 &place, std::map<U32, U32> &places)
{
    if (places.find(place) == places.end())
        place = 0;
    else
        place = places[place];
}

#endif
