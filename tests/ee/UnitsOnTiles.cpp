// Units and the tiles they are on: which, who is sent off them, how far others are
// to go. The path finding is answered here.
#include "../difftest/Difftest.h"

#include "Replace.h"
#include "SmallWorld.h"
#include "Watch.h"

#include "../../src/ee/EEAIPathSubSector.h"
#include "../../src/ee/EEAutoPathRequest.h"
#include "../../src/ee/EEDoppelgangerManager.h"
#include "../../src/ee/EEEffectManager.h"
#include "../../src/ee/EEGraphicEffect.h"
#include "../../src/ee/EEPathManager.h"
#include "../../src/ee/EEPlayerStatistics.h"
#include "../../src/ee/EESavedGroup.h"
#include "../../src/ee/EETechTree.h"
#include "../../src/ee/Passable.h"
#include "../../src/ee/UnitFunctions.h"
#include "../../src/lle/GETerrainMesh.h"

typedef std::vector<U2DPoint<S32> > Tiles;

static Virtuals sUnitTable;
static Virtuals sClassTable;
static GE3DPoint sWhere;

static void PutTiles(Test &t, const Tiles &tiles)
{
    t.Put((U32)tiles.size());
    for (U32 i = 0; i < tiles.size(); i++)
        t.Put(&tiles[i], 8);
}

static void __fastcall WhereIsIt(EEUnit *unit, int, GE3DPoint &location)
{
    PutThing(*sTest, unit);
    location = sWhere;
}

static U32 __fastcall MayStand(EEUnit *there, int, EEUnit *unit)
{
    PutThing(*sTest, there);
    PutThing(*sTest, unit);
    return sTest->OneIn(4) ? 0xcdcdcd00 : 0xcdcdcd01;
}

static U32 __fastcall IsGone(EEUnit *unit)
{
    sTest->Put("gone");
    PutThing(*sTest, unit);
    return sTest->OneIn(4) ? 0xcdcdcd01 : 0xcdcdcd00;
}

static void __fastcall GoesAway(EEUnit *unit, int, EEPlayer *player, EEUnitClass *unitClass, S32 x, S32 y, bool isAll)
{
    sTest->Put("goes");
    PutThing(*sTest, unit);
    sTest->Put(player->mPlayerNumber);
    sTest->Put(unitClass == NULL ? -1 : (S32)unitClass->mIndex);
    sTest->Put(x);
    sTest->Put(y);
    sTest->Put(isAll);
}

static void MakeTables(Test &t)
{
    sTest = &t;
    sUnitTable.Copy("EEComplexUnit::vftable", 60);
    sUnitTable.Set(18, (void *)MayStand);
    sUnitTable.Set(22, (void *)IsGone);
    sUnitTable.Set(23, (void *)WhereIsIt);
    sUnitTable.Set(31, (void *)GoesAway);
}

static void Place(Test &t)
{
    static const S32 sTypes[] = { kClassLandCitizen, kClassNavalCitizen, 1, 3, 25 };
    static const float sSizes[] = { 0.3f, 1.0f, 2.0f, 3.0f };

    MakeWorld(t);
    for (S32 i = 0; i < kThings; i++) {
        EEComplexUnit *thing = sThings[i];
        EEUnitClass *unitClass = sClasses[i];
        GETransformation &location = const_cast<GETransformation &>(thing->GetLocation());

        location.SetOrientationYPR(t.RandomFloat(-3.0f, 3.0f), t.RandomFloat(-0.5f, 0.5f), 0.0f);
        location.SetPosition(t.RandomFloat(0.0f, 9.0f), t.RandomFloat(0.0f, 9.0f), t.RandomFloat(0.0f, 2.0f));
        sUnitTable.Give(thing);
        thing->mTileX = t.Random(2, 6);
        thing->mTileY = t.Random(2, 6);
        thing->mTile = sTiles[thing->mTileY * kSize + thing->mTileX];
        thing->mTile->mHeight = t.RandomFloat(0.0f, 2.0f);
        unitClass->mClassType = i == 0 ? 1 : sTypes[t.Random(0, 4)];
        unitClass->mTerrain = t.Random(0, 7);
        unitClass->mField_a8 = t.OneIn(2);
        unitClass->mFamily = t.OneIn(2) ? 17 : 18;
        unitClass->mInnerCollisionSphere = sSizes[t.Random(0, 3)];
        sUpgrades[i]->mAttack = t.OneIn(2) ? 0.0f : 3.0f;
        if (i > 0 && !t.OneIn(6)) {
            sNodes[i].mUnit = t.OneIn(9) ? NULL : (RTSUnit *)thing;
            sNodes[i].mNext = thing->mTile->mFirstUnit;
            thing->mTile->mFirstUnit = &sNodes[i];
        }
    }
    sWhere.SetXYZ(t.RandomFloat(0.0f, 9.0f), t.RandomFloat(0.0f, 9.0f), t.RandomFloat(0.0f, 2.0f));
}

DIFFTEST(TilesOfUnit, "FUN_0063305a")
{
    void (*take)(EEUnit *, Tiles &, float);
    t.Function(take);
    MakeTables(t);
    while (t.Case(20000)) {
        Tiles tiles;

        Place(t);
        if (t.OneIn(8))
            sThings[0]->mTileX = -10000;
        if (t.OneIn(8))
            sThings[0]->mTileY = -10000;
        take(sThings[0], tiles, t.RandomFloat(0.0f, 2.0f));
        PutTiles(t, tiles);
    }
}

DIFFTEST(FreeTilesAround, "FUN_00636734")
{
    void (*around)(EEUnit *, Tiles &);
    t.Function(around);
    MakeTables(t);
    while (t.Case(20000)) {
        Tiles tiles;

        Place(t);
        sThings[0]->mTileX = t.Random(-1, 8);
        if (t.OneIn(9))
            EEWorld::DAT_00918300.mMap = NULL;
        around(sThings[0], tiles);
        PutTiles(t, tiles);
    }
}

struct Doing {
    U32 mUnknown[9];
    U32 mState;
};

DIFFTEST(OffTheSite, "FUN_0063892e")
{
    void (*send)(EEUnit *, EEUnitClass *, RTSPlayer *, const U2DPoint<S32> &, bool);
    static Doing sDoing[kThings];
    t.Function(send);
    MakeTables(t);
    while (t.Case(20000)) {
        static const U32 sStates[] = { 5000, 4026, 4004, 1000 };
        S32 i;

        Place(t);
        for (i = 0; i < kThings; i++) {
            sDoing[i].mState = sStates[t.Random(0, 3)];
            *(Doing **)&sThings[i]->mAction = t.OneIn(5) ? NULL : &sDoing[i];
            sClasses[i]->mIndex = 100 + i;
        }
        U2DPoint<S32> tile(t.Random(3, 5), t.Random(3, 5));
        bool hasBuilding = t.OneIn(2);
        send(hasBuilding ? (EEUnit *)sThings[0] : NULL, sClasses[0], sPlayers[t.Random(0, 2)], tile, t.OneIn(3));
    }
}

static U32 __fastcall FindWay(EEPathManager *, int, EEComplexUnit *unit, EEMap *map, const U2DPoint<S32> &from,
                              const U2DPoint<S32> &to, const U2DRectangle<S32> &bounds, Tiles &way, U32 id, S32 limit,
                              void *modifier, Tiles *tiles)
{
    PutThing(*sTest, unit);
    sTest->Put(map == (EEMap *)sMap);
    sTest->Put(&from, 8);
    sTest->Put(&to, 8);
    sTest->Put(&bounds, 16);
    sTest->Put((U32)way.size());
    sTest->Put(id);
    sTest->Put(limit);
    sTest->Put(modifier != NULL);
    sTest->Put(tiles == NULL);
    if (!sTest->OneIn(4))
        way.push_back(U2DPoint<S32>(to.GetX() + sTest->OneIn(4), to.GetY() + sTest->OneIn(4)));
    if (sTest->OneIn(2))
        way.push_back(from);
    return 0;
}

DIFFTEST(HowFarByWay, "FUN_00635924")
{
    float (*ask)(EEComplexUnit *, const U2DPoint<S32> &, S32, bool);
    t.Function(ask);
    MakeTables(t);
    Replace(t, "EEPathManager::FUN_004a189c", (void *)FindWay);
    while (t.Case(20000)) {
        Place(t);
        sThings[0]->mTileX = t.Random(0, 40);
        sThings[0]->mTileY = t.Random(0, 40);
        sMap->mSize = t.Random(30, 60);
        U2DPoint<S32> tile(t.Random(0, 40), t.Random(0, 40));
        t.Put(ask(sThings[0], tile, t.Random(-2, 70), t.OneIn(2)));
        t.Put(&tile, 8);
    }
}

static const S32 kSectors = 4;
static EEAIPathSubSector *sSectors[kSectors];

static EEAIPathSubSector *__fastcall SectorAt(void *, int, U32 x, U32 y)
{
    sTest->Put(x);
    sTest->Put(y);
    return sTest->OneIn(12) ? NULL : sSectors[(x + 2 * y) % kSectors];
}

static U32 __fastcall IsBetweenPassable(EEAIPathSubSector *, int, EEAIPathSubSector *other, const Passable_0061e60c &passable)
{
    sTest->Put(other->mID);
    sTest->Put(&passable, 0x15);
    return sTest->OneIn(2) ? 0xcdcdcd01 : 0xcdcdcd00;
}

static void __fastcall CanBeOn(EEUnitClass *, int, EEUnit *unit, Passable_0061e60c &passable)
{
    PutThing(*sTest, unit);
    sTest->Put(&passable, 0x15);
    passable.mIsPassable[sTest->Random(0, 14)] = true;
}

static double __fastcall DistanceTo(EEComplexUnit *unit, int, EEComplexUnit *other)
{
    PutThing(*sTest, unit);
    PutThing(*sTest, other);
    return sTest->OneIn(3) ? 64.0 : sTest->Random(0, 130);
}

static EEAutoPathRequest *__fastcall Search(void *, int, U32 player, const U2DPoint<S32> &from, const U2DPoint<S32> &to,
                                            const Passable_0061e60c &passable, U32 id, S32 limit, void *modifier,
                                            bool isInOneTurn)
{
    sTest->Put(player);
    sTest->Put(&from, 8);
    sTest->Put(&to, 8);
    sTest->Put(&passable, 0x15);
    sTest->Put(id);
    sTest->Put(limit);
    sTest->Put(modifier == NULL);
    sTest->Put(isInOneTurn);
    if (sTest->OneIn(8))
        return NULL;
    EEAutoPathRequest *request = new EEAutoPathRequest(1, player, from, to, passable);
    request->mIsDone = !sTest->OneIn(6);
    for (S32 i = sTest->Random(0, 3); i > 0; i--)
        request->mWay.push_back(U2DPoint<S32>(sTest->Random(0, 8), sTest->Random(0, 8)));
    return request;
}

DIFFTEST(IsWayThere, "FUN_0062a522")
{
    bool (*ask)(EEComplexUnit *, EEComplexUnit *, U2DPoint<S32> &, bool, S32);
    S32 i;
    t.Function(ask);
    MakeTables(t);
    sClassTable.Copy("EEUnitClass::vftable", 60);
    sClassTable.Set(10, (void *)CanBeOn);
    for (i = 0; i < kSectors; i++) {
        Tiles tiles;
        sSectors[i] = new EEAIPathSubSector;
        for (S32 x = 0; x < 4; x++)
            tiles.push_back(U2DPoint<S32>(2 * i + x % 2, 3 * i % 7 + x / 2));
        sSectors[i]->FUN_0042ec8b(tiles);
        sSectors[i]->mID = i;
    }
    Replace(t, "EEAIContinentManager::FUN_0042c52f", (void *)SectorAt);
    Replace(t, "EEAIPathSubSector::FUN_0042eae8", (void *)IsBetweenPassable);
    Replace(t, "EEComplexUnit::FUN_00406d5e", (void *)DistanceTo);
    Replace(t, "EEPathManager::FUN_004a15e7", (void *)Search);
    while (t.Case(40000)) {
        U2DPoint<S32> from(-1, -1);

        Place(t);
        for (i = 0; i < kSectors; i++) {
            sSectors[i]->mCenter.SetXY(t.Random(0, 8), t.Random(0, 8));
            sSectors[i]->mKind = t.Random(11, 15);
            sSectors[i]->mNeighbours.clear();
            for (S32 j = 0; j < kSectors; j++)
                if (t.OneIn(2))
                    sSectors[i]->mNeighbours.push_back(sSectors[j]);
        }
        for (i = 0; i < 2; i++) {
            sClassTable.Give((EEUnitClass *)sClasses[i]);
            sClasses[i]->mTerrain = t.Random(1, 7);
            sClasses[i]->mSpeed = t.OneIn(8) ? 0.0f : 1.0f;
            sClasses[i]->mField_3b0 = t.OneIn(4);
            sUpgrades[i]->mRange = (float)t.Random(0, 6);
            sThings[i]->mUnknown1d8 = t.OneIn(8) ? (EEComplexUnit *)sThings[3] : NULL;
        }
        t.Put(ask(sThings[0], sThings[1], from, t.OneIn(2), t.OneIn(3) ? -1 : t.Random(-1, 27)));
        t.Put(&from, 8);
    }
}

static void __cdecl SomeTiles(EEUnit *unit, Tiles &tiles, float more)
{
    PutThing(*sTest, unit);
    sTest->Put(more);
    for (S32 i = sTest->Random(1, 5); i > 0; i--)
        tiles.push_back(U2DPoint<S32>(sTest->Random(0, 12), sTest->Random(0, 12)));
}

DIFFTEST(HighestGround, "FUN_0062a199")
{
    float (*ask)(EEUnit *, const GE3DPoint &);
    t.Function(ask);
    MakeTables(t);
    GETerrainMesh &mesh = *new (&sMap->GetTerrainMesh()) GETerrainMesh;
    mesh.CreateFlatMesh(6, 6);
    Replace(t, "FUN_0063305a", (void *)SomeTiles);
    while (t.Case(20000)) {
        Place(t);
        for (U32 y = 0; y < 14; y++)
            for (U32 x = 0; x < 14; x++)
                if (mesh.GetIsValidPoint(x, y))
                    mesh.SetZ(x, y, t.RandomFloat(-3.0f, 3.0f));
        t.Put(ask(sThings[0], GE3DPoint(t.RandomFloat(4.0f, 8.0f), t.RandomFloat(4.0f, 8.0f), 0.0f)));
    }
}

DIFFTEST(UnderWater, "FUN_0062a476")
{
    void (*sink)(EEUnit *, GE3DPoint &);
    t.Function(sink);
    MakeTables(t);
    Watch(t, "FUN_0062a199", "_ul:f");
    while (t.Case(5000)) {
        GE3DPoint location(t.RandomFloat(0.0f, 9.0f), t.RandomFloat(0.0f, 9.0f), t.RandomFloat(-1.5f, 1.5f));
        Place(t);
        sClasses[0]->mField_1d4 = t.RandomFloat(0.0f, 2.0f);
        sink(sThings[0], location);
        t.Put(&location, sizeof(location));
    }
}

DIFFTEST(WallPiece, "FUN_0063842b")
{
    S32 (*turn)(GETransformation &, S32, S32);
    S32 which = 0;
    t.Function(turn);
    while (t.Case(100)) {
        GETransformation location;
        location.MakeIdentity();
        t.Put(turn(location, which % 16 - 1, which));
        t.Put(&location, sizeof(location));
        which++;
    }
}

// ---- a unit changes its player ----

static Virtuals sGroupTable;
static Made<EESavedGroup> sGroups[kSavedGroupCount];
static Made<EEGraphicEffect> sEffects[2];

static S32 WhichGroup(void *group)
{
    return (S32)((char *)group - (char *)(EESavedGroup *)sGroups[0]) / (S32)sizeof(sGroups[0]);
}

static U32 __fastcall IsIn(EESavedGroup *group, int, EEComplexUnit *unit)
{
    sTest->Put(WhichGroup(group));
    PutThing(*sTest, unit);
    return sTest->OneIn(4) ? 0xcdcdcd01 : 0xcdcdcd00;
}

static void __fastcall LeaveGroup(EESavedGroup *group, int, EEComplexUnit *unit)
{
    sTest->Put("leaves");
    sTest->Put(WhichGroup(group));
    PutThing(*sTest, unit);
}

static EEUnit *__cdecl AnotherOne(EEUnit *unit, U32 player, EEUnitClass *unitClass)
{
    PutThing(*sTest, unit);
    sTest->Put(player);
    sTest->Put(unitClass == NULL);
    return (EEComplexUnit *)sThings[1];
}

static void __fastcall Count(EEPlayerStatistics *statistics, int, U32 which, U32 amount)
{
    S32 i;
    for (i = 0; i < 3 && statistics != &sPlayers[i]->mStatistics; i++)
        ;
    sTest->Put(i);
    sTest->Put(which);
    sTest->Put(amount);
}

static void __fastcall Uncount(EEPlayerStatistics *statistics, int, U32 which, U32 amount)
{
    sTest->Put("less");
    Count(statistics, 0, which, amount);
}

static S32 __fastcall ShowEffect(void *, int, EEUnit *unit, EEGraphicEffect *effect, U32 *id, bool keeps, U32 weapon, U32 queue)
{
    PutThing(*sTest, unit);
    sTest->Put(effect == sEffects[1]);
    sTest->Put(id == NULL && !keeps && weapon == 0 && queue == 0);
    return 0;
}

DIFFTEST(AnotherPlayers, "FUN_00638670")
{
    EEComplexUnit *(*change)(EEUnit *, U32, bool);
    static Doing sDoing[kThings];
    S32 i;
    t.Function(change);
    MakeTables(t);
    sUnitTable.Set(24, Watch("goes", "@bbb:v"));
    sClassTable.Copy("EEUnitClass::vftable", 60);
    sClassTable.Set(8, Watch("follows", "uu:v"));
    sClassTable.Set(21, Watch("is complex", ":b"));
    sClassTable.Set(29, Watch("enters", "u:v"));
    sGroupTable.Copy("EESavedGroup::vftable", 30);
    sGroupTable.Set(3, (void *)IsIn);
    sGroupTable.Set(10, (void *)LeaveGroup);
    Replace(t, "FUN_0062f2e5", (void *)AnotherOne);
    Watch(t, "EEPlayer::FUN_00559e80", "u:v");
    Watch(t, "EEPlayer::FUN_00558cb6", "ib:v");
    Watch(t, "EEPlayer::FUN_0055c0a2", "i:v");
    Watch(t, "EEComplexUnit::FUN_005efcf0", "@i:v");
    Watch(t, "EEComplexUnit::FUN_005efd6d", "@iib:v");
    Watch(t, "EEComplexUnit::FUN_005e9664", "@i:v");
    Watch(t, "EEComplexUnit::FUN_005e95d2", "@:v");
    Watch(t, "EEComplexUnit::FUN_005f077c", "@i:v");
    Watch(t, "EEPhysics::FUN_0054770c", "uu:v");
    Watch(t, "EEPlayerStatistics::FUN_0055dd66", "_u:r");
    Replace(t, "EEPlayerStatistics::FUN_0055dbcf", (void *)Count);
    Replace(t, "EEPlayerStatistics::FUN_0055db8e", (void *)Uncount);
    Replace(t, "EEEffectManager::FUN_004fae07", (void *)ShowEffect);
    while (t.Case(30000)) {
        Place(t);
        for (i = 0; i < kSavedGroupCount; i++) {
            sGroupTable.Give((EESavedGroup *)sGroups[i]);
            for (S32 j = 0; j < 3; j++)
                sPlayers[j]->mSavedGroups[i] = sGroups[i];
        }
        for (i = 0; i < 2; i++) {
            sClassTable.Give((EEUnitClass *)sClasses[i]);
            sClasses[i]->mClassType = t.Random(1, 30);
            if (t.OneIn(2))
                sClasses[i]->mClassType = t.OneIn(2) ? kClassGate : kClassAirplane;
            sClasses[i]->mIndex = t.OneIn(3) ? 0xdf : 7;
            sClasses[i]->mIsInSet9 = t.OneIn(2);
            sClasses[i]->mUnknown61e = t.OneIn(2);
            sEffects[i]->mField_b0 = 0.5f;
            sClasses[i]->mField_250 = t.OneIn(4) ? NULL : (EEGraphicEffect *)sEffects[i];
            sUpgrades[i]->mHitPoints = t.Random(1, 4);
            sThings[i]->mHitPoints = t.Random(1, 4);
            sThings[i]->mComplexUnit = sThings[i];
            sThings[i]->mUnknown1cc = t.OneIn(3) ? (EEComplexUnit *)sThings[2] : NULL;
            sThings[i]->mAnimation = t.Random(0, 20);
            sThings[i]->mUnknown27c = t.Random(0, 2);
            sDoing[i].mState = t.Random(1, 100);
            *(Doing **)&sThings[i]->mAction = t.OneIn(5) ? NULL : &sDoing[i];
        }
        if (t.OneIn(12))
            sThings[1]->mComplexUnit = NULL;
        // without one what's shown would be looked for in no unit, as in the original
        if (sThings[1]->mComplexUnit == NULL)
            sClasses[0]->mField_250 = NULL;
        std::vector<S32> *queue = new (&sThings[1]->mBuildingQueue) std::vector<S32>;
        for (i = t.Random(0, 2); i > 0; i--)
            queue->push_back(i);
        PutThing(t, change(sThings[0], t.Random(0, 2), t.OneIn(2)));
        t.Put((U32)queue->size());
        t.Put(sThings[1]->mUnknown27c);
    }
}
