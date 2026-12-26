// EEHerd: the animals' functions that don't match byte for byte
// (docs/GAMECODE.md). The rest of the game is replaced on both sides, and says
// what it was asked.
#define protected public
#include "../../src/lle/U2DConvexHull.h"
#undef protected
#include "Watch.h"

#define private public
#define protected public
#include "../../src/ee/EEAnimal.h"
#include "../../src/ee/EEFCircle.h"
#include "../../src/ee/EEHerd.h"
#include "../../src/ee/EEUGAttackUnit.h"
#include "../../src/ee/EEUGLocation.h"
#include "../../src/ee/RTSRegionTable.h"
#undef protected
#undef private

typedef std::vector<EEComplexUnit *> Units;
typedef std::vector<U2DPoint<S32> > Tiles;

const S32 kAnimals = 4;
const S32 kHerds = 5;

// the start of IsHerdTarget, which src/ee/EEHerd.cpp has for itself
struct HerdTarget {
    U16 mContinent;
    bool mIsFish;
    bool mIsUnderWay;
};

static Made<EEAnimal> sAnimals[kAnimals];
static EEAnimal *sAnimalRows[kAnimals];
static Made<EEHerd> sHerds[kHerds];
static EEAIContinent *sContinents[3];           // the first is none
static Virtuals sHerdVirtuals;
static Virtuals sUnitVirtuals;

static S32 __fastcall AnyNumber(RTSPhysics *, int, S32 first, S32 last)
{
    sTest->Put(first);
    sTest->Put(last);
    return last < first ? first : sTest->Random(first, last);
}

static double __fastcall AnyFraction(RTSPhysics *, int, float least, float most)
{
    sTest->Put(least);
    sTest->Put(most);
    return sTest->RandomFloat(least, most);
}

static void Lend(void *vector, void *first, U32 size)
{
    ((void **)vector)[1] = first;
    ((void **)vector)[2] = (char *)first + size;
    ((void **)vector)[3] = (char *)first + size;
}

static void SetUp(Test &t)
{
    std::vector<EEAnimal *> *rows;

    sTest = &t;
    t.Find("EEAnimal::DAT_008cfa38", rows);
    Lend(rows, sAnimalRows, sizeof(sAnimalRows));
    sContinents[1] = new EEAIContinent;
    sContinents[2] = new EEAIContinent;
    Lend(&DAT_00917bc8.mContinents, sContinents, sizeof(sContinents));
    Replace(t, "RTSPhysics::FUN_005531c2", (void *)AnyNumber);
    Replace(t, "RTSPhysics::FUN_005531a8", (void *)AnyFraction);
}

static void MakeAnimals(Test &t)
{
    S32 i;

    MakeWorld(t);
    for (i = 0; i < kAnimals; i++) {
        sAnimals[i].Clear();
        sAnimalRows[i] = sAnimals[i];
        for (S32 *field = &sAnimals[i]->mField_70; field <= &sAnimals[i]->mField_e0; field++)
            *field = t.Random(0, 100);
        sAnimals[i]->mIndex = i;
        sAnimals[i]->mField_78 = RandomBool(t);
        sAnimals[i]->mField_84 = RandomBool(t);
        sAnimals[i]->mGraphic = t.OneIn(2) ? NULL : (EEGraphicObject *)(0x1000 + i);
    }
    for (i = 0; i < kThings; i++) {
        sThings[i]->mUnitID = 100 + i;
        sThings[i]->mTileX = t.OneIn(4) ? kOffTheMap : t.Random(0, kSize - 1);
        sThings[i]->mTileY = t.Random(0, kSize - 1);
        sThings[i]->mUnknown33b = t.OneIn(3);
        sThings[i]->mUnknown343 = t.OneIn(2);
        sThings[i]->mReferenceCount = 5;
        sClasses[i]->mAnimal = t.Random(0, kAnimals - 1);
        sUpgrades[i]->mGraphic = (EEGraphicObject *)(0x2000 + i);
        EEWaypoint waypoint;
        for (S32 j = t.Random(0, 4); j > 0; j--) {
            waypoint.mLocation.SetXYZ(t.RandomFloat(0.0f, 9.0f), t.RandomFloat(0.0f, 9.0f), 0.0f);
            sThings[i]->mWaypoints.push_back(waypoint);
        }
    }
}

static void ClearUnits()
{
    for (S32 i = 0; i < kThings; i++)
        sThings[i]->mWaypoints.clear();
}

static void AddUnits(Test &t, Units &units, S32 least)
{
    for (S32 i = t.Random(least, 4); i > 0; i--)
        units.push_back(sThings[t.Random(0, kThings - 1)]);
}

// what isn't a pointer of a herd's
static void PutHerd(Test &t, EEHerd *herd)
{
    t.Put(herd->mUnits.size());
    for (U32 i = 0; i < herd->mUnits.size(); i++)
        PutThing(t, herd->mUnits[i]);
    t.Put(&herd->mRange, (char *)&herd->mUnknowna4 - (char *)&herd->mRange);
    t.Put(herd->mUnknowna4 == NULL ? -1 : herd->mUnknowna4->mIndex);
    t.Put(herd->mPathRequest == NULL);
    PutThing(t, herd->mLeader);
    PutThing(t, herd->mTarget);
    t.Put(&herd->mUnknownb8, (char *)&herd->mUnknownf9 + 1 - (char *)&herd->mUnknownb8);
    for (S32 j = 0; j < kThings; j++) {
        t.Put(sThings[j]->mReferenceCount);
        t.Put(sThings[j]->mUnknown200 == herd);
    }
}

DIFFTEST(NewHerd, "??0EEHerd@@QAE@PAVEEPlayer@@JG@Z")
{
    void (__fastcall *make)(void *, int, EEPlayer *, S32, U16);
    t.Function(make);
    SetUp(t);
    while (t.Case(3000)) {
        static Made<EEHerd> sHerd;
        MakeAnimals(t);
        memset((void *)(EEHerd *)sHerd, 0xcd, sizeof(EEHerd));
        make(sHerd, 0, sPlayers[1], t.Random(0, kAnimals - 1), (U16)t.Random());
        t.Put(sHerd->mPlayer == (EEPlayer *)sPlayers[1]);
        t.Put(sHerd->mGraphics.size());
        t.Put(sHerd->mGraphics.begin() == sHerd->mGraphics.end());
        t.Put(sHerd->mTiles.Size());
        PutHerd(t, sHerd);
        ClearUnits();
    }
}

DIFFTEST(TileOfRange, "EEHerd::FUN_0049de43")
{
    void *(__fastcall *any)(EEHerd *, int, U2DPoint<S32> *);
    t.Function(any);
    SetUp(t);
    while (t.Case(2000)) {
        U2DPoint<S32> tile;
        MakeWorld(t);
        sHerds[0]->mRange.SetLeft(t.Random(0, 50));
        sHerds[0]->mRange.SetTop(t.Random(0, 50));
        sHerds[0]->mRange.SetRight(t.Random(50, 99));
        sHerds[0]->mRange.SetBottom(t.Random(50, 99));
        t.Put(any(sHerds[0], 0, &tile) == &tile);
        t.Put(&tile, 8);
    }
}

static void __fastcall Prey(EEPlayer *player, int, EEHerd **test, std::vector<EEHerd *> &herds)
{
    sTest->Put(player->mPlayerNumber);
    sTest->Put(*test == (EEHerd *)sHerds[0]);
    for (S32 i = sTest->Random(0, 4); i > 0; i--)
        herds.push_back(sHerds[sTest->Random(1, kHerds - 1)]);
}

static double __fastcall DistanceOfHerds(EEHerd *herd, int, EEHerd *other)
{
    for (S32 i = 0; i < kHerds; i++) {
        if (herd == (EEHerd *)sHerds[i])
            sTest->Put(i);
        if (other == (EEHerd *)sHerds[i])
            sTest->Put(i);
    }
    return sTest->Random(0, 5) * 0.5;
}

static void __fastcall Surround(EEHerd *herd, int, EEComplexUnit *prey)
{
    sTest->Put("surround");
    PutThing(*sTest, prey);
    herd->mTarget = sTest->OneIn(3) ? NULL : prey;
}

DIFFTEST(FindPrey, "EEHerd::FUN_0049e022")
{
    bool (EEHerd::*find)();
    t.Function(find);
    SetUp(t);
    Replace(0x4a0007, (void *)Prey);
    if (!t.IsOriginal())
        Replace(t, "EEPlayer::FUN_004a0007", (void *)Prey);
    Replace(t, "EEAIArea::FUN_0041135b", (void *)DistanceOfHerds);
    Replace(t, "EEHerd::FUN_0049f0c3", (void *)Surround);
    Watch(t, "EEComplexUnit::FUN_00406d5e", "u:f");
    while (t.Case(20000)) {
        S32 i;
        MakeAnimals(t);
        for (i = 0; i < kHerds; i++) {
            sHerds[i].Clear();
            AddUnits(t, sHerds[i]->mUnits, i == 0 ? 1 : 0);
        }
        EEHerd *herd = sHerds[0];
        herd->mPlayer = sPlayers[t.Random(0, 2)];
        herd->mLeader = t.OneIn(2) ? NULL : (EEComplexUnit *)sThings[0];
        herd->mTarget = t.OneIn(2) ? NULL : (EEComplexUnit *)sThings[1];
        t.Put((herd->*find)());
        PutHerd(t, herd);
        for (i = 0; i < kHerds; i++)
            sHerds[i]->mUnits.clear();
        ClearUnits();
    }
}

DIFFTEST(HerdHunts, "EEHerd::FUN_0049f4fb")
{
    U32 (EEHerd::*tick)(U32);
    t.Function(tick);
    SetUp(t);
    sMade[0] = (U32)Watch("delete goal", "i:v");
    Watch(t, "??0EEUGAttackUnit@@QAE@PAVEEComplexUnit@@PAVEEUnit@@_N@Z", "uub:h");
    Watch(t, "EEHerd::FUN_0049de9d", "upbi:b");
    Watch(t, "EEHerd::FUN_0049eea6", "ib:v");
    while (t.Case(10000)) {
        MakeAnimals(t);
        EEHerd *herd = sHerds[0];
        sHerds[0].Clear();
        AddUnits(t, herd->mUnits, 0);
        for (S32 i = 0; i < kThings; i++)
            sThings[i]->mCurrentGoal = t.OneIn(2) ? NULL : (EEUnitGoal *)1;
        herd->mUnknowna4 = sAnimals[t.Random(0, kAnimals - 1)];
        herd->mTarget = t.OneIn(5) ? NULL : (EEComplexUnit *)sThings[1];
        herd->mUnknownc4 = t.Random(0, 11);
        t.Put((herd->*tick)(t.Random()));
        PutHerd(t, herd);
        herd->mUnits.clear();
        ClearUnits();
    }
}

DIFFTEST(IsTarget, "IsHerdTarget::FUN_0049ff5f")
{
    bool (EEAIArea::*is)(EEComplexUnit *);      // any class
    t.Function(is);
    SetUp(t);
    Watch(t, "EEAIContinentManager::FUN_0041e111", "u:r");
    while (t.Case(100000)) {
        static const S32 sIndices[] = { 0x6b, 0x6c, 0x6d, 0x6e, 0xd2, 0xd3, 0xd4 };
        static const S32 sTypes[] = { 9, 10, 11, 26, 27, 28 };
        HerdTarget test;
        MakeAnimals(t);
        test.mContinent = (U16)t.Random(0, 3);
        test.mIsFish = t.OneIn(2);
        test.mIsUnderWay = t.OneIn(2);
        sClasses[0]->mIndex = sIndices[t.Random(0, 6)];
        sClasses[0]->mClassType = sTypes[t.Random(0, 5)];
        t.Put(((EEAIArea *)&test->*is)(sThings[0]));
        ClearUnits();
    }
}

DIFFTEST(TargetsIn, "?FUN_00488b73@@YAJABV?$U2DRectangle@J@@AAV?$vector@PAVEEComplexUnit@@V?$allocator@PAVEEComplexUnit@@@std@@@std@@ABUIsHerdTarget@@_N@Z")
{
    static Made<RTSRegionTable<EEComplexUnit *> > sTable;
    S32 (*find)(const U2DRectangle<S32> &, Units &, const HerdTarget &, bool);
    t.Function(find);
    SetUp(t);
    Watch(t, "EEAIContinentManager::FUN_0041e111", "u:r");
    DAT_00917bc8.mWidth = kSize;
    DAT_00917bc8.mHeight = kSize;
    while (t.Case(20000)) {
        RTSRegion<EEComplexUnit *> regions[9];
        HerdTarget test;
        Units units;
        U2DRectangle<S32> area;
        S32 i;
        MakeAnimals(t);
        sTable->mRegions = regions;
        sTable->mTilesPerRegion = 3;
        sTable->mTilesInRegion = 9;
        sTable->mWidth = 3;
        sTable->mHeight = 3;
        sMap->mUnitRegions = sTable;
        for (i = 0; i < kThings; i++) {
            S32 x = t.Random(0, kSize - 1);
            S32 y = t.Random(0, kSize - 1);
            sThings[i]->mTileX = x;
            sThings[i]->mTileY = y;
            sThings[i]->mHitPoints = 1;
            sClasses[i]->mTerrain = (unsigned char)t.Random(0, 7);
            sClasses[i]->mIndex = 0x6c;
            regions[x / 3 * 3 + y / 3].mUnits.push_back(sThings[i]);
            if (t.OneIn(3))                                     // one that is in two
                regions[t.Random(0, 8)].mUnits.push_back(sThings[i]);
        }
        test.mContinent = (U16)(t.OneIn(2) ? 0 : t.Random(1, 3));
        test.mIsFish = !t.OneIn(4);
        test.mIsUnderWay = t.OneIn(4);
        area.SetLeft(t.Random(-1, 5));
        area.SetTop(t.Random(-1, 5));
        area.SetRight(t.Random(3, kSize));
        area.SetBottom(t.Random(3, kSize));
        if (t.OneIn(2))
            units.push_back(sThings[0]);
        t.Put(find(area, units, test, t.OneIn(2)));
        t.Put(units.size());
        for (U32 j = 0; j < units.size(); j++)
            PutThing(t, units[j]);
        ClearUnits();
    }
}

// where the map ends, in the two functions that leave it or sit down
static void *__fastcall TileAt(EEMap *, int, U32 x, U32 y)
{
    sTest->Put(x);
    sTest->Put(y);
    return sTest->OneIn(2) ? NULL : (EETile *)sTiles[0];
}

static EEAIContinent *__fastcall AnyContinent(EEAIContinentManager *, int, unsigned char kind, URandom &random)
{
    sTest->Put((U32)kind);
    sTest->Put(&random == &gPhysicsThread->mRandom);
    return sContinents[sTest->Random(0, 2)];
}

static void *__fastcall AnyTile(EEAIContinent *, int, U2DPoint<S32> *result)
{
    result->SetXY(sTest->Random(-20, 20), sTest->Random(-20, 20));
    return result;
}

DIFFTEST(HerdLeaves, "EEHerd::FUN_0049f83d")
{
    static Made<EEUGLocation> sLocations[4];
    static Made<EEUGAttackUnit> sAttack;
    static Virtuals sGoal;
    static Virtuals sOtherGoal;
    static Virtuals sContinent;
    U32 (EEHerd::*tick)(U32);
    void *(__fastcall *makeQueue)(void *, int, EEComplexUnit *);
    S32 i;

    t.Function(tick);
    t.Find("??0EEGoalQueueContainer@@QAE@PAVEEComplexUnit@@@Z", makeQueue);
    SetUp(t);
    sGoal.Copy("EEUGLocation::vftable", 40);
    sOtherGoal.Copy("EEUGAttackUnit::vftable", 40);
    sContinent.Copy("EEAIContinent::vftable", 14);
    sContinent.Set(8, (void *)AnyTile);
    sContinent.Give(sContinents[1]);
    sContinent.Give(sContinents[2]);
    sMade[0] = (U32)Watch("delete goal", "i:v");
    Watch(t, "??0EEUGLocation@@QAE@MMM_N00M0E@Z", "fffbbbfbb:h");
    Watch(t, "EEHerd::FUN_0049de9d", "upbi:b");
    Replace(t, "EEMap::FUN_004039ac", (void *)TileAt);
    Replace(t, "EEAIContinentManager::FUN_00426168", (void *)AnyContinent);
    while (t.Case(20000)) {
        static U32 sQueues[kThings][sizeof(EEGoalQueueContainer) / 4];
        MakeAnimals(t);
        EEHerd *herd = sHerds[0];
        sHerds[0].Clear();
        for (i = 0; i < 4; i++) {
            sLocations[i].Clear();
            sGoal.Give((EEUGLocation *)sLocations[i]);
            sLocations[i]->mLocation.SetXYZ(t.RandomFloat(-20.0f, 20.0f), t.RandomFloat(-20.0f, 20.0f), 0.0f);
        }
        sOtherGoal.Give((EEUGAttackUnit *)sAttack);
        for (i = 0; i < kThings; i++) {
            const_cast<GETransformation &>(sThings[i]->GetLocation()).SetPosition(
                t.RandomFloat(-20.0f, 20.0f), t.RandomFloat(-20.0f, 20.0f), 1.0f);
            makeQueue(sQueues[i], 0, sThings[i]);
            EEGoalQueueContainer *queue = (EEGoalQueueContainer *)sQueues[i];
            for (S32 j = t.Random(0, 3); j > 0; j--)
                queue->mGoals.push_back(t.OneIn(4) ? (EEUnitGoal *)(EEUGAttackUnit *)sAttack
                                                   : (EEUnitGoal *)(EEUGLocation *)sLocations[t.Random(0, 3)]);
            Lend(&sThings[i]->mGoalQueues, queue, sizeof(EEGoalQueueContainer));
        }
        AddUnits(t, herd->mUnits, 0);
        herd->mUnknownc4 = kHerdLeaves;
        t.Put((herd->*tick)(t.Random()));
        PutHerd(t, herd);
        for (i = 0; i < kThings; i++) {
            ((EEGoalQueueContainer *)sQueues[i])->mGoals.clear();
            Lend(&sThings[i]->mGoalQueues, NULL, 0);
        }
        herd->mUnits.clear();
        ClearUnits();
    }
}

static bool __fastcall Joins(EEHerd *herd, int, EEComplexUnit *unit)
{
    S32 i;
    sTest->Put("joins");
    PutThing(*sTest, unit);
    for (i = 0; i < kHerds && (EEHerd *)sHerds[i] != herd; i++)
        ;
    sTest->Put(i);                                              // kHerds: a new one
    return !sTest->OneIn(3);
}

static bool __fastcall MayJoin(EEHerd *herd, int, EEComplexUnit *unit)
{
    sTest->Put("may join");
    PutThing(*sTest, unit);
    sTest->Put((U32)herd->mUnknownf6);
    return sTest->OneIn(3);
}

static bool __fastcall HasUnit(EEHerd *herd, int, EEComplexUnit *unit)
{
    sTest->Put("has");
    PutThing(*sTest, unit);
    sTest->Put((U32)herd->mUnknownf6);
    return sTest->OneIn(6);
}

DIFFTEST(AnimalGetsHerd, "EEPlayer::FUN_00554bfd")
{
    bool (EEPlayer::*add)(EEComplexUnit *);
    t.Function(add);
    SetUp(t);
    sMade[0] = (U32)Watch("delete herd", "i:v");
    Watch(t, "EEHerd::FUN_0049e237", "_u:b");
    Watch(t, "EEAIContinentManager::FUN_0042c464", "p:v");
    Replace(t, "EEHerd::FUN_0049efdb", (void *)MayJoin);
    Replace(t, "EEHerd::FUN_0049c882", (void *)Joins);
    Replace(t, "EEHerd::FUN_004a00b0", (void *)HasUnit);
    Watch(t, "??0EEHerd@@QAE@PAVEEPlayer@@JG@Z", "pis:h");
    while (t.Case(20000)) {
        MakeAnimals(t);
        EEPlayer *player = sPlayers[0];
        EEComplexUnit *unit = sThings[0];
        for (S32 i = 0; i < kHerds; i++) {
            sHerds[i].Clear();
            sHerds[i]->mUnknownf6 = (U16)i;
        }
        for (S32 j = t.Random(0, kHerds); j > 0; j--)
            player->mHerds.push_back(sHerds[j - 1]);
        U32 count = player->mHerds.size();
        unit->mUnknown1e4 = t.OneIn(2) ? NULL : (EEComplexUnit *)sThings[1];
        EEWorld::DAT_00918300.mLastHerd = (unsigned short)t.Random(0, 9);
        DAT_00917bc8.mLastID = t.Random(0, 9);
        t.Put((player->*add)(unit));
        t.Put(player->mHerds.size());
        if (player->mHerds.size() > count)
            t.Put(player->mHerds.back()->mID);
        t.Put((U32)EEWorld::DAT_00918300.mLastHerd);
        t.Put(DAT_00917bc8.mLastID);
        player->mHerds.clear();
        ClearUnits();
    }
}

static Made<EEFInwardCircle> sCircle;

static EEFormation *__cdecl MakeCircle(S32 kind)
{
    sTest->Put(kind);
    return (EEFInwardCircle *)sCircle;
}

static void __fastcall Slots(EEFCircle *circle, int, Units &units, std::vector<EEFormationSlot> &slots)
{
    sTest->Put(&circle->mLocation, sizeof(GE3DPoint));
    sTest->Put(circle->mLeastRadius);
    sTest->Put(units.size());
    for (S32 i = sTest->Random(0, 3); i > 0; i--)
        slots.push_back(EEFormationSlot(GE3DPoint(sTest->RandomFloat(0.0f, 9.0f), sTest->RandomFloat(0.0f, 9.0f), 0.0f),
                                        NULL, sTest->RandomFloat(-3.0f, 3.0f)));
}

static S32 __cdecl Ships(const U2DRectangle<S32> &area, Units &units, const HerdTarget &test, bool isUnique)
{
    sTest->Put(&area, sizeof(area));
    sTest->Put((U32)test.mContinent);
    sTest->Put(test.mIsFish);
    sTest->Put(test.mIsUnderWay);
    sTest->Put(isUnique);
    AddUnits(*sTest, units, 0);
    return units.size();
}

DIFFTEST(BirdsSitDown, "EEHerd::FUN_0049cc37")
{
    static Virtuals sCircleVirtuals;
    bool (EEHerd::*land)();
    t.Function(land);
    SetUp(t);
    sCircleVirtuals.Copy("EEFInwardCircle::vftable", 3);
    sCircleVirtuals.Set(2, (void *)Slots);
    sUnitVirtuals.Copy("EEComplexUnit::vftable", 60);
    sUnitVirtuals.Set(23, Watch("middle", "L:v"));
    sMade[0] = (U32)Watch("delete goal", "i:v");
    Watch(t, "??0EEUGLocation@@QAE@ABVGE3DPoint@@_N11M1E@Z", "lbbbfbb:h");
    Watch(t, "EEHerd::FUN_0049de9d", "upbi:b");
    Watch(t, "EEComplexUnit::FUN_00406d5e", "u:d");
    Replace(t, "EEFormation::FUN_004d7cfc", (void *)MakeCircle);
    Replace(t, "?FUN_00488b73@@YAJABV?$U2DRectangle@J@@AAV?$vector@PAVEEComplexUnit@@V?$allocator@PAVEEComplexUnit@@@std@@@std@@ABUIsHerdTarget@@_N@Z",
            (void *)Ships);
    while (t.Case(20000)) {
        S32 i;
        MakeAnimals(t);
        EEHerd *herd = sHerds[0];
        sHerds[0].Clear();
        sCircle.Clear();
        sCircleVirtuals.Give((EEFInwardCircle *)sCircle);
        for (i = 0; i < kThings; i++) {
            sUnitVirtuals.Give((EEComplexUnit *)sThings[i]);
            // up to 7 waypoints more, so that the one asked for is there
            EEWaypoint waypoint;
            if (t.OneIn(2))
                while (sThings[i]->mWaypoints.size() < 9) {
                    waypoint.mLocation.SetXYZ(t.RandomFloat(0.0f, 9.0f), t.RandomFloat(0.0f, 9.0f), 0.0f);
                    sThings[i]->mWaypoints.push_back(waypoint);
                }
            else
                while (sThings[i]->mWaypoints.size() > 1)
                    sThings[i]->mWaypoints.pop_back();
        }
        for (i = 1; i < 3; i++)
            sContinents[i]->mKind = (unsigned char)(t.OneIn(2) ? kContinentWater : t.Random(1, 4));
        AddUnits(t, herd->mUnits, 0);
        herd->mContinent = (U16)t.Random(0, 2);
        herd->mTarget = t.OneIn(2) ? NULL : (EEComplexUnit *)sThings[1];
        t.Put((herd->*land)());
        PutHerd(t, herd);
        herd->mUnits.clear();
        ClearUnits();
    }
}

static EEUnit *__fastcall UnitOf(RTSWorld *, int, U32 id)
{
    sTest->Put(id);
    return id < kThings ? (EEUnit *)(EEComplexUnit *)sThings[id] : NULL;
}

static void __fastcall NewTiles(EEHerd *, int, const Tiles &tiles)
{
    sTest->Put("tiles");
    sTest->Put(tiles.size());
    for (U32 i = 0; i < tiles.size(); i++)
        sTest->Put(&tiles[i], 8);
}

static void __fastcall Young(EEHerd *, int, Units &units)
{
    sTest->Put(units.size());
    AddUnits(*sTest, units, 0);
}

DIFFTEST(HerdIsLoaded, "EEHerd::FUN_0049e6df")
{
    static Virtuals sOnlyUnit;
    S32 (EEHerd::*load)(U32, U32);
    t.Function(load);
    SetUp(t);
    sHerdVirtuals.Copy("EEHerd::vftable", 11);
    sHerdVirtuals.Set(2, (void *)NewTiles);
    sUnitVirtuals.Copy("EEComplexUnit::vftable", 60);
    sOnlyUnit.Copy("EEUnit::vftable", 40);
    Replace(t, "RTSWorld::FUN_0053b889", (void *)UnitOf);
    Replace(t, "EEHerd::FUN_0049ddb9", (void *)Young);
    Watch(t, "EEHerd::FUN_0049ef73", "ii:v");
    Watch(t, "EEHerd::FUN_0049d43e", ":v");
    Watch(t, "EEAIContinentManager::FUN_0041e111", "u:r");
    while (t.Case(30000)) {
        S32 i;
        MakeAnimals(t);
        EEHerd *herd = sHerds[0];
        sHerds[0].Clear();
        sHerdVirtuals.Give(herd);
        if (t.OneIn(4))
            sAnimalRows[t.Random(0, kAnimals - 1)] = NULL;
        // the animal of the units has to be there
        for (i = 0; i < kThings; i++) {
            while (sAnimalRows[sClasses[i]->mAnimal] == NULL)
                sClasses[i]->mAnimal = t.Random(0, kAnimals - 1);
            if (t.OneIn(5))
                sOnlyUnit.Give((EEComplexUnit *)sThings[i]);
            else
                sUnitVirtuals.Give((EEComplexUnit *)sThings[i]);
            if (t.OneIn(5))
                sThings[i]->mUnknown200 = herd;
        }
        for (i = t.Random(0, 5); i > 0; i--)
            herd->mUnits.push_back((EEComplexUnit *)(t.OneIn(5) ? -1 : t.Random(0, kThings)));
        herd->mLeader = (EEComplexUnit *)(t.OneIn(3) ? -1 : t.Random(0, kThings));
        herd->mTarget = (EEComplexUnit *)(t.OneIn(3) ? -1 : t.Random(0, kThings));
        herd->mPlayer = (EEPlayer *)t.Random(0, 2);
        herd->mUnknowna4 = (EEAnimal *)t.Random(0, kAnimals - 1);
        t.Put((herd->*load)(1, 0));
        t.Put(herd->mPlayer->mPlayerNumber);
        PutHerd(t, herd);
        herd->mUnits.clear();
        ClearUnits();
    }
}
