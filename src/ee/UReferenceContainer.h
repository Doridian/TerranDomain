// UReferenceContainer: pointers to counted objects, a reference held to each.
// A template of the game's: its name is from RTTI, its members' are ours.
#ifndef EE_UREFERENCECONTAINER_H
#define EE_UREFERENCECONTAINER_H

#include "../common/Types.h"

#include <vector>

template <class T>
class UReferenceContainer {
public:
    UReferenceContainer() {}
    virtual ~UReferenceContainer()
    {
        LetGo();
        mItems.clear();
    }

    // drops the references, and leaves the pointers for the caller to clear
    void LetGo()
    {
        for (std::vector<T>::iterator item = mItems.begin(); item != mItems.end(); ++item)
            (*item)->Dereference();
    }

    std::vector<T> mItems;
};

#endif
