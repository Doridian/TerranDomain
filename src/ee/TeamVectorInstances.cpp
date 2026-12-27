// The insert of the library's vector of EETeam (see ObjectVectorInstances.cpp). It's the only one of all types
// that matches without the last of the library's clean-ups, which leave no code: what else its class has that
// makes the compiler count less isn't known.
#ifndef PORT
#define DINKUM_BODIES
#define DINKUM_LAST_NOT_CLEANED

#include "EETeam.h"

#include <vector>

typedef std::vector<EETeam> Teams;

void (Teams::*gInsertTeam)(Teams::iterator, size_t, const EETeam &) = &Teams::insert;

#endif
