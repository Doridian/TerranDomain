// What the engine does with its lists of objects. Not exported: inline or a
// template in the original, by the code of its users. The names are ours.
#ifndef LLE_UCONTAINERS_H
#define LLE_UCONTAINERS_H

#include "../common/Types.h"

// deletes what the pointers of a vector point to, and empties it; how many
// there were
template <class T>
U32 UDeleteAll(T &container)
{
    U32 count = 0;
    typename T::iterator i;
    for (i = container.begin(); i != container.end(); ++i) {
        delete *i;
        count++;
    }
    container.clear();
    return count;
}

#endif
