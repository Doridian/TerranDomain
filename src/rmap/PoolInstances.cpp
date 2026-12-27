// The pool of a list's nodes that the engine's headers give every module that
// includes them (UList<T>::sPool, src/lle/UList.h), with the functions it takes.
// The plug-in has no such list. The original's is an exported class of lle's
// (U2DSparseArrayPointContainer), which VC6 instantiates wherever it's seen.
#ifndef PORT
#include "../lle/U2DSparseArrayPointContainerListHeader.h"

void *gRangePool = &UList<U2DSparseArrayPointContainerNode>::sPool;

#endif
