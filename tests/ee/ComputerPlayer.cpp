// The computer player's managers, with only the fields that a function reads.
// What it asks the rest of the game is replaced on both sides.
#include "SmallWorld.h"

#include "../../src/ee/Class_0048737e.h"
#include "../../src/ee/EECPBuildManager.h"
#include "../../src/ee/EECPCivilizationManager.h"
#include "../../src/ee/EEComputerPlayer.h"
#include "../../src/ee/EETechTree.h"
#include "../../src/ee/RTSRegionTable.h"
#include "../../src/ee/TileTests.h"
#include "Replace.h"

static Test *sTest;
static Made<EECPBuildManager> sManager;
static Made<EECPCivilizationManager> sCivilization;
static Made<EEComputerPlayer> sComputer;
static bool sYes;

typedef std::deque<QueuedBuilding> Queue;
typedef std::vector<U2DPoint<S32> > Tiles;

#define QUEUE "?$deque@U?$pair@KV?$U2DPoint@J@@@std@@V?$allocator@U?$pair@KV?$U2DPoint@J@@@std@@@2@@std@@"

static QueuedBuilding RandomBuilding(Test &t)
{
    return QueuedBuilding(t.Random(0, 5), U2DPoint<S32>(t.Random(0, 20), t.Random(0, 20)));
}

static void PutQueue(Test &t, Queue &queue)
{
    t.Put((U32)queue.size());
    for (Queue::iterator i = queue.begin(); i != queue.end(); ++i) {
        t.Put((*i).first);
        t.Put((*i).second.GetX());
        t.Put((*i).second.GetY());
    }
}

// One queue for all cases, so that it grows and wraps around in its map
static void TestPush(Test &t, bool atFront)
{
    void (Queue::*push)(const QueuedBuilding &);
    Queue queue;

    t.Function(push);
    while (t.Case(4000)) {
        for (S32 i = t.Random(0, 40); i > 0; i--) {
            QueuedBuilding building = RandomBuilding(t);

            (queue.*push)(building);
        }
        for (i = t.Random(0, 45); i > 0 && queue.size() > 0; i--) {
            if (atFront != t.OneIn(4))
                queue.pop_back();
            else
                queue.pop_front();
        }
        PutQueue(t, queue);
    }
}

DIFFTEST(BuildQueuePushFront, "?push_front@" QUEUE "QAEXABU?$pair@KV?$U2DPoint@J@@@2@@Z") { TestPush(t, true); }
DIFFTEST(BuildQueuePushBack, "?push_back@" QUEUE "QAEXABU?$pair@KV?$U2DPoint@J@@@2@@Z") { TestPush(t, false); }

DIFFTEST(BuildQueueErase, "?erase@" QUEUE "QAE?AViterator@12@V312@0@Z")
{
    Queue::iterator (Queue::*erase)(Queue::iterator, Queue::iterator);
    Queue queue;

    t.Function(erase);
    while (t.Case(4000)) {
        for (S32 i = t.Random(0, 40); i > 0; i--) {
            if (t.OneIn(2))
                queue.push_back(RandomBuilding(t));
            else
                queue.push_front(RandomBuilding(t));
        }
        S32 from = t.Random(0, queue.size());
        S32 to = t.OneIn(20) ? queue.size() : t.Random(from, queue.size());
        Queue::iterator next = (queue.*erase)(queue.begin() + from, queue.begin() + to);

        t.Put((S32)(next - queue.begin()));
        PutQueue(t, queue);
    }
}

static bool __fastcall IsUnfinished(EECPUnitManager *, void *, U32 unitClass)
{
    sTest->Put(unitClass);
    return sYes;
}
static EETechTreeNode *__fastcall GetTechnology(EETechTree *, void *, S32 id) { return (EETechTreeNode *)id; }
static void __fastcall Need(EECPResourceManager *, void *, EETechTreeNode *technology, S32 count)
{
    sTest->Put((S32)technology);
    sTest->Put(count);
}

DIFFTEST(BuildLater, "EECPBuildManager::FUN_0046802d")
{
    void (EECPBuildManager::*build)(U32, bool, bool);
    EECPBuildManager manager(sCivilization);
    EEUnitClass **classes;

    t.Function(build);
    t.Find("EEUnitClass::DAT_009418a0", classes);
    sTest = &t;
    Replace(0x48eb1f, IsUnfinished);
    Replace(t, "EECPUnitManager::FUN_0048eb1f", IsUnfinished);
    Replace(0x4019a1, GetTechnology);
    Replace(t, "EETechTree::FUN_004019a1", GetTechnology);
    Replace(0x48b9e9, Need);
    Replace(t, "EECPResourceManager::FUN_0048b9e9", Need);
    manager.mPlayer = sComputer;
    while (t.Case(4000)) {
        U32 i;

        for (i = 0; i < kThings; i++) {
            sClasses[i].Clear();
            sClasses[i]->mTech = i % 3 * 1000 + i;
            classes[i] = sClasses[i];
        }
        sYes = t.OneIn(3);
        (manager.*build)(t.Random(0, kThings - 1), t.OneIn(3), t.OneIn(2));
        for (i = 0; i < kEpochCount; i++) {
            if (manager.mToBuild[i].size() > 8)
                manager.mToBuild[i].clear();
            PutQueue(t, manager.mToBuild[i]);
        }
    }
}

static S32 __fastcall AntiaircraftGun(EECPCivilizationManager *) { return 3; }
static void FindUnits(U32 set, U32 player, std::vector<EEUnit *> &units)
{
    sTest->Put(set);
    sTest->Put(player);
    for (S32 i = 0; i < kThings; i++)
        if (sThings[i]->mHitPoints > 0)
            units.push_back(sThings[i]);
}

DIFFTEST(AntiaircraftReaches, "EECPBuildManager::FUN_00465185")
{
    bool (EECPBuildManager::*isReached)(S32, S32);

    t.Function(isReached);
    sTest = &t;
    Replace(0x46d1dd, AntiaircraftGun);
    Replace(t, "EECPCivilizationManager::FUN_0046d1dd", AntiaircraftGun);
    Replace(0x6363cd, FindUnits);
    Replace(t, "FUN_006363cd", FindUnits);
    sComputer.Clear();          // the other side has been here
    sManager->mPlayer = sComputer;
    while (t.Case(20000)) {
        MakeWorld(t);
        sComputer->mCivilization = sCivilization;
        sComputer->mPlayerNumber = t.Random(0, 7);
        sComputer->mUpgrades.resize(8);
        sComputer->mUpgrades[3] = sUpgrades[0];
        sUpgrades[0]->mRange = t.OneIn(3) ? (float)t.Random(0, 12) : t.RandomFloat(0.0f, 12.0f);
        for (S32 i = 0; i < kThings; i++) {
            sThings[i]->mTileX = t.Random(0, 20);
            sThings[i]->mTileY = t.Random(0, 20);
        }
        t.Put((sManager->*isReached)(t.Random(0, 20), t.Random(0, 20)));
    }
}

static bool __fastcall IsServed(void *, void *, S32 effect, S32 x, S32 y, U32 player)
{
    return (x * 7 + y * 3 + effect + player) % 3 == 0;
}

DIFFTEST(LeastServed, "??RLeastServedSorter@@QBE_NPAVClass_0048737e@@0@Z")
{
    struct Sorter {
        S32 mEffect;
        U32 mPlayer;
    } sorter;
    bool (Sorter::*isLess)(Class_0048737e *, Class_0048737e *);
    static Made<Class_0048737e> areas[2];

    areas[0].Clear();           // the other side has been here
    areas[1].Clear();

    t.Function(isLess);
    Replace(0x663ca0, IsServed);
    Replace(t, "EEAEManager::FUN_00663ca0", IsServed);
    while (t.Case(10000)) {
        MakeWorld(t);
        for (S32 i = 0; i < kThings; i++) {
            sThings[i]->mTileX = t.Random(0, 20);
            sThings[i]->mTileY = t.Random(0, 20);
        }
        for (i = 0; i < 2; i++) {
            areas[i]->mResources.clear();
            for (S32 j = t.Random(0, 5); j > 0; j--)
                areas[i]->mResources.push_back(sThings[t.Random(0, kThings - 1)]);
        }
        sorter.mEffect = t.Random(0, 5);
        sorter.mPlayer = t.Random(0, 7);
        t.Put((sorter.*isLess)(areas[0], areas[1]));
    }
}

DIFFTEST(NearestGate, "NearestGateSorter::operator()")
{
    bool (U2DPoint<S32>::*isLess)(EEUnit *, EEUnit *);

    t.Function(isLess);
    while (t.Case(10000)) {
        U2DPoint<S32> from(t.Random(-3, 6), t.Random(-3, 6));

        for (S32 i = 0; i < 2; i++) {
            sThings[i]->mTileX = t.Random(-3, 6);
            sThings[i]->mTileY = t.Random(-3, 6);
        }
        t.Put((from.*isLess)(sThings[0], sThings[1]));
    }
}

DIFFTEST(TilePartition, "?Partition@std@@YA?AV?$vector_iterator@V?$U2DPoint@J@@PAV1@AAV1@@1@V21@0UTileSorter@@PAV?$U2DPoint@J@@@Z")
{
    Tiles::iterator (*partition)(Tiles::iterator, Tiles::iterator, TileSorter, U2DPoint<S32> *);

    t.Function(partition);
    while (t.Case(10000)) {
        Tiles tiles;
        S32 i;

        for (i = t.Random(17, 60); i > 0; i--)
            tiles.push_back(U2DPoint<S32>(t.Random(0, 20), t.Random(0, 20)));
        U2DPoint<S32> from(t.Random(0, 20), t.Random(0, 20));

        t.Put((S32)(partition(tiles.begin(), tiles.end(), TileSorter(from), NULL) - tiles.begin()));
        t.Put(&tiles[0], tiles.size() * sizeof(tiles[0]));
    }
}

DIFFTEST(RegionsOfTiles, "?FUN_0046a644@?$RTSRegionTable@PAVEEComplexUnit@@@@QBEXABV?$U2DRectangle@J@@AAV?$vector@PAV?$RTSRegion@PAVEEComplexUnit@@@@V?$allocator@PAV?$RTSRegion@PAVEEComplexUnit@@@@@std@@@std@@@Z")
{
    typedef RTSRegionTable<EEComplexUnit *> Table;
    void (Table::*find)(const U2DRectangle<S32> &, std::vector<RTSRegion<EEComplexUnit *> *> &) const;
    static Made<Table> table;
    static Made<RTSRegion<EEComplexUnit *> > regions[6 * 6];

    t.Function(find);
    table->mRegions = regions[0];
    while (t.Case(20000)) {
        std::vector<RTSRegion<EEComplexUnit *> *> found;
        U2DRectangle<S32> tiles;

        table->mWidth = t.Random(1, 6);
        table->mHeight = t.Random(1, 6);
        table->mTilesPerRegion = t.Random(1, 7);
        tiles.SetLeft(t.Random(-12, 50));
        tiles.SetTop(t.Random(-12, 50));
        tiles.SetRight(tiles.GetLeft() + t.Random(-3, 30));
        tiles.SetBottom(tiles.GetTop() + t.Random(-3, 30));
        (((Table *)table)->*find)(tiles, found);
        t.Put((U32)found.size());
        for (U32 i = 0; i < found.size(); i++)
            t.Put((S32)(found[i] - (RTSRegion<EEComplexUnit *> *)regions[0]));
    }
}
