#ifndef EE_DELETEALL_H
#define EE_DELETEALL_H

#include "../common/Types.h"

// Deletes everything in a list, and returns how many there were (our name)
template <class List>
U32 DeleteAll(List &things)
{
    U32 count = 0;

    for (typename List::iterator at = things.begin(); at != things.end(); ++at) {
        delete *at;
        count++;
    }
    things.clear();
    return count;
}

#endif
