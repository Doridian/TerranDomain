// How a file asks for vector's Fill for a type, a function of its own in the original (docs/DECOMPILING.md,
// "The STL"). It's private, and not in the files of the members that call it: where VC6 has its body it
// puts it inline. DINKUM_FILL_DEFINED has to be defined before <vector>.
#ifndef DINKUM_FILLINSTANCES
#define DINKUM_FILLINSTANCES

#include "vector"

// VC6 ignores `template T *std::vector<T>::Fill(...);`, so pointers ask for them
struct FillInstances {
    template <class T>
    struct Of {
        typedef T *(std::vector<T>::*Member)(T *, size_t, const T &);
        static Member Get() { return &std::vector<T>::Fill; }
    };
};

#endif
