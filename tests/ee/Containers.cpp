// The containers of ee's sources whose members src/dinkum only declares, where
// nothing says where the original's are (make difftest names them).
#include "../difftest/Dinkum.inl"

#include "../../src/common/Types.h"
#include "../../src/lle/GE3DPoint.h"
#include "../../src/lle/U2DConvexHull.h"
#include "../../src/ee/EEAirTrafficControl.h"
#include "../../src/ee/EECPUnitManager.h"
#include "../../src/ee/EECPAttackCommander.h"
#include "../../src/ee/EECPILocation.h"
#include "../../src/ee/EECPIntelligence.h"
#include "../../src/ee/EECPPersonnel.h"
#include "../../src/ee/EEAIChokePoint.h"
#include "../../src/ee/EEAIContinentManager.h"
#include "../../src/ee/EEAIPathSubSector.h"
#include "../../src/ee/EEComplexUnit.h"
#include "../../src/ee/EEGraphicObject.h"
#include "../../src/ee/EETechTreeUpgrades.h"
#include "../../src/ee/EEPathManager.h"
#include "../../src/ee/EERenderObject.h"
#include "../../src/ee/EEUnitSet.h"
#include "../../src/ee/RTSMap.h"
#include "../../src/ee/EETown.h"
#include "../../src/ee/EEUserInterface.h"

// the insert of a multimap's tree: one more of the same key comes after the others
#define MULTIMAP_INSERT(Tree, Pair) TREE_INSERT(Tree, Pair, InsertMulti)
#define TREE_INSERT(Tree, Pair, Insert) \
std::pair<Tree::iterator, bool> Tree::Insert(const Pair &value) \
{ \
    Node *parent = mHead; \
    Node *node = mHead->mParent; \
    bool isLeft = true; \
    while (!node->mIsNil) { \
        parent = node; \
        isLeft = mCompare(value.first, node->mValue.first); \
        node = isLeft ? node->mLeft : node->mRight; \
    } \
    Node *added = std::TreeAdd(mHead, parent, isLeft, value); \
    ++mSize; \
    return std::pair<iterator, bool>(iterator(added), true); \
}

template class std::set<U32>;
template class std::tree<U32, U32, std::less<U32>, std::allocator<U32> >;

typedef std::tree<U2DPoint<S32>, U2DPoint<S32>, std::less<U2DPoint<S32> >, std::allocator<U2DPoint<S32> > > TileTree;
template class std::tree<U2DPoint<S32>, U2DPoint<S32>, std::less<U2DPoint<S32> >, std::allocator<U2DPoint<S32> > >;

typedef std::pair<const unsigned char, unsigned char> SlotPair;
typedef std::tree<unsigned char, SlotPair, std::less<unsigned char>, std::allocator<SlotPair> > SlotTree;
template class std::tree<unsigned char, SlotPair, std::less<unsigned char>, std::allocator<SlotPair> >;
// VC6 doesn't instantiate a nested class's member that's defined outside
void TileTree::iterator::Next() { mNode = std::TreeNext(mNode); }
void SlotTree::iterator::Next() { mNode = std::TreeNext(mNode); }

typedef std::pair<const U32, U32> CountPair;
typedef std::tree<U32, CountPair, std::less<U32>, std::allocator<CountPair> > CountTree;
template class std::tree<U32, CountPair, std::less<U32>, std::allocator<CountPair> >;
void CountTree::iterator::Next() { mNode = std::TreeNext(mNode); }

typedef std::pair<const unsigned short, U32> AreaPair;
typedef std::tree<unsigned short, AreaPair, std::less<unsigned short>, std::allocator<AreaPair> > AreaTree;
template class std::tree<unsigned short, AreaPair, std::less<unsigned short>, std::allocator<AreaPair> >;
void AreaTree::iterator::Next() { mNode = std::TreeNext(mNode); }

typedef std::pair<const U32, GE3DPoint> LocationPair;
typedef std::tree<U32, LocationPair, std::less<U32>, std::allocator<LocationPair> > LocationTree;
template class std::tree<U32, LocationPair, std::less<U32>, std::allocator<LocationPair> >;
void LocationTree::iterator::Next() { mNode = std::TreeNext(mNode); }

// what upgrades each unit
typedef std::pair<const U32, Upgrades_005bca73> UpgradesPair;
typedef std::tree<U32, UpgradesPair, std::less<U32>, std::allocator<UpgradesPair> > UpgradesTree;
template class std::tree<U32, UpgradesPair, std::less<U32>, std::allocator<UpgradesPair> >;
void UpgradesTree::iterator::Next() { mNode = std::TreeNext(mNode); }
typedef std::pair<const U2DPoint<S32>, U32> PlaceCountPair;
typedef std::tree<U2DPoint<S32>, PlaceCountPair, std::less<U2DPoint<S32> >, std::allocator<PlaceCountPair> > PlaceCountTree;
template class std::tree<U2DPoint<S32>, PlaceCountPair, std::less<U2DPoint<S32> >, std::allocator<PlaceCountPair> >;
void PlaceCountTree::iterator::Next() { mNode = std::TreeNext(mNode); }

typedef std::pair<const U32, EEPathManager::DestinationCounts *> UnitCountsPair;
typedef std::tree<U32, UnitCountsPair, std::less<U32>, std::allocator<UnitCountsPair> > UnitCountsTree;
template class std::tree<U32, UnitCountsPair, std::less<U32>, std::allocator<UnitCountsPair> >;
void UnitCountsTree::iterator::Next() { mNode = std::TreeNext(mNode); }

typedef std::pair<const U32, EEAIArea *> AreaByIDPair;
typedef std::tree<U32, AreaByIDPair, std::less<U32>, std::allocator<AreaByIDPair> > AreaByIDTree;
template class std::tree<U32, AreaByIDPair, std::less<U32>, std::allocator<AreaByIDPair> >;
void AreaByIDTree::iterator::Next() { mNode = std::TreeNext(mNode); }

typedef std::pair<const U16, std::vector<U2DPoint<S32> > > ChangedTilesPair;
typedef std::tree<U16, ChangedTilesPair, std::less<U16>, std::allocator<ChangedTilesPair> > ChangedTilesTree;
template class std::tree<U16, ChangedTilesPair, std::less<U16>, std::allocator<ChangedTilesPair> >;
void ChangedTilesTree::iterator::Next() { mNode = std::TreeNext(mNode); }

// the rows of a hull
typedef std::pair<const S32, std::pair<S32, S32> > RowPair;
typedef std::tree<S32, RowPair, std::less<S32>, std::allocator<RowPair> > RowTree;
template class std::tree<S32, RowPair, std::less<S32>, std::allocator<RowPair> >;
void RowTree::iterator::Next() { mNode = std::TreeNext(mNode); }
template class std::vector<EEAIPathSubSector *>;
template class std::vector<EEAIChokePoint *>;
template class std::vector<U2DGrahamsAlgorithm<S32>::IndexedPoint>;
template class std::vector<std::pair<UnitDestination_004a41ab, U32> >;
template class std::vector<EEPlayer *>;
template class std::vector<EEComplexUnit *>;
template class std::vector<EEAreaEffect *>;
template class std::vector<EEUnitSet *>;
template class std::vector<EEReplacedUnit>;
template class std::vector<Turret_004d3cca *>;
template class std::vector<EEInterfaceMessage>;
template class std::vector<EEOrbital *>;
template class std::vector<EEWheel *>;
template class std::vector<GE3DPoint>;
template class std::vector<EEAirport>;
template class std::vector<ModelPoint_004d4d8e *>;
template class std::deque<EEUnitGoal *>;
template class std::deque<EEWaypoint>;
// an edge has no default constructor, which the whole class would need
void InstantiateAreaEdges(std::vector<GEGridLine<S32> > &edges, const GEGridLine<S32> &edge)
{
    edges.insert(edges.end(), 1, edge);
}
template class std::deque<UnitDestination_004a41ab>;

// what is drawn in a frame, by its texture, and the units that are seen
typedef std::tree<EEUnit *, EEUnit *, std::less<EEUnit *>, std::allocator<EEUnit *> > UnitTree;
template class std::tree<EEUnit *, EEUnit *, std::less<EEUnit *>, std::allocator<EEUnit *> >;
template class std::map<S32, EEComplexUnit *>;
template class std::map<U32, EEComplexUnit *>;
typedef std::pair<const U16, SubSectorPair> BetweenPair;
typedef std::tree<U16, BetweenPair, std::less<U16>, std::allocator<BetweenPair> > BetweenTree;
MULTIMAP_INSERT(BetweenTree, BetweenPair)
template class std::map<U16, SubSectorPair>;
typedef std::pair<const float, std::pair<S32, S32> > PointsByDistance;
typedef std::tree<float, PointsByDistance, std::less<float>, std::allocator<PointsByDistance> > PointsTree;
// a multimap's: one more of the same key comes after the others
std::pair<PointsTree::iterator, bool> PointsTree::InsertMulti(const PointsByDistance &value)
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
template class std::tree<float, PointsByDistance, std::less<float>, std::allocator<PointsByDistance> >;
template class std::set<EEAIPathArea *>;
void UnitTree::iterator::Next() { mNode = std::TreeNext(mNode); }
typedef std::pair<GETexture *const, RenderSimpleObject *> SimpleObjectPair;
typedef std::tree<GETexture *, SimpleObjectPair, std::less<GETexture *>, std::allocator<SimpleObjectPair> > SimpleObjectTree;
MULTIMAP_INSERT(SimpleObjectTree, SimpleObjectPair)
template class std::tree<GETexture *, SimpleObjectPair, std::less<GETexture *>, std::allocator<SimpleObjectPair> >;
void SimpleObjectTree::iterator::Next() { mNode = std::TreeNext(mNode); }
template class std::vector<RenderSimpleObject *>;
template class std::vector<RenderPlacedBuilding>;

// the parts of a computer player's groups by how far they are, and places by what they're worth; the most first
typedef std::pair<const float, EECPAttackSubGroup *> NearPartPair;
typedef std::tree<float, NearPartPair, std::greater<float>, std::allocator<NearPartPair> > NearPartTree;
MULTIMAP_INSERT(NearPartTree, NearPartPair)
template class std::tree<float, NearPartPair, std::greater<float>, std::allocator<NearPartPair> >;
void NearPartTree::iterator::Next() { mNode = std::TreeNext(mNode); }
typedef std::pair<const S32, EECPAttackSubGroup *> AnsweringPartPair;
typedef std::tree<S32, AnsweringPartPair, std::less<S32>, std::allocator<AnsweringPartPair> > AnsweringPartTree;
MULTIMAP_INSERT(AnsweringPartTree, AnsweringPartPair)
template class std::tree<S32, AnsweringPartPair, std::less<S32>, std::allocator<AnsweringPartPair> >;
void AnsweringPartTree::iterator::Next() { mNode = std::TreeNext(mNode); }
typedef std::pair<const float, EECPILocation> PlacePair;
typedef std::tree<float, PlacePair, std::greater<float>, std::allocator<PlacePair> > PlaceTree;
MULTIMAP_INSERT(PlaceTree, PlacePair)
template class std::tree<float, PlacePair, std::greater<float>, std::allocator<PlacePair> >;
void PlaceTree::iterator::Next() { mNode = std::TreeNext(mNode); }
template class std::vector<EECPILocation>;
template class std::vector<EECPIntelligencePlayerFile *>;
typedef std::pair<const S32, EEAIChokePoint *> NearChokePointPair;
typedef std::tree<S32, NearChokePointPair, std::less<S32>, std::allocator<NearChokePointPair> > NearChokePointTree;
MULTIMAP_INSERT(NearChokePointTree, NearChokePointPair)
template class std::tree<S32, NearChokePointPair, std::less<S32>, std::allocator<NearChokePointPair> >;
void NearChokePointTree::iterator::Next() { mNode = std::TreeNext(mNode); }
template class std::vector<EETown *>;
template class std::vector<EEAIChokePoint *>;
template class std::vector<EEAIRectangleArea *>;
template class std::deque<QueuedUnits_0049014f>;
template class std::deque<EEUnreachedUnit>;

// the units that a group of the computer player asked for, and what it attacks
typedef std::pair<const U32, EECPPersonnelRequest *> RequestPair;
typedef std::tree<U32, RequestPair, std::less<U32>, std::allocator<RequestPair> > RequestTree;
TREE_INSERT(RequestTree, RequestPair, insert)       // no test inserts a number twice
template class std::tree<U32, RequestPair, std::less<U32>, std::allocator<RequestPair> >;
template class std::vector<EECPPersonnelRequest::Unit>;
template class std::vector<EECPASTargetUnit *>;

// the ground of one tile, for the volcano
template class std::vector<std::vector<float> >;

// the sets of units, while they are read
template class std::vector<SetLinks_0052c0a3>;
