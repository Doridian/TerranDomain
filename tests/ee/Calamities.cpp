// Calamities: their ticks, whom they reach, where a volcano's rocks go, and how
// they are saved.
#include "../difftest/Difftest.h"

#include "Replace.h"
#include "SmallWorld.h"

#define private public
#include "../../src/ee/EECCAreaEffect.h"
#include "../../src/ee/EECCEarthquake.h"
#include "../../src/ee/EECCHurricane.h"
#include "../../src/ee/EECCTeleport.h"
#include "../../src/ee/EECCVolcano.h"
#include "../../src/ee/EECalamity.h"
#include "../../src/ee/EECalamityManager.h"
#include "../../src/ee/EEContagionManager.h"
#include "../../src/ee/EEEffectManager.h"
#include "../../src/ee/EEGameVariant.h"
#include "../../src/ee/EEGraphicEffect.h"
#include "../../src/ee/EEUnitSet.h"
#include "../../src/ee/EEWorld.h"
#include "../../src/ee/EEWorldTable.h"
#include "../../src/ee/EEPCalamityHelper.h"
#include "../../src/ee/EEActiveGroup.h"
#include "../../src/ee/EESoundObject.h"
#include "../../src/lle/FSMemoryFile.h"
#include "../../src/lle/GERectangle.h"

static Test *sTest;
static void *sClassVirtuals[0x100];
static void *sUnitVirtuals[0x100];
static void *sCalamityVirtuals[0x40];
static Made<EECalamity> sCalamity;
static Made<EEGraphicEffect> sEffect, sOtherEffect, sHitEffect;

static S32 UnitIndex(void *unit)
{
    for (S32 i = 0; i < kThings; i++)
        if ((void *)(EEComplexUnit *)sThings[i] == unit)
            return i;
    return unit == NULL ? -1 : -2;
}

static S32 EffectIndex(EEGraphicEffect *effect)
{
    return effect == NULL ? 0 : effect == sEffect ? 1 : effect == sOtherEffect ? 2 : effect == sHitEffect ? 3 : 4;
}

static void Note(const char *what, S32 value)
{
    sTest->Put(what);
    sTest->Put(value);
}

static void NotePoint(const char *what, const GE3DPoint &point)
{
    sTest->Put(what);
    sTest->Put(point.GetX());
    sTest->Put(point.GetY());
    sTest->Put(point.GetZ());
}

// --- what they call -------------------------------------------------------------

static S32 __cdecl UnitsNear(const GE3DPoint &center, float radius, std::vector<EEComplexUnit *> &units)
{
    NotePoint("units near", center);
    sTest->Put(radius);
    for (S32 i = 0; i < kThings; i++)
        if (!sTest->OneIn(4))
            units.push_back(sThings[i]);
    return units.size();
}

static S32 __cdecl UnitsNear2(GE2DPoint center, float radius, std::vector<EEComplexUnit *> &units)
{
    return UnitsNear(GE3DPoint(center.GetX(), center.GetY(), 0.0f), radius, units);
}

static S32 __cdecl UnitsIn(const GERectangle &area, std::vector<EEComplexUnit *> &units)
{
    sTest->Put(area.GetLeft());
    sTest->Put(area.GetTop());
    sTest->Put(area.GetRight());
    sTest->Put(area.GetBottom());
    for (S32 i = 0; i < kThings; i++)
        if (!sTest->OneIn(4))
            units.push_back(sThings[i]);
    return units.size();
}

static S32 __fastcall ShowOnUnit(void *, S32, EEUnit *unit, EEGraphicEffect *effect, S32 *, S32 a, S32 b, S32 c)
{
    Note("shows", UnitIndex(unit));
    Note("effect", EffectIndex(effect));
    Note("with", a + b * 2 + c * 4);
    return 0;
}
static S32 __fastcall ShowBetween(void *, S32, EEUnit *from, EEUnit *to, EEGraphicEffect *effect, S32 *)
{
    Note("shows from", UnitIndex(from));
    Note("to", UnitIndex(to));
    Note("effect", EffectIndex(effect));
    return 0;
}

static bool __fastcall IsInSet(void *, S32, S32 object, S32 set)
{
    Note("object", object);
    Note("in set", set);
    return !sTest->OneIn(4);
}
static bool __fastcall IsProtected(EEComplexUnit *unit, S32, S32 kind, EEGraphicEffect *&effect)
{
    Note("protected", UnitIndex(unit));
    Note("from", kind);
    if (sTest->OneIn(2))
        return false;
    effect = sTest->OneIn(2) ? (EEGraphicEffect *)sOtherEffect : NULL;
    return true;
}
static void __fastcall Hurt(EEComplexUnit *unit, S32, EEUnit *by, S32 damage, U32 player, S32 kind)
{
    Note("hurts", UnitIndex(unit));
    Note("by", UnitIndex(by));
    Note("damage", damage);
    Note("player", player);
    Note("kind", kind);
}
static bool __fastcall IsBuilding(EEUnitClass *unitClass) { return unitClass->mField_3ae; }
static S32 __fastcall SetOf(void *) { return 77; }
static void __fastcall Plays(void *, S32, EECalamity *) { Note("plays", 1); }
static void __fastcall SetsSound(void *, S32, EECalamity *, EESoundObject *, float volume, float reach, bool isFirst)
{
    Note("sound", isFirst);
    sTest->Put(volume);
    sTest->Put(reach);
}

static void MakeCalamity(Test &t)
{
    sTest = &t;
    MakeWorld(t);
    sCalamity.Clear();
    sEffect.Clear();
    sOtherEffect.Clear();
    sHitEffect.Clear();
    sEffect->mField_8c = t.Random(0, 3000);
    sHitEffect->mField_6c = t.Random(7, 8);
    sCalamity->mTimeAlive = t.OneIn(5) ? 0.0f : t.RandomFloat(0.0f, 6000.0f);
    sCalamity->mTargetLocation.SetXYZ(t.RandomFloat(0.0f, 9.0f), t.RandomFloat(0.0f, 9.0f), t.RandomFloat(-1.0f, 3.0f));
    sCalamity->mIntPlaceHolder1 = t.Random(0, 900);
    sCalamity->mFloatPlaceHolder2 = t.RandomFloat(0.0f, 5.0f);
    sCalamity->mBoolPlaceHolder1 = RandomBool(t);
    sCalamity->mPlayerNumber = t.Random(0, 2);
    sClassVirtuals[0x1c / 4] = (void *)SetOf;
    sClassVirtuals[0x2c / 4] = (void *)Plays;
    sClassVirtuals[0x48 / 4] = (void *)SetsSound;
    sClassVirtuals[0x54 / 4] = (void *)IsBuilding;
    sUnitVirtuals[0x70 / 4] = (void *)Hurt;
    for (S32 i = 0; i < kThings; i++) {
        *(void ***)(EEComplexUnit *)sThings[i] = sUnitVirtuals;
        *(void ***)(EEUnitClass *)sClasses[i] = sClassVirtuals;
        sThings[i]->mUnitID = t.OneIn(6) ? 3 : i;
        sThings[i]->mComplexUnit = sThings[i];
        ((GETransformation &)sThings[i]->GetLocation()).SetPosition(t.RandomFloat(0.0f, 9.0f), t.RandomFloat(0.0f, 9.0f), 1.0f);
    }
}

static void PutCalamity(Test &t)
{
    t.Put(sCalamity->mTimeAlive);
    t.Put(sCalamity->mIntPlaceHolder1);
    t.Put(sCalamity->mBoolPlaceHolder1);
    NotePoint("at", sCalamity->mTargetLocation);
    t.Put(UnitIndex(sCalamity->mTargetUnit));
}

// --- the hurricane ----------------------------------------------------------------

static double __cdecl DistanceOf(EEUnit *unit, EEUnit *other)
{
    Note("distance of", UnitIndex(unit));
    Note("to", UnitIndex(other));
    return sTest->Random(0, 40) * 0.5f;
}
static double __cdecl ReachOf(EEUnit *unit, EEUnit *other)
{
    Note("reach of", UnitIndex(unit));
    Note("to", UnitIndex(other));
    return sTest->Random(0, 4) * 0.5f;
}
static bool __fastcall MakesHurricane(EECCHurricane *, S32, EECalamity *calamity)
{
    Note("makes", 0);
    calamity->mTargetUnit = sThings[0];
    return true;
}

DIFFTEST(HurricaneTick, "EECCHurricane::Slot38")
{
    S32 (EECCHurricane::*tick)(EECalamity *, float);
    static Made<EECCHurricane> sHurricane;
    t.Function(tick);
    Replace(t, "FUN_00635f39", (void *)UnitsNear);
    Replace(t, "FUN_006309d0", (void *)DistanceOf);
    Replace(t, "FUN_00632d7b", (void *)ReachOf);
    Replace(t, "EECCHurricane::FUN_004aad83", (void *)MakesHurricane);
    Replace(t, "EEUnitSetManager::FUN_004a7618", (void *)IsInSet);
    Replace(t, "EEEffectManager::FUN_004fae07", (void *)ShowOnUnit);
    Replace(t, "EEEffectManager::FUN_004fb4df", (void *)ShowBetween);
    Replace(t, "EEComplexUnit::FUN_005ec289", (void *)IsProtected);
    while (t.Case(5000)) {
        MakeCalamity(t);
        sHurricane.Clear();
        *(void ***)(EECCHurricane *)sHurricane = sClassVirtuals;
        sHurricane->mDuration = t.RandomFloat(1000.0f, 9000.0f);
        sHurricane->mBeginEffect = t.OneIn(4) ? NULL : (EEGraphicEffect *)sEffect;
        sHurricane->mHitEffect = sHitEffect;
        sHurricane->mDamage = t.Random(1, 30);
        sHurricane->mInterval = t.Random(1, 800);
        sHurricane->mReach = t.RandomFloat(0.0f, 5.0f);
        sHurricane->mField_d1 = RandomBool(t);
        sCalamity->mTargetUnit = t.OneIn(3) ? NULL : (EEComplexUnit *)sThings[0];
        sThings[0]->mComplexUnit = sThings[t.Random(0, 1)];
        for (S32 i = 0; i < kThings; i++)
            sThings[i]->mUnknown334 = RandomBool(t);
        t.Put((sHurricane->*tick)(sCalamity, t.RandomFloat(0.0f, 1000.0f)));
        PutCalamity(t);
        t.Put(sThings[0]->mUnknown334);
        t.Put(sThings[1]->mUnknown334);
    }
}

// --- the earthquake ----------------------------------------------------------------

static bool __fastcall Cracks(void *, S32, EECalamity *) { Note("cracks", 0); return true; }
static void __fastcall NotesFactor(void *, S32, EECalamity *calamity) { Note("factor", calamity->mBoolPlaceHolder1); }
static void __fastcall Shakes(void *, S32, EECalamity *, float seconds) { Note("shakes", 0); sTest->Put(seconds); }
static void __fastcall Sounds(void *, S32, EECalamity *) { Note("sounds", 0); }

DIFFTEST(EarthquakeTick, "EECCEarthquake::Slot38")
{
    S32 (EECCEarthquake::*tick)(EECalamity *, float);
    static Made<EECCEarthquake> sEarthquake;
    static Made<EEGameVariant> sVariant;
    U32 *table;
    t.Function(tick);
    t.Find("EEGameVariant::DAT_008cf528", table);
    Replace(t, "FUN_00635f39", (void *)UnitsNear);
    Replace(t, "EECCEarthquake::FUN_004aa0af", (void *)Cracks);
    Replace(t, "EECCEarthquake::FUN_004aa409", (void *)NotesFactor);
    Replace(t, "EECCEarthquake::FUN_004aa52e", (void *)Shakes);
    Replace(t, "EECCEarthquake::FUN_004aa4e7", (void *)Sounds);
    Replace(t, "EEEffectManager::FUN_004fae07", (void *)ShowOnUnit);
    Replace(t, "EEComplexUnit::FUN_005ec289", (void *)IsProtected);
    while (t.Case(5000)) {
        EEGameVariant *variant = sVariant;
        MakeCalamity(t);
        sEarthquake.Clear();
        *(void ***)(EECCEarthquake *)sEarthquake = sClassVirtuals;
        table[1] = (U32)&variant;
        table[2] = (U32)(&variant + 1);
        EEWorld::DAT_00918300.mOptions.mGameVariant = 0;
        sVariant->mField_e0 = t.RandomFloat(0.1f, 3.0f);
        sEarthquake->mDamage = t.Random(1, 30);
        sEarthquake->mInterval = t.Random(1, 800);
        sEarthquake->mSeconds = t.RandomFloat(0.0f, 4.0f);
        sEarthquake->mReach = t.RandomFloat(0.0f, 9.0f);
        sEarthquake->mSpeed = t.RandomFloat(-1.0f, 6.0f);
        sEarthquake->mField_d1 = RandomBool(t);
        sCalamity->mOriginatingUnit = t.OneIn(3) ? NULL : (EEComplexUnit *)sThings[0];
        // walls of some parts
        for (S32 i = 1; i < kThings; i++) {
            if (t.OneIn(2))
                sThings[i]->mUnknown1cc = sThings[t.Random(0, i - 1)];
            else if (t.OneIn(2))
                sThings[i]->mUnknown1d0 = sThings[0];
        }
        t.Put((sEarthquake->*tick)(sCalamity, t.RandomFloat(0.0f, 1000.0f)));
        PutCalamity(t);
    }
}

// --- the volcano ---------------------------------------------------------------------

DIFFTEST(VolcanoPlace, "EECCVolcano::FUN_004adb20")
{
    void (EECCVolcano::*find)(const GE3DPoint &, GE3DPoint &);
    static Made<EECCVolcano> sVolcano;
    t.Function(find);
    while (t.Case(5000)) {
        MakeCalamity(t);
        sPhysics->mRandom = URandom(t.Random() >> 1);
        for (S32 i = 0; i < kSize * kSize; i++) {
            sTiles[i]->mHeight = (float)i;
            if (t.OneIn(5))
                sTilePointers[i] = NULL;
        }
        sTilePointers[40] = sTiles[40];
        sVolcano->mNearest = t.RandomFloat(0.0f, 2.0f);
        sVolcano->mFarthest = t.RandomFloat(2.0f, 6.0f);
        GE3DPoint place(1.0f, 2.0f, 3.0f);
        (sVolcano->*find)(GE3DPoint(4.5f, 4.5f, 2.0f), place);
        NotePoint("place", place);
        t.Put(sPhysics->mRandom.GetSeed());
    }
}

static bool __cdecl CanWalk(S32 kind, EEComplexUnit *unit)
{
    Note("can walk", UnitIndex(unit));
    Note("kind", kind);
    return !sTest->OneIn(5);
}
static bool __cdecl CanWalkFrom(EEUnit *building, EEComplexUnit *unit) { return CanWalk(UnitIndex(building), unit); }
static bool __fastcall IsInSetSeldom(void *, S32, S32 object, S32 set)
{
    Note("object", object);
    Note("in set", set);
    return sTest->OneIn(8);
}
static S32 __fastcall NextWaypoint(EEComplexUnit *unit)
{
    Note("goes on", UnitIndex(unit));
    return sTest->OneIn(4);
}
static S32 __fastcall GetWaypoint(EEComplexUnit *unit, S32, GE3DPoint &point, float &distance)
{
    Note("waypoint", UnitIndex(unit));
    if (sTest->OneIn(4))
        return 1;
    distance = 1.0f;
    point.SetXYZ(sTest->RandomFloat(0.0f, 9.0f), sTest->RandomFloat(0.0f, 9.0f), sTest->RandomFloat(0.0f, 3.0f));
    return 0;
}
static void __fastcall Moves(EEComplexUnit *unit, S32, const GETransformation &there, bool is)
{
    Note("moves", UnitIndex(unit));
    Note("is", is);
    NotePoint("there", GE3DPoint(there.GetX(), there.GetY(), there.GetZ()));
}
static void __fastcall Stops(EEComplexUnit *unit) { Note("stops", UnitIndex(unit)); }
static void __fastcall SetsState(EEComplexUnit *unit, S32, S32 state) { Note("state", state); Note("of", UnitIndex(unit)); }
static void __fastcall IsThere(void *, S32, EEComplexUnit *unit) { Note("there", UnitIndex(unit)); }
static double __fastcall HeightOf(void *, S32, EEComplexUnit *unit, const GE3DPoint &location)
{
    Note("height of", UnitIndex(unit));
    NotePoint("where", location);
    return 7.0f;
}
static double __fastcall MeshHeight(void *, S32, float x, float y)
{
    Note("mesh", 0);
    sTest->Put(x);
    sTest->Put(y);
    return 5.0f;
}
static bool __cdecl HasRoom(const U2DPoint<S32> &tile, EEComplexUnit *unit)
{
    Note("room", tile.GetX());
    Note("y", tile.GetY());
    Note("for", UnitIndex(unit));
    return !sTest->OneIn(3);
}
static void __cdecl TilesAround(S32 distance, S32 x, S32 y, S32 size, std::vector<U2DPoint<S32> > &tiles, bool isAdding)
{
    Note("around", distance);
    Note("x", x);
    Note("y", y);
    Note("size", size);
    Note("adding", isAdding);
    tiles.clear();
    // no two as far as another: std::sort's order of those isn't the point
    for (S32 i = sTest->Random(0, 5); i > 0; i--)
        tiles.push_back(U2DPoint<S32>(x + size - 1 + sTest->Random(0, 1) * i, y - i));
}

DIFFTEST(VolcanoMovesUnits, "FUN_004ad368")
{
    void (*move)(EEUnitClass *, S32, S32);
    static GETerrainMesh::GETMTileRow sRows[7];
    t.Function(move);
    Replace(t, "FUN_0063617e", (void *)UnitsIn);
    Replace(t, "FUN_0062a829", (void *)CanWalk);
    Replace(t, "FUN_00630de5", (void *)TilesAround);
    Replace(t, "FUN_0062c7c8", (void *)HasRoom);
    Replace(t, "EEComplexUnit::FUN_005edcf4", (void *)NextWaypoint);
    Replace(t, "EEComplexUnit::FUN_005ec49b", (void *)GetWaypoint);
    Replace(t, "EEComplexUnit::FUN_005f043b", (void *)Moves);
    Replace(t, "EEComplexUnit::FUN_005e9770", (void *)Stops);
    Replace(t, "EEComplexUnit::FUN_005efcf0", (void *)SetsState);
    Replace(*(U32 *)0x0082327c, (void *)MeshHeight);            // the imported GETerrainMesh::GetMeshZ
    while (t.Case(5000)) {
        S32 i;
        MakeCalamity(t);
        sClassVirtuals[0x24 / 4] = (void *)HeightOf;
        sClassVirtuals[0x74 / 4] = (void *)IsThere;
        sMap->mTerrainMesh.mTileRows = sRows;
        sMap->mTerrainMesh.mTileRowCount = 7;
        for (i = 0; i < 7; i++) {
            sRows[i].mStart = t.Random(0, 2);
            sRows[i].mLength = t.Random(0, 7);
        }
        for (i = 0; i < kThings; i++) {
            sClasses[i]->mTerrain = (unsigned char)t.Random(0, 3);
            sThings[i]->mComplexUnit = t.OneIn(5) ? NULL : (EEComplexUnit *)sThings[t.Random(0, kThings - 1)];
            ((U32 *)&sThings[i]->mWaypoints)[4] = t.Random(0, 1);           // its size
        }
        for (i = 0; i < kSize * kSize; i++)
            if (t.OneIn(6))
                sTiles[i]->mFirstUnit = &sNodes[0];
        sClasses[0]->mField_194 = t.Random(1, 6);
        move(sClasses[0], t.Random(2, 6), t.Random(2, 6));
        sMap->mTerrainMesh.mTileRows = NULL;
    }
}

// --- the area's -----------------------------------------------------------------------

static void __fastcall TilesOf(void *, S32, EECalamity *, std::vector<U2DPoint<S32> > &tiles)
{
    Note("tiles", tiles.size());
    tiles.push_back(U2DPoint<S32>(1, 2));
}
static void *__fastcall ManagerOf(void *) { return sTiles; }
static EEContagionHelper *__fastcall HelperOf(void *, S32, S32 number) { Note("helper", number); return NULL; }
static bool __fastcall Catches(void *, S32, EEComplexUnit *unit, bool isNew)
{
    Note("catches", UnitIndex(unit));
    Note("new", isNew);
    return true;
}

DIFFTEST(AreaCatches, "EECCAreaEffect::FUN_004a9db7")
{
    void (EECCAreaEffect::*catches)(EECalamity *);
    static Made<EECCAreaEffect> sArea;
    t.Function(catches);
    Replace(t, "FUN_00636262", (void *)UnitsNear2);
    Replace(t, "EECCAreaEffect::FUN_004a9aa2", (void *)TilesOf);
    Replace(t, "EEWorld::FUN_0052e5ed", (void *)ManagerOf);
    Replace(t, "EEContagionManager::FUN_004af5a8", (void *)HelperOf);
    Replace(t, "EEContagionHelper::FUN_004aea34", (void *)Catches);
    Replace(t, "EEUnitSetManager::FUN_004a7618", (void *)IsInSet);
    while (t.Case(3000)) {
        MakeCalamity(t);
        sArea.Clear();
        *(void ***)(EECCAreaEffect *)sArea = sClassVirtuals;
        sArea->mRadius = t.Random(0, 9);
        sCalamity->mOriginatingUnit = t.OneIn(3) ? NULL : (EEComplexUnit *)sThings[t.Random(0, kThings - 1)];
        (sArea->*catches)(sCalamity);
    }
}

// --- saved games --------------------------------------------------------------------------

static void PutFile(Test &t, FSMemoryFile &file)
{
    S32 length = 0;
    file.GetPosition(length);
    t.Put(length);
    file.SetPosition(0, 0, false);
    for (S32 i = 0; i < length; i++) {
        unsigned char byte = 0;
        file.Read(byte);
        t.Put((S32)byte);
    }
}

static S32 sLive;           // after so many helpers it fails
static S32 __fastcall SaveHelper(void *helper, S32, U32 major, U32 minor, FSFile *file)
{
    Note("major", major);
    Note("minor", minor);
    file->Write(((EEContagionHelper *)helper)->mNumber);
    return sLive-- > 0 ? 0 : 6;
}
static void *TheManager() { return sTiles; }
static bool __fastcall NumberOf(void *, S32, EECalamity *calamity, U32 &index)
{
    index = (U32)calamity;
    return !sTest->OneIn(8);
}

DIFFTEST(ContagionsSave, "EEContagionManager::Save")
{
    S32 (EEContagionManager::*save)(U32, U32, FSFile *);
    static Made<EEContagionManager> sManager;
    static Made<EEContagionHelper> sHelpers[4];
    static void *sHelperVirtuals[0x10];
    t.Function(save);
    sTest = &t;
    sHelperVirtuals[0xc / 4] = (void *)SaveHelper;
    Replace(t, "EECalamityManager::Instance", (void *)TheManager);
    Replace(t, "EECalamityManager::FUN_004a8fe3", (void *)NumberOf);
    while (t.Case(1000)) {
        FSMemoryFile file;
        std::vector<EEContagionHelper *> helpers;
        sLive = t.Random(0, 6);
        for (S32 i = t.Random(0, 4); i > 0; i--) {
            *(void ***)(EEContagionHelper *)sHelpers[i - 1] = sHelperVirtuals;
            sHelpers[i - 1]->mNumber = t.Random();
            sHelpers[i - 1]->mCalamity = (EECalamity *)t.Random();
            helpers.push_back(sHelpers[i - 1]);
        }
        memcpy(&sManager->mHelpers, &helpers, sizeof(helpers));
        t.Put((sManager->*save)(t.Random(0, 9), t.Random(0, 300), &file));
        PutFile(t, file);
    }
}

// a calamity goes to a file and comes back as another
static void SaveAndLoad(Test &t)
{
    S32 (EECalamity::*save)(U32, U32, FSFile *);
    S32 (EECalamity::*load)(U32, U32, FSFile *);
    static Made<EECCHurricane> sClass;
    static Made<EECalamity> sLoaded;
    t.Find("EECalamity::Save", save);
    t.Find("EECalamity::Load", load);
    Replace(t, "EECalamityManager::Instance", (void *)TheManager);
    Replace(t, "EECalamityManager::FUN_004a900e", (void *)HelperOf);
    while (t.Case(2000)) {
        FSMemoryFile file;
        S32 i;
        MakeCalamity(t);
        sLoaded.Clear();
        sClass->mIndex = t.Random();
        std::vector<S32> &effects = *new (&sCalamity->mEffectGeneration) std::vector<S32>;
        std::vector<S32> &loaded = *new (&sLoaded->mEffectGeneration) std::vector<S32>;
        for (i = t.Random(0, 7); i > 0; i--)
            effects.push_back(t.Random());
        for (i = t.Random(0, 2); i > 0; i--)
            loaded.push_back(t.Random());
        sCalamity->mClass = sClass;
        sCalamity->mUnknown4.SetLeft(t.RandomFloat(-9.0f, 9.0f));
        sCalamity->mUnknown4.SetTop(t.RandomFloat(-9.0f, 9.0f));
        sCalamity->mUnknown4.SetRight(t.RandomFloat(-9.0f, 9.0f));
        sCalamity->mUnknown4.SetBottom(t.RandomFloat(-9.0f, 9.0f));
        sCalamity->mUnknown20.SetXYZ(t.RandomFloat(-9.0f, 9.0f), t.RandomFloat(-9.0f, 9.0f), t.RandomFloat(-9.0f, 9.0f));
        sCalamity->mTilePlaceHolder1.SetXY(t.Random(), t.Random());
        sCalamity->mTargetUnit = t.OneIn(2) ? NULL : (EEComplexUnit *)sThings[1];
        sCalamity->mOriginatingUnit = t.OneIn(2) ? NULL : (EEComplexUnit *)sThings[2];
        sCalamity->mEpicenterFactor = t.RandomFloat(-9.0f, 9.0f);
        sCalamity->mFloatPlaceHolder1 = t.RandomFloat(-9.0f, 9.0f);
        sCalamity->mHeight = t.RandomFloat(-9.0f, 9.0f);
        sCalamity->mDiscreteUpdateTime = t.RandomFloat(-9.0f, 9.0f);
        sCalamity->mTimeElapsedSinceLastUpdate = t.RandomFloat(-9.0f, 9.0f);
        sCalamity->mEffectHandle = t.Random();
        sCalamity->mIntPlaceHolder2 = t.Random();
        sCalamity->mBoolPlaceHolder2 = RandomBool(t);
        sCalamity->mInitialized = RandomBool(t);
        sCalamity->mHasTargetLocation = RandomBool(t);
        sCalamity->mHasTargetUnit = RandomBool(t);
        t.Put((sCalamity->*save)(t.Random(0, 9), t.Random(0, 300), &file));
        PutFile(t, file);
        file.SetPosition(0, 0, false);
        t.Put((sLoaded->*load)(t.Random(0, 9), t.Random(0, 300), &file));
        t.Put((U32)loaded.size());
        for (i = 0; i < (S32)loaded.size(); i++)
            t.Put(loaded[i]);
        effects.~vector();
        loaded.~vector();
        memset(&effects, 0, sizeof(effects));
        memset(&loaded, 0, sizeof(loaded));
        t.Put((char *)&*(EECalamity *)sLoaded + 4, sizeof(EECalamity) - 4);
    }
}

DIFFTEST(CalamityEffectsLoad, "FUN_004a85fb") { SaveAndLoad(t); }
DIFFTEST(CalamityEffectsSave, "FUN_004a8699") { SaveAndLoad(t); }

// --- where they may be ------------------------------------------------------------------

static bool __fastcall IsFarFromEdge(void *, S32, S32 x, S32 y, S32 distance)
{
    Note("x", x);
    Note("y", y);
    Note("distance", distance);
    return !sTest->OneIn(4);
}

DIFFTEST(HurricanePlace, "EECCHurricane::Slot4c")
{
    bool (EECCHurricane::*may)(EEComplexUnit *, S32, S32);
    static Made<EECCHurricane> sHurricane;
    t.Function(may);
    Replace(t, "FUN_00635f39", (void *)UnitsNear);
    EEUnitClass **classes;
    t.Find("EEUnitClass::DAT_009418a0", classes);
    Replace(t, "RTSMap::FUN_0051871b", (void *)IsFarFromEdge);
    while (t.Case(3000)) {
        static const S32 sKinds[] = { 182, 660, 7, 42, 181 };
        MakeCalamity(t);
        sHurricane->mIsOnWater = RandomBool(t);
        sHurricane->mEdgeDistance = t.Random(0, 20);
        sHurricane->mUnitClass = t.Random(0, 9);
        for (S32 k = 0; k < 10; k++)
            classes[k] = sClasses[k % kThings];
        for (S32 i = 0; i < kThings; i++) {
            sClasses[i]->mInnerCollisionSphere = t.RandomFloat(0.0f, 5.0f);
            sClasses[i]->mIndex = t.OneIn(3) ? sKinds[t.Random(0, 4)] : 9;
        }
        for (S32 j = 0; j < kSize * kSize; j++)
            sTiles[j]->mHeight = (float)t.Random(-1, 1);
        t.Put((sHurricane->*may)(sThings[0], t.Random(0, kSize - 1), t.Random(0, kSize - 1)));
    }
}

static bool __cdecl MayBuild(EEPlayer *player, U32 unitClass, RTSTile *tile)
{
    Note("builds", player == NULL ? -1 : player->mPlayerNumber);
    Note("class", unitClass);
    for (S32 i = 0; i < kSize * kSize; i++)
        if ((EETile *)sTiles[i] == tile)
            Note("on", i);
    return !sTest->OneIn(20);
}

DIFFTEST(VolcanoMayBe, "EECCVolcano::Slot4c")
{
    bool (EECCVolcano::*may)(EEComplexUnit *, S32, S32);
    static Made<EECCVolcano> sVolcano;
    t.Function(may);
    EEUnitClass **classes;
    t.Find("EEUnitClass::DAT_009418a0", classes);
    Replace(t, "FUN_0063932e", (void *)MayBuild);
    while (t.Case(3000)) {
        MakeCalamity(t);
        sVolcano->mUnitClass = t.Random(0, 9);
        for (S32 k = 0; k < 10; k++)
            classes[k] = sClasses[k % kThings];
        for (S32 i = 0; i < kThings; i++)
            sClasses[i]->mField_194 = t.Random(0, 5);
        sMap->mLeftEdge = t.Random(0, 3);
        sMap->mRightEdge = t.Random(12, 17);
        sMap->mPlayableHeight = t.Random(6, 9);
        t.Put((sVolcano->*may)(t.OneIn(4) ? NULL : (EEComplexUnit *)sThings[1], t.Random(0, kSize), t.Random(0, kSize)));
    }
}

// --- what's seen of an earthquake ---------------------------------------------------------

static bool __fastcall Covers(void *, S32, EECalamity *) { Note("covers", 0); return !sTest->OneIn(5); }
static S32 __fastcall CracksTo(void *, S32, const GE3DPoint &from, float x, float y)
{
    NotePoint("from", from);
    sTest->Put(x);
    sTest->Put(y);
    return sTest->OneIn(10);
}

DIFFTEST(EarthquakeCracks, "EECCEarthquake::FUN_004aa0af")
{
    bool (EECCEarthquake::*crack)(EECalamity *);
    static Made<EECCEarthquake> sEarthquake;
    t.Function(crack);
    Replace(t, "EECCEarthquake::FUN_004aa262", (void *)Covers);
    Replace(t, "EECCEarthquake::FUN_004aa2c9", (void *)CracksTo);
    while (t.Case(2000)) {
        MakeCalamity(t);
        sPhysics->mRandom = URandom(t.Random() >> 1);
        sEarthquake->mCrackCount = t.Random(0, 9);
        sEarthquake->mReach = t.RandomFloat(0.0f, 12.0f);
        t.Put((sEarthquake->*crack)(sCalamity));
        t.Put(sPhysics->mRandom.GetSeed());
    }
}

static void __fastcall LooksAt(void *, S32, float part, GE3DPoint &point)
{
    sTest->Put(part);
    point.SetXYZ(3.25f, 4.5f, 1.0f);
}
static void __fastcall Looks(void *, S32, const GE3DPoint &point, bool a, bool b)
{
    NotePoint("looks", point);
    Note("a", a);
    Note("b", b);
}

DIFFTEST(EarthquakeShakes, "EECCEarthquake::FUN_004aa52e")
{
    void (EECCEarthquake::*shake)(EECalamity *, float);
    static Made<EECCEarthquake> sEarthquake;
    t.Function(shake);
    Replace(t, "EECameraControl::FUN_0051d56a", (void *)LooksAt);
    Replace(t, "EECameraControl::FUN_0051ec85", (void *)Looks);
    while (t.Case(3000)) {
        MakeCalamity(t);
        sPhysics->mRandom = URandom(t.Random() >> 1);
        sEarthquake->mShake = t.Random(0, 9);
        sEarthquake->mShakeInterval = t.RandomFloat(0.0f, 2.0f);
        sCalamity->mFloatPlaceHolder1 = t.RandomFloat(0.0f, 2.0f);
        sCalamity->mEpicenterFactor = t.RandomFloat(0.0f, 0.3f);
        EEWorld::DAT_00918300.mCamera.mProgress = t.RandomFloat(0.0f, 1.0f);
        sPlayers[1]->mUnknownb48 = t.OneIn(4);
        (sEarthquake->*shake)(sCalamity, t.RandomFloat(0.0f, 1.0f));
        t.Put(sCalamity->mFloatPlaceHolder1);
        NotePoint("shaken", sCalamity->mUnknown20);
        t.Put(sPlayers[1]->mUnknownb48);
    }
}

// --- emptied, and its sound -----------------------------------------------------------------

static void __fastcall LetsGo(EEUnit *unit) { Note("lets go", UnitIndex(unit)); }

DIFFTEST(CalamityEmpty, "EECalamity::FUN_004a7d2d")
{
    void (EECalamity::*empty)();
    t.Function(empty);
    Replace(t, "RTSUnit::FUN_004fcad3", (void *)LetsGo);
    while (t.Case(300)) {
        MakeCalamity(t);
        U32 *words = (U32 *)(EECalamity *)sCalamity;
        for (U32 i = 0; i < sizeof(EECalamity) / 4; i++)
            words[i] = t.Random();
        std::vector<S32> &effects = *new (&sCalamity->mEffectGeneration) std::vector<S32>;
        for (S32 j = 0; j < 6; j++)
            effects.push_back(t.Random());
        sCalamity->mSound = NULL;
        sCalamity->mSound2 = NULL;
        sCalamity->mTargetUnit = t.OneIn(2) ? NULL : (EEComplexUnit *)sThings[1];
        sCalamity->mOriginatingUnit = t.OneIn(2) ? NULL : (EEComplexUnit *)sThings[2];
        (sCalamity->*empty)();
        for (S32 k = 0; k < 6; k++)
            t.Put(effects[k]);
        effects.~vector();
        memset(&effects, 0, sizeof(effects));
        t.Put(words + 1, sizeof(EECalamity) - 4);
    }
}

static void __cdecl SoundAt(float volume, const GE3DPoint &location, float *loudness, float *pan, float *pitch, float reach)
{
    NotePoint("sound at", location);
    sTest->Put(volume);
    sTest->Put(reach);
    *loudness = sTest->RandomFloat(0.0f, 1.0f);
    *pan = 0.25f;
    *pitch = 0.75f;
}
static S32 __fastcall SetsParameters(void *, S32, void *playing, float loudness, float pan, float pitch)
{
    Note("playing", (S32)playing);
    sTest->Put(loudness);
    sTest->Put(pan);
    sTest->Put(pitch);
    return 0;
}

DIFFTEST(CalamitySound, "EECalamityClass::FUN_004a8874")
{
    void (EECalamityClass::*set)(EECalamity *, EESoundObject *, float, float, bool);
    static Made<EECCHurricane> sClass;
    static U32 sSound[0x40];
    t.Function(set);
    Replace(t, "FUN_0062ecd1", (void *)SoundAt);
    Replace(*(U32 *)0x008233e8, (void *)SetsParameters);        // the imported SESoundManager::SetSoundParameters
    while (t.Case(2000)) {
        MakeCalamity(t);
        ((EESoundObject *)sSound)->mField_7c = t.RandomFloat(0.0f, 1.0f);
        sCalamity->mSound = (SESMInstanceNode *)t.Random(0, 1);
        sCalamity->mSound2 = (SESMInstanceNode *)(t.Random(0, 1) * 2);
        ((EECalamityClass *)(EECCHurricane *)sClass->*set)(sCalamity, (EESoundObject *)sSound,
            t.OneIn(3) ? -1.0f : t.RandomFloat(-0.5f, 1.5f), t.RandomFloat(0.0f, 4.0f), RandomBool(t));
    }
}

// --- the units that calamities make and catch ---------------------------------------------

static EEUnit *__fastcall Makes(EEUnitClass *unitClass, S32, const GETransformation &location, U32 player, bool a, EEUnit *b)
{
    Note("makes", unitClass == sClasses[1]);
    Note("for", player);
    Note("with", a);
    Note("after", b != NULL);
    sTest->Put(location.GetX());
    return sThings[2];
}

DIFFTEST(CalamityMakesUnit, "FUN_004a9492")
{
    EEUnit *(*make)(EECalamity *, U32, const GETransformation &, S32);
    t.Function(make);
    while (t.Case(300)) {
        MakeCalamity(t);
        GETransformation there;
        there.SetPosition(t.RandomFloat(0.0f, 9.0f), 1.0f, 2.0f);
        sClassVirtuals[0x34 / 4] = (void *)Makes;
        EEUnitClass **classes;
        t.Find("EEUnitClass::DAT_009418a0", classes);
        classes[3] = t.OneIn(4) ? NULL : (EEUnitClass *)sClasses[1];
        Note("made", UnitIndex(make(sCalamity, 3, there, t.Random(-1, 3))));
    }
}

static void __fastcall Begins(void *, S32, EECalamity *calamity)
{
    NotePoint("begins at", calamity->mTargetLocation);
    Note("on", UnitIndex(calamity->mTargetUnit));
    Note("from", UnitIndex(calamity->mOriginatingUnit));
}

static void __fastcall Uses(void *, S32, EEPlayer *player, bool used)
{
    Note("media for", player->mPlayerNumber);
    Note("used", used);
}

DIFFTEST(UnitCalamityMade, "EEUnitCalamityClass::FUN_004afca6")
{
    EECalamity *(EEUnitCalamityClass::*make)(EEUnit *, EEComplexUnit *);
    static U32 sClass[0x80];
    t.Function(make);
    while (t.Case(300)) {
        MakeCalamity(t);
        memset(sClass, 0, sizeof(sClass));
        *(void ***)sClass = sClassVirtuals;
        sClassVirtuals[0x24 / 4] = (void *)Begins;
        sClassVirtuals[0x28 / 4] = (void *)Uses;
        sThings[1]->mTileX = t.Random(0, 500);
        sThings[1]->mTileY = t.Random(0, 500);
        EECalamity *made = (((EEUnitCalamityClass *)sClass)->*make)(sThings[1], t.OneIn(3) ? NULL : (EEComplexUnit *)sThings[2]);
        NotePoint("target", made->mTargetLocation);
    }
}

static void __fastcall MiddleOf(EEComplexUnit *unit, S32, GE3DPoint &location)
{
    Note("middle of", UnitIndex(unit));
    location.SetXYZ(sTest->RandomFloat(-2.0f, 9.0f), sTest->RandomFloat(-2.0f, 9.0f), 1.0f);
}
static S32 __cdecl UnitsOnTiles(const U2DRectangle<S32> &area, std::vector<EEComplexUnit *> &, const void *, bool isUnique)
{
    Note("left", area.GetLeft());
    Note("top", area.GetTop());
    Note("right", area.GetRight());
    Note("bottom", area.GetBottom());
    Note("unique", isUnique);
    return 0;
}

DIFFTEST(ContagionNear, "EEContagionHelper::FUN_004aeba5")
{
    void (EEContagionHelper::*find)(float, EEComplexUnit *, std::vector<EEComplexUnit *> &);
    static Made<EEContagionHelper> sHelper;
    t.Function(find);
    Replace(t, "?FUN_00488b73@@YAJABV?$U2DRectangle@J@@AAV?$vector@PAVEEComplexUnit@@V?$allocator@PAVEEComplexUnit@@@std@@@std@@ABUIsAnyUnit@@_N@Z",
            (void *)UnitsOnTiles);
    while (t.Case(3000)) {
        MakeCalamity(t);
        std::vector<EEComplexUnit *> units;
        sUnitVirtuals[0x5c / 4] = (void *)MiddleOf;
        sThings[1]->mUnknown1d8 = t.OneIn(5) ? (EEComplexUnit *)sThings[2] : NULL;
        (sHelper->*find)(t.OneIn(4) ? (float)t.Random(0, 3) : t.RandomFloat(0.0f, 6.0f), sThings[1], units);
    }
}

static bool __cdecl PlaceNear(const GE3DPoint &from, EEUnit *unit, EEUnitClass *, S32 x, S32 y, S32 size, S32 distance,
                              bool a, bool b, bool c, bool d, GETransformation &location, EEUnit *other)
{
    NotePoint("place from", from);
    Note("for", UnitIndex(unit));
    Note("x", x);
    Note("y", y);
    Note("size", size);
    Note("distance", distance);
    Note("with", a + b * 2 + c * 4 + d * 8 + (other != NULL) * 16);
    location.SetPosition(sTest->RandomFloat(0.0f, 9.0f), 3.0f, sTest->RandomFloat(0.0f, 9.0f));
    return sTest->OneIn(2);
}
static void __fastcall IsAt(void *, S32, EEComplexUnit *unit, const GE3DPoint &location)
{
    Note("in its group", UnitIndex(unit));
    NotePoint("at", location);
}
static void __fastcall HasHitPoints(EEUnit *unit, S32, S32 hitPoints) { Note("hit points", hitPoints); Note("of", UnitIndex(unit)); }
static void __fastcall Hides(EEUnit *unit, S32, bool is) { Note("hidden", is); Note("one", UnitIndex(unit)); }
static void __fastcall ComesBack(EEUnit *unit, S32, bool a, bool b, bool c)
{
    Note("comes back", UnitIndex(unit));
    Note("with", a + b * 2 + c * 4);
}
static void *__fastcall PlaysSound(void *, S32, U32, float a, float b, float c, bool isLooping, char *)
{
    sTest->Put(a);
    sTest->Put(b);
    sTest->Put(c);
    Note("looping", isLooping);
    return NULL;
}
static void __fastcall HasSound(void *, S32, SESMInstanceNode *sound) { Note("sound", sound != NULL); }

DIFFTEST(TeleportEnds, "EECCTeleport::FUN_004ac2d8")
{
    void (EECCTeleport::*end)(EECalamity *);
    static Made<EECCTeleport> sTeleport;
    static U32 sSound[0x40];
    static U32 sGroup[0x100];
    t.Function(end);
    Replace(t, "FUN_0062e201", (void *)PlaceNear);
    Replace(t, "EEComplexUnit::FUN_005f043b", (void *)Moves);
    Replace(t, "EEActiveGroup::FUN_005df33d", (void *)IsAt);
    Replace(t, "EEEffectManager::FUN_004fae07", (void *)ShowOnUnit);
    Replace(t, "EEUnit::FUN_00616f30", (void *)HasHitPoints);
    Replace(t, "EEComplexUnit::FUN_005f01cf", (void *)Hides);
    Replace(t, "EECalamity::FUN_004a855d", (void *)HasSound);
    Replace(*(U32 *)0x008233ec, (void *)PlaysSound);            // the imported SESoundManager::PlayAndReturnReferencedNode
    while (t.Case(3000)) {
        MakeCalamity(t);
        sTeleport.Clear();
        sUnitVirtuals[0x60 / 4] = (void *)ComesBack;
        sTeleport->mEndEffect = sEffect;
        sTeleport->mEndSound = (EESoundObject *)sSound;
        ((EESoundObject *)sSound)->mField_7c = t.RandomFloat(0.0f, 1.0f);
        sTeleport->mDamage = t.OneIn(4) ? 0.5f : t.RandomFloat(0.0f, 1.0f);
        sTeleport->mDistance = t.Random(0, 9);
        sCalamity->mOriginatingUnit = t.OneIn(9) ? NULL : (EEComplexUnit *)sThings[1];
        sThings[1]->mHitPoints = t.Random(0, 200);
        sThings[1]->mActiveGroup = t.OneIn(2) ? NULL : (EEActiveGroup *)sGroup;
        sThings[1]->mUnknowndc = U2DPoint<float>(t.RandomFloat(-9.0f, 9.0f), t.RandomFloat(-9.0f, 9.0f));
        (sTeleport->*end)(sCalamity);
    }
}

// --- the calamities of a saved game --------------------------------------------------------

static std::vector<EECalamity *> *sActive;
static void __fastcall ActiveOnes(void *, S32, std::vector<EECalamity *> *&calamities) { calamities = sActive; }
static bool __fastcall OffsetOf(void *, S32, EECalamityClass *calamityClass, U32 &)
{
    Note("offset of", (S32)calamityClass);
    return true;
}
static bool __fastcall TargetOf(void *, S32, EEComplexUnit *&unit)
{
    if (sTest->OneIn(2))
        return false;
    unit = sThings[sTest->Random(0, kThings - 1)];
    return true;
}
static S32 __fastcall SavesOne(EECalamity *calamity, S32, U32 major, U32 minor, FSFile *file)
{
    Note("saves", calamity->mTargetUnitID);
    Note("major", major);
    Note("minor", minor);
    file->Write(calamity->mPlayerNumber);
    return 0;
}
static S32 __fastcall SavesContagions(void *, S32, U32, U32, FSFile *file) { file->Write(sLive); return sLive; }
static void *sContagionVirtuals[0x10];
static void **sContagions = sContagionVirtuals;
static void *__fastcall TheContagions(void *) { return &sContagions; }

DIFFTEST(CalamitiesSave, "EEPCalamityHelper::Save")
{
    S32 (EEPCalamityHelper::*save)(U32, U32, FSFile *);
    static Made<EEPCalamityHelper> sHelper;
    static Made<EECalamity> sOnes[5];
    t.Function(save);
    sContagionVirtuals[0xc / 4] = (void *)SavesContagions;
    sCalamityVirtuals[0xc / 4] = (void *)SavesOne;
    Replace(t, "EECalamityManager::Instance", (void *)TheManager);
    Replace(t, "EECalamityManager::FUN_004a8fab", (void *)ActiveOnes);
    Replace(t, "EECalamityManager::GetCalamityClassOffsetToSave", (void *)OffsetOf);
    Replace(t, "EECalamity::FUN_004a8058", (void *)TargetOf);
    Replace(t, "EEWorld::FUN_0052e5ed", (void *)TheContagions);
    while (t.Case(1000)) {
        FSMemoryFile file;
        std::vector<EECalamity *> active;
        MakeCalamity(t);
        sActive = &active;
        sLive = t.Random(0, 6);
        for (S32 i = t.Random(0, 5); i > 0; i--) {
            sOnes[i - 1].Clear();
            *(void ***)(EECalamity *)sOnes[i - 1] = sCalamityVirtuals;
            sOnes[i - 1]->mPlayerNumber = t.Random();
            sOnes[i - 1]->mClass = (EECalamityClass *)t.Random();
            active.push_back(sOnes[i - 1]);
        }
        t.Put((sHelper->*save)(t.Random(0, 9), t.Random(0, 300), &file));
        PutFile(t, file);
    }
}

// --- what a player's part of it is ----------------------------------------------------------

DIFFTEST(PlayerMakesRoom, "EEPlayer::FUN_0055b4ad")
{
    void (EEPlayer::*make)(EEUnit *);
    static GETerrainMesh::GETMTileRow sRows[7];
    t.Function(make);
    Replace(t, "FUN_0063617e", (void *)UnitsIn);
    Replace(t, "FUN_0062a829", (void *)CanWalkFrom);
    Replace(t, "FUN_00630de5", (void *)TilesAround);
    Replace(t, "FUN_0062c7c8", (void *)HasRoom);
    Replace(t, "EEUnitSetManager::FUN_004a7618", (void *)IsInSetSeldom);
    Replace(t, "EEComplexUnit::FUN_005edcf4", (void *)NextWaypoint);
    Replace(t, "EEComplexUnit::FUN_005ec49b", (void *)GetWaypoint);
    Replace(t, "EEComplexUnit::FUN_005f043b", (void *)Moves);
    Replace(t, "EEComplexUnit::FUN_005e9770", (void *)Stops);
    Replace(t, "EEComplexUnit::FUN_005efcf0", (void *)SetsState);
    Replace(*(U32 *)0x0082327c, (void *)MeshHeight);            // the imported GETerrainMesh::GetMeshZ
    while (t.Case(5000)) {
        S32 i;
        MakeCalamity(t);
        sClassVirtuals[0x74 / 4] = (void *)IsThere;
        sMap->mTerrainMesh.mTileRows = sRows;
        sMap->mTerrainMesh.mTileRowCount = 7;
        for (i = 0; i < 7; i++) {
            sRows[i].mStart = t.Random(0, 2);
            sRows[i].mLength = t.Random(0, 7);
        }
        for (i = 0; i < kThings; i++) {
            sThings[i]->mComplexUnit = t.OneIn(5) ? NULL : (EEComplexUnit *)sThings[t.Random(0, kThings - 1)];
            ((U32 *)&sThings[i]->mWaypoints)[4] = t.Random(0, 1);           // its size
        }
        for (i = 0; i < kSize * kSize; i++)
            if (t.OneIn(6))
                sTiles[i]->mFirstUnit = &sNodes[0];
        sClasses[0]->mField_194 = t.Random(1, 6);
        sThings[0]->mTileX = t.Random(0, 6);
        sThings[0]->mTileY = t.Random(0, 6);
        (sPlayers[0]->*make)(sThings[0]);
        sMap->mTerrainMesh.mTileRows = NULL;
    }
}

static void NoteText(const char *what, const UWideString &text)
{
    sTest->Put(what);
    sTest->Put((const char *)text);
}
static S32 __fastcall StringOf(void *, S32, S32 number, UWideString &text)
{
    Note("string", number);
    text = number == 0x7c45 ? "title" : number == 0x7c46 ? "%s lost" : "%s won";
    return 0;
}
static void __fastcall Tells(void *, S32, const GEColor &, const UWideString &title, const UWideString &text, U32 time, S32 last)
{
    NoteText("title", title);
    NoteText("text", text);
    Note("time", time);
    Note("last", last);
}
static bool __fastcall IsPerson(EEPlayer *player) { return player->mUnknown465; }

DIFFTEST(PlayerTellsResult, "EEPlayer::FUN_0055bcea")
{
    void (EEPlayer::*tell)(U32);
    static void *sPlayerVirtuals[0x40];
    EEWorldTable *world;
    t.Function(tell);
    t.Find("DAT_00917bb0", world);
    sPlayerVirtuals[0x74 / 4] = (void *)IsPerson;
    std::vector<DbWorldRow> rows(26);
    memcpy(&world->mRows, &rows, sizeof(rows));
    Replace(*(U32 *)0x0082319c, (void *)StringOf);              // the imported UResourceFile::GetString
    Replace(t, "EEUserInterface::FUN_00661e91", (void *)Tells);
    while (t.Case(500)) {
        MakeCalamity(t);
        EEPlayer *player = sPlayers[t.Random(0, 2)];
        *(void ***)player = sPlayerVirtuals;
        rows[25].field_10 = t.Random(0, 9000);
        new (&player->mName) UWideString(t.OneIn(2) ? "Ann" : "Bob");
        new (&player->mUnknown468.mName) UWideString(t.OneIn(2) ? "Greece" : "Rome");
        player->mUnknown465 = RandomBool(t);
        player->mUnknowna30 = t.Random(0, 3);
        (player->*tell)(t.Random(0, 3));
        t.Put(player->mUnknowna30);
    }
    memset(&world->mRows, 0, sizeof(world->mRows));
}
