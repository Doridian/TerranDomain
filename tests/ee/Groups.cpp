// Groups of units that are made up here: a unit is its class, its place and its
// player. What the game's own code says about the map's areas, and what a unit does
// with its way, is replaced in the game's image, which both sides call.
#include "TableFile.h"

#define private public
#include "../../src/ee/EEAIContinentManager.h"
#include "../../src/ee/EEActiveGroup.h"
#include "../../src/ee/EEAIPathSubSector.h"
#include "../../src/ee/EEAutoPathRequest.h"
#include "../../src/ee/EEComplexUnit.h"
#include "../../src/ee/EEFormation.h"
#include "../../src/ee/EEGroupPathRequest.h"
#include "../../src/ee/EEPlayer.h"
#include "../../src/ee/EESavedGroup.h"
#include "../../src/ee/EESelectedGroup.h"
#include "../../src/ee/EEUnitClass.h"
#include "../../src/ee/EEUnitClassUpgrade.h"
#include "../../src/ee/EEUnitGoal.h"
#include "../../src/ee/EEWorld.h"
#include "../../src/ee/EEWorldTable.h"

extern "C" __declspec(dllimport) int __stdcall VirtualProtect(void *address, U32 size, U32 protection, U32 *old);

const S32 kSize = 16;               // tiles, both ways
const S32 kThings = 14;
const U32 kReadWriteExecute = 0x40;

template <class T>
class Made {
public:
    T *operator->() { return (T *)mBytes; }
    operator T *() { return (T *)mBytes; }
    void Clear() { memset(mBytes, 0, sizeof(mBytes)); }

private:
    U32 mBytes[(sizeof(T) + 3) / 4];
};

static Made<EEComplexUnit> sThings[kThings];
static Made<EEUnitClass> sClasses[kThings];
static Made<EEPlayer> sPlayers[2];
static unsigned short sAreaOf[kSize][kSize];
static Made<EEAIPathArea> sAreas[5];
static Made<EEAIPathSubSector> sSubSectors[kSize][kSize];
static Test *sTest;

// --- instead of the game's

static void Replace(U32 function, void *with)
{
    unsigned char *code = (unsigned char *)function;
    U32 old;
    VirtualProtect(code, 5, kReadWriteExecute, &old);
    code[0] = 0xe9;                 // jmp
    *(U32 *)(code + 1) = (U32)with - (function + 5);
}

static unsigned short __fastcall AreaOfUnit(void *, int, EEUnit *unit)
{
    return sAreaOf[unit->mTileX % kSize][unit->mTileY % kSize];
}

static EEAIPathArea *__fastcall AreaOfTile(void *, int, const U2DPoint<S32> &tile)
{
    unsigned short area = sAreaOf[(U32)tile.GetX() % kSize][(U32)tile.GetY() % kSize];
    return area != 0 ? (EEAIPathArea *)sAreas[area] : NULL;
}

static EEAIPathSubSector *__fastcall SubSectorOfTile(void *, int, U32 x, U32 y)
{
    return sSubSectors[x % kSize][y % kSize];
}

static void __fastcall GoTheWay(EEComplexUnit *unit, int, const std::vector<GE3DPoint> &way)
{
    sTest->Put(unit->mUnitID);
    sTest->Put((U32)way.size());
    for (U32 i = 0; i < way.size(); i++) {
        sTest->Put(way[i].GetX());
        sTest->Put(way[i].GetY());
        sTest->Put(way[i].GetZ());
    }
}

// --- a class's virtual functions

static bool __fastcall Flies(EEUnitClass *unitClass)
{
    return unitClass->mUnknown4dc & 1;
}

static void __fastcall CanEnter(EEUnitClass *unitClass, int, EEUnit *, Passable_0061e60c &passable)
{
    passable.Clear();
    for (U32 i = 0; i < kPassableCount; i++)
        passable.mIsPassable[i] = (unitClass->mIndex >> i % 2 & 1) != 0;
}

static void MakeThings(Test &t)
{
    static void *sTable[64];
    S32 i;
    S32 j;

    sTest = &t;
    sTable[0x54 / 4] = (void *)Flies;
    sTable[0x28 / 4] = (void *)CanEnter;
    void (*function)();                     // written, so this side's
    t.Find("EEAIContinentManager::FUN_0041e111", function);
    Replace((U32)function, (void *)AreaOfUnit);
    t.Find("EEAIContinentManager::FUN_00425f16", function);
    Replace((U32)function, (void *)AreaOfTile);
    t.Find("EEAIContinentManager::FUN_0042c52f", function);
    Replace((U32)function, (void *)SubSectorOfTile);
    void (*goTheWay)();
    t.Find("EEComplexUnit::FUN_005edf6b", goTheWay);
    Replace((U32)goTheWay, (void *)GoTheWay);
    DAT_00917bc8.mWidth = kSize - 2;
    DAT_00917bc8.mHeight = kSize - 3;
    for (i = 0; i < 5; i++)
        sAreas[i]->mID = i;
    for (i = 0; i < kSize; i++)
        for (j = 0; j < kSize; j++) {
            sAreaOf[i][j] = (unsigned short)(t.OneIn(3) ? t.Random(0, 4) : 1);
            sSubSectors[i][j]->mCenter.SetXY(t.Random(0, kSize - 1), t.Random(0, kSize - 1));
        }
    for (i = 0; i < 2; i++) {
        sPlayers[i].Clear();
        sPlayers[i]->mPlayerNumber = i;
        EEWorld::DAT_00918300.mPlayers[i] = sPlayers[i];
    }
    EEWorld::DAT_00918300.mPlayerCount = 2;
    EEWorld::DAT_00918300.mOwnPlayer = 1;
    for (i = 0; i < kThings; i++) {
        sClasses[i].Clear();
        *(void ***)(EEUnitClass *)sClasses[i] = sTable;
        sClasses[i]->mIndex = t.Random(0, 3);
        sClasses[i]->mUnknown4dc = t.OneIn(4) ? 1 : t.Random(0, 7) * 2;
        sClasses[i]->mTerrain = t.OneIn(4) ? 1 : 2;
        sClasses[i]->mOuterCollisionSphere = t.RandomFloat(0.25f, 2.0f);
        sThings[i].Clear();
        EEComplexUnit *thing = sThings[i];
        *(U32 *)thing = 0x00831494;     // the game's vtable, for its RTTI
        thing->mReferenceCount = 1000;
        thing->mClass = sClasses[i];
        thing->mPlayer = sPlayers[0];
        thing->mHitPoints = t.OneIn(6) ? 0 : 5;
        thing->mIsValid = !t.OneIn(6);
        thing->mUnknown33b = t.OneIn(8);
        thing->mTile = t.OneIn(8) ? NULL : (RTSTile *)thing;
        thing->mTileX = t.Random(0, kSize - 1);
        thing->mTileY = t.Random(0, kSize - 1);
        thing->mUnitID = i * kUnitHashSize;
        thing->mNext = i + 1 < kThings ? (EEComplexUnit *)sThings[i + 1] : NULL;
    }
    sPlayers[0]->mHash[0].mFirst = sThings[0];
    sPlayers[0]->mHash[0].mCount = kThings;
}

static S32 IndexOf(EEComplexUnit *unit)
{
    for (S32 i = 0; i < kThings; i++)
        if (unit == sThings[i])
            return i;
    return -1;
}

static void PutUnits(Test &t, const std::vector<EEComplexUnit *> &units)
{
    t.Put((U32)units.size());
    for (U32 i = 0; i < units.size(); i++)
        t.Put(IndexOf(units[i]));
}

static void PutGroup(Test &t, EEGroup *group)
{
    PutUnits(t, group->mUnits);
    t.Put(group->mUnknown38);
    t.Put((U32)group->mCounts.size());
    for (std::map<U32, U32>::iterator count = group->mCounts.begin(); count != group->mCounts.end(); ++count) {
        t.Put(count->first);
        t.Put(count->second);
    }
}

// made by its own side's constructor, as it has virtual functions
class SavedGroup {
public:
    SavedGroup(Test &t)
    {
        void (EESavedGroup::*construct)(EEPlayer *, U32);
        t.Find("EESavedGroup::EESavedGroup", construct);
        (((EESavedGroup *)mBytes)->*construct)(sPlayers[0], 3);
    }
    void Add(Test &t, S32 count)
    {
        for (S32 i = 0; i < count; i++)
            if (t.Random(0, 3) != 0)
                (*this)->FUN_005f62fd(sThings[i]);
    }
    void Destroy(Test &t)
    {
        void (EESavedGroup::*destroy)();
        t.Find("EESavedGroup::~EESavedGroup", destroy);
        (((EESavedGroup *)mBytes)->*destroy)();
    }
    EESavedGroup *operator->() { return (EESavedGroup *)mBytes; }

private:
    U32 mBytes[sizeof(EESavedGroup) / 4];
};

DIFFTEST(GroupRemove, "EEGroup::FUN_005f6ec9")
{
    void (EEGroup::*remove)(S32);
    t.Function(remove);
    while (t.Case(3000)) {
        MakeThings(t);
        SavedGroup group(t);
        group.Add(t, t.Random(1, kThings));
        for (S32 times = t.Random(1, 3); times > 0 && group->mUnits.size() > 0; times--)
            (group.operator->()->*remove)(t.Random(0, group->mUnits.size() - 1));
        PutGroup(t, group.operator->());
        group.Destroy(t);
    }
}

DIFFTEST(SavedGroupCheck, "EESavedGroup::FUN_005f912f")
{
    while (t.Case(3000)) {
        MakeThings(t);
        SavedGroup group(t);
        group.Add(t, t.Random(0, kThings));
        for (U32 i = 0; i < kThings; i++) {
            if (t.OneIn(5))
                sThings[i]->mHitPoints = -t.Random(0, 1);
            if (t.OneIn(5))
                sThings[i]->mPlayer = sPlayers[1];
        }
        group->FUN_005f912f();
        PutGroup(t, group.operator->());
        group.Destroy(t);
    }
}

DIFFTEST(GroupDivide, "EEGroup::FUN_005f70a3")
{
    void (*divide)(std::vector<EEComplexUnit *> &, std::vector<EEGroupPart *> &, S32, bool);
    t.Function(divide);
    while (t.Case(5000)) {
        std::vector<EEComplexUnit *> units;
        std::vector<EEGroupPart *> parts;
        U32 i;
        MakeThings(t);
        for (i = 0; i < kThings; i++)
            if (!t.OneIn(5))
                units.push_back(sThings[i]);
        if (t.OneIn(10))
            units.clear();
        divide(units, parts, t.Random(-1, 6), RandomBool(t));
        t.Put((U32)parts.size());
        for (i = 0; i < parts.size(); i++) {
            EEGroupPart *part = parts[i];
            PutUnits(t, part->mUnits);
            t.Put((U32)part->mKind);
            t.Put((S32)part->mArea);
            t.Put(part->mPassable.mIsPassable, sizeof(part->mPassable.mIsPassable));
            t.Put(part->mTiles.GetLeft());
            t.Put(part->mTiles.GetTop());
            t.Put(part->mTiles.GetRight());
            t.Put(part->mTiles.GetBottom());
            delete part;
        }
    }
}

DIFFTEST(GroupTakesWay, "EEGroup::FUN_005f6809")
{
    void (EEGroup::*take)(EEGroupPathRequest *);
    EEFormation *(*make)(EEFormationKind);
    static Made<EEGroupPathRequest> sRequest;
    static Made<EEAutoPathRequest> sWay;
    t.Function(take);
    t.Find("EEFormation::FUN_004d7cfc", make);
    while (t.Case(3000)) {
        MakeThings(t);
        SavedGroup group(t);
        std::vector<S32> &ids = *new (&sRequest->mUnits) std::vector<S32>;
        std::vector<U2DPoint<S32> > &way = *new (&sWay->mWay) std::vector<U2DPoint<S32> >;
        S32 i;
        group.Add(t, kThings);
        for (i = 0; i < kThings; i++)
            if (!t.OneIn(6))
                ids.push_back(sThings[i]->mUnitID);
        if (t.OneIn(8))
            ids.push_back(12345);
        for (i = t.Random(0, 6); i > 0; i--)
            way.push_back(U2DPoint<S32>(t.Random(0, kSize - 1), t.Random(0, kSize - 1)));
        sRequest->mRequest = t.OneIn(10) ? NULL : (EEAutoPathRequest *)sWay;
        group->mFormation = t.OneIn(5) ? NULL : make((EEFormationKind)t.Random(0, kFormationCount - 1));
        if (group->mFormation != NULL) {
            group->mFormation->mLocation = GE3DPoint(t.RandomFloat(0.0f, 9.0f), 2.0f, 3.0f);
            group->mFormation->mOrientation.SetOrientationYPR(t.RandomFloat(0.0f, 6.0f), 0.0f, 0.0f);
        }
        (group.operator->()->*take)(sRequest);
        if (group->mFormation != NULL)
            t.Put(group->mFormation->mLocation.GetX());
        ids.~vector();
        way.~vector();
        group.Destroy(t);
    }
}

DIFFTEST(SelectedGroupArea, "EESelectedGroup::FUN_005f93f3")
{
    unsigned short (EESelectedGroup::*areaOf)();
    t.Function(areaOf);
    while (t.Case(3000)) {
        MakeThings(t);
        SavedGroup group(t);            // it only reads a group's own part
        for (S32 i = t.Random(1, kThings) - 1; i >= 0; i--)
            group->mUnits.push_back(sThings[i]);
        t.Put((U32)(((EESelectedGroup *)group.operator->())->*areaOf)());
        group->mUnits.clear();
        group.Destroy(t);
    }
}

// An active group on zeroed memory: only its own functions are called, and its
// virtual ones that count and give units, which are the saved group's too.
class ActiveGroup {
public:
    ActiveGroup(Test &t) : mGroup(t)
    {
        memset(mBytes, 0, sizeof(mBytes));
        memcpy(mBytes, mGroup.operator->(), 4);
        new (&(*this)->mUnits) std::vector<EEComplexUnit *>;
        new (&(*this)->mLocations) std::map<U32, GE3DPoint>;
    }
    void Destroy(Test &t)
    {
        (*this)->mUnits.~vector();
        (*this)->mLocations.~map();
        mGroup.Destroy(t);
    }
    EEActiveGroup *operator->() { return (EEActiveGroup *)mBytes; }

private:
    SavedGroup mGroup;
    U32 mBytes[sizeof(EEActiveGroup) / 4];
};

DIFFTEST(ActiveGroupAverages, "EEActiveGroup::FUN_005dce49")
{
    void (EEActiveGroup::*compute)();
    EEWorldTable *table;
    static Made<EEUnitClassUpgrade> sUpgrades[kThings];
    t.Function(compute);
    t.Find("DAT_00917bb0", table);
    while (t.Case(4000)) {
        MakeThings(t);
        ActiveGroup group(t);
        table->mRows.resize(60);
        table->mRows[49].field_0 = t.RandomFloat(0.5f, 2.0f);
        for (S32 i = t.Random(0, kThings); --i >= 0;) {
            EEUnitClassUpgrade *upgrade = sUpgrades[i];
            sThings[i]->mUpgrade = upgrade;
            upgrade->mSpeed = t.OneIn(5) ? 0.0f : t.RandomFloat(0.0f, 9.0f);
            upgrade->mAcceleration = t.OneIn(5) ? 0.0f : t.RandomFloat(0.0f, 9.0f);
            upgrade->mAngularAcceleration = t.OneIn(5) ? 0.0f : t.RandomFloat(0.0f, 9.0f);
            upgrade->mMaxAngularVelocity = t.OneIn(5) ? 0.0f : t.RandomFloat(0.0f, 9.0f);
            group->mUnits.push_back(sThings[i]);
        }
        (group.operator->()->*compute)();
        t.Put(&group->mSpeed, (char *)&group->mUnknownb4 - (char *)&group->mSpeed);
        group.Destroy(t);
    }
}

DIFFTEST(ActiveGroupPlaces, "EEActiveGroup::FUN_005df185")
{
    bool (EEActiveGroup::*isTaken)(const GE3DPoint &);
    t.Function(isTaken);
    while (t.Case(4000)) {
        MakeThings(t);
        ActiveGroup group(t);
        GE3DPoint location(t.RandomFloat(0.0f, 4.0f), t.RandomFloat(0.0f, 4.0f), 0.0f);
        for (S32 i = t.Random(0, 5); --i >= 0;) {
            sClasses[i]->mInnerCollisionSphere = t.RandomFloat(0.0f, 4.0f);
            group->mLocations[t.OneIn(5) ? 77 : sThings[i]->mUnitID]
                = t.OneIn(9) ? location : GE3DPoint(t.RandomFloat(0.0f, 4.0f), t.RandomFloat(0.0f, 4.0f), 0.0f);
        }
        t.Put((group.operator->()->*isTaken)(location));
        group.Destroy(t);
    }
}

DIFFTEST(KilledUnitPays, "FUN_004b7e84")
{
    static const U32 kIndices[] = { 1, 52, 698 };
    bool (*pays)(EEComplexUnit *);
    t.Function(pays);
    while (t.Case(1000)) {
        MakeThings(t);
        EEComplexUnit *unit = sThings[0];
        EEComplexUnit *other = sThings[1];
        unit->mComplexUnit = t.OneIn(5) ? NULL : other;
        other->mComplexUnit = other;
        other->mUnknown338 = !t.OneIn(5);
        other->mUnknown340 = t.OneIn(5);
        sClasses[1]->mIndex = kIndices[t.Random(0, 2)];
        sClasses[1]->mUnknown4dc = !t.OneIn(5);
        t.Put(pays(unit));
    }
}

// --- who builds which part of a wall

static void __fastcall BuildsPart(EEComplexUnit *unit, int, EEComplexUnit *part)
{
    sTest->Put(IndexOf(unit));
    sTest->Put((U32)part);              // no pointer: parts are numbers here
}

static void __fastcall GoesOn(EEComplexUnit *unit, int, U32 queue)
{
    sTest->Put(IndexOf(unit));
    sTest->Put(queue);
}

static void __fastcall GetsState(EEComplexUnit *unit, int, S32 state)
{
    sTest->Put(IndexOf(unit));
    sTest->Put(state);
}

static void __fastcall EntersState(EEUnitClass *unitClass, int, EEComplexUnit *unit)
{
    sTest->Put(IndexOf(unit));
    sTest->Put(unitClass == unit->mClass);
}

DIFFTEST(WallParts, "FUN_00629859")
{
    void (*dealOut)(EEActiveGroup *, std::vector<EEUnit *> &);
    static void *sTable[64];
    static unsigned char sGoals[2][64];         // only their kinds are read
    void (*function)();
    t.Function(dealOut);
    t.Find("EEComplexUnit::FUN_005e8b19", function);
    Replace((U32)function, (void *)BuildsPart);
    t.Find("EEComplexUnit::FUN_005eae25", function);
    Replace((U32)function, (void *)GoesOn);
    t.Find("EEComplexUnit::FUN_005efcf0", function);
    Replace((U32)function, (void *)GetsState);
    sTable[0x74 / 4] = (void *)EntersState;
    ((EEUnitGoal *)sGoals[0])->mKind = kGoalBuildRepair;
    ((EEUnitGoal *)sGoals[1])->mKind = kGoalGather;
    while (t.Case(3000)) {
        MakeThings(t);
        ActiveGroup group(t);
        std::vector<EEUnit *> parts;
        S32 i;
        for (i = 0; i < kThings; i++) {
            *(void ***)(EEUnitClass *)sClasses[i] = sTable;
            sThings[i]->mCurrentGoal = t.OneIn(3) ? NULL : (EEUnitGoal *)sGoals[t.Random(0, 1)];
        }
        for (i = t.Random(1, kThings) - 1; i >= 0; i--)
            group->mUnits.push_back(sThings[i]);
        S32 count = t.OneIn(4) ? t.Random(1, 3) : t.Random(1, 40);
        for (i = 0; i < count; i++)
            parts.push_back((EEUnit *)(100 + i));
        dealOut(group.operator->(), parts);
        group.Destroy(t);
    }
}
