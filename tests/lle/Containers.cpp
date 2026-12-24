// The containers that lle's sources use, with the members src/dinkum only
// declares, so that the test program links.
#include "../difftest/Dinkum.inl"

#include "../../src/lle/ESChecksum.h"
#include "../../src/lle/ESProfile.h"
#include "../../src/lle/FSPersistent.h"
#include "../../src/lle/GEFontBitmap.h"
#include "../../src/lle/GELOD.h"
#include "../../src/lle/GEModelManager.h"
#include "../../src/lle/GERectangle.h"
#include "../../src/lle/GETextureManager.h"
#include "../../src/lle/GEViewport.h"
#include "../../src/lle/TSScheduler.h"
#include "../../src/lle/U2DSparseArray.h"
#include "../../src/lle/UGraph.h"
#include "../../src/lle/UReferenceCounter.h"
#define private public
#include "../../src/lle/GERasterizer.h"
#include "../../src/lle/UIManager.h"
#include "../../src/lle/FSArchive.h"
#include "../../src/lle/GEPolygonGroup.h"
#include "../../src/lle/GETerrainMesh.h"
#include "../../src/lle/GETextureSet.h"
#include "../../src/lle/U2DConvexHull.h"
#undef private
#include "../../src/lle/NELagLossSimulator.h"
#include "../../src/lle/NEMessageManager.h"
#include "../../src/lle/NEMessages.h"
#include "../../src/lle/NEProtocol.h"
#include "../../src/lle/NESynchronousClient.h"
#include "../../src/lle/NESynchronousServer.h"
#include "../../src/lle/NETimestampedMessage.h"
#include "../../src/lle/UIBackground.h"
#include "../../src/lle/UIBackgroundTable.h"
#include "../../src/lle/UIESliderChange.h"
#include "../../src/lle/UIFontTable.h"
#include "../../src/lle/UIHotKey.h"

typedef UReferenceCounter Counter;

struct Triangle {               // GEModelOptimize.cpp's
    U32 mVertices[3];
};
struct NewVertex {              // and GEModelLegacy.cpp's
    GETextureCoordinate mCoordinate;
    U32 mVertex;
};
struct Corner {
    U32 mPolygon;
    U32 mCorner;
};
struct SplitVertex : public NewVertex {
    std::vector<Corner> mCorners;
};
struct NewMaterial {
    UString mName;
    UString mTextureFilename;
    std::vector<U32> mPolygons;
    U32 mTextureIndex;
};

template class std::deque<NEMessage *>;
template class std::deque<NEXferFile *>;
template class std::deque<U32>;
template class std::deque<UIForm::DirtyRectangle>;
template class std::deque<UIManager::TriggeredEvent>;

template class std::vector<Corner>;
template class std::vector<ESChecksumEntry>;
template class std::vector<FSArchive>;
template class std::vector<FSFileSpec>;
template class std::vector<GE2DPoint>;
template class std::vector<GE3DPlane>;
template class std::vector<GE3DPoint>;
template class std::vector<GEBoundingBox>;
template class std::vector<std::vector<GEBoundingBox> >;
template class std::vector<GELODVertex *>;
template class std::vector<GEPolygon *>;
template class std::vector<GERasterizer::Screen *>;
template class std::vector<GERectangle>;
template class std::vector<GETerrainMesh::GETMMaterial>;
template class std::vector<GETerrainMesh::GETMPolygon *>;
template class std::vector<GETerrainMesh::GETMRenderVertex *>;
template class std::vector<GETerrainMesh::TileRow>;
template class std::vector<GETexture *>;
template class std::vector<std::vector<GETexture *> >;
template class std::vector<GETextureSet *>;
template class std::vector<NEMessage *>;
template class std::vector<NEPendingMessage>;
template class std::vector<NEProtocol *>;
template class std::vector<NETimestampedMessage *>;
template class std::vector<NewMaterial>;
template class std::vector<NewVertex>;
template class std::vector<S32>;
template class std::vector<SplitVertex>;
template class std::vector<Triangle>;
template class std::vector<TSThread *>;
template class std::vector<U2DGrahamsAlgorithm<float>::IndexedPoint>;
template class std::vector<U2DPoint<float> >;
template class std::vector<U2DPoint<S32> >;
template class std::vector<U32>;
template class std::vector<std::vector<U32> >;
template class std::vector<U2DSparseArrayPointContainerListHeader *>;
template class std::vector<UGraphSeries>;
template class std::vector<GEFont *>;
template class std::vector<UICDatabase>;
template class std::vector<UIBackground *>;
template class std::vector<UIBackgroundTable *>;
template class std::vector<UIEntity *>;
template class std::vector<UIEventData>;
template class std::vector<UIFontTable *>;
template class std::vector<UIForm *>;
template class std::vector<UIHotKey *>;
template class std::vector<std::vector<UIHotKey *> >;
template class std::vector<UIManager::ControlEventCallback>;
template class std::vector<UIManager::FormEventCallback>;
template class std::vector<UWideString *>;
template class std::vector<UString *>;
template class std::vector<UString>;
template class std::vector<UWideString>;
template class std::vector<unsigned char>;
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
typedef unsigned char Slot;
typedef NEPlayerTiming *TimingPointer;
typedef std::deque<NEXferFile *> *XfersPointer;
typedef std::multimap<U32, Slot> SlotsByChecksum;
typedef PAIR(Slot, bool) AnsweredPair;
typedef PAIR(Slot, NECDIPlayer) DebugPair;
typedef PAIR(Slot, Slot) SendToSlotPair;
typedef PAIR(Slot, TimingPointer) TimingPair;
typedef PAIR(Slot, XfersPointer) XfersPair;
typedef PAIR(U32, SlotsByChecksum) ChecksumsPair;
typedef PAIR(U32, Slot) ChecksumPair;
typedef PAIR(U32, U32) CountPair;
typedef UIEvent *EventPointer;
typedef PAIR(U32, EventPointer) EventPair;
typedef PAIR(float, UWideString) SliderTextPair;
typedef GEModel *ModelPointer;
typedef GETexture *TexturePointer;
typedef PAIR(U32, S32) FramePair;
typedef std::pair<S32, S32> Range;
typedef PAIR(float, Range) DistancePair;
typedef PAIR(S32, Range) RowPair;
typedef PAIR(TexturePointer, U32) TextureIndexPair;
typedef PAIR(UString, ModelPointer) ModelPair;
typedef PAIR(UString, TexturePointer) TexturePair;

// the only tree of multimaps: one more of the same key comes after the others
typedef std::tree<U32, ChecksumPair, std::less<U32>, std::allocator<ChecksumPair> > ChecksumTree;
std::pair<ChecksumTree::iterator, bool> ChecksumTree::insert(const ChecksumPair &value)
{
    Node *parent = mHead;
    Node *node = mHead->mParent;
    bool isLeft = true;
    while (!node->mIsNil) {
        parent = node;
        isLeft = value.first < node->mValue.first;
        node = isLeft ? node->mLeft : node->mRight;
    }
    Node *added = std::TreeAdd(mHead, parent, isLeft, value);
    ++mSize;
    return std::pair<iterator, bool>(iterator(added), true);
}

// NESynchronousServer has a map of numbers and the models' optimizers a
// multimap, and both are the same tree to the linker. The map's operator[] adds
// a 0, the multimap has a 0 only as its first
typedef std::tree<U32, CountPair, std::less<U32>, std::allocator<CountPair> > CountTree;
std::pair<CountTree::iterator, bool> CountTree::insert(const CountPair &value)
{
    Node *parent = mHead;
    Node *node = mHead->mParent;
    bool isLeft = true;
    while (!node->mIsNil) {
        if (value.second == 0 && value.first == node->mValue.first)
            return std::pair<iterator, bool>(iterator(node), false);
        parent = node;
        isLeft = value.first < node->mValue.first;
        node = isLeft ? node->mLeft : node->mRight;
    }
    Node *added = std::TreeAdd(mHead, parent, isLeft, value);
    ++mSize;
    return std::pair<iterator, bool>(iterator(added), true);
}

// U2DPolygon's distances are a multimap, too
typedef std::tree<float, DistancePair, std::less<float>, std::allocator<DistancePair> > DistanceTree;
std::pair<DistanceTree::iterator, bool> DistanceTree::insert(const DistancePair &value)
{
    Node *parent = mHead;
    Node *node = mHead->mParent;
    bool isLeft = true;
    while (!node->mIsNil) {
        parent = node;
        isLeft = value.first < node->mValue.first;
        node = isLeft ? node->mLeft : node->mRight;
    }
    Node *added = std::TreeAdd(mHead, parent, isLeft, value);
    ++mSize;
    return std::pair<iterator, bool>(iterator(added), true);
}

TREE(CounterPointer, ObjectPair)
TREE(float, DistancePair)
TREE(S32, RowPair)
TREE(TexturePointer, TextureIndexPair)
TREE(UString, UString)
TREE(UString, FATPair)
TREE(UString, CallerPair)
TREE(UString, ModelPair)
TREE(UString, TexturePair)
TREE(UWideString, ProfilePair)
TREE(UWideString, TagPair)
TREE(Text, ReferencePair)
TREE(S32, PersistentPair)
TREE(U32, LinePair)
TREE(U32, FramePair)
TREE(U32, BucketPair)
TREE(Slot, AnsweredPair)
TREE(Slot, DebugPair)
TREE(Slot, SendToSlotPair)
TREE(Slot, TimingPair)
TREE(Slot, XfersPair)
TREE(U32, ChecksumsPair)
TREE(U32, ChecksumPair)
TREE(U32, CountPair)
TREE(U32, EventPair)
TREE(float, SliderTextPair)

typedef std::vector<Slot>::iterator SlotIterator;
template void std::sort(SlotIterator, SlotIterator, NESlotComesFirst);
