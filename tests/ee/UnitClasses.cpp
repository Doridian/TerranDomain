// EEUnitClass: what the classes do with a unit, on a small map. What they call
// only notes that it was called.
#include "Ground.h"
#include "Replace.h"

#include "../../src/ee/EEFOFindNewTarget.h"
#include "../../src/ee/EEGraphicObject.h"
#include "../../src/ee/EEMiniMap.h"
#include "../../src/ee/EESelectedGroup.h"
#include "../../src/ee/EEUGAttackUnit.h"
#include "../../src/ee/EEUGGather.h"
#include "../../src/ee/EEUGLocation.h"
#include "../../src/ee/EEUIManager.h"
#include "../../src/ee/EEUnitBehavior.h"
#include "../../src/ee/EEUnitSet.h"

static Test *sTest;

static U32 sClassVirtuals[0x100];
static U32 sUnitVirtuals[0x100];
static U32 sPlayerVirtuals[0x100];

static bool sYes;
static bool __fastcall SaysYes(void *) { return sYes; }

// ---- the ground ----

DIFFTEST(ClassLevelsGround, "EEUnitClass::FUN_0061d80b")
{
    static const S32 sIndices[] = { 698, 52, 42, 366, 359, 7, 7, 7 };
    void (EEUnitClass::*level)(GETerrainMesh &, U32, U32, float &);
    t.Function(level);
    sClassVirtuals[0x54 / 4] = (U32)SaysYes;
    while (t.Case(5000)) {
        MakeWorld(t);
        MakeGround(t);
        EEUnitClass *unitClass = sClasses[0];
        *(U32 **)unitClass = sClassVirtuals;
        sYes = !t.OneIn(4);
        unitClass->mIndex = sIndices[t.Random(0, 7)];
        unitClass->mField_194 = t.Random(1, 4);
        float z = -5.0f;
        S32 most = kSize - unitClass->mField_194;
        S32 x = t.Random(0, most);
        (unitClass->*level)(sMap->mTerrainMesh, x, t.Random(0, most), z);
        t.Put(z);
        PutGround(t);
    }
}

static void LevelFrom(Test &t, bool isAlongY)
{
    void (*level)(EEComplexUnit *);
    t.Function(level);
    while (t.Case(5000)) {
        MakeWorld(t);
        MakeGround(t);
        EEComplexUnit *unit = sThings[0];
        S32 size = t.Random(1, 2);
        unit->mClass->mField_194 = size;
        S32 before = t.Random(size * 3, kSize - 2);
        S32 beside = t.Random(0, kSize - size);
        unit->mTileX = isAlongY ? beside : before;
        unit->mTileY = isAlongY ? before : beside;
        if (t.OneIn(20))
            unit->mTileX = kSize;
        level(unit);
        PutGround(t);
    }
}

DIFFTEST(ClassLevelsAlongY, "EEUnitClass::FUN_0061f4a4") { LevelFrom(t, true); }
DIFFTEST(ClassLevelsAlongX, "EEUnitClass::FUN_0061f59a") { LevelFrom(t, false); }

// ---- where it can go ----

static bool __fastcall IsInSet(EEUnitSet *, void *, S32) { return sYes; }

DIFFTEST(ClassPassable, "EEUnitClass::FUN_0061e60c")
{
    void (EEUnitClass::*look)(EEUnit *, Passable_0061e60c &);
    static Made<EEUnitSet> sSet;
    t.Function(look);
    Replace(t, "EEUnitSet::FUN_0052bfa4", IsInSet);
    for (S32 set = 0; set < 99; set++)
        DAT_00917570.mSets.push_back(set == 98 ? (EEUnitSet *)sSet : NULL);
    while (t.Case(5000)) {
        MakeWorld(t);
        EEUnitClass *unitClass = sClasses[0];
        sYes = t.OneIn(2);
        unitClass->mTerrain = (unsigned char)t.Random(0, 7);
        for (S32 i = 0; i < 11; i++)
            unitClass->mCanEnter[i] = RandomBool(t);
        unitClass->mField_7c = t.Random(0, 3);
        unitClass->mField_3ac = RandomBool(t);
        Passable_0061e60c passable;
        (unitClass->*look)(sThings[0], passable);
        t.Put(&passable, sizeof(passable));
    }
}

static std::vector<U2DPoint<S32> > *sFound;
static void __fastcall FindTiles(EEUnitClass *, void *, EEUnit *, std::vector<U2DPoint<S32> > *tiles, S32 distance, bool all)
{
    sTest->Put(distance);
    sTest->Put(all);
    for (S32 i = sTest->Random(0, 4); i > 0; i--) {
        U2DPoint<S32> tile;
        tile.SetXY(sTest->Random(0, kSize - 1), sTest->Random(0, kSize - 1));
        tiles->push_back(tile);
    }
}

static Made<EEAIContinent> sContinents[3];
static EEAIContinent *SomeContinent(S32 which) { return which == 0 ? NULL : (EEAIContinent *)sContinents[which - 1]; }
static EEAIContinent *__fastcall ContinentOfUnit(void *, void *, EEUnit *) { return SomeContinent(sTest->Random(0, 3)); }
static EEAIContinent *__fastcall ContinentOfTile(void *, void *, S32 x, S32 y)
{
    sTest->Put(x);
    sTest->Put(y);
    return SomeContinent(sTest->Random(0, 3));
}

DIFFTEST(ClassWaterBeside, "EEUnitClass::FUN_00620b3a")
{
    EEAIContinent *(EEUnitClass::*find)(EEUnit *, EEUnit *);
    t.Function(find);
    sTest = &t;
    sClassVirtuals[0x44 / 4] = (U32)FindTiles;
    Replace(t, "EEAIContinentManager::FUN_0042c49a", ContinentOfUnit);
    Replace(t, "EEAIContinentManager::FUN_0041c537", ContinentOfTile);
    while (t.Case(20000)) {
        S32 i;
        MakeWorld(t);
        for (i = 0; i < kSize * kSize; i++)
            sTiles[i]->mTerrainType = t.OneIn(3) ? 9 : 1;
        for (i = 0; i < 3; i++)
            sContinents[i]->mKind = !t.OneIn(3);
        *(U32 **)(EEUnitClass *)sClasses[0] = sClassVirtuals;
        EEAIContinent *found = (sClasses[0]->*find)(sThings[0], t.OneIn(2) ? (EEUnit *)sThings[1] : NULL);
        for (i = 0; i < 3 && (EEAIContinent *)sContinents[i] != found; i++)
            ;
        t.Put(found == NULL ? -1 : i);
    }
}

// ---- farms around a granary, and the way of a bomber ----

static bool __fastcall MayBuild(void *, void *, S32 technology, S32, S32, S32, S32, S32)
{
    sTest->Put(technology);
    return sYes;
}
static bool IsFree(EEPlayer *, S32 unitClass, S32 x, S32 y, S32 width, S32 height, bool)
{
    sTest->Put(unitClass);
    sTest->Put(x);
    sTest->Put(y);
    sTest->Put(width);
    sTest->Put(height);
    return !sTest->OneIn(3);
}
static EEUnit *__fastcall MakeFarm(EEUnitClass *, void *, S32 x, S32 y, S32 player, bool, EEUnit *)
{
    sTest->Put(x);
    sTest->Put(y);
    sTest->Put(player);
    return sThings[2];
}
static void __fastcall NoteHitPoints(EEUnit *unit, void *, S32 hitPoints)
{
    sTest->Put((S32)(unit - sThings[0]));
    sTest->Put(hitPoints);
}
static void __fastcall NoteTile(EEUnit *, void *, S32 x, S32 y, bool isInWorld)
{
    sTest->Put(x);
    sTest->Put(y);
    sTest->Put(isInWorld);
}

DIFFTEST(ClassFarms, "EEUnitClass::FUN_0061efd9")
{
    void (EEUnitClass::*make)(EEUnit *, EEPlayer *);
    t.Function(make);
    sTest = &t;
    Replace(t, "FUN_0062e940", IsFree);
    EEUnitClass **classes;
    t.Find("EEUnitClass::DAT_009418a0", classes);
    sClassVirtuals[0x30 / 4] = (U32)MakeFarm;
    Replace(t, "EEUnit::FUN_00616f30", NoteHitPoints);
    Replace(t, "EEUnit::FUN_00616f9d", NoteTile);
    for (U32 i = 0; i < 0x100; i++)
        sPlayerVirtuals[i] = (U32)MayBuild;     // the only virtual function that is called
    while (t.Case(5000)) {
        MakeWorld(t);
        classes[42] = sClasses[3];
        *(U32 **)(EEUnitClass *)sClasses[3] = sClassVirtuals;
        sClasses[3]->mField_194 = t.Random(1, 6);
        sClasses[3]->mTech = t.Random(1, 100);
        *(U32 **)(EEPlayer *)sPlayers[1] = sPlayerVirtuals;
        sYes = !t.OneIn(10);
        sThings[0]->mTileX = t.Random(0, 100);
        sThings[0]->mTileY = t.Random(0, 100);
        (sClasses[0]->*make)(sThings[0], sPlayers[1]);
    }
}

static void __fastcall NoteWaypoint(EEUnitClass *, void *, EEComplexUnit *, float x, float y, float z, bool isForced)
{
    sTest->Put(x);
    sTest->Put(y);
    sTest->Put(z);
    sTest->Put(isForced);
}

DIFFTEST(ClassWaypoints, "EEUnitClass::FUN_00621277")
{
    void (EEUnitClass::*go)(EEComplexUnit *, const GE3DPoint &, const GE3DPoint &, bool);
    t.Function(go);
    sTest = &t;
    Replace(t, "EEUnitClass::FUN_0061d72c", NoteWaypoint);
    while (t.Case(5000)) {
        MakeWorld(t);
        EEComplexUnit *unit = sThings[0];
        unit->mUpgrade->mSpeed = t.RandomFloat(1.0f, 3.0f);
        unit->mClass->mSpeed = 2.0f;
        unit->mClass->mMaxAngularVelocity = t.RandomFloat(0.5f, 2.0f);
        unit->mClass->mField_1d4 = t.RandomFloat(1.0f, 5.0f);
        GE3DPoint from(t.RandomFloat(0.0f, 20.0f), t.RandomFloat(0.0f, 20.0f), t.RandomFloat(0.0f, 3.0f));
        GE3DPoint to(t.RandomFloat(0.0f, 20.0f), t.RandomFloat(0.0f, 20.0f), t.RandomFloat(0.0f, 3.0f));
        if (t.OneIn(5))
            to = from;
        (sClasses[0]->*go)(unit, from, to, t.OneIn(2));
    }
}

// ---- turrets ----

static Made<EEGraphicObject> sGraphic;
static Made<Turret_004d3cca> sTurrets[2];
static float sAngles[2];
static EEGraphicObject *__fastcall GraphicOf(EEUnit *) { return sGraphic; }

static void Turn(Test &t, GETransformation &transformation)
{
    transformation = GETransformation();
    if (!t.OneIn(5))
        transformation.SetOrientationYPR(t.RandomFloat(-3.0f, 3.0f), t.OneIn(2) ? t.RandomFloat(-0.5f, 0.5f) : 0.0f, 0.0f);
    transformation.SetPosition(t.RandomFloat(0.0f, 9.0f), t.RandomFloat(0.0f, 9.0f), t.RandomFloat(0.0f, 2.0f));
}

static EEComplexUnit *MakeTurrets(Test &t, S32 least)
{
    MakeWorld(t);
    EEComplexUnit *unit = sThings[0];
    for (S32 i = 0; i < 0x100; i++)
        sUnitVirtuals[i] = (U32)GraphicOf;
    *(U32 **)(EEUnit *)unit = sUnitVirtuals;
    sGraphic.Clear();
    for (S32 j = t.Random(least, 2); j > 0; j--)
        sGraphic->mTurrets.push_back(sTurrets[j - 1]);
    for (S32 k = 0; k < 2; k++) {
        sTurrets[k]->mPoint.SetXYZ(t.RandomFloat(-1.0f, 1.0f), t.RandomFloat(-1.0f, 1.0f), t.RandomFloat(0.0f, 1.0f));
        Turn(t, sTurrets[k]->mTransformation);
        sAngles[k] = t.OneIn(4) ? 0.0f : t.RandomFloat(-3.1f, 3.1f);
    }
    unit->mUnknown204 = sAngles;
    GETransformation location;
    Turn(t, location);
    memcpy((void *)&unit->mModel.GetLocation(), &location, sizeof(location));
    unit->mUpgrade->mField_e8 = t.RandomFloat(0.5f, 2.0f);
    unit->mUpgrade->mTurretMaxAngularVelocity = t.RandomFloat(0.1f, 2.0f);
    sPhysics->mUnknown8c = t.RandomFloat(0.01f, 1.0f);
    return unit;
}

static GE3DPoint sPlace;
static void __fastcall PlaceOfGoal(EEUnitGoal *, void *, GE3DPoint &location) { location = sPlace; }

DIFFTEST(ClassTurretsTurn, "EEUnitClass::FUN_0062428c")
{
    void (EEUnitClass::*turn)(EEComplexUnit *);
    static const unsigned char sKinds[] = { 2, 2, 3, 11, 15, 1 };
    static Made<EEUGAttackUnit> sGoal;
    static U32 sGoalVirtuals[0x40];
    t.Function(turn);
    sGoalVirtuals[0x28 / 4] = (U32)PlaceOfGoal;
    while (t.Case(20000)) {
        EEComplexUnit *unit = MakeTurrets(t, 0);
        *(U32 **)(EEUnitGoal *)sGoal = sGoalVirtuals;
        sGoal->mKind = sKinds[t.Random(0, 5)];
        sGoal->mTargetUnit = sThings[1];
        sThings[1]->mTileX = t.Random(0, 8);
        sThings[1]->mTileY = t.Random(0, 8);
        GETransformation there;
        Turn(t, there);
        memcpy((void *)&sThings[1]->mModel.GetLocation(), &there, sizeof(there));
        sPlace.SetXYZ(t.RandomFloat(0.0f, 9.0f), t.RandomFloat(0.0f, 9.0f), 0.0f);
        unit->mCurrentGoal = t.OneIn(8) ? NULL : (EEUnitGoal *)sGoal;
        (unit->mClass->*turn)(unit);
        t.Put(sAngles, sizeof(sAngles));
    }
}

static void IsAimed(Test &t, S32 least)
{
    bool (EEUnitClass::*isAimed)(EEComplexUnit *, const GE3DPoint &, bool);
    t.Function(isAimed);
    while (t.Case(20000)) {
        EEComplexUnit *unit = MakeTurrets(t, least);
        unit->mClass->mField_b0 = t.OneIn(2) ? 0.0f : t.RandomFloat(-3.0f, 3.0f);
        unit->mClass->mField_b4 = t.OneIn(8) ? 6.2831854820251465f : t.RandomFloat(0.0f, 6.0f);
        unit->mClass->mField_b8 = t.OneIn(2);
        GE3DPoint target(t.RandomFloat(0.0f, 9.0f), t.RandomFloat(0.0f, 9.0f), t.RandomFloat(0.0f, 9.0f));
        if (t.OneIn(8))
            target = unit->mModel.GetLocation().GetPosition();
        t.Put((unit->mClass->*isAimed)(unit, target, t.OneIn(2)));
    }
}

DIFFTEST(ClassUnitAims, "EEUnitClass::FUN_0061fcaf") { IsAimed(t, 0); }
DIFFTEST(ClassTurretAims, "EEUnitClass::FUN_0061fee0") { IsAimed(t, 1); }

// ---- the frames of the animation ----

static void __fastcall NoteFrame(EEComplexUnit *unit, void *, U32 frame) { sTest->Put(frame); }
static void __fastcall NoteAnimation(EEComplexUnit *, void *, U32 animation, S32 time, bool quiet)
{
    sTest->Put(animation);
    sTest->Put(time);
    sTest->Put(quiet);
}
static ModelPoints_00570597 *__fastcall TrailOf(EEGraphicObject *, void *, U32 animation, U32 trail)
{
    sTest->Put(animation);
    sTest->Put(trail);
    return NULL;
}
static double __fastcall RandomShare(void *) { return sTest->Random(0, 4) * 0.25; }

DIFFTEST(ClassNextFrame, "EEUnitClass::FUN_0062462b")
{
    S32 (EEUnitClass::*next)(EEComplexUnit *);
    t.Function(next);
    sTest = &t;
    Replace(t, "EEComplexUnit::FUN_005e7c72", NoteFrame);
    Replace(t, "EEComplexUnit::FUN_005efd6d", NoteAnimation);
    Replace(t, "EEGraphicObject::FUN_004d291f", TrailOf);
    Replace(t, "RTSPhysics::FUN_004446a5", RandomShare);
    while (t.Case(50000)) {
        MakeWorld(t);
        EEComplexUnit *unit = sThings[0];
        for (S32 i = 0; i < 0x100; i++)
            sUnitVirtuals[i] = (U32)GraphicOf;
        sUnitVirtuals[0x58 / 4] = (U32)SaysYes;
        sYes = t.OneIn(5);
        *(U32 **)(EEUnit *)unit = sUnitVirtuals;
        sGraphic.Clear();
        S32 animation = t.OneIn(2) ? t.Random(7, 8) : 3;
        unit->mAnimation = animation;
        S32 first = t.Random(0, 5);
        S32 count = t.Random(1, 9);
        sGraphic->mFirstFrames[animation] = first;
        sGraphic->mFrameCounts[animation] = count;
        sGraphic->mLastFrames[animation] = first + count - 1;
        sGraphic->mField_84[animation] = t.OneIn(10) ? 0 : t.Random(1, 100);
        sGraphic->mField_8c[animation] = t.OneIn(2) ? 0 : t.Random(1, 500);
        sGraphic->mField_88[animation] = RandomBool(t);
        sGraphic->mField_a0[animation] = RandomBool(t);
        sGraphic->mField_78[animation] = RandomBool(t);
        sGraphic->mField_90[animation] = -1;
        sGraphic->mField_94[animation] = t.Random(-1, 8);
        unit->mModel.mFrame = first + t.Random(0, count - 1);
        unit->mUpgrade->mField_219 = RandomBool(t);
        unit->mClass->mIsInSet6e = RandomBool(t);
        unit->mClass->mSpeed = 1.5f;
        unit->mClass->mMaxAngularVelocity = 1.5f;
        unit->mVelocity = t.RandomFloat(0.0f, 3.0f);
        unit->mAngularVelocity.Set(t.RandomFloat(-3.0f, 3.0f), 0.0f, 0.0f);
        unit->mUnknown337 = t.OneIn(3);
        unit->mUnknown2fc = t.Random(0, 200);
        sPhysics->mTickMilliseconds = t.Random(0, 300);
        t.Put((unit->mClass->*next)(unit));
        t.Put(unit->mUnknown337);
        t.Put(unit->mUnknown2fc);
        t.Put(unit->mUnknown23c);
        t.Put(unit->mUnknown308);
    }
}

// ---- cloaks ----

static S32 FindNear(const GE3DPoint &location, float distance, std::vector<EEComplexUnit *> &units)
{
    sTest->Put(&location, sizeof(location));
    sTest->Put(distance);
    for (S32 i = sTest->Random(0, 4); i > 0; i--)
        units.push_back(sThings[sTest->Random(0, kThings - 1)]);
    return units.size();
}
static bool IsHiddenFrom(EEUnit *, EEPlayer *) { return sTest->OneIn(2); }
static bool __fastcall HasEffect(EEComplexUnit *, void *, S32 kind) { sTest->Put(kind); return sYes; }
static void __fastcall ApplyEffect(void *, void *, S32 kind, S32 &before, S32 &value, EEComplexUnit *)
{
    sTest->Put(kind);
    sTest->Put(before);
    sTest->Put(value);
    before = 77;
    value = sTest->Random(0, 9);
}
static void __fastcall MiddleOf(EEUnit *, void *, GE3DPoint &location) { location.SetXYZ(1.0f, 2.0f, 3.0f); }
static void __fastcall NoteMoved(EEMiniMap *, void *, EEUnit *, S32 x, S32 y, S32 newX, S32 newY)
{
    sTest->Put(x);
    sTest->Put(y);
    sTest->Put(newX);
    sTest->Put(newY);
}

DIFFTEST(ClassCloaks, "EEUnitClass::FUN_006240d8")
{
    void (EEUnitClass::*cloak)(EEComplexUnit *);
    t.Function(cloak);
    sTest = &t;
    Replace(t, "FUN_00635f39", (void *)FindNear);
    Replace(t, "FUN_00631a70", IsHiddenFrom);
    Replace(t, "EEComplexUnit::FUN_005ec271", HasEffect);
    Replace(t, "EEUnitAreaEffectList::FUN_00664ea1", ApplyEffect);
    Replace(t, "EEMiniMap::FUN_00515d68", NoteMoved);
    while (t.Case(20000)) {
        MakeWorld(t);
        EEComplexUnit *unit = sThings[0];
        sUnitVirtuals[0x5c / 4] = (U32)MiddleOf;
        *(U32 **)(EEUnit *)unit = sUnitVirtuals;
        sYes = t.OneIn(2);
        unit->mClass->mField_330 = t.Random(0, 9);
        unit->mUnknown339 = t.OneIn(5) ? false : true;
        unit->mUnknown33a = RandomBool(t);
        unit->mTileX = t.Random(0, 8);
        unit->mTileY = t.Random(0, 8);
        (unit->mClass->*cloak)(unit);
        t.Put(unit->mUnknown33a);
    }
}

// ---- healing the units in it ----

static bool __fastcall IsSelected(void *, void *, EEComplexUnit *) { return sYes; }
static void __fastcall NoteShown(void *) { sTest->Put("shown"); }

DIFFTEST(ClassHealsInside, "EEUnitClass::FUN_00625a31")
{
    void (EEUnitClass::*heal)(EEComplexUnit *);
    static U32 sSelectionVirtuals[0x20];
    static U32 *sSelection = sSelectionVirtuals;
    static U32 sShownVirtuals[8];
    static U32 *sShown = sShownVirtuals;
    static Made<EEUIFMainGame> sWindow;
    static U32 sManager[0x200];
    t.Function(heal);
    sTest = &t;
    Replace(t, "EEUnit::FUN_00616f30", NoteHitPoints);
    sSelectionVirtuals[0xc / 4] = (U32)IsSelected;
    sShownVirtuals[0x10 / 4] = (U32)NoteShown;
    sWindow->mGroups[kGroupMain] = (EEUIFMGGroup *)&sShown;
    gUIManager = (EEUIManager *)sManager;
    gUIManager->mUnknown12c = sWindow;
    while (t.Case(20000)) {
        MakeWorld(t);
        EEComplexUnit *unit = sThings[0];
        sYes = t.OneIn(2);
        for (S32 i = 0; i < 3; i++)
            sPlayers[i]->mSelection = (EESelectedGroup *)&sSelection;
        EEWorld::DAT_00918300.mUnknownba0 = t.OneIn(8);
        unit->mUpgrade->mHealingPoints = t.Random(0, 3);
        unit->mUnknown290 = t.Random(0, 1000);
        sPhysics->mTickMilliseconds = t.Random(0, 1500);
        for (S32 j = t.Random(0, 3); j > 0; j--) {
            sThings[j]->mUpgrade->mHitPoints = t.Random(1, 5);
            unit->mUnknown6c.push_back(sThings[j]);
        }
        (unit->mClass->*heal)(unit);
        t.Put(unit->mUnknown290);
        EEWorld::DAT_00918300.mUnknownba0 = false;
    }
}

// ---- its way round what it ran into ----

static void __fastcall NoteCall(void *, void *, void *) { sTest->Put("call"); }
static void __fastcall NoteStop(EEComplexUnit *) { sTest->Put("stop"); }
static void __fastcall NoteWaits(EEComplexUnit *, void *, EEUnit *other) { sTest->Put(other == NULL); }
static void __fastcall NoteState(EEComplexUnit *, void *, S32 state) { sTest->Put(state); }
static void __fastcall NoteVelocity(EEComplexUnit *, void *, float velocity) { sTest->Put(velocity); }
static void __fastcall NoteAdded(EEComplexUnit *, void *, const GE3DPoint &location, bool)
{
    sTest->Put(&location, sizeof(location));
}
static bool NearerTarget(EEFOFindNewTargetScreenBase &, EEUnitGoal *, EEComplexUnit *, const U2DPoint<S32> &from, S32 distance,
                         bool isInSet, bool)
{
    sTest->Put(from.GetX());
    sTest->Put(from.GetY());
    sTest->Put(distance);
    sTest->Put(isInSet);
    return sTest->OneIn(4);
}
static double HowFar(EEComplexUnit *, EEUnit *, float, float) { return 2.0; }
static bool CanStand(const U2DPoint<S32> &tile, EEComplexUnit *)
{
    sTest->Put(tile.GetX());
    sTest->Put(tile.GetY());
    return sTest->Random(0, 5) != 0 && (U32)tile.GetX() < (U32)kSize && (U32)tile.GetY() < (U32)kSize;
}
static bool IsBlocked(S32 x, S32 y, float, EEUnit **, bool)
{
    sTest->Put(x);
    sTest->Put(y);
    return !sTest->OneIn(3);
}
static void SomeTiles(std::vector<U2DPoint<S32> > &tiles)
{
    for (S32 i = sTest->Random(0, 3); i > 0; i--) {
        U2DPoint<S32> tile;
        tile.SetXY(sTest->Random(0, 4), sTest->Random(0, 4));
        tiles.push_back(tile);
    }
}
static void TilesOf(EEUnit *, std::vector<U2DPoint<S32> > &tiles, float) { SomeTiles(tiles); }
static void TilesBetween(S32 x, S32 y, S32 toX, S32 toY, std::vector<U2DPoint<S32> > &tiles, bool first, bool second)
{
    S32 numbers[] = { x, y, toX, toY, first, second };
    sTest->Put(numbers, sizeof(numbers));
    SomeTiles(tiles);
}
static bool __fastcall FindPath(void *, void *, EEComplexUnit *unit, EEMap *, S32 terrain, const U2DPoint<S32> &from,
                                const U2DPoint<S32> &to, std::vector<GE3DPoint> &path, S32 most, bool, bool *)
{
    sTest->Put(terrain);
    sTest->Put(from.GetX());
    sTest->Put(from.GetY());
    sTest->Put(to.GetX());
    sTest->Put(to.GetY());
    sTest->Put(most);
    U32 count = unit->mUnknown194.size();
    sTest->Put(count);
    for (U32 j = 0; j < count; j++)
        sTest->Put(&unit->mUnknown194[j], sizeof(U2DPoint<S32>));
    for (S32 i = sTest->Random(0, 3); i > 0; i--)
        path.push_back(GE3DPoint(sTest->RandomFloat(0.0f, 4.0f), sTest->RandomFloat(0.0f, 4.0f), 0.0f));
    if (sTest->OneIn(2))
        path.push_back(GE3DPoint(to.GetX() + 0.5f, to.GetY() + 0.25f, 0.0f));
    return true;
}
static void NotePath(std::vector<GE3DPoint> &path, std::deque<EEWaypoint> &, bool)
{
    U32 count = path.size();
    sTest->Put(count);
    for (U32 i = 0; i < count; i++)
        sTest->Put(&path[i], sizeof(GE3DPoint));
}
static GE3DPoint sFrom;
static void __fastcall PlaceOfUnit(EEUnit *, void *, GE3DPoint &location) { location = sFrom; }
static void __fastcall PlaceForUnit(EEUnitGoal *, void *, EEComplexUnit *, GE3DPoint &location)
{
    sTest->Put("goal's place");
    location = sPlace;
}
static double __fastcall HowFarSquared(EEComplexUnit *, void *, const GE3DPoint &location)
{
    return location.GetX() * 12.0f;
}

DIFFTEST(ClassGoesRound, "EEUnitClass::FUN_006225e7")
{
    void (EEUnitClass::*go)(EEComplexUnit *);
    static Made<EEUGGather> sGoal;
    static Made<EEUGAttackUnit> sAttack;
    static U32 sGoalVirtuals[2][0x41];
    static const S32 sTerrains[] = { 0, 1, 2, 4 };
    t.Function(go);
    sTest = &t;
    memcpy(sGoalVirtuals[0], (U32 *)Original("EEUGGather::vftable") - 1, 0x30 * 4);
    memcpy(sGoalVirtuals[1], (U32 *)Original("EEUGLocation::vftable") - 1, 0x30 * 4);
    for (S32 g = 0; g < 2; g++) {
        sGoalVirtuals[g][1 + 0x28 / 4] = (U32)PlaceOfGoal;
        sGoalVirtuals[g][1 + 0x8 / 4] = (U32)PlaceForUnit;
    }
    Replace(t, "EEComplexUnit::FUN_005e9770", NoteStop);
    Replace(t, "EEComplexUnit::FUN_005e8651", NoteCall);
    Replace(t, "EEComplexUnit::FUN_005eff37", NoteWaits);
    Replace(t, "EEComplexUnit::FUN_005e8bac", NoteAdded);
    Replace(t, "EEComplexUnit::FUN_005efcf0", NoteState);
    Replace(t, "EEComplexUnit::FUN_0054a55b", NoteVelocity);
    Replace(t, "EEComplexUnit::FUN_0060a86b", HowFarSquared);
    Replace(t, "FUN_00630013", NearerTarget);
    Replace(t, "FUN_00633541", HowFar);
    Replace(t, "FUN_0062c7c8", CanStand);
    Replace(t, "FUN_00637c09", IsBlocked);
    Replace(t, "FUN_0063305a", TilesOf);
    Replace(t, "FUN_0063379d", TilesBetween);
    Replace(t, "EEPathManager::FUN_004a1e11", FindPath);
    Replace(t, "EEPathManager::FUN_004a2034", NotePath);
    while (t.Case(60000)) {
        S32 i;
        MakeWorld(t);
        EEComplexUnit *unit = sThings[0];
        for (i = 0; i < 0x100; i++)
            sUnitVirtuals[i] = (U32)PlaceOfUnit;
        for (i = 0; i < 0x100; i++)
            sClassVirtuals[i] = (U32)NoteCall;
        *(U32 **)(EEUnit *)unit = sUnitVirtuals;
        *(U32 **)unit->mClass = sClassVirtuals;
        *(U32 **)(EEUnitGoal *)sGoal = sGoalVirtuals[t.Random(0, 1)] + 1;
        sGoal->mUnknown1c = t.OneIn(2);
        sGoal->mUnknown18 = 0;
        sGoal->mResourceTarget = t.OneIn(4) ? NULL : (EEUnit *)sThings[1];
        sThings[1]->mResource = t.Random(2, 3);
        sAttack->mKind = t.OneIn(4) ? 3 : kGoalAttackUnit;
        sAttack->mTargetUnit = sThings[1];
        sAttack->mUnknown3c = t.Random(0, 3) - 1;
        sThings[1]->mComplexUnit = sThings[1];
        sThings[1]->mClass->mIsInSet9 = t.OneIn(2);
        unit->mCurrentGoal = t.OneIn(6) ? NULL : (EEUnitGoal *)sGoal;
        unit->mUnknown1ec = t.OneIn(5) ? NULL : (EEUnitGoal *)sAttack;
        unit->mClass->mField_3b0 = !t.OneIn(4);
        unit->mVelocity = t.OneIn(5) ? 0.0f : 1.0f;
        unit->mClass->mInnerCollisionSphere = t.RandomFloat(0.1f, 1.0f);
        unit->mClass->mTerrain = (unsigned char)sTerrains[t.Random(0, 3)];
        sFrom.SetXYZ(t.RandomFloat(0.0f, 8.0f), t.RandomFloat(0.0f, 8.0f), 0.0f);
        sPlace.SetXYZ(t.RandomFloat(0.0f, 8.0f), t.RandomFloat(0.0f, 8.0f), 0.0f);
        unit->mTileX = (S32)sFrom.GetX();
        unit->mTileY = (S32)sFrom.GetY();
        for (i = 1; i < kThings; i++) {
            RTSTile *tile = sTiles[t.Random(0, kSize * kSize - 1)];
            sNodes[i].mUnit = sThings[i];
            sNodes[i].mNext = tile->mFirstUnit;
            tile->mFirstUnit = &sNodes[i];
        }
        for (i = t.OneIn(2) ? 0 : t.Random(1, 10); i > 0; i--) {
            EEWaypoint waypoint;
            waypoint.mLocation.SetXYZ(t.RandomFloat(0.0f, 5.0f), t.RandomFloat(0.0f, 5.0f), 0.0f);
            unit->mWaypoints.push_back(waypoint);
        }
        if (t.OneIn(2)) {
            unit->mUnknown20c = sThings[2];
            sThings[2]->mClass->mInnerCollisionSphere = t.OneIn(2) ? 2.0f : 1.0f;
            sThings[2]->mTileX = t.Random(0, 8);
            sThings[2]->mTileY = t.Random(0, 8);
        }
        unit->mUnknown33f = t.OneIn(2);
        unit->mCollisionState = t.Random(0, 3);
        unit->mCollisionResolutionCount = 3.0f;
        (unit->mClass->*go)(unit);
        t.Put(unit->mUnknown33f);
        t.Put((U32)unit->mCollisionState);
        t.Put(unit->mCollisionResolutionCount);
        t.Put((U32)unit->mCurrentPhysicsAction);
        t.Put((S32)sGoal->mUnknown18);
        t.Put((S32)sAttack->mUnknown3c);
    }
}

// ---- what a projectile hits ----

static bool __fastcall DoesHit(void *, void *, const GETransformation &location, const GEModel *, U32,
                               const GE3DLine &line, bool withLine, U32 detail, float x, float y, float z)
{
    sTest->Put(&location, sizeof(location));
    if (withLine)
        sTest->Put(&line, sizeof(line));
    sTest->Put(withLine);
    sTest->Put(detail);
    sTest->Put(x);
    sTest->Put(y);
    sTest->Put(z);
    return sTest->OneIn(4);
}
static bool __fastcall MayPass(EEUnit *, void *, EEUnit *) { return sYes; }
static bool IsTargetable(EEUnitClass *) { return !sTest->OneIn(5); }
static bool __fastcall IsInThatSet(EEUnitSetManager *, void *, S32, S32 set)
{
    sTest->Put(set);
    return sYes;
}

DIFFTEST(ClassHits, "EEUnitClass::FUN_0061f6a4")
{
    EEComplexUnit *(EEUnitClass::*find)(EEComplexUnit *);
    static const S32 sTypes[] = { kClassBomb, kClassBuilding, kClassBuilding19, kClassMiningBuilding, kClassFortress, 1, 1, 1 };
    static Made<EEUGAttackUnit> sGoal;
    static Made<RTSRegionTable<EEComplexUnit *> > sRegions;
    static Made<RTSRegion<EEComplexUnit *> > sCells[9];
    t.Function(find);
    sTest = &t;
    Replace(*(U32 *)0x8243e8, DoesHit);         // the imported GEPhysicalModel::Intersects
    Replace(t, "EEUUGetIsUnitClassTargetable", IsTargetable);
    Replace(t, "EEUnitSetManager::FUN_004a7618", IsInThatSet);
    while (t.Case(40000)) {
        S32 i;
        MakeWorld(t);
        *(void **)(EEUnitGoal *)sGoal = Original(t.OneIn(6) ? "EEUGLocation::vftable" : "EEUGAttackUnit::vftable");
        for (i = 0; i < 9; i++)
            sCells[i].Clear();
        sRegions->mRegions = sCells[0];
        sRegions->mWidth = 3;
        sRegions->mHeight = 3;
        sRegions->mTilesPerRegion = 3;
        sMap->mUnitRegions = sRegions;
        for (i = 0; i < 0x100; i++)
            sUnitVirtuals[i] = (U32)MayPass;
        sYes = t.OneIn(4);
        for (i = 0; i < kThings; i++) {
            EEComplexUnit *thing = sThings[i];
            GETransformation there;
            Turn(t, there);
            memcpy((void *)&thing->mModel.GetLocation(), &there, sizeof(there));
            thing->mModel.mScale = t.RandomFloat(0.5f, 1.5f);
            thing->mModel.mModel = t.OneIn(8) ? NULL : (GEModel *)1;
            *(U32 **)(EEUnit *)thing = sUnitVirtuals;
            thing->mClass->mClassType = sTypes[t.Random(0, 7)];
            thing->mClass->mIsInSet9 = t.OneIn(3);
            thing->mClass->mIndex = t.OneIn(6) ? 315 : 7;
            thing->mUpgrade->mField_e8 = t.RandomFloat(0.5f, 3.0f);
            thing->mUpgrade->mHitPoints = t.Random(1, 30);
            thing->mUpgrade->mField_219 = t.OneIn(2);
            thing->mUnknown342 = t.OneIn(2);
            if (i > 0 && t.OneIn(2))
                sCells[4]->mUnits.push_back(thing);
        }
        EEComplexUnit *projectile = sThings[0];
        projectile->mTileX = t.Random(3, 6);
        projectile->mTileY = t.OneIn(8) ? 9 : t.Random(3, 5);
        projectile->mUnknown1e0 = sThings[t.Random(1, 2)];
        projectile->mUnknown118.SetXYZ(t.RandomFloat(0.0f, 9.0f), t.RandomFloat(0.0f, 9.0f), 0.0f);
        projectile->mCurrentGoal = t.OneIn(5) ? NULL : (EEUnitGoal *)sGoal;
        sGoal->mTargetUnit = sThings[t.Random(1, 5)];
        EEComplexUnit *hit = (projectile->mClass->*find)(projectile);
        for (i = 0; i < kThings && (EEComplexUnit *)sThings[i] != hit; i++)
            ;
        t.Put(i);
        t.Put(projectile->mUnknown1e0->mUnknown342);
    }
}

// ---- it helps one of its player's that was shot at ----

static EEUnitGoal *__fastcall CopyOfGoal(EEUnitGoal *goal) { sTest->Put("copy"); return goal; }
static S32 __fastcall StateOfGoal(void *) { return 1234; }
static U32 sOrderVirtuals[0x20];
static void *__fastcall MakeAttack(void *goal, void *, EEComplexUnit *, EEUnit *, bool)
{
    sTest->Put("attack");
    *(U32 **)goal = sOrderVirtuals;
    return goal;
}
static void *__fastcall MakeLocation(void *goal, void *, float x, float y, float, bool, bool, bool, float, bool, U32)
{
    sTest->Put("location");
    sTest->Put(x);
    sTest->Put(y);
    *(U32 **)goal = sOrderVirtuals;
    return goal;
}
static void __fastcall NoteOrder(EEComplexUnit *, void *, EEUnitGoal *, bool, U32 queue) { sTest->Put(queue); }
static bool OneOf3(EEUnit *, EEPlayer *, bool) { return sTest->OneIn(3); }
static bool __fastcall Mostly(void *, void *, void *) { return !sTest->OneIn(6); }
static bool __fastcall Rarely(void *, void *, EEUnit *, bool) { return sTest->OneIn(6); }
static bool HasPlace(EEComplexUnit *, EEComplexUnit *, U2DPoint<S32> &) { return !sTest->OneIn(3); }
static EEUnitAction *__fastcall ActionOf(EEUnitClass *, void *, S32 state)
{
    sTest->Put(state);
    return sTest->OneIn(4) ? NULL : (EEUnitAction *)1;
}

DIFFTEST(ClassHelps, "EEUnitClass::FUN_00623450")
{
    void (EEUnitClass::*help)(EEComplexUnit *);
    static Made<EEUnitBehavior> sBehaviors[kThings];
    static Made<EEUGAttackUnit> sGoals[kThings];
    t.Function(help);
    sTest = &t;
    sOrderVirtuals[0x10 / 4] = (U32)CopyOfGoal;
    sOrderVirtuals[0x30 / 4] = (U32)StateOfGoal;
    Replace(t, "??0EEUGAttackUnit@@QAE@PAVEEComplexUnit@@PAVEEUnit@@_N@Z", MakeAttack);
    Replace(t, "??0EEUGLocation@@QAE@MMM_N00M0E@Z", MakeLocation);
    Replace(t, "EEComplexUnit::FUN_005f05bd", NoteOrder);
    Replace(t, "EEComplexUnit::FUN_005efcf0", NoteState);
    Replace(t, "EEComplexUnit::FUN_005e8651", NoteCall);
    Replace(t, "EEComplexUnit::FUN_005ec9bb", Rarely);
    Replace(t, "EEUnitClass::FUN_00622017", ActionOf);
    Replace(t, "FUN_00631b64", OneOf3);
    Replace(t, "FUN_00635f39", (void *)FindNear);
    Replace(t, "EEUnitBehavior::FUN_004d6b5b", Mostly);
    Replace(t, "EEComplexUnit::FUN_004c02a3", Mostly);
    Replace(t, "FUN_0062d696", HasPlace);
    while (t.Case(40000)) {
        S32 i;
        MakeWorld(t);
        for (i = 0; i < 0x100; i++)
            sClassVirtuals[i] = (U32)NoteCall;
        sClassVirtuals[0x54 / 4] = (U32)SaysYes;
        sYes = !t.OneIn(4);
        for (i = 0; i < kThings; i++) {
            EEComplexUnit *thing = sThings[i];
            *(U32 **)thing->mClass = sClassVirtuals;
            thing->mClass->mIsProjectile = t.OneIn(8);
            thing->mClass->mClassType = t.OneIn(4) ? t.OneIn(2) ? kClassLandCitizen : kClassNavalCitizen : 1;
            thing->mPlayer = sPlayers[t.OneIn(5) ? 0 : 1];
            ((U32 *)thing)[1] = 1000;           // references
            thing->mBehavior = sBehaviors[i];
            sBehaviors[i]->mField_6e = !t.OneIn(6);
            thing->mHitPoints = t.Random(0, 5);
            thing->mUpgrade->mAttack = t.OneIn(4) ? 1.0f : 0.0f;
            thing->mUpgrade->mSpeed = t.OneIn(3) ? 0.0f : 1.0f;
            thing->mCurrentGoal = t.OneIn(2) ? NULL : (EEUnitGoal *)sGoals[i];
            sGoals[i]->mUnknown1c = t.OneIn(4);
            sGoals[i]->mKind = t.OneIn(4) ? 3 : kGoalAttackUnit;
            sGoals[i]->mTargetUnit = sThings[t.Random(0, 5)];
            GETransformation there;
            Turn(t, there);
            memcpy((void *)&thing->mModel.GetLocation(), &there, sizeof(there));
        }
        sThings[0]->mUnknown1dc = sThings[1];
        (sClasses[0]->*help)(sThings[0]);
        t.Put(sThings[0]->mUnknown1dc == NULL);
    }
}
