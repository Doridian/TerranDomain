// The containers that lle's sources use, with the members src/dinkum only
// declares, so that the test program links.
#include "../difftest/Dinkum.inl"

#include "../../src/lle/ESChecksum.h"
#include "../../src/lle/ESProfile.h"
#include "../../src/lle/FSPersistent.h"
#include "../../src/lle/GERectangle.h"
#include "../../src/lle/GEViewport.h"
#include "../../src/lle/TSScheduler.h"
#include "../../src/lle/U2DSparseArray.h"
#include "../../src/lle/UReferenceCounter.h"
#define private public
#include "../../src/lle/FSArchive.h"
#include "../../src/lle/GEPolygonGroup.h"
#undef private

typedef UReferenceCounter Counter;

template class std::deque<U32>;

template class std::vector<ESChecksumEntry>;
template class std::vector<FSArchive>;
template class std::vector<FSFileSpec>;
template class std::vector<GE2DPoint>;
template class std::vector<GE3DPlane>;
template class std::vector<GE3DPoint>;
template class std::vector<GEPolygon *>;
template class std::vector<GERectangle>;
template class std::vector<TSThread *>;
template class std::vector<U2DPoint<S32> >;
template class std::vector<U2DSparseArrayPointContainerListHeader *>;
template class std::vector<UString *>;
template class std::vector<UString>;
template class std::vector<UWideString>;
template class std::vector<void (*)(bool)>;

// VC6 doesn't instantiate a nested class's member that's defined outside
#define TREE(K, V) \
    template class std::tree<K, V, std::less<K>, std::allocator<V> >; \
    void std::tree<K, V, std::less<K>, std::allocator<V> >::iterator::Next() { mNode = std::TreeNext(mNode); }
#define PAIR(K, T) std::pair<const K, T>
typedef const char *Text;
typedef Counter *CounterPointer;
typedef FSPersistent *PersistentPointer;
typedef Counter::ReferenceMap *ReferenceMapPointer;
typedef Counter::ObjectMap *ObjectMapPointer;
typedef PAIR(CounterPointer, ReferenceMapPointer) ObjectPair;
typedef PAIR(UString, FSArchive::ArchivedFile) FATPair;
typedef PAIR(UString, U32) CallerPair;
typedef PAIR(UWideString, ESProfileHistory) ProfilePair;
typedef PAIR(UWideString, UWideString) TagPair;
typedef PAIR(Text, U32) ReferencePair;
typedef PAIR(S32, PersistentPointer) PersistentPair;
typedef PAIR(U32, UString) LinePair;
typedef PAIR(U32, ObjectMapPointer) BucketPair;

TREE(CounterPointer, ObjectPair)
TREE(UString, UString)
TREE(UString, FATPair)
TREE(UString, CallerPair)
TREE(UWideString, ProfilePair)
TREE(UWideString, TagPair)
TREE(Text, ReferencePair)
TREE(S32, PersistentPair)
TREE(U32, LinePair)
TREE(U32, BucketPair)
