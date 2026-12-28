// Complex units on a small map that is made up here. The unit under test is
// made by its own side's constructor; what it reads of its class, player and
// the tiles are only fields.
#include "../difftest/Difftest.h"
#include "Replace.h"
#include "ScriptedFile.h"

#include "../../src/lle/U2DPoint.h"
#define private public
#include "../../src/ee/EEAIContinent.h"
#include "../../src/ee/EEAIContinentManager.h"
#include "../../src/ee/EEAIPathSector.h"
#include "../../src/ee/EEComplexUnit.h"
#include "../../src/ee/EEDataPreLoading.h"
#include "../../src/ee/EEGraphicObject.h"
#include "../../src/ee/EEMiniMap.h"
#include "../../src/ee/EEOrbital.h"
#include "../../src/ee/EEPathManager.h"
#include "../../src/ee/EEPlayer.h"
#include "../../src/ee/EETechTree.h"
#include "../../src/ee/EEUGAttackGround.h"
#include "../../src/ee/EEUGAttackUnit.h"
#include "../../src/ee/EEUGBuildRepair.h"
#include "../../src/ee/EEUGGather.h"
#include "../../src/ee/EEUGLocation.h"
#include "../../src/ee/EEUnitAction.h"
#include "../../src/ee/UnitAIWords.h"
#include "../../src/ee/EEUnitClass.h"
#include "../../src/ee/EEUnitClassUpgrade.h"
#include "../../src/ee/EEUnitSet.h"
#include "../../src/ee/EEWheel.h"
#include "../../src/ee/EEWorld.h"
#include "../../src/ee/EmpireEarth.h"
#include "../../src/ee/EEPhysics.h"
#include "../../src/ee/RTSTile.h"

const S32 kSize = 9;                // tiles, both ways
const S32 kPlayers = 4;

// room for an object that no constructor makes
template <class T>
class Made {
public:
    T *operator->() { return (T *)mBytes; }
    operator T *() { return (T *)mBytes; }
    void Clear() { memset(mBytes, 0, sizeof(mBytes)); }

private:
    U32 mBytes[(sizeof(T) + 3) / 4];
};

static Made<EEMap> sMap;
static Made<RTSTile> sTiles[kSize * kSize];
static RTSTile *sTilePointers[kSize * kSize];
static U32 sSeen[kSize * kSize][2];
static GETerrainMesh::GETMTile sMeshTiles[kSize][kSize];
static GETerrainMesh::GETMTileRow sMeshRows[kSize];
static Made<EEPlayer> sPlayers[kPlayers];
static Made<EETechTree> sTechTree;
static Made<TechData_005bd8cf> sTechnology;
static Made<EEUnitClass> sClass;
static Made<EEUnitClassUpgrade> sUpgrade;
static Made<EEPhysics> sPhysics;
static U32 sMiniMap[0x5000];
static unsigned short sPixels[0x2000];

static bool sSlot54;
static bool __fastcall ClassSlot54(void *) { return sSlot54; }
static U32 sClassVirtuals[0x100];

static void MakeWorld(Test &t)
{
    S32 i;

    sMap->mTiles = sTilePointers;
    sMap->mSize = kSize;
    sMap->mTerrainMesh.mTileRows = sMeshRows;
    for (i = 0; i < kSize * kSize; i++) {
        sTiles[i].Clear();
        sTilePointers[i] = sTiles[i];
        sTiles[i]->mSeenBy = sSeen[i];
        // everybody sees every tile already: the first sight of one counts for a player's statistics
        sSeen[i][0] = 0x00010001 * t.Random(1, 9);
        sSeen[i][1] = 0x00010001 * t.Random(1, 9);
        sMeshTiles[i / kSize][i % kSize].mReferenceCount = (unsigned short)t.Random(0, 3);
    }
    for (i = 0; i < kSize; i++) {
        sMeshRows[i].mTiles = sMeshTiles[i];
        sMeshRows[i].mStart = 0;
        sMeshRows[i].mLength = kSize;
    }
    for (i = 0; i < kPlayers; i++) {
        sPlayers[i].Clear();
        sPlayers[i]->mPlayerNumber = i;
        sPlayers[i]->mUnknown466 = !t.OneIn(8);
        sPlayers[i]->mUnknownb3f = !t.OneIn(3);
        sPlayers[i]->mTechTree = sTechTree;
        for (S32 j = 0; j < kPlayers; j++)
            sPlayers[i]->mIsEnemy[j] = t.Random(0, 1);
        EEWorld::DAT_00918300.mPlayers[i] = sPlayers[i];
    }
    EEWorld::DAT_00918300.mMap = sMap;
    EEWorld::DAT_00918300.mPlayerCount = kPlayers;
    EEWorld::DAT_00918300.mOwnPlayer = 1;
    sPhysics->mTime = t.Random(0, 100000);
    gPhysicsThread = sPhysics;
    memset(sMiniMap, 0, sizeof(sMiniMap));
    memset(sPixels, 0, sizeof(sPixels));
    sMiniMap[0x140 / 4] = (U32)sPixels;
    DAT_009428a8 = (EEMiniMap *)sMiniMap;
    sClass.Clear();
    sClassVirtuals[0x54 / 4] = (U32)ClassSlot54;
    *(U32 **)(EEUnitClass *)sClass = sClassVirtuals;
    sUpgrade.Clear();
    // the class's technology is the epoch 1 itself, or none
    sTechnology->mId = 1;
    sTechnology->mKind = t.Random(3, 4);
    for (i = 0; i < kEpochCount; i++)
        sTechTree->mEpochs[i].mData = sTechnology;
    sClass->mTech = t.OneIn(4) ? 2 : 1;
}

static void PutWorld(Test &t)
{
    t.Put(sSeen, sizeof(sSeen));
    t.Put(sMeshTiles, sizeof(sMeshTiles));
    t.Put(sMiniMap + 0x1015c / 4, 0x200);
}

// the unit that is tested, anew for each case
static EEComplexUnit *MakeUnit(Test &t)
{
    static Made<EEComplexUnit> sUnit;
    void (EEComplexUnit::*construct)();
    EEComplexUnit *unit = sUnit;
    t.Find("EEComplexUnit::EEComplexUnit", construct);
    std::vector<EEUnitBehavior *> *behaviors;
    t.Find("EEUnitBehavior::DAT_008d2040", behaviors);
    if (behaviors->size() == 0) {               // the constructor takes one of them
        static Made<EEUnitBehavior> sBehaviors[8];
        for (S32 i = 0; i < 8; i++)
            behaviors->push_back(sBehaviors[i]);
    }
    sUnit.Clear();
    (unit->*construct)();
    unit->mClass = sClass;
    unit->mUpgrade = sUpgrade;
    return unit;
}

static void SightWorld(Test &t)
{
    MakeWorld(t);
    sSlot54 = t.OneIn(2);
    sClass->mField_194 = t.Random(0, 3);
    sUpgrade->mLineOfSight = t.OneIn(8) ? 0.0f : 3.0f;
}

static EEComplexUnit *MakeSeer(Test &t)
{
    EEComplexUnit *unit = MakeUnit(t);
    unit->mPlayer = t.OneIn(10) ? NULL : (EEPlayer *)sPlayers[t.Random(1, kPlayers - 1)];
    unit->mHitPoints = t.Random(0, 1);
    unit->mUnknown340 = t.Random(0, 2) != 0;
    unit->mUnknown345 = t.OneIn(5);
    if (unit->mPlayer != NULL) {
        for (S32 i = t.Random(0, 3); i > 0; i--)
            unit->GetPlayer()->mUnknown824.push_back(sPlayers[t.Random(1, kPlayers - 1)]);
        for (S32 j = t.Random(0, 2); j > 0; j--)
            sPlayers[1]->mUnknown824.push_back(sPlayers[t.Random(1, kPlayers - 1)]);
    }
    return unit;
}

DIFFTEST(ComplexUnitStartsToSee, "EEComplexUnit::FUN_005ea210")
{
    void (EEComplexUnit::*see)(S32, S32);
    t.Function(see);
    while (t.Case(20000)) {
        SightWorld(t);
        EEComplexUnit *unit = MakeSeer(t);
        S32 x = t.OneIn(12) ? -10000 : t.Random(0, kSize - 1);
        (unit->*see)(x, t.Random(0, kSize - 1));
        PutWorld(t);
    }
}

DIFFTEST(ComplexUnitStopsSeeing, "EEComplexUnit::FUN_005ef0e4")
{
    void (EEComplexUnit::*stop)(S32, S32);
    t.Function(stop);
    while (t.Case(20000)) {
        SightWorld(t);
        EEComplexUnit *unit = MakeSeer(t);
        S32 room = sClass->mField_194 > 1 ? sClass->mField_194 : 1;
        S32 x = t.OneIn(12) ? -10000 : t.Random(0, kSize - room);
        (unit->*stop)(x, t.Random(0, kSize - room));
        PutWorld(t);
    }
}

// calls the two above as virtual functions
DIFFTEST(ComplexUnitSightMoves, "EEComplexUnit::FUN_006178f0")
{
    void (EEComplexUnit::*move)(S32, S32, S32, S32);
    t.Function(move);
    while (t.Case(20000)) {
        SightWorld(t);
        EEComplexUnit *unit = MakeSeer(t);
        S32 room = sClass->mField_194 > 1 ? sClass->mField_194 : 1;
        S32 x = t.OneIn(3) ? -10000 : t.Random(0, kSize - room);
        S32 newX = t.OneIn(3) ? -10000 : t.Random(0, kSize - room);
        S32 y = t.Random(0, kSize - room);
        (unit->*move)(x, y, newX, t.Random(0, kSize - room));
        PutWorld(t);
    }
}

DIFFTEST(ComplexUnitFirstOrder, "EEComplexUnit::FUN_005efc8e")
{
    void (EEComplexUnit::*first)();
    static Made<EEUGLocation> sGoals[6];
    t.Function(first);
    while (t.Case(5000)) {
        S32 i;
        MakeWorld(t);
        EEComplexUnit *unit = MakeUnit(t);
        S32 count = t.Random(0, 6);
        for (i = 0; i < 6; i++) {
            sGoals[i].Clear();
            sGoals[i]->mKind = (unsigned char)(t.OneIn(3) ? 2 : 1);
            sGoals[i]->mIsAutoWaypoint = t.Random(0, 3) != 0;
        }
        unit->mGoalQueues[0].mGoals.clear();
        for (i = 0; i < count; i++)
            unit->mGoalQueues[0].mGoals.push_back(sGoals[i]);
        unit->mUnknown1ec = sGoals[5];
        (unit->*first)();
        for (i = 0; i < 6 && (EEUGLocation *)sGoals[i] != unit->mUnknown1ec; i++)
            ;
        t.Put(unit->mUnknown1ec == NULL ? -1 : i);
    }
}

DIFFTEST(ComplexUnitUnreached, "EEComplexUnit::FUN_005ec9bb")
{
    bool (EEComplexUnit::*isUnreached)(EEUnit *, bool);
    static Made<EEComplexUnit> sOther;
    t.Function(isUnreached);
    while (t.Case(20000)) {
        U32 i;
        MakeWorld(t);
        EEComplexUnit *unit = MakeUnit(t);
        unit->mTileX = t.Random(0, 1);
        unit->mTileY = t.Random(0, 1);
        sOther->mTileX = t.Random(0, 1);
        sOther->mTileY = t.Random(0, 1);
        sOther->mUnitID = t.Random(0, 5);
        for (i = t.Random(0, 5); i > 0; i--) {
            EEUnreachedUnit unreached;
            unreached.mTile.SetXY(t.Random(0, 1), t.Random(0, 1));
            unreached.mOtherTile.SetXY(t.Random(0, 1), t.Random(0, 1));
            unreached.mUnitID = i;
            unreached.mUntil = sPhysics->mTime + t.Random(-1, 2);
            unit->mUnknowna0.push_back(unreached);
        }
        t.Put((unit->*isUnreached)(sOther, t.OneIn(2)));
        t.Put((U32)unit->mUnknowna0.size());
        for (i = 0; i < unit->mUnknowna0.size(); i++)
            t.Put(unit->mUnknowna0[i].mUnitID);
    }
}

DIFFTEST(ComplexUnitTileOnLand, "EEComplexUnit::FUN_00616a49")
{
    U2DPoint<S32> (EEComplexUnit::*find)(bool, S32);
    static U16 sContinentOf[kSize * kSize];
    static Made<EEAIContinent> sContinents[4];
    static Made<EEComplexUnit> sCarrier;
    static Made<EEUnitClass> sCarrierClass;
    EEAIContinent *continents[4];
    char *manager = (char *)&DAT_00917bc8;      // the fields that its own code reads
    t.Function(find);
    while (t.Case(20000)) {
        S32 i;
        MakeWorld(t);
        for (i = 0; i < 4; i++) {
            continents[i] = sContinents[i];
            sContinents[i]->mKind = i == 1 || t.OneIn(4);
        }
        for (i = 0; i < kSize * kSize; i++)
            sContinentOf[i] = t.OneIn(3) ? t.Random(0, 3) : 1;
        *(U16 **)(manager + 0xf4) = sContinentOf;
        *(EEAIContinent ***)(manager + 0x40) = continents;
        DAT_00917bc8.mWidth = kSize;
        DAT_00917bc8.mHeight = kSize;
        EEComplexUnit *unit = MakeUnit(t);
        unit->mClass->mField_194 = t.Random(0, 3);
        unit->mTileX = t.Random(-1, kSize);
        unit->mTileY = t.Random(-1, kSize);
        sCarrier->mClass = sCarrierClass;
        sCarrierClass->mField_194 = t.Random(0, 3);
        sCarrier->mTileX = t.Random(-1, kSize);
        sCarrier->mTileY = t.Random(-1, kSize);
        unit->mUnknown1d8 = t.OneIn(3) ? (EEComplexUnit *)sCarrier : NULL;
        U2DPoint<S32> tile = (unit->*find)(t.OneIn(2), t.Random(0, 3));
        t.Put(tile.GetX());
        t.Put(tile.GetY());
    }
}

DIFFTEST(ComplexUnitGraphicChanges, "EEComplexUnit::FUN_005f1463")
{
    void (EEComplexUnit::*change)(EEGraphicObject *, EEGraphicObject *);
    static Made<EEGraphicObject> sGraphics[2];
    static U32 sParts[2][4];                    // of each: a vtable, a model, a speed and an angle
    const S32 kAnimation = 3;
    t.Function(change);
    while (t.Case(20000)) {
        S32 i;
        U32 j;
        MakeWorld(t);
        for (i = 0; i < 2; i++) {
            sParts[i][1] = t.Random();
            sParts[i][2] = t.Random();
            sParts[i][3] = t.Random();
            sGraphics[i].Clear();
            sGraphics[i]->mFirstFrames[kAnimation] = t.Random(0, 20);
            sGraphics[i]->mFrameCounts[kAnimation] = t.Random(1, 20);
            sGraphics[i]->mLastFrames[kAnimation] = sGraphics[i]->mFirstFrames[kAnimation]
                + sGraphics[i]->mFrameCounts[kAnimation] - t.Random(1, 3);
            sGraphics[i]->mTurrets.resize(t.Random(0, 4), (Turret_004d3cca *)sParts[i]);
            sGraphics[i]->mOrbitals.resize(t.Random(0, 4), (EEOrbital *)sParts[i]);
            sGraphics[i]->mWheels.resize(t.Random(0, 4), (EEWheel *)sParts[i]);
        }
        EEComplexUnit *unit = MakeUnit(t);
        sUpgrade->mGraphic = sGraphics[1];
        unit->mAnimation = kAnimation;
        unit->mUnknown308 = t.Random(0, 40);
        unit->mUnknown204 = new float[4];
        for (i = 0; i < 4; i++)
            unit->mUnknown204[i] = t.RandomFloat(-3.0f, 3.0f);
        // twice: the first time it has no parts yet, and they come from the first
        for (i = 0; i < 2; i++) {
            unit->mModel.SetFrame(t.Random(0, 45));
            (unit->*change)(sGraphics[i], sGraphics[1 - i]);
            t.Put(unit->mUnknown308);
            t.Put(unit->mModel.GetFrame());
            t.Put(unit->mUnknown204, sGraphics[1 - i]->mTurrets.size() * sizeof(float));
            t.Put(unit->mOrbitalCount);
            for (j = 0; j < unit->mOrbitalCount; j++) {
                t.Put((U32 *)unit->mOrbitals[j] + 1, 12);
                *((float *)unit->mOrbitals[j] + 3) = t.RandomFloat(-3.0f, 3.0f);
            }
            t.Put(unit->mWheelCount);
            for (j = 0; j < unit->mWheelCount; j++) {
                t.Put((U32 *)unit->mWheels[j] + 1, 12);
                *((float *)unit->mWheels[j] + 3) = t.RandomFloat(-3.0f, 3.0f);
            }
        }
    }
}

// a goal that notes which units have become others, and sometimes leaves the queue
static Test *sTest;
static std::deque<EEUnitGoal *> *sGoalQueue;
static S32 sLeaves;
static void __fastcall NoteReplaced(EEUnitGoal *goal, void *, EEUnit *unit, EEUnit *other, EEUnit *by)
{
    sTest->Put(goal->mUnknown14);
    sTest->Put(unit->mUnitID);
    sTest->Put(other->mUnitID);
    if (sLeaves > 0 && --sLeaves == 0)
        sGoalQueue->pop_back();
}

DIFFTEST(ComplexUnitOthersReplaced, "EEComplexUnit::FUN_005ee5b3")
{
    void (EEComplexUnit::*replace)(std::vector<EEReplacedUnit> &);
    static U32 sGoalVirtuals[0x20];
    static Made<EEUGLocation> sGoals[4];
    static Made<EEComplexUnit> sOthers[6];
    U32 i;
    t.Function(replace);
    sTest = &t;
    sGoalVirtuals[0x6c / 4] = (U32)NoteReplaced;
    while (t.Case(20000)) {
        MakeWorld(t);
        EEComplexUnit *unit = MakeUnit(t);
        for (i = 0; i < 6; i++) {
            sOthers[i].Clear();
            sOthers[i]->mUnitID = i;
            sOthers[i]->mIsValid = !t.OneIn(4);
            for (S32 j = 0; j < 20; j++)
                sOthers[i]->Reference();
        }
        sGoalQueue = &unit->mGoalQueues[0].mGoals;
        sLeaves = t.Random(0, 6);
        for (i = t.Random(0, 4); i > 0; i--) {
            *(U32 **)(EEUGLocation *)sGoals[i - 1] = sGoalVirtuals;
            sGoals[i - 1]->mUnknown14 = i;
            sGoalQueue->push_back(sGoals[i - 1]);
        }
        for (i = t.Random(0, 4); i > 0; i--)
            unit->mCitizenBuildQueue.push_back(sOthers[t.Random(0, 5)]);
        for (i = t.Random(0, 2); i > 0; i--)
            unit->mUnknown6c.push_back(sOthers[t.Random(0, 5)]);
        std::vector<EEReplacedUnit> units;
        for (i = t.Random(0, 3); i > 0; i--) {
            EEReplacedUnit replaced;
            replaced.mFrom = sOthers[t.Random(0, 5)];
            replaced.mTo = sOthers[t.Random(0, 5)];
            units.push_back(replaced);
        }
        (unit->*replace)(units);
        t.Put((U32)unit->mCitizenBuildQueue.size());
        for (i = 0; i < unit->mCitizenBuildQueue.size(); i++)
            t.Put(unit->mCitizenBuildQueue[i]->mUnitID);
        for (i = 0; i < unit->mUnknown6c.size(); i++)
            t.Put(unit->mUnknown6c[i]->mUnitID);
        for (i = 0; i < 6; i++)
            t.Put(sOthers[i]->GetReferenceCount());
    }
}

// all but the gates, whose class is asked
DIFFTEST(ComplexUnitIsPassable, "EEComplexUnit::FUN_006167c7")
{
    bool (EEComplexUnit::*isPassable)(EEUnit *);
    static Made<EEComplexUnit> sOther;
    t.Function(isPassable);
    while (t.Case(5000)) {
        MakeWorld(t);
        EEComplexUnit *unit = MakeUnit(t);
        EEComplexUnit *first = sOther;
        sClass->mClassType = t.OneIn(3) ? kClassGate : 1;
        sClass->mField_37c = t.OneIn(2);
        unit->mHitPoints = t.Random(0, 1);
        unit->mUnknown345 = t.OneIn(3);
        // a gate that is alive only where it's not open for certain
        if (sClass->mClassType == kClassGate) {
            unit->mUnknown1cc = first;
            first->mUnknown33b = true;
        }
        t.Put((unit->*isPassable)(NULL));
    }
}

DIFFTEST(ComplexUnitHasNeighbour, "EEComplexUnit::FUN_0061648e")
{
    bool (EEComplexUnit::*look)();
    static RTSTileUnit sNodes[6];
    static Made<EEComplexUnit> sOthers[6];
    static Made<EEUnitClass> sOtherClass;
    t.Function(look);
    while (t.Case(20000)) {
        MakeWorld(t);
        EEComplexUnit *unit = MakeUnit(t);
        sClass->mField_194 = t.Random(0, 3);
        sClass->mIndex = t.OneIn(4) ? 42 : 7;
        sOtherClass->mIndex = 7;
        unit->mPlayer = sPlayers[t.Random(1, kPlayers - 1)];
        unit->mTileX = t.OneIn(12) ? -10000 : t.Random(0, 5);
        unit->mTileY = t.Random(0, 5);
        unit->mTile = sTiles[0];
        unit->mFlags = (unsigned char)t.Random(0, 63);
        unit->mUnknown346 = t.OneIn(2);
        unit->mUnknown339 = t.OneIn(5);
        EEWorld::DAT_00918300.mUnknownba0 = t.OneIn(8);
        S32 i;
        for (i = 0; i < 6; i++) {
            S32 x = unit->mTileX + t.Random(-1, 4);
            S32 y = unit->mTileY + t.Random(-1, 4);
            sOthers[i].Clear();
            sOthers[i]->mClass = sOtherClass;
            sOthers[i]->mPlayer = sPlayers[t.Random(1, kPlayers - 1)];
            sOthers[i]->mComplexUnit = sOthers[i];
            sOthers[i]->mFlags = (unsigned char)t.Random(0, 63);
            if (x < 0 || y < 0 || x >= kSize || y >= kSize || t.OneIn(2))
                continue;
            RTSTile *tile = sTiles[y * kSize + x];
            sNodes[i].mUnit = sOthers[i];
            sNodes[i].mNext = tile->mFirstUnit;
            tile->mFirstUnit = &sNodes[i];
        }
        t.Put((unit->*look)());
        t.Put((U32)unit->mFlags);
        for (i = 0; i < 6; i++)
            t.Put((U32)sOthers[i]->mFlags);
        EEWorld::DAT_00918300.mUnknownba0 = false;
    }
}

// goals that note what is called on them, and which the unit perhaps can't do
static bool sCanDo[8];
static void __fastcall NoteDeleted(EEUnitGoal *goal, void *, U32) { sTest->Put(goal->mUnknown14); }
static void __fastcall NoteStarted(EEUnitGoal *goal, void *, EEComplexUnit *) { sTest->Put(goal->mUnknown14 + 100); }
static void __fastcall NoteEnded(EEUnitGoal *goal, void *, EEComplexUnit *) { sTest->Put(goal->mUnknown14 + 200); }
static void __fastcall NoteLeaves(EEUnitGoal *goal, void *, EEComplexUnit *) { sTest->Put(goal->mUnknown14 + 300); }
static bool __fastcall NoteCanDo(EEUnitGoal *goal, void *, EEComplexUnit *)
{
    sTest->Put(goal->mUnknown14 + 400);
    return sCanDo[goal->mUnknown14];
}

DIFFTEST(ComplexUnitNextOrder, "EEComplexUnit::FUN_005eae25")
{
    void (EEComplexUnit::*next)(U32);
    static U32 sGoalVirtuals[0x20];
    static Made<EEUGLocation> sGoals[8];
    t.Function(next);
    sTest = &t;
    sGoalVirtuals[0] = (U32)NoteDeleted;
    sGoalVirtuals[0x4c / 4] = (U32)NoteEnded;
    sGoalVirtuals[0x54 / 4] = (U32)NoteStarted;
    sGoalVirtuals[0x68 / 4] = (U32)NoteLeaves;
    sGoalVirtuals[0x70 / 4] = (U32)NoteCanDo;
    while (t.Case(10000)) {
        S32 i;
        MakeWorld(t);
        EEComplexUnit *unit = MakeUnit(t);
        for (i = 0; i < 8; i++)
            sGoals[i]->mUnknown14 = i;
        for (i = t.Random(0, 7); i > 0; i--) {
            *(U32 **)(EEUGLocation *)sGoals[i] = sGoalVirtuals;
            sGoals[i]->mKind = (unsigned char)(t.OneIn(2) ? 2 : 1);
            sGoals[i]->mIsAutoWaypoint = t.OneIn(2);
            sCanDo[i] = t.OneIn(4);
            unit->mGoalQueues[0].mGoals.push_back(sGoals[i]);
        }
        unit->mUnknown1ec = sGoals[7];
        (unit->*next)(t.OneIn(8) ? 1 : 0);
        t.Put((U32)unit->mGoalQueues[0].mGoals.size());
        t.Put(unit->mCurrentGoal == NULL ? 0 : unit->mCurrentGoal->mUnknown14);
        t.Put(unit->mUnknown1ec == NULL ? 0 : unit->mUnknown1ec->mUnknown14);
    }
}

// What the rest calls is replaced by functions that note what they get and
// answer at random, on both sides.
static Made<EEComplexUnit> sOthers[4];          // units that others refer to; their ids are 1 to 4
static Made<EEUnitAction> sAction;

static void PutOther(EEUnit *unit)
{
    S32 i;
    for (i = 0; i < 4 && (EEComplexUnit *)sOthers[i] != unit; i++)
        ;
    sTest->Put(unit == NULL ? -1 : i);
}

static void MakeOthers()
{
    for (S32 i = 0; i < 4; i++) {
        sOthers[i].Clear();
        *(void **)(EEComplexUnit *)sOthers[i] = Original("EEComplexUnit::vftable");
        ((U32 *)(EEComplexUnit *)sOthers[i])[1] = 1000;     // references
        sOthers[i]->mUnitID = i + 1;
        sOthers[i]->mClass = sClass;
        sOthers[i]->mUpgrade = sUpgrade;
    }
}

static void PutReferences()
{
    for (S32 i = 0; i < 4; i++)
        sTest->Put(((U32 *)(EEComplexUnit *)sOthers[i])[1]);
}

static void __fastcall NoteOrder(EEComplexUnit *, void *, EEUGLocation *goal, bool now, U32 queue)
{
    sTest->Put("order");
    sTest->Put(goal->mLocation.GetX());
    sTest->Put(goal->mLocation.GetY());
    sTest->Put(goal->mYaw);
    sTest->Put(goal->mUnknown1c);
    sTest->Put(goal->mIsForcedMove);
    sTest->Put(goal->mShouldFace);
    sTest->Put(goal->mIsAutoWaypoint);
    sTest->Put((U32)goal->mGroupPathState);
    sTest->Put(now);
    sTest->Put(queue);
}

static void __fastcall NoteState(EEComplexUnit *, void *, S32 state)
{
    sTest->Put("state");
    sTest->Put(state);
}

static void __fastcall NoteClassState(EEUnitClass *, void *, EEComplexUnit *) { sTest->Put("class's state"); }

static bool __fastcall FindsPlace(EEUGGather *, void *, EEComplexUnit *) { return sTest->OneIn(2); }

static bool CanStandOn(const U2DPoint<S32> &tile, EEComplexUnit *)
{
    sTest->Put(tile.GetX());
    sTest->Put(tile.GetY());
    return sTest->OneIn(6);
}

DIFFTEST(ComplexUnitMakesWay, "EEComplexUnit::FUN_005ed8c3")
{
    bool (EEComplexUnit::*makeWay)(EEPlayer *, EEUnitClass *, S32, S32, bool);
    static Made<EEUnitClass> sBuilding;
    static Made<EEUGGather> sGather;
    static const S32 sStates[] = { kStateIdle, kStateWaitForOpenPosition, kStateGatherResource, kStateCheckRange };
    t.Function(makeWay);
    sTest = &t;
    Replace(t, "EEComplexUnit::FUN_005f05bd", NoteOrder);
    Replace(t, "EEComplexUnit::FUN_005efcf0", NoteState);
    Replace(t, "EEUGGather::FUN_0060fe7e", FindsPlace);
    Replace(t, "EEUnitClass::FUN_0061ad41", NoteClassState);
    Replace(t, "FUN_0062c7c8", CanStandOn);
    while (t.Case(20000)) {
        MakeWorld(t);
        EEComplexUnit *unit = MakeUnit(t);
        *(void **)(EEUnitClass *)sClass = Original("EEUnitClass::vftable");
        *(void **)(EEUGGather *)sGather = Original("EEUGGather::vftable");
        sPhysics->mRandom = URandom(t.Random(1, 100000));
        sClass->mFamily = t.OneIn(3) ? 17 : 3;
        sUpgrade->mAttack = t.OneIn(2) ? 0.0f : 5.0f;
        sUpgrade->mSpeed = t.OneIn(6) ? 0.0f : 1.5f;
        sBuilding->mField_194 = t.Random(0, 3);
        sAction->mState = sStates[t.Random(0, 3)];
        unit->mAction = t.OneIn(8) ? NULL : (EEUnitAction *)sAction;
        unit->mCurrentGoal = sGather;
        unit->mPlayer = sPlayers[t.Random(0, kPlayers - 1)];
        EEPlayer *player = t.OneIn(8) ? NULL : (EEPlayer *)sPlayers[t.Random(0, kPlayers - 1)];
        S32 x = t.Random(-3, 40);
        S32 y = t.Random(-3, 40);
        bool isForced = t.OneIn(3);
        t.Put((unit->*makeWay)(player, sBuilding, x, y, isForced));
        t.Put(sPhysics->mRandom.GetSeed());
    }
}

static bool __fastcall IsInRange(EEComplexUnit *unit, void *, EEUnit *)
{
    sTest->Put("in range");
    PutOther(unit);
    return sTest->OneIn(2);
}

static bool IsWallBetween(EEComplexUnit *unit, EEUnit *, S32 *, S32 *, S32 *)
{
    sTest->Put("wall");
    PutOther(unit);
    return sTest->OneIn(2);
}

DIFFTEST(ComplexUnitAttacker, "EEComplexUnit::FUN_005f1214")
{
    EEComplexUnit *(EEComplexUnit::*attacker)();
    static Made<EEUGAttackUnit> sAttack;
    static Made<EEUGAttackGround> sGround;
    static Made<EEUGLocation> sLocation;
    t.Function(attacker);
    sTest = &t;
    Replace(t, "EEComplexUnit::FUN_005f0ce8", IsInRange);
    Replace(t, "FUN_00637f5a", IsWallBetween);
    while (t.Case(20000)) {
        MakeWorld(t);
        MakeOthers();
        EEComplexUnit *unit = MakeUnit(t);
        EEUnitGoal *goals[] = { NULL, sAttack, sGround, sLocation };
        *(void **)(EEUGAttackUnit *)sAttack = Original("EEUGAttackUnit::vftable");
        *(void **)(EEUGAttackGround *)sGround = Original("EEUGAttackGround::vftable");
        *(void **)(EEUGLocation *)sLocation = Original("EEUGLocation::vftable");
        sAttack->mTargetUnit = t.OneIn(4) ? (EEUnit *)(EEComplexUnit *)sOthers[1] : unit;
        sGround->mLocation = GE3DPoint(t.Random(0, 80) * 0.1f, t.Random(0, 80) * 0.1f, 3.0f);
        unit->mModel.mLocation.SetPosition(GE3DPoint(t.Random(0, 80) * 0.1f, t.Random(0, 80) * 0.1f, 1.0f));
        sClass->mShootsHigh = t.OneIn(4);
        sUpgrade->mField_219 = t.OneIn(4);
        sUpgrade->mAreaEffect = t.Random(0, 60) * 0.1f;
        sOthers[0]->mCurrentGoal = goals[t.Random(0, 3)];
        unit->mUnknown1dc = t.OneIn(8) ? NULL : (EEComplexUnit *)sOthers[0];
        PutOther((unit->*attacker)());
        PutOther(unit->mUnknown1dc);
        PutReferences();
    }
}

static void __fastcall NotePlace(EEComplexUnit *, void *, const GETransformation &location, bool isInWorld)
{
    sTest->Put(&location, sizeof(location));
    sTest->Put(isInWorld);
}

DIFFTEST(ComplexUnitTurnsToMiddle, "EEComplexUnit::FUN_005f0ade")
{
    void (EEComplexUnit::*turn)(S32, S32, S32);
    t.Function(turn);
    sTest = &t;
    Replace(t, "EEComplexUnit::FUN_005f043b", NotePlace);
    while (t.Case(20000)) {
        MakeWorld(t);
        EEComplexUnit *unit = MakeUnit(t);
        unit->mModel.mLocation.SetPosition(
            GE3DPoint(t.Random(0, 9000) * 0.001f, t.Random(0, 9000) * 0.001f, t.Random(0, 100) * 0.01f));
        S32 x = t.Random(-2, 12);
        S32 y = t.Random(-2, 12);
        (unit->*turn)(x, y, t.Random(0, 7));
    }
}

static bool __fastcall HasCalamity(EEUnitClass *, void *, U32 flag)
{
    sTest->Put(flag);
    return sTest->OneIn(2);
}

DIFFTEST(ComplexUnitTakesCalamities, "EEComplexUnit::FUN_005e9131")
{
    bool (EEComplexUnit::*take)(EEComplexUnit *, U32 *);
    t.Function(take);
    sTest = &t;
    Replace(t, "EEUnitClass::FUN_0061e45d", HasCalamity);
    while (t.Case(10000)) {
        MakeWorld(t);
        MakeOthers();
        EEComplexUnit *unit = MakeUnit(t);
        unit->mUnknown250 = t.Random(0, 63);
        sOthers[0]->mUnknown250 = t.OneIn(5) ? 0 : t.Random(0, 63);
        U32 flags = 77;
        t.Put((unit->*take)(sOthers[0], &flags));
        t.Put(flags);
    }
}

static bool __fastcall MayEnter(EEUnitClass *, void *, EEUnit *, EEUnit *unit)
{
    sTest->Put("may enter");
    PutOther(unit);
    return !sTest->OneIn(4);
}

static bool __fastcall IsInSet(EEUnitSet *, void *, S32 object)
{
    sTest->Put(object);
    return sTest->OneIn(2);
}

static bool FindFreePlace(const GE3DPoint &from, EEUnit *unit, EEUnitClass *unitClass, S32 x, S32 y, S32 size,
                          S32 distance, bool a, bool b, bool isNearest, bool overWater, GETransformation &location,
                          EEUnit *other)
{
    sTest->Put("place");
    sTest->Put(from.GetX());
    sTest->Put(from.GetY());
    sTest->Put(from.GetZ());
    PutOther(unit);
    PutOther(other);
    sTest->Put(unitClass != NULL);
    sTest->Put(x);
    sTest->Put(y);
    sTest->Put(size);
    sTest->Put(distance);
    sTest->Put(a);
    sTest->Put(b);
    sTest->Put(isNearest);
    sTest->Put(overWater);
    location.SetPosition(GE3DPoint(1.0f, 2.0f, (float)sTest->Random(0, 5)));
    return !sTest->OneIn(4);
}

static EEComplexUnit *__fastcall NoteGetsOut(EEComplexUnit *, void *, U32 index, const GETransformation &location)
{
    sTest->Put("out");
    sTest->Put(index);
    sTest->Put(&location, sizeof(location));
    return NULL;
}

static void __fastcall NoteGone(EEComplexUnit *, void *, EEComplexUnit *unit)
{
    sTest->Put("gone");
    PutOther(unit);
}

DIFFTEST(ComplexUnitOneGetsOut, "EEComplexUnit::FUN_005eeeb8")
{
    bool (EEComplexUnit::*getOut)(EEComplexUnit *);
    static const char *sKinds[] = { "EEUCBuilding::vftable", "EEUCFortress::vftable", "EEUCLandTransport::vftable",
                                    "EEUCNavalTransport::vftable" };
    static U32 sSet[16];
    static const S32 sTypes[] = { 0, kClassFortress, kClassLandTransport, kClassNavalTransport };
    t.Function(getOut);
    sTest = &t;
    Replace(t, "EEUCFortress::FUN_00601e40", MayEnter);
    Replace(t, "EEUCHelicopterTransport::FUN_00601e40", MayEnter);
    Replace(t, "EEUnitSet::FUN_0052bfa4", IsInSet);
    Replace(t, "FUN_0062e201", FindFreePlace);
    Replace(t, "EEComplexUnit::FUN_005eed30", NoteGetsOut);
    Replace(t, "EEComplexUnit::FUN_005ee9e3", NoteGone);
    DAT_00917570.mSets.resize(100, (EEUnitSet *)sSet);
    while (t.Case(20000)) {
        S32 i;
        MakeWorld(t);
        MakeOthers();
        EEComplexUnit *unit = MakeUnit(t);
        S32 kind = t.Random(0, 3);
        *(void **)(EEUnitClass *)sClass = Original(sKinds[kind]);
        // now and then a transport's type without its class
        sClass->mClassType = t.OneIn(8) ? kClassFortress : sTypes[kind];
        sClass->mIndex = t.Random(0, 9);
        sClass->mField_194 = t.Random(0, 3);
        sClass->mField_3a8 = t.Random(0, 50) * 0.1f;
        sClass->mTerrain = (unsigned char)t.Random(0, 7);
        sUpgrade->mRange = t.Random(0, 50) * 0.1f;
        unit->mTileX = t.Random(0, 8);
        unit->mTileY = t.Random(0, 8);
        for (i = t.Random(0, 3); i > 0; i--)
            unit->mUnknown6c.push_back(sOthers[t.Random(0, 3)]);
        for (i = 0; i < 4; i++)
            sOthers[i]->mHitPoints = t.Random(-1, 3);
        t.Put((unit->*getOut)(sOthers[t.Random(0, 3)]));
    }
}

static bool __fastcall YesOrNo(void *, void *, EEComplexUnit *) { return sTest->OneIn(2); }

static Made<EEAIPathSector> sSectors[2];

static EEAIPathSector *__fastcall SectorOfUnit(EEAIContinentManager *, void *, EEUnit *)
{
    return sTest->OneIn(6) ? NULL : (EEAIPathSector *)sSectors[0];
}

static EEAIPathSector *__fastcall SectorOfTile(EEAIContinentManager *, void *, const U2DPoint<S32> &tile)
{
    sTest->Put(tile.GetX());
    sTest->Put(tile.GetY());
    return sTest->OneIn(6) ? NULL : (EEAIPathSector *)sSectors[1];
}

DIFFTEST(ComplexUnitNearlyThere, "EEComplexUnit::FUN_005f0844")
{
    bool (EEComplexUnit::*isNearly)();
    static Made<EEUGLocation> sLocation;
    static Made<EEUGAttackGround> sGround;
    t.Function(isNearly);
    sTest = &t;
    Replace(t, "EEPathManager::FUN_004a151c", YesOrNo);
    Replace(t, "EEPathManager::FUN_004a14ce", YesOrNo);
    Replace(t, "EEAIContinentManager::FUN_004612ce", SectorOfUnit);
    Replace(t, "EEAIContinentManager::FUN_00425fd4", SectorOfTile);
    while (t.Case(40000)) {
        S32 i;
        MakeWorld(t);
        EEComplexUnit *unit = MakeUnit(t);
        *(void **)(EEUGLocation *)sLocation = Original("EEUGLocation::vftable");
        *(void **)(EEUGAttackGround *)sGround = Original("EEUGAttackGround::vftable");
        sLocation->mIsAutoWaypoint = !t.OneIn(6);
        EEUnitGoal *goals[] = { NULL, sGround, sLocation };
        unit->mCurrentGoal = goals[t.OneIn(5) ? t.Random(0, 1) : 2];
        for (i = t.Random(0, 3); i > 0; i--)
            unit->mGoalQueues[0].mGoals.push_back(sLocation);
        DAT_00917d00.mUnknownc8 = t.Random(1, 4);
        for (i = t.Random(0, 9); i > 0; i--) {
            EEWaypoint waypoint;
            waypoint.mLocation = GE3DPoint(t.Random(-20, 90) * 0.1f, t.Random(-20, 90) * 0.1f, 0.0f);
            unit->mWaypoints.push_back(waypoint);
        }
        sClass->mTerrain = (unsigned char)t.Random(0, 7);
        unit->mUnknown2dc = t.Random(0, 2) * t.Random(1, 300);
        for (i = 0; i < 2; i++)
            sSectors[i]->mPlace.SetXY(t.Random(0, 2), t.Random(0, 2));
        t.Put((unit->*isNearly)());
    }
}

static RTSUnit *__fastcall UnitOfId(RTSWorld *, void *, U32 id)
{
    static Made<EEUnit> sSimple;
    sTest->Put(id);
    if (id == 5) {
        *(void **)(EEUnit *)sSimple = Original("EEUnit::vftable");
        ((U32 *)(EEUnit *)sSimple)[1] = 1000;
        sSimple->mUnitID = 5;
        return (EEUnit *)sSimple;
    }
    return id >= 1 && id <= 4 ? (RTSUnit *)(EEComplexUnit *)sOthers[id - 1] : NULL;
}

static S32 __fastcall LoadedUnit(EEUnit *, void *, U32, U32) { return sTest->OneIn(20) ? 3 : 0; }
static bool __fastcall WasGone(EEPlayer *, void *, U32 id)
{
    sTest->Put(id);
    return sTest->OneIn(3);
}

static EEPPatrolGroup *__fastcall PatrolOf(EEPlayer *, void *, U32 id)
{
    static U32 sPatrol[32];
    sTest->Put(id);
    sPatrol[0] = (U32)Original("EEPPatrolGroup::vftable");
    return sTest->OneIn(3) ? NULL : (EEPPatrolGroup *)sPatrol;
}

static Made<EETechTreeNode> sNode;
static EETechTreeNode *__fastcall NodeOf(EETechTree *, void *, S32 technology)
{
    sTest->Put(technology);
    sNode->mData = sTechnology;
    return sTest->OneIn(3) ? NULL : (EETechTreeNode *)sNode;
}

static EETechTreeNode *__fastcall OwnNode(EEUnit *, void *)
{
    sNode->mData = sTechnology;
    return sTest->OneIn(3) ? NULL : (EETechTreeNode *)sNode;
}

static S32 __fastcall LoadedGoal(EEUnitGoal *goal, void *, U32, U32)
{
    sTest->Put("goal");
    sTest->Put(goal->mUnknown14);
    return sTest->OneIn(6) ? 3 : 0;
}

static void __fastcall NoteEmptied(EEGoalQueueContainer *, void *) { sTest->Put("emptied"); }
static void __fastcall NoteTarget(EEComplexUnit *, void *, EEUnit *unit)
{
    sTest->Put("target");
    PutOther(unit);
}
static void __fastcall NotePlayer(EEPlayer *, void *, EEUnit *) { sTest->Put("player"); }
static void __fastcall NoteTechnology(EEPlayer *, void *, EEComplexUnit *, bool isNew)
{
    sTest->Put("technology");
    sTest->Put(isNew);
}
static void __fastcall NoteMedia(EEDataPreLoading *, void *, U32 player, U32 technology)
{
    sTest->Put("media");
    sTest->Put(player);
    sTest->Put(technology);
}

// an id as the loader leaves it: of a unit, of none, or of one that's gone
static EEComplexUnit *SomeId(Test &t) { return (EEComplexUnit *)(t.OneIn(3) ? -1 : t.Random(0, 6)); }

const S32 kNone = 100000;                           // no technology
const S32 kImprovement = 200000 + 1;             // a unit's, not a technology

DIFFTEST(ComplexUnitAfterLoading, "EEComplexUnit::FUN_00628e89")
{
    S32 (EEComplexUnit::*finish)(U32, U32);
    static Made<EEGraphicObject> sGraphic;
    static Made<EEUGLocation> sLocation;
    static Made<EEUGAttackUnit> sAttack;
    static Made<EEUGBuildRepair> sBuild;
    static U32 sTurret[8];
    EEUnitClass **classes;                      // this side's
    void *locationTable = Original("EEUGLocation::vftable");
    void *attackTable = Original("EEUGAttackUnit::vftable");
    void *buildTable = Original("EEUGBuildRepair::vftable");

    t.Function(finish);
    t.Find("EEUnitClass::DAT_009418a0", classes);
    sTest = &t;
    Replace(t, "RTSWorld::FUN_0053b889", UnitOfId);
    Replace(t, "EEUnit::FUN_00628e89", LoadedUnit);
    Replace(t, "EEPlayer::FUN_0055c5bb", WasGone);
    Replace(t, "EEPlayer::FUN_00556dcf", PatrolOf);
    Replace(t, "EETechTree::FUN_004019a1", NodeOf);
    Replace(t, "EEUnit::FUN_0040dce7", OwnNode);
    Replace((U32)Original("EEUnitGoal::FUN_0060b3ee"), LoadedGoal);
    Replace((U32)Original("EEUGAttackUnit::FUN_0060b3ee"), LoadedGoal);
    Replace((U32)Original("EEUGBuildRepair::FUN_0060b3ee"), LoadedGoal);
    Replace(t, "EEGoalQueueContainer::FUN_005f5ac9", NoteEmptied);
    Replace(t, "EEComplexUnit::FUN_005efcf0", NoteState);
    Replace(t, "EEComplexUnit::FUN_005f007a", NoteTarget);
    Replace(t, "EEPlayer::FUN_0055495e", NotePlayer);
    Replace(t, "EEPlayer::FUN_00554e1c", NotePlayer);
    Replace(t, "EEPlayer::FUN_0055542d", NoteTechnology);
    Replace(t, "EEDataPreLoading::FUN_004ceea3", NoteMedia);
    while (t.Case(40000)) {
        S32 i;
        MakeWorld(t);
        MakeOthers();
        EEComplexUnit *unit = MakeUnit(t);
        EEUnitGoal *goals[] = { sLocation, sAttack, sBuild };
        sSlot54 = t.OneIn(2);
        *(void **)(EEUGLocation *)sLocation = locationTable;
        *(void **)(EEUGAttackUnit *)sAttack = attackTable;
        *(void **)(EEUGBuildRepair *)sBuild = buildTable;
        sLocation->mKind = kGoalLocation;
        sAttack->mKind = kGoalAttackUnit;
        sBuild->mKind = kGoalBuildRepair;
        for (i = 0; i < 3; i++)
            goals[i]->mUnknown14 = i;
        sAttack->mAttackingUnit = NULL;
        sBuild->mTargetTechTreeID = t.Random(1, 40);
        sTechnology->mObject = t.Random(-1, 3);
        classes[1] = sClass;
        sNode->mUnknown1d = true;
        sGraphic.Clear();
        sGraphic->mLastFrames[0] = t.Random(0, 9);
        sGraphic->mTurrets.resize(t.Random(0, 3), (Turret_004d3cca *)sTurret);
        sUpgrade->mGraphic = sGraphic;
        sClass->mField_1b0 = t.Random(0, 1);
        unit->mPlayer = sPlayers[1];
        unit->mAnimation = 0;
        unit->mUnitID = 9;
        unit->mHitPoints = t.Random(0, 2);
        unit->mUnknown340 = t.OneIn(2);
        unit->mAction = t.OneIn(3) ? NULL : (EEUnitAction *)sAction;
        if (t.OneIn(8))
            unit->mClass = NULL;
        for (i = t.Random(0, 3); i > 0; i--)
            unit->mCitizenBuildQueue.push_back((EEComplexUnit *)t.Random(1, 4));
        for (i = t.Random(0, 3); i > 0; i--)
            unit->mUnknown6c.push_back((EEComplexUnit *)t.Random(1, 4));
        for (i = t.Random(0, 3); i > 0; i--)
            unit->mUnknownb4.push_back(SomeId(t));
        for (i = t.Random(0, 3); i > 0; i--)
            unit->mBuildingQueue.push_back(t.OneIn(4) ? kImprovement : t.Random(1, 40));
        for (i = t.Random(0, 4); i > 0; i--)
            unit->mGoalQueues[0].mGoals.push_back(goals[t.Random(0, 2)]);
        if (t.OneIn(2))
            sOthers[t.Random(0, 3)]->mUnknown6c.push_back(unit);
        unit->mUnknown25c = t.OneIn(3) ? kNone : t.Random(1, 40);
        unit->mUnknown27c = 5;
        unit->mUnknown1c4 = (EEPPatrolGroup *)SomeId(t);
        unit->mUnknown1cc = SomeId(t);
        unit->mUnknown1d0 = SomeId(t);
        unit->mUnknown1d4 = SomeId(t);
        unit->mUnknown1d8 = SomeId(t);
        unit->mUnknown1dc = SomeId(t);
        unit->mUnknown1e0 = SomeId(t);
        unit->mUnknown1e4 = SomeId(t);
        unit->mUnknown1f8 = SomeId(t);
        unit->mUnknown1fc = SomeId(t);
        unit->mUnknown2f4 = t.Random(0, 3);
        unit->mUnknown204 = new float[4];
        for (i = 0; i < 4; i++)
            unit->mUnknown204[i] = i + 0.5f;
        t.Put((unit->*finish)(t.OneIn(8), t.OneIn(2) ? 231 : 223));
        t.Put((U32)unit->mCitizenBuildQueue.size());
        t.Put((U32)unit->mUnknown6c.size());
        for (i = 0; i < (S32)unit->mUnknown6c.size(); i++)
            PutOther(unit->mUnknown6c[i]);
        t.Put((U32)unit->mUnknownb4.size());
        for (i = 0; i < (S32)unit->mUnknownb4.size(); i++)
            PutOther(unit->mUnknownb4[i]);
        t.Put((U32)unit->mBuildingQueue.size());
        t.Put(unit->mUnknown25c);
        t.Put(unit->mUnknown27c);
        t.Put(unit->mUnknown1c4 != NULL);
        PutOther(unit->mUnknown1cc);
        PutOther(unit->mUnknown1d0);
        PutOther(unit->mUnknown1d4);
        PutOther(unit->mUnknown1d8);
        PutOther(unit->mUnknown1dc);
        PutOther(unit->mUnknown1e0);
        PutOther(unit->mUnknown1e4);
        PutOther(unit->mUnknown1fc);
        t.Put(sNode->mUnknown1d);
        t.Put(sAttack->mAttackingUnit == unit);
        if (unit->mUnknown204 != NULL && unit->mClass != NULL)
            t.Put(unit->mUnknown204, sGraphic->mTurrets.size() * 4);
        PutReferences();
    }
}

// what loads a part of a unit, for the loader itself: each reads from the file, too
static float sTurretAngles[0x100];

static S32 __fastcall LoadUnitPart(EEUnit *, void *, U32 major, U32 minor, FSFile &file)
{
    sTest->Put(major);
    sTest->Put(minor);
    return ((ScriptedFile &)file).Part(100);
}
static S32 __fastcall LoadQueue(EEGoalQueueContainer *queue, void *, U32 major, U32 minor, FSFile &file)
{
    sTest->Put(major);
    sTest->Put(minor);
    queue->mUnknown20++;                // which of them it was
    return ((ScriptedFile &)file).Part(101);
}
static void __fastcall MakeTurrets(EEComplexUnit *unit, void *, U32 count)
{
    sTest->Put(count);
    unit->mUnknown204 = sTurretAngles;
}
static EEUnitAction *__fastcall ActionOf(EEUnitClass *, void *, U32 state)
{
    sTest->Put(state);
    return state % 3 != 1 ? (EEUnitAction *)sAction : NULL;
}
static bool sIsScenario;
static bool IsScenario() { return sIsScenario; }

DIFFTEST(ComplexUnitLoads, "EEComplexUnit::FUN_00628d9e")
{
    // the oldest and the newest of each way to read it
    static const U32 kVersions[] = { 0, 27, 28, 200, 201, 204, 205, 210, 211, 212, 213, 214, 215, 218, 219, 220, 222, 223,
                                     224, 225, 226, 227, 228, 229, 230, 231, 232, 300 };
    S32 (EEComplexUnit::*load)(U32, U32, FSFile &);
    EEUnitClass **classes;
    std::vector<std::pair<U32, U2DPoint<S32> > > &destinations = DAT_00917d00.mUnknownac;
    S32 i;

    t.Function(load);
    t.Find("EEUnitClass::DAT_009418a0", classes);
    sTest = &t;
    Replace(t, "EEUnit::FUN_00628d9e", LoadUnitPart);
    Replace(t, "EEGoalQueueContainer::FUN_005f5bad", LoadQueue);
    Replace(t, "EEComplexUnit::FUN_005ea12d", MakeTurrets);
    Replace(t, "EEUnitClass::FUN_00622017", ActionOf);
    Replace(t, "EEComplexUnit::FUN_005efcf0", NoteState);
    Replace(t, "FUN_0053db96", IsScenario);
    for (i = 0; i < (S32)kUnitClassCount; i++)
        classes[i] = (EEUnitClass *)(1000 + i);
    while (t.Case(1500)) {
        MakeWorld(t);
        EEComplexUnit *unit = MakeUnit(t);
        // most come to the end
        U32 reads = t.OneIn(3) ? t.Random(0, 230) : 2000;
        ScriptedFile file(t, reads, t.OneIn(3) ? t.Random(0, 230) : 0);

        file.SetLastNone(40);
        sIsScenario = t.OneIn(2);
        sClass->mField_e8 = 2.5f;
        if (t.OneIn(4))
            unit->mClass = NULL;
        unit->mUnitID = 9;
        unit->mGoalQueues.resize(3, EEGoalQueueContainer(unit));
        unit->mUnknowncc.resize(8, 0);
        memset(sTurretAngles, 0, sizeof(sTurretAngles));
        destinations.clear();
        for (i = t.Random(0, 1); i > 0; i--) {              // it empties them first
            unit->mBuildingQueue.push_back(7);
            unit->mCitizenBuildQueue.push_back(NULL);
            unit->mUnknown6c.push_back(NULL);
            unit->mWaypoints.push_back(EEWaypoint());
        }
        t.Put((unit->*load)(t.OneIn(8), t.OneIn(4) ? t.Random(195, 235)
                                                   : kVersions[t.Random(0, sizeof(kVersions) / sizeof(kVersions[0]) - 1)],
                            file));
        t.Put(file.GetCount());
        t.Put((U32)unit->mBuildingQueue.size());
        for (i = 0; i < (S32)unit->mBuildingQueue.size(); i++)
            t.Put(unit->mBuildingQueue[i]);
        t.Put((U32)unit->mCitizenBuildQueue.size());
        for (i = 0; i < (S32)unit->mCitizenBuildQueue.size(); i++)
            t.Put((U32)unit->mCitizenBuildQueue[i]);
        t.Put((U32)unit->mUnknown6c.size());
        for (i = 0; i < (S32)unit->mUnknown6c.size(); i++)
            t.Put((U32)unit->mUnknown6c[i]);
        t.Put((U32)unit->mWaypoints.size());
        for (i = 0; i < (S32)unit->mWaypoints.size(); i++)
            t.Put(&unit->mWaypoints[i], sizeof(EEWaypoint));
        t.Put((U32)unit->mUnknownb4.size());
        for (i = 0; i < (S32)unit->mUnknownb4.size(); i++)
            t.Put((U32)unit->mUnknownb4[i]);
        for (i = 0; i < 3; i++)
            t.Put(unit->mGoalQueues[i].mUnknown20);
        for (i = 0; i < 8; i++)
            t.Put(unit->mUnknowncc[i]);
        t.Put((U32)destinations.size());
        for (i = 0; i < (S32)destinations.size(); i++)
            t.Put(&destinations[i], sizeof(destinations[i]));
        t.Put(sTurretAngles, sizeof(sTurretAngles));
        t.Put(&unit->mUnknowndc, sizeof(unit->mUnknowndc));
        t.Put(&unit->mProjectileStart, (char *)&unit->mModel - (char *)&unit->mProjectileStart);
        t.Put(&unit->mModel.GetLocation(), sizeof(GETransformation));
        t.Put(unit->mModel.GetFrame());
        t.Put(unit->mModel.GetScale());
        t.Put(&unit->mAngularVelocity, sizeof(unit->mAngularVelocity));
        t.Put(&unit->mUnknown188, sizeof(unit->mUnknown188));
        t.Put(&unit->mCollisionTile, sizeof(unit->mCollisionTile));
        t.Put(&unit->mUnknown1ac, sizeof(unit->mUnknown1ac));
        t.Put(&unit->mUnknown1c0, (char *)&unit->mUnknown204 - (char *)&unit->mUnknown1c0);
        t.Put(&unit->mBehavior, (char *)(unit + 1) - (char *)&unit->mBehavior);
    }
}
