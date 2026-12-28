// UReferenceContainer: pointers to counted objects, a reference held to each.
// A template of the game's: its name is from RTTI, its members' are ours.
#ifndef EE_UREFERENCECONTAINER_H
#define EE_UREFERENCECONTAINER_H

#include "../common/Types.h"
#include "../lle/UReferenceCounter.h"

#include <algorithm>
#include <vector>

// How a reference is dropped: a unit has a way of its own (RTSUnit.h). Our name.
inline void DropReference(UReferenceCounter *counter)
{
    counter->Dereference();
}

// It has a constructor of its own, without a parameter: ee:00570597. Our name.
template <class T>
class UReferenceVector : public std::vector<T> {
};

template <class T>
class UReferenceContainer {
public:
    UReferenceContainer() {}
    virtual ~UReferenceContainer() { Clear(); }

    typename std::vector<T>::iterator begin() { return mItems.begin(); }
    typename std::vector<T>::iterator end() { return mItems.end(); }
    T &operator[](U32 index) { return mItems[index]; }
    U32 FUN_0040dd91() const { return mItems.size(); }

    // whether it's in there, and where
    bool FUN_00664fda(const T &item, typename std::vector<T>::iterator &where)
    {
        where = std::find(begin(), end(), item);
        return where != end();
    }
    bool Contains(const T &item)
    {
        typename std::vector<T>::iterator where;
        return FUN_00664fda(item, where);
    }
    void Add(const T &item)
    {
        T added = item;
        added->Reference();
        mItems.push_back(added);
    }
    void AddOnce(const T &item)                 // unless it's in there
    {
        if (!Contains(item))
            Add(item);
    }
    bool FUN_0055d34b(typename std::vector<T>::iterator &where)      // drops one
    {
        bool result = false;
        if (where != mItems.end()) {
            DropReference(*where);
            result = true;
            mItems.erase(where);
        }
        return result;
    }
    bool FUN_0055ceef(const T &item)                               // the same
    {
        typename std::vector<T>::iterator where;
        bool result = false;
        if (FUN_00664fda(item, where))
            result = FUN_0055d34b(where);
        return result;
    }

    bool Replace(const T &item, const T &by)
    {
        typename std::vector<T>::iterator where;
        bool isFound = FUN_00664fda(item, where);

        if (isFound) {
            DropReference(*where);
            *where = by;
            (*where)->Reference();
        }
        return isFound;
    }

    // drops the references
    void LetGo()
    {
        for (typename std::vector<T>::iterator item = mItems.begin(); item != mItems.end(); ++item)
            DropReference(*item);
        mItems.clear();
    }
    void FUN_005f1820(const UReferenceContainer &from)      // has the same ones
    {
        Clear();
        for (typename std::vector<T>::const_iterator item = from.mItems.begin(); item != from.mItems.end(); ++item) {
            T added = *item;
            added->Reference();
            mItems.push_back(added);
        }
    }
    void Clear()
    {
        LetGo();
        mItems.clear();
    }

    UReferenceVector<T> mItems;
};

#endif
