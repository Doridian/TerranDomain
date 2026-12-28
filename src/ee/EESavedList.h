// Lists of numbers in a saved game.
#ifndef EE_EESAVEDLIST_H
#define EE_EESAVEDLIST_H

#include "../common/Types.h"
#include "../lle/FSFile.h"
#include "../lle/UString.h"

#include <vector>

// Saves a list; the names say what it is, and nothing shows them.
template <class T>
S32 FUN_0047bce4(FSFile &file, std::vector<T> &items, UString name)
{
    UString sizeName = name + "-Size";
    UString elementName = name + "-Element";
    U32 count = items.size();
    typename std::vector<T>::iterator at;
    S32 result = file.Write(count);

    for (at = items.begin(); at != items.end() && result == keseOK; ++at)
        result = file.Write(*at);
    return result;
}

// Loads a list that FUN_0047bce4 saved
template <class T>
S32 FUN_0047bc46(FSFile &file, std::vector<T> &items, UString name)
{
    UString sizeName = name + "-Size";
    UString elementName = name + "-Element";
    U32 count = 0;
    S32 result = file.Read(count);

    for (U32 i = 0; i < count; i++) {
        T item;

        result = file.Read(item);
        items.insert(items.end(), item);
    }
    return result;
}

#endif
