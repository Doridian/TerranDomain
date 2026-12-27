// The members of the library's maps that are functions of their own in the
// original, once for each type (docs/DECOMPILING.md, "The STL"): the script's
// tables of keywords, macros and functions.
#ifndef PORT
#define DINKUM_BODIES
#undef DINKUM_INLINE_DEEPER
#undef DINKUM_COPY_CALLED
#define DINKUM_MADE_IN_PLACE

#include "Script.h"
#include "../lle/UString.h"

#include <map>

typedef UString Key1;
typedef std::pair<const Key1, RandomMapKeyword> Value1;
typedef std::tree<Key1, Value1, std::less<Key1>, std::allocator<Value1> > Tree1;

typedef UString Key2;
typedef std::pair<const Key2, UString> Value2;
typedef std::tree<Key2, Value2, std::less<Key2>, std::allocator<Value2> > Tree2;

typedef UString Key3;
typedef std::pair<const Key3, S32> Value3;
typedef std::tree<Key3, Value3, std::less<Key3>, std::allocator<Value3> > Tree3;

#include <TreeInstances.h>
struct TreeInstances {
#include "TreeInstances.inl"
};
#include <TreeInstances.h>
#include "TreeInstances.inl"

#endif
