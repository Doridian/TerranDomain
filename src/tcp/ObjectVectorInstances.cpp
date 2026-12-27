// The members of the library's vectors that are functions of their own in the
// original, once for each type (docs/DECOMPILING.md, "The STL"): those of
// objects, where insert calls Fill and has the destructor's call in place.
//
// VC6 ignores `template void Vector::reserve(size_t);`, so pointers to the
// members ask for them. Nothing uses the pointers.
#ifndef PORT
#define DINKUM_BODIES
#define DINKUM_FILLS_CALLED
#define DINKUM_DESTROYED_IN_PLACE

#include "TCPProtocol.h"

#include <vector>

typedef std::vector<DetectedGame> DetectedGames;
typedef std::vector<UWideString> WideStrings;

void (DetectedGames::*gInsertDetectedGame)(DetectedGames::iterator, size_t, const DetectedGame &) = &DetectedGames::insert;
void (WideStrings::*gInsertWideString)(WideStrings::iterator, size_t, const UWideString &) = &WideStrings::insert;

#endif
