// The pools of the lists' nodes that the engine's headers give every module that
// includes them (UList<T>::sPool, src/lle/UList.h), with the functions they take.
// The plug-in has no such lists. The original's are in exported classes of lle's
// (GELOD, U2DSparseArrayPointContainer), which VC6 instantiates wherever they're
// seen.
#ifndef PORT
#include "../lle/GELOD.h"
#include "../lle/U2DSparseArrayPointContainerListHeader.h"

void *gRangePool = &UList<U2DSparseArrayPointContainerNode>::sPool;
void *gVertexPool = &UList<GELODVertex *>::sPool;
void *gPolygonPool = &UList<GELODPolygon *>::sPool;
void *gMetaVertexPool = &UList<GELODMetaVertex *>::sPool;

#endif
