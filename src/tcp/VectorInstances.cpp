// The members of the library's vectors that are functions of their own in the
// original, once for each type (docs/DECOMPILING.md, "The STL"): those of
// pointers.
//
// VC6 ignores `template void Vector::reserve(size_t);`, so pointers to the
// members ask for them. Nothing uses the pointers.
#ifndef PORT
#define DINKUM_BODIES

#include "TCPProtocol.h"

#include <vector>

typedef std::vector<Connection *> Connections;          // sockaddr_in *'s is folded with it

void (Connections::*gInsertConnection)(Connections::iterator, size_t, Connection *const &) = &Connections::insert;

#endif
