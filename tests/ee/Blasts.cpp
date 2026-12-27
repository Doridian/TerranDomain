// What a blast hurts, whether a builder is where it can build, and where a
// transport meets those that it takes. What they
// ask is replaced on both sides, and answers by chance.
#include "ComputerWorld.h"

#include "../../src/ee/DbWeaponToHit.h"
#include "../../src/ee/EEEffectManager.h"
#include "../../src/ee/EEUCTransport.h"
#include "../../src/ee/EEUGBuildRepair.h"
#include "../../src/ee/UnitFunctions.h"

const S32 kHits = 3;                // kinds of weapon, and of what is hit

static Virtuals sUnitFunctions;
static Virtuals sKindFunctions;
static Made<EEEffectManager> sEffects;

static float __fastcall HowFar(EEComplexUnit *unit, void *, EEComplexUnit *other)
{
    Tell(1, Number(unit), Number(other));
    return (float)Next(12);
}
static bool __cdecl IsTargetable(EEUnitClass *unitClass)
{
    Tell(2, (S32)((Made<EEUnitClass> *)unitClass - sClasses), 0);
    return Next(6) != 0;
}
static bool __fastcall IsAffected(EEComplexUnit *unit, void *, S32 kind, EEGraphicEffect *&graphic)
{
    Tell(3, Number(unit), kind);
    graphic = Next(2) == 0 ? NULL : (EEGraphicEffect *)&sEffects;
    return Next(2) == 0;
}
static S32 __fastcall StartEffect(EEEffectManager *effects, void *, EEUnit *unit, EEGraphicEffect *, U32 *id, bool keepsUnit,
                                  U32 weapon, U32 queue)
{
    Tell(4, effects == sEffects, Number(unit));
    Tell(id == NULL, keepsUnit, weapon * 16 + queue);
    return 0;
}
static float __fastcall Share(void *, void *, S32 ammoType, EEUnitClass *unitClass, U32 player, U32 otherPlayer)
{
    Tell(5, ammoType, (S32)((Made<EEUnitClass> *)unitClass - sClasses));
    Tell(5, player, otherPlayer);
    return ((S32)Next(6) - 1) * 0.37f;
}
static float __fastcall HeightFactor(EEUnitClass *, void *, EEComplexUnit *unit, EEComplexUnit *target)
{
    Tell(6, Number(unit), Number(target));
    return Next(5) * 0.5f;
}
static void __fastcall IsHurt(EEUnit *unit, void *, EEUnit *attacker, S32 damage, U32 player, S32 kind)
{
    Tell(7, Number(unit), Number(attacker));
    Tell(damage, player, kind);
    unit->mHitPoints -= damage;
    if (unit->mHitPoints < 0)
        unit->mHitPoints = Next(2) == 0 ? 0 : -1;
}

DIFFTEST(BlastHurts, "EEUnitClass::FUN_0061dae6")
{
    void (EEUnitClass::*blast)(EEComplexUnit *, float, float, S32, S32, EEUnit *);
    float (*hits)[kWeaponKindCount];
    S32 i;

    t.Function(blast);
    ReplaceGame(t);
    sUnitFunctions.Fill((void *)No);
    sUnitFunctions.Set(0x70 / 4, (void *)IsHurt);
    ReplaceBoth(t, 0x406d5e, "EEComplexUnit::FUN_00406d5e", (void *)HowFar);
    ReplaceBoth(t, 0x631a09, "EEUUGetIsUnitClassTargetable", (void *)IsTargetable);
    ReplaceBoth(t, 0x5ec289, "EEComplexUnit::FUN_005ec289", (void *)IsAffected);
    ReplaceBoth(t, 0x4fae07, "EEEffectManager::FUN_004fae07", (void *)StartEffect);
    ReplaceBoth(t, 0x4d5f2c, "Class_00917de0::FUN_004d5f2c", (void *)Share);
    ReplaceBoth(t, 0x61e500, "EEUnitClass::FUN_0061e500", (void *)HeightFactor);
    t.Find("DAT_008d2050", hits);
    EEWorld::DAT_00918300.mEffects = sEffects;
    while (t.Case(20000)) {
        MakeSides(t);
        for (i = 0; i < kHits * kHits; i++)
            hits[i / kHits][i % kHits] = t.Random(0, 4) * 0.5f;
        for (i = 0; i < kThings; i++) {
            RTSTile *tile;

            sUnitFunctions.Give((EEComplexUnit *)sThings[i]);
            sThings[i]->mTileX = t.Random(2, 5);
            sThings[i]->mTileY = t.Random(2, 5);
            if (i == 0 && t.OneIn(4))
                sThings[i]->mTileX = 0;                         // at the map's edge
            sThings[i]->mPlayer = sSides[t.Random(1, 2)];
            sThings[i]->mComplexUnit = t.OneIn(9) ? NULL : (EEComplexUnit *)sThings[i];
            sThings[i]->mHitPoints = t.Random(0, 40);
            sThings[i]->mResource = t.Random(1, 3);
            sThings[i]->mResourceAmount = t.Random(0, 9);
            sThings[i]->mUnknown1c0 = t.OneIn(2) ? NULL : (EEUnitClass *)sClasses[t.Random(0, kThings - 1)];
            sClasses[i]->mIndex = t.OneIn(3) ? 367 : 7;
            sClasses[i]->mClassType = t.OneIn(3) ? kClassLandCitizen : kClassLand;
            sClasses[i]->mField_bc = t.Random(0, kHits - 1);
            sClasses[i]->mField_35c = t.OneIn(2) ? 0.0f : 0.5f;
            for (S32 j = 0; j < kHits; j++)
                sUpgrades[i]->mArmor[j] = (float)t.Random(0, 6);
            tile = sTiles[sThings[i]->mTileX * kSize + sThings[i]->mTileY];
            sNodes[i].mUnit = (EEComplexUnit *)sThings[i];
            sNodes[i].mNext = tile->mFirstUnit;
            tile->mFirstUnit = &sNodes[i];
        }
        (sClasses[1]->*blast)(sThings[0], t.Random(0, 30) * 0.1f, t.Random(0, 100) * 0.5f, t.Random(0, 5),
                              t.Random(0, kHits - 1), t.OneIn(3) ? NULL : (EEUnit *)sThings[t.Random(1, kThings - 1)]);
        for (i = 0; i < kThings; i++)
            Tell(sThings[i]->mHitPoints, sThings[i]->mResourceAmount, sThings[i]->mUnknown332);
        t.Put(sState);
        ForgetSides();
    }
}

// a builder and a building
static EEComplexUnit *__cdecl NearestPart(EEUnit *unit, EEComplexUnit *part)
{
    Tell(10, Number(unit), Number(part));
    return sThings[2];
}
static bool __cdecl IsNearEnough(EEComplexUnit *unit, EEComplexUnit *target)
{
    Tell(11, Number(unit), Number(target));
    return Next(5) != 0;
}
static void __fastcall TilesAround(EEUnitClass *unitClass, void *, EEUnit *unit, std::vector<U2DPoint<S32> > *tiles,
                                   bool isPastWalls, bool add)
{
    Tell(12, Number(unit), isPastWalls * 2 + add);
    for (S32 i = Next(6); i > 0; i--)
        tiles->push_back(U2DPoint<S32>(Next(3), Next(3)));
}

DIFFTEST(BuilderIsThere, "EEUGBuildRepair::FUN_0060bc54")
{
    static Made<EEUGBuildRepair> goal;
    bool (EEUGBuildRepair::*is)(EEComplexUnit *);

    t.Function(is);
    ReplaceGame(t);
    sKindFunctions.Fill((void *)No);
    sKindFunctions.Set(0x44 / 4, (void *)TilesAround);
    ReplaceBoth(t, 0x6311a8, "FUN_006311a8", (void *)NearestPart);
    ReplaceBoth(t, 0x631537, "FUN_00631537", (void *)IsNearEnough);
    while (t.Case(40000)) {
        MakeSides(t);
        goal.Clear();
        goal->mTargetUnit = t.OneIn(9) ? NULL : (EEUnit *)sThings[1];
        sThings[0]->mTileX = t.Random(0, 2);
        sThings[0]->mTileY = t.Random(0, 2);
        sThings[1]->mUnknown1d0 = t.OneIn(3) ? (EEComplexUnit *)sThings[3] : NULL;
        for (S32 i = 1; i < 3; i++) {
            sKindFunctions.Give((EEUnitClass *)sClasses[i]);
            sClasses[i]->mIndex = t.OneIn(4) ? kFarm : 7;
        }
        t.Put((goal->*is)(sThings[0]));
        t.Put(sState);
        ForgetSides();
    }
}

// where a transport and those that it takes meet
static S32 sContinentAt;            // how often it was asked: first the units' one, then the transport's
static U32 sWhich[2];               // the answers, kContinents for none
static U16 sAreas[2];

static EEAIContinent *__fastcall ContinentAt(const EEAIContinentManager *, void *, U32 x, U32 y)
{
    U32 which = sWhich[sContinentAt++ % 2];

    Tell(20, x, y);
    return which == kContinents ? NULL : (EEAIContinent *)sContinents[which];
}
static S32 sAreaAsked;
static U16 __fastcall AreaOf(const EEAIContinentManager *, void *, const U2DPoint<S32> &tile, S32 which)
{
    Tell(21, tile.GetX() * 100 + tile.GetY(), which);
    return sAreas[sAreaAsked++ % 2];
}
static void GiveTiles(S32 what, EEAIContinent *continent, U16 area, std::vector<U2DPoint<S32> > &tiles)
{
    Tell(what, continent->mNumber, area);
    for (S32 i = Next(2) == 0 ? 0 : Next(5); i > 0; i--)
        tiles.push_back(U2DPoint<S32>(Next(4), Next(2)));
}
static void __fastcall TilesOfArea(EEAIContinent *continent, void *, U16 area, std::vector<U2DPoint<S32> > &tiles)
{
    GiveTiles(22, continent, area, tiles);
}
static void __fastcall TilesBeside(EEAIContinent *continent, void *, U16 number, std::vector<U2DPoint<S32> > &tiles)
{
    GiveTiles(23, continent, number, tiles);
}
static bool __fastcall IsBeside(const EEAIContinentManager *, void *, S32 x, S32 y, U16 continent)
{
    Tell(24, x * 100 + y, continent);
    return Next(3) != 0;
}
static void __cdecl TakeNearer(EEUnit *container, const U2DPoint<S32> &tile, const U2DPoint<S32> &toward, bool onWater,
                               float &nearest, U2DPoint<S32> &place)
{
    Tell(25, Number((EEComplexUnit *)container), tile.GetX() * 100 + tile.GetY());
    Tell(toward.GetX() * 100 + toward.GetY(), onWater, *(S32 *)&nearest);
    nearest += 1.0f;
    if (Next(3) == 0)
        place = tile;
}
static bool __cdecl TakeHere(EEUnit *container, const U2DPoint<S32> &at, const U2DPoint<S32> &toward, bool onWater,
                             U2DPoint<S32> &place)
{
    Tell(26, Number((EEComplexUnit *)container), at.GetX() * 100 + at.GetY());
    Tell(toward.GetX() * 100 + toward.GetY(), onWater, 0);
    if (Next(2) == 0)
        place = at;
    return true;
}

DIFFTEST(TransportMeets, "EEUCTransport::FUN_00609c7b")
{
    static bool connected[kContinents * kContinents];
    static Made<EEUCTransport> transport;
    float (EEUCTransport::*meet)(EEUnit *, const U2DPoint<S32> &, const U2DPoint<S32> &, const U2DPoint<S32> &, bool,
                                 U2DPoint<S32> &);
    S32 i;

    t.Function(meet);
    ReplaceGame(t);
    sContinentFunctions.Set(0x30 / 4, (void *)TilesOfArea);
    sContinentFunctions.Set(0x2c / 4, (void *)TilesBeside);
    ReplaceBoth(t, 0x41c537, "EEAIContinentManager::FUN_0041c537", (void *)ContinentAt);
    ReplaceBoth(t, 0x425f9f, "EEAIContinentManager::FUN_00425f9f", (void *)AreaOf);
    ReplaceBoth(t, 0x4264bc, "EEAIContinentManager::FUN_004264bc", (void *)IsBeside);
    ReplaceBoth(t, 0x60979a, "FUN_0060979a", (void *)TakeNearer);
    ReplaceBoth(t, 0x6096df, "FUN_006096df", (void *)TakeHere);
    while (t.Case(40000)) {
        U2DPoint<S32> place(7, 8);

        MakeSides(t);
        sContinentAt = 0;
        sAreaAsked = 0;
        for (i = 0; i < 2; i++) {
            sWhich[i] = t.Random(0, kContinents - 1);
            sAreas[i] = (U16)(t.OneIn(2) ? 0 : t.Random(1, 9));
        }
        if (t.OneIn(9))
            sWhich[0] = kContinents;
        if (sAreas[0] == 0 && sAreas[1] == 0 && t.OneIn(4))
            sWhich[1] = kContinents;
        for (i = 0; i < kContinents; i++)
            sContinents[i]->mKind = (unsigned char)t.Random(1, 2);
        for (i = 0; i < kContinents * kContinents; i++)
            connected[i] = !t.OneIn(3);
        DAT_00917bc8.mUnknownfc = connected;
        DAT_00917bc8.mContinentCount = kContinents;

        float way = (transport->*meet)(sThings[0], U2DPoint<S32>(t.Random(0, 3), t.Random(0, 1)),
                                       U2DPoint<S32>(t.Random(0, 8), t.Random(0, 8)),
                                       U2DPoint<S32>(t.Random(0, 8), t.Random(0, 8)), t.OneIn(2), place);

        t.Put(way);
        Tell(place.GetX(), place.GetY(), sState);
        ForgetSides();
    }
}
