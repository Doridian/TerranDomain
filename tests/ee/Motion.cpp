// How units move: the functions of the physics models that don't match byte for
// byte. A unit moves on the small map in random ways; what the model calls of
// other classes notes what it gets and answers at random.
#include "Replace.h"
#include "SmallWorld.h"

#define private public
#include "../../src/ee/DbWeaponToHit.h"
#include "../../src/ee/EEUnitAction.h"
#include "../../src/ee/EEEffectManager.h"
#include "../../src/ee/EEPhysicsModel.h"
#include "../../src/ee/EEUGAttackUnit.h"
#include "../../src/ee/EEUGCastCalamity.h"
#include "../../src/ee/EEUGHealUnit.h"
#include "../../src/ee/EEWorldTable.h"
#include "../../src/ee/UnitAIWords.h"
#undef private

static Test *sRun;
static U32 sClassVirtuals[0x100];
static U32 sUnitVirtuals[0x100];
static U32 sGoalVirtuals[0x100];
static Made<EEUGAttackUnit> sGoals[kThings];
static Made<EEUnitAction> sAction;
static GETerrainMesh::GETMTile sMeshTiles[kSize][kSize];
static GETerrainMesh::GETMTileRow sMeshRows[kSize];

static void PutThing(EEUnit *unit)
{
    S32 i;
    for (i = 0; i < kThings && (EEComplexUnit *)sThings[i] != unit; i++)
        ;
    sRun->Put(unit == NULL ? -1 : i);
}

static void PutPoint(const GE3DPoint &point) { sRun->Put(&point, sizeof(point)); }

static bool __fastcall AnswerClass(EEUnitClass *) { return sRun->OneIn(2); }

static bool __fastcall AnswerFlag(EEUnitClass *, int, EEComplexUnit *unit, float distance)
{
    sRun->Put("flag");
    sRun->Put(distance);
    return sRun->OneIn(2);
}

static bool __fastcall MayStandWith(EEUnit *unit, int, EEUnit *other)
{
    sRun->Put("with");
    PutThing(unit);
    PutThing(other);
    return sRun->OneIn(2);
}

static void __fastcall Hit(EEUnit *unit, int, EEUnit *attacker, S32 damage, U32 player, S32 kind)
{
    sRun->Put("hit");
    PutThing(unit);
    PutThing(attacker);
    sRun->Put(damage);
    sRun->Put(player);
    sRun->Put(kind);
}

static void __fastcall GoalPlace(EEUnitGoal *, int, GE3DPoint &location)
{
    location = GE3DPoint(sRun->RandomFloat(0.0f, (float)kSize), sRun->RandomFloat(0.0f, (float)kSize), 0.0f);
}

static bool MayStand(const U2DPoint<S32> &tile, EEComplexUnit *unit)
{
    sRun->Put("tile");
    sRun->Put(&tile, sizeof(tile));
    PutThing(unit);
    return sRun->OneIn(2);
}

static GE3DPoint sWaypoint;

static S32 __fastcall NextWaypoint(EEComplexUnit *, int, GE3DPoint &location)
{
    location = sWaypoint;
    return sRun->OneIn(4) ? 7 : 0;
}

static S32 __fastcall NextWaypointAndWay(EEComplexUnit *, int, GE3DPoint &location, float &distance)
{
    location = sWaypoint;
    distance = sRun->RandomFloat(0.0f, 5.0f);
    return 0;
}

static S32 __fastcall WayLeft(EEComplexUnit *, int, float &distance)
{
    distance = sRun->RandomFloat(0.0f, 3.0f);
    return 0;
}

static void __fastcall NoteBlocker(EEComplexUnit *, int, EEUnit *blocker)
{
    sRun->Put("blocker");
    PutThing(blocker);
}

static bool __fastcall NoteMove(EEPhysicsModel *, int, EEComplexUnit *unit, const GEVector &offset, GE3DPoint &location,
                                float &yaw)
{
    sRun->Put("move");
    sRun->Put(&offset, sizeof(offset));
    PutPoint(location);
    sRun->Put(yaw);
    return sRun->OneIn(2);
}

static void __fastcall NoteDepth(EEPhysicsModel *, int, EEComplexUnit *, GE3DPoint &location)
{
    sRun->Put("depth");
    PutPoint(location);
    location.SetZ(-0.25f);
}

static void __fastcall NoteNumber(EEComplexUnit *, int, U32 number)
{
    sRun->Put("number");
    sRun->Put(number);
}

static void __fastcall EnterState(EEUnitClass *, int, EEComplexUnit *unit)
{
    sRun->Put("enter");
    PutThing(unit);
}

static float __fastcall MeshHeight(void *, int, float x, float y)
{
    sRun->Put(x);
    sRun->Put(y);
    return sRun->RandomFloat(-0.5f, 0.5f);
}

static void __fastcall PutInWorld(EEComplexUnit *unit, int, const GETransformation &location, bool flag)
{
    sRun->Put("place");
    sRun->Put(&location, sizeof(location));
    sRun->Put(flag);
    unit->mModel.SetLocation(location);
}

static void PutInAir(const GETransformation &location, EEComplexUnit *unit, S32 &x, S32 &y)
{
    sRun->Put("air");
    sRun->Put(&location, sizeof(location));
    unit->mModel.SetLocation(location);
    x = y = 0;
}

static void __fastcall NoteAnimation(EEComplexUnit *, int, U32 animation, S32 time, bool flag)
{
    sRun->Put("animation");
    sRun->Put(animation);
    sRun->Put(time);
    sRun->Put(flag);
}

static void __fastcall NoteEffect(EEEffectManager *, int, EEUnit *unit, EEGraphicEffect *effect, S32 a, S32 b, S32 c, S32 d)
{
    sRun->Put("effect");
    PutThing(unit);
    sRun->Put((U32)effect);
    sRun->Put(a | b | c | d);
}

static S32 __fastcall NoteEffectAt(EEEffectManager *, int, const GE3DPoint &location, EEGraphicEffect *effect, S32 *id)
{
    sRun->Put("effect at");
    PutPoint(location);
    sRun->Put((U32)effect);
    return 0;
}

static void __fastcall GroundBelow(EEMap *, int, const GE3DPoint &point, GE3DPoint &ground)
{
    ground = GE3DPoint(point.GetX(), point.GetY(), sRun->RandomFloat(-2.0f, 0.5f));
}

static void __fastcall MiddleOfTile(EEMap *, int, U32 x, U32 y, GE3DPoint &location)
{
    location = GE3DPoint(x + 0.5f, y + 0.5f, 0.0f);
}

static float __fastcall FamilyDamage(void *, int, S32 family, EEUnitClass *target, U32 player, U32 otherPlayer)
{
    sRun->Put("family");
    sRun->Put(family);
    sRun->Put(player);
    sRun->Put(otherPlayer);
    return sRun->OneIn(4) ? 0.0f : sRun->RandomFloat(0.0f, 3.0f);
}

static void ReplaceOthers(Test &t)
{
    sRun = &t;
    sClassVirtuals[0x54 / 4] = (U32)AnswerClass;
    sClassVirtuals[0x5c / 4] = (U32)AnswerClass;
    sClassVirtuals[0x74 / 4] = (U32)EnterState;
    sClassVirtuals[0x88 / 4] = (U32)AnswerFlag;
    sUnitVirtuals[0x48 / 4] = (U32)MayStandWith;
    sUnitVirtuals[0x70 / 4] = (U32)Hit;
    sGoalVirtuals[0x28 / 4] = (U32)GoalPlace;
    Replace(*(U32 *)0x0082327c, MeshHeight);    // the imported GETerrainMesh::GetMeshZ
    Replace(t, "EEMap::FUN_004c0201", GroundBelow);
    Replace(t, "EEToHitTable::FUN_004d5f2c", FamilyDamage);
    Replace(t, "EEMap::FUN_0051200b", MiddleOfTile);
    Replace(t, "EEEffectManager::FUN_004fae07", NoteEffect);
    Replace(t, "EEEffectManager::FUN_004fb842", NoteEffectAt);
    Replace(t, "FUN_0062c7c8", MayStand);
    Replace(t, "FUN_0063854f", PutInAir);
    Replace(t, "EEComplexUnit::FUN_005e9664", NoteNumber);
    Replace(t, "EEComplexUnit::FUN_005efcf0", NoteNumber);
    Replace(t, "EEComplexUnit::FUN_005ec49b", NextWaypointAndWay);
    Replace(t, "EEComplexUnit::FUN_005ec655", WayLeft);
    Replace(t, "EEComplexUnit::FUN_005ec69d", NextWaypoint);
    Replace(t, "EEComplexUnit::FUN_005efd6d", NoteAnimation);
    Replace(t, "EEComplexUnit::FUN_005eff37", NoteBlocker);
    Replace(t, "EEComplexUnit::FUN_005f043b", PutInWorld);
}

static float Speed(Test &t, float most) { return t.OneIn(4) ? 0.0f : t.RandomFloat(0.0f, most); }

// often one of a few values, so that two can be equal
static float Size(Test &t) { return t.OneIn(4) ? t.RandomFloat(0.1f, 3.0f) : t.Random(1, 5) * 0.5f; }

static void MakeMovers(Test &t)
{
    S32 i;

    MakeWorld(t);
    sMap->mTerrainMesh.mTileRows = sMeshRows;
    sMap->mLeftEdge = t.Random(-1, 8);
    sMap->mRightEdge = t.Random(8, 17);
    sMap->mPlayableHeight = t.Random(2, 9);
    for (i = 0; i < kSize; i++) {
        sMeshRows[i].mTiles = sMeshTiles[i];
        sMeshRows[i].mStart = 0;
        sMeshRows[i].mLength = kSize;
    }
    sPhysics->mUnknown88 = t.OneIn(2) ? 20.0f : t.RandomFloat(5.0f, 30.0f);
    sPhysics->mUnknown8c = t.OneIn(2) ? 0.05f : t.RandomFloat(0.01f, 0.5f);
    sPhysics->mTickTime = 50.0f;
    EEWorld::DAT_00918300.mField_b7c = t.Random(0, 15);
    sWaypoint = GE3DPoint(t.RandomFloat(0.0f, (float)kSize), t.RandomFloat(0.0f, (float)kSize), t.RandomFloat(-1.0f, 4.0f));
    for (i = 0; i < kSize * kSize; i++) {
        sTiles[i]->mHeight = t.OneIn(3) ? 0.0f : t.RandomFloat(-1.0f, 1.0f);
        sTiles[i]->mUnknown14 = (signed char)t.Random(-1, 1);
    }
    sAction.Clear();
    sAction->mState = t.OneIn(3) ? kStateDescend : t.OneIn(2) ? kStateTaxi : t.Random(1010, 1016);
    for (i = 0; i < kThings; i++) {
        EEUnitClass *unitClass = sClasses[i];
        EEUnitClassUpgrade *upgrade = sUpgrades[i];
        EEComplexUnit *unit = sThings[i];
        S32 j;

        *(U32 **)unitClass = sClassVirtuals;
        for (j = 0; j < 17; j++)
            unitClass->mCanEnter[j] = !t.OneIn(3);
        unitClass->mField_1c8 = t.OneIn(2);
        unitClass->mField_1c9 = t.OneIn(2);
        unitClass->mField_1cc = t.RandomFloat(0.0f, 0.7f);
        unitClass->mField_1d4 = t.RandomFloat(0.5f, 4.0f);
        unitClass->mField_24c = (EEGraphicEffect *)t.Random(0, 1);
        unitClass->mField_260 = (EEGraphicEffect *)t.Random(0, 1);
        unitClass->mField_344 = t.Random(1, 2);
        unitClass->mField_354 = t.OneIn(2) ? 1.0f : t.RandomFloat(0.0f, 1.0f);
        unitClass->mField_358 = t.RandomFloat(0.0f, 0.3f);
        unitClass->mField_3b0 = !t.OneIn(3);
        unitClass->mField_194 = t.Random(1, 2);
        unitClass->mField_bc = t.Random(0, 3);
        unitClass->mAmmoType = t.Random(0, 3);
        unitClass->mAcceleration = t.RandomFloat(0.0f, 10.0f);
        unitClass->mInnerCollisionSphere = Size(t);
        upgrade->mAcceleration = t.RandomFloat(0.1f, 4.0f);
        upgrade->mSpeed = Speed(t, 5.0f);
        upgrade->mAngularAcceleration = t.RandomFloat(0.1f, 6.0f);
        upgrade->mMaxAngularVelocity = t.RandomFloat(0.1f, 6.0f);
        upgrade->mPerAcceleration = 1.0f / upgrade->mAcceleration;
        upgrade->mPerAngularAcceleration = 1.0f / upgrade->mAngularAcceleration;
        upgrade->mPerMaxAngularVelocity = 1.0f / upgrade->mMaxAngularVelocity;
        upgrade->mAttack = (float)t.Random(0, 10);
        upgrade->mField_e8 = t.RandomFloat(0.5f, 1.5f);
        for (j = 0; j < kArmorCount; j++)
            upgrade->mArmor[j] = t.RandomFloat(0.0f, 6.0f);

        *(U32 **)unit = sUnitVirtuals;
        unit->mComplexUnit = t.OneIn(4) && i != 0 ? NULL : unit;
        GETransformation location;
        location.SetOrientationYPR(t.RandomFloat(-3.1f, 3.1f), t.OneIn(2) ? 0.0f : t.RandomFloat(-1.0f, 1.0f), 0.0f);
        location.SetPosition(t.RandomFloat(-0.2f, kSize + 0.2f), t.RandomFloat(-0.2f, kSize + 0.2f),
                             t.OneIn(3) ? 0.0f : t.RandomFloat(-1.0f, 5.0f));
        unit->mModel.SetLocation(location);
        unit->mTileX = t.Random(0, kSize - 1);
        unit->mTileY = t.Random(0, kSize - 1);
        unit->mUnknown188 = GEOrientation(t.RandomFloat(-3.1f, 3.1f), t.RandomFloat(-1.0f, 1.0f), 0.0f);
        unit->mAngularVelocity = GEOrientation(t.OneIn(4) ? 0.0f : t.RandomFloat(-2.0f, 2.0f), t.RandomFloat(-2.0f, 2.0f),
                                               t.RandomFloat(-2.0f, 2.0f));
        unit->mVelocity = Speed(t, 5.0f);
        unit->mCruiseAltitude = t.RandomFloat(0.0f, 5.0f);
        unit->mUnknown220 = t.RandomFloat(-3.0f, 3.0f);
        unit->mUnknown230 = t.OneIn(2) ? 0.0f : t.RandomFloat(-0.5f, 0.5f);
        unit->mUnknown234 = t.OneIn(2) ? 0.0f : t.RandomFloat(-0.5f, 0.5f);
        unit->mUnknown244 = Size(t);
        unit->mUnknown24c = t.OneIn(2) ? 0.0f : 100.0f;
        unit->mUnknown2d8 = t.Random(0, 1);
        unit->mUnknown2e0 = t.Random(0, 3);
        unit->mCurrentPhysicsAction = t.Random(0, 6);
        unit->mCurrentPhysicsOrder = t.Random(0, 6);
        unit->mReloadTime = t.Random(0, 2);
        unit->mCollisionState = (U16)t.Random(0, 3);
        unit->mAction = t.OneIn(5) ? NULL : (EEUnitAction *)sAction;
        *(U32 *)((char *)&unit->mWaypoints + 0x10) = t.Random(0, 3);      // how many: the rest isn't asked for
        sGoals[i].Clear();
        *(U32 **)(EEUGAttackUnit *)sGoals[i] = sGoalVirtuals;
        sGoals[i]->mKind = t.OneIn(4) ? kGoalLocation : kGoalAttackUnit;
        sGoals[i]->mTargetUnit = sThings[t.Random(0, 2)];
        unit->mCurrentGoal = t.OneIn(5) ? NULL : (EEUGAttackUnit *)sGoals[i];
    }
}

static void PutMover(EEComplexUnit *unit)
{
    sRun->Put(&unit->GetLocation(), sizeof(GETransformation));
    sRun->Put(&unit->mUnknown188, sizeof(unit->mUnknown188));
    sRun->Put(&unit->mAngularVelocity, sizeof(unit->mAngularVelocity));
    sRun->Put(&unit->mUnknown118, sizeof(unit->mUnknown118));
    sRun->Put(unit->mVelocity);
    sRun->Put(unit->mUnknown21c);
    sRun->Put(unit->mUnknown220);
    sRun->Put(unit->mUnknown230);
    sRun->Put(unit->mUnknown234);
    sRun->Put(unit->mCollisionResolutionCount);
    sRun->Put((U32)unit->mCollisionState);
    sRun->Put(unit->mUnknown33f);
    sRun->Put(unit->mModel.GetScale());
}

// this side's models
static EEPhysicsModel *Model(Test &t, S32 kind)
{
    static EEPhysicsModel **sides[2];
    EEPhysicsModel **&models = sides[t.IsOriginal()];
    if (models == NULL) {
        static DbWorldRow rows[80];             // row 79 has how near trampling is
        void (*make)();
        t.Find("EEPhysicsModel::FUN_00547f3d", make);
        t.Find("EEPhysicsModel::DAT_00919bd0", models);
        rows[79].field_0 = 0.5f;
        ((DbWorldRow **)&DAT_00917bb0.mRows)[1] = rows;
        ((DbWorldRow **)&DAT_00917bb0.mRows)[2] = rows + 80;
        make();
        ((DbWorldRow **)&DAT_00917bb0.mRows)[1] = NULL;
        ((DbWorldRow **)&DAT_00917bb0.mRows)[2] = NULL;
    }
    return models[kind];
}

static void Collide(Test &t, S32 kind)
{
    bool (EEPhysicsModel::*collide)(EEComplexUnit *, EEComplexUnit *);
    float *toHit;
    t.Function(collide);
    t.Find("DAT_008d2050", toHit);
    ReplaceOthers(t);
    EEPhysicsModel *model = Model(t, kind);
    while (t.Case(40000)) {
        MakeMovers(t);
        for (S32 i = 0; i < kWeaponKindCount * kWeaponKindCount; i++)
            toHit[i] = t.RandomFloat(0.0f, 1.0f);
        EEComplexUnit *unit = sThings[0];
        EEComplexUnit *other = sThings[1];
        unit->mComplexUnit = unit;
        other->mComplexUnit = other;
        // mostly near enough to touch
        GETransformation location(other->GetLocation());
        float range = t.OneIn(3) ? 0.4f : 2.0f;
        location.SetX(unit->GetX() + (t.OneIn(8) ? 0.0f : t.RandomFloat(-range, range)));
        location.SetY(unit->GetY() + (t.OneIn(8) ? 0.0f : t.RandomFloat(-range, range)));
        other->mModel.SetLocation(location);
        if (t.OneIn(3))
            other->mUnknown244 = unit->mUnknown244;
        if (t.OneIn(3))
            other->mUnknown230 = other->mUnknown234 = 0.0f;
        if (t.OneIn(4))
            sWaypoint = location.GetPosition();
        t.Put((model->*collide)(unit, other));
        PutMover(unit);
        PutMover(other);
    }
}

DIFFTEST(Collide, "EEPhysicsModel::FUN_00549179") { Collide(t, kPhysicsModelLand); }
DIFFTEST(CollideLarge, "EEPhysicsModel::FUN_00548a3c") { Collide(t, kPhysicsModelLand); }
DIFFTEST(CollideNaval, "EEPMNaval::FUN_00548a3c") { Collide(t, kPhysicsModelNaval); }

DIFFTEST(PitchNaval, "EEPMNaval::FUN_005480a2")
{
    void (EEPhysicsModel::*turn)(EEComplexUnit *, float, float, float &, float &);
    t.Function(turn);
    ReplaceOthers(t);
    EEPhysicsModel *model = Model(t, kPhysicsModelNaval);
    while (t.Case(10000)) {
        float velocity;
        float pitch;
        MakeMovers(t);
        sClasses[0]->mAngularAcceleration = t.RandomFloat(0.1f, 6.0f);
        (model->*turn)(sThings[0], t.RandomFloat(-1.5f, 1.5f), t.RandomFloat(-1.5f, 1.5f), velocity, pitch);
        t.Put(velocity);
        t.Put(pitch);
    }
}

DIFFTEST(Yaw, "EEPhysicsModel::FUN_005484d9")
{
    void (EEPhysicsModel::*turn)(EEComplexUnit *, const GE3DPoint &, const GE3DPoint &, float &, float &, float &, bool);
    t.Function(turn);
    ReplaceOthers(t);
    EEPhysicsModel *model = Model(t, kPhysicsModelLand);
    while (t.Case(10000)) {
        float left;
        float velocity;
        float yaw;
        MakeMovers(t);
        (model->*turn)(sThings[0], sThings[0]->GetLocation().GetPosition(), sWaypoint, left, velocity, yaw, t.OneIn(2));
        t.Put(left);
        t.Put(velocity);
        t.Put(yaw);
    }
}

// whether to turn faster or slower
static void Brake(Test &t)
{
    S32 (EEPhysicsModel::*brake)(EEComplexUnit *, float, float);
    t.Function(brake);
    ReplaceOthers(t);
    EEPhysicsModel *model = Model(t, kPhysicsModelLand);
    while (t.Case(20000)) {
        MakeMovers(t);
        float velocity = t.RandomFloat(-2.0f, 2.0f);
        // often as far as it needs to stop
        float angle = t.OneIn(3) ? t.RandomFloat(-1.0f, 1.0f)
                                 : velocity * velocity * 0.5f / sUpgrades[0]->mAngularAcceleration * t.RandomFloat(0.8f, 1.5f);
        t.Put((model->*brake)(sThings[0], velocity, angle));
    }
}

DIFFTEST(BrakePitch, "EEPhysicsModel::FUN_0054f7c7") { Brake(t); }
DIFFTEST(BrakeYaw, "EEPhysicsModel::Slot2c") { Brake(t); }

static void Step(Test &t, S32 kind)
{
    bool (EEPhysicsModel::*step)(EEComplexUnit *, const GEVector &, GE3DPoint &, float &);
    t.Function(step);
    ReplaceOthers(t);
    Replace(t, "EEPhysicsModel::FUN_00549ff3", NoteMove);
    if (kind == kPhysicsModelSubmergedNaval)
        Replace(t, "EEPMSubmergedNaval::FUN_005513ad", NoteDepth);
    EEPhysicsModel *model = Model(t, kind);
    while (t.Case(20000)) {
        MakeMovers(t);
        EEComplexUnit *unit = sThings[0];
        RTSTileUnit *node = sNodes;
        GEVector offset(t.RandomFloat(-1.5f, 1.5f), t.RandomFloat(-1.5f, 1.5f), t.RandomFloat(-0.1f, 0.1f));
        GE3DPoint location(unit->GetLocation().GetPosition());
        S32 x = (S32)location.GetX();
        S32 y = (S32)location.GetY();
        float yaw = t.RandomFloat(-3.0f, 3.0f);

        if (x >= 0 && x < kSize && y >= 0 && y < kSize && !t.OneIn(4)) {
            unit->mTileX = x;
            unit->mTileY = y;
            unit->mTile = sTiles[y * kSize + x];
        }
        location += offset;
        if (t.OneIn(3))
            sWaypoint = location;
        // who stands there and beside it
        for (S32 i = 1; i < kThings; i++) {
            S32 toX = (S32)(location.GetX() - (t.OneIn(3) ? offset.GetX() : 0.0f));
            S32 toY = (S32)(location.GetY() - (t.OneIn(3) ? offset.GetY() : 0.0f));
            if (toX >= 0 && toX < kSize && toY >= 0 && toY < kSize && t.OneIn(3)) {
                RTSTile *tile = sTiles[toY * kSize + toX];
                sThings[i]->mComplexUnit = sThings[i];
                node->mUnit = sThings[i];
                node->mNext = tile->mFirstUnit;
                tile->mFirstUnit = node++;
            }
        }
        t.Put((model->*step)(unit, offset, location, yaw));
        PutPoint(location);
        t.Put(yaw);
        PutMover(unit);
    }
}

DIFFTEST(StepLand, "EEPMLand::FUN_00549ff3") { Step(t, kPhysicsModelLand); }
DIFFTEST(StepNaval, "EEPMNaval::FUN_00549ff3") { Step(t, kPhysicsModelNaval); }
DIFFTEST(StepSubmerged, "EEPMSubmergedNaval::FUN_00549ff3") { Step(t, kPhysicsModelSubmergedNaval); }

DIFFTEST(LeanSeaAnimal, "EEPMSeaAnimal::FUN_0055108f")
{
    double (EEPhysicsModel::*lean)(EEComplexUnit *, float);
    t.Function(lean);
    ReplaceOthers(t);
    EEPhysicsModel *model = Model(t, kPhysicsModelSeaAnimal);
    while (t.Case(5000)) {
        MakeMovers(t);
        float most = sUpgrades[0]->mMaxAngularVelocity;
        float velocity = t.OneIn(8) ? 0.0f : t.RandomFloat(-most, most) * (t.OneIn(3) ? 0.15f : 1.2f);
        t.Put((model->*lean)(sThings[0], velocity));
    }
}

// A tick of a unit. With an order to attack, to cast, to heal or to go somewhere
static void Act(Test &t, S32 kind)
{
    static Made<EEUGCastCalamity> sCast;
    static Made<EEUGHealUnit> sHeal;
    void *attack = Original("EEUGAttackUnit::vftable");
    void *cast = Original("EEUGCastCalamity::vftable");
    void *heal = Original("EEUGHealUnit::vftable");
    void (EEPhysicsModel::*act)(EEComplexUnit *);
    t.Function(act);
    ReplaceOthers(t);
    Replace(t, "EEPMSubmergedNaval::FUN_005513ad", NoteDepth);
    EEPhysicsModel *model = Model(t, kind);
    while (t.Case(10000)) {
        MakeMovers(t);
        EEComplexUnit *unit = sThings[0];
        unit->mTile = sTiles[t.Random(0, kSize * kSize - 1)];
        sUpgrades[0]->mSpeed = t.RandomFloat(0.1f, 5.0f);   // without, a helicopter leans infinitely far
        // on the map: one that falls has to be
        GETransformation location(unit->GetLocation());
        location.SetX(t.RandomFloat(0.01f, kSize - 0.01f));
        location.SetY(t.RandomFloat(0.01f, kSize - 0.01f));
        unit->mModel.SetLocation(location);
        switch (t.Random(0, 2)) {
        case 0:
            *(void **)(EEUGAttackUnit *)sGoals[0] = attack;
            sGoals[0]->mTargetUnit = sThings[t.Random(1, 2)];
            sThings[1]->mTile = sThings[2]->mTile = sTiles[t.Random(0, kSize * kSize - 1)];
            unit->mCurrentGoal = (EEUGAttackUnit *)sGoals[0];
            break;
        case 1:
            sCast.Clear();
            *(void **)(EEUGCastCalamity *)sCast = cast;
            sCast->mSourceUnit = unit;
            sCast->mTileX = t.Random(0, 8);
            sCast->mTileY = t.Random(0, 8);
            unit->mCurrentGoal = (EEUGCastCalamity *)sCast;
            break;
        default:
            sHeal.Clear();
            *(void **)(EEUGHealUnit *)sHeal = heal;
            sHeal->mHealee = sThings[1];
            unit->mCurrentGoal = (EEUGHealUnit *)sHeal;
            break;
        }
        // a few ticks, one after the other
        for (S32 i = 0; i < 3; i++) {
            (model->*act)(unit);
            PutMover(unit);
        }
    }
}

DIFFTEST(ActHelicopterFight, "EEPMHelicopter::FUN_0054da82") { Act(t, kPhysicsModelHelicopter); }
DIFFTEST(ActHelicopterFall, "EEPMHelicopter::FUN_0054ddff") { Act(t, kPhysicsModelHelicopter); }
DIFFTEST(ActAirplaneMove, "EEPMAirplane::FUN_0054d7ae") { Act(t, kPhysicsModelAirplane); }
DIFFTEST(ActAirplaneFight, "EEPMAirplane::FUN_0054da82") { Act(t, kPhysicsModelAirplane); }
DIFFTEST(ActAirplaneFall, "EEPMAirplane::FUN_0054ddff") { Act(t, kPhysicsModelAirplane); }
DIFFTEST(ActAirplaneStop, "EEPMAirplane::FUN_0054de35") { Act(t, kPhysicsModelAirplane); }
DIFFTEST(ActProjectileSink, "EEPMProjectile::FUN_0054ddff") { Act(t, kPhysicsModelProjectile); }
DIFFTEST(ActNavalSink, "EEPMNaval::FUN_0054ddff") { Act(t, kPhysicsModelNaval); }
DIFFTEST(ActSubmergedSink, "EEPMSubmergedNaval::FUN_0054ddff") { Act(t, kPhysicsModelSubmergedNaval); }
DIFFTEST(ActSubmergedStop, "EEPMSubmergedNaval::FUN_0054de35") { Act(t, kPhysicsModelSubmergedNaval); }
