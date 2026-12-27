// As ObjectVectorInstances.cpp, for the one class with a virtual destructor: what VC6 makes for its
// vtable is another function when the class is exported, as it is here.
#ifndef PORT
#define DINKUM_BODIES
#define DINKUM_ASSIGN
#define DINKUM_FILL_CALLED
#define DINKUM_DESTROYED_IN_PLACE

#include "FSArchive.h"

#include <vector>

typedef std::vector<FSArchive> Vector1;

void (Vector1::*gInsert1)(Vector1::iterator, size_t, const FSArchive &) = &Vector1::insert;

#endif
