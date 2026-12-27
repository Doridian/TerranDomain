// The world and its tick, on the small world of SmallWorld.h: its checksum and
// the dump of it, units that become others, and units sorted into the map's list.
#include "../difftest/Difftest.h"

#include "Replace.h"
#include "SmallWorld.h"

#define private public
#include "../../src/ee/EECalamityManager.h"
#include "../../src/ee/EEMiniMap.h"
#include "../../src/ee/EEPhysics.h"
#include "../../src/ee/EEStartingResources.h"
#include "../../src/ee/EEUIManager.h"

#include <stdio.h>

static Test *sTest;
static RTSUnitLink sLinks[kThings];

static void Note(const char *what, S32 value)
{
    sTest->Put(what);
    sTest->Put(value);
}

// --- the checksum ---------------------------------------------------------------

static S32 sSizes[8];                       // the groups'
static EEComplexUnit *sMembers[8][kThings];
struct TestGroup {
    void **mVirtuals;
    S32 mNumber;
    U32 mRest[0x40];
};
static TestGroup sGroups[8];

static S32 __fastcall GroupSize(TestGroup *group) { return sSizes[group->mNumber]; }
static EEComplexUnit *__fastcall GroupUnit(TestGroup *group, S32, U32 index) { return sMembers[group->mNumber][index]; }

static U32 __fastcall UnitSum(RTSUnit *unit, S32, U32 parts) { return unit->mUnitID * (parts | 1); }
static void __fastcall UnitDump(RTSUnit *unit, S32, FILE *file, U32 parts)
{
    fprintf(file, "unit %u %x\n", unit->mUnitID, parts);
}
static U32 __fastcall NumberSum(U32 *what) { return what[1] * 7; }
static void __fastcall NumberDump(U32 *what, S32, FILE *file) { fprintf(file, "number %u\n", what[1]); }
static void __fastcall ClientDump(void *, S32, FILE *file) { fprintf(file, "client\n"); }
static U32 sCalamities[0x20];
static void *Calamities() { return sCalamities; }
static U32 __fastcall MapSum(void *) { return 0x1234567; }
static void EndsRecording() {}

// what's in the one file of a directory
static void PutDump(Test &t, const char *directory)
{
    char name[MAX_PATH];
    WIN32_FIND_DATAA found;
    static char text[0x8000];

    sprintf(name, "%s*.log", directory);
    HANDLE search = FindFirstFileA(name, &found);
    if (search == INVALID_HANDLE_VALUE) {
        t.Put("no file");
        return;
    }
    FindClose(search);
    sprintf(name, "%s%s", directory, found.cFileName);
    FILE *file = fopen(name, "rb");
    U32 size = fread(text, 1, sizeof(text) - 1, file);
    fclose(file);
    text[size] = 0;
    t.Put(size);
    t.Put(text);
    DeleteFileA(name);
}

DIFFTEST(WorldChecksum, "EEPhysics::FUN_00545ebf")
{
    U32 (EEPhysics::*sum)(bool, U32);
    static void *sUnitVirtuals[0x100];
    static void *sGroupVirtuals[0x40];
    static void *sNumberVirtuals[0x40];
    static void *sMapVirtuals[0x40];
    static U32 sAir[3][2][0x20];
    static U32 sHelper[0x10], sGoingOn[0x10];
    t.Function(sum);
    sTest = &t;
    sUnitVirtuals[0x44 / 4] = (void *)UnitDump;
    sUnitVirtuals[0x4c / 4] = (void *)UnitSum;
    sGroupVirtuals[0x14 / 4] = (void *)GroupUnit;
    sGroupVirtuals[0x18 / 4] = (void *)GroupSize;
    sNumberVirtuals[4 / 4] = (void *)NumberDump;
    sNumberVirtuals[8 / 4] = (void *)NumberSum;
    sNumberVirtuals[0x14 / 4] = (void *)NumberDump;
    sMapVirtuals[0x28 / 4] = (void *)NumberDump;
    Replace(t, "EEAirTrafficControl::FUN_005432d3", (void *)NumberSum);
    Replace(t, "EEAirTrafficControl::DumpOOSInformation", (void *)NumberDump);
    Replace(t, "EECalamityManager::Instance", (void *)Calamities);
    Replace(t, "EEMap::FUN_00511de6", (void *)MapSum);
    Replace(t, "EEPathManager::FUN_004a1065", (void *)ClientDump);
    Replace(*(U32 *)0x00823b00, (void *)EndsRecording);      // the imported ESEndRecording
    const char *directory = t.EmptyDirectory();
    SetCurrentDirectoryA(directory);
    while (t.Case(1000)) {
        static const U32 sParts[] = { 4, 0x10, 0x40, 0x100, 0x200 };
        S32 i, j;
        MakeWorld(t);
        *(void ***)(EEMap *)sMap = sMapVirtuals;
        EEWorld &world = EEWorld::DAT_00918300;
        for (i = 0; i < kThings; i++) {
            *(void ***)(EEComplexUnit *)sThings[i] = sUnitVirtuals;
            sThings[i]->mUnitID = t.Random();
            sThings[i]->mLink = &sLinks[i];
            sLinks[i].mNext = i + 1 < kThings ? (EEComplexUnit *)sThings[i + 1] : NULL;
        }
        world.RTSWorld::mUnits.mFirst = t.OneIn(5) ? NULL : (EEComplexUnit *)sThings[t.Random(0, kThings - 1)];
        for (i = 0; i < 8; i++) {
            sGroups[i].mVirtuals = sGroupVirtuals;
            sGroups[i].mNumber = i;
            sSizes[i] = t.Random(0, 4);
            for (j = 0; j < kThings; j++)
                sMembers[i][j] = sThings[t.Random(0, kThings - 1)];
        }
        for (i = 0; i < 3; i++) {
            sPlayers[i]->mSelection = t.OneIn(4) ? NULL : (EESelectedGroup *)&sGroups[i];
            for (j = t.Random(0, 3); j > 0; j--)
                sPlayers[i]->mUnknown834.push_back((EEActiveGroup *)&sGroups[t.Random(3, 7)]);
            for (j = 0; j < 2; j++) {
                sAir[i][j][1] = t.Random();
                sPlayers[i]->mAirTrafficControls[j] = (EEAirTrafficControl *)sAir[i][j];
            }
        }
        sCalamities[0] = (U32)sNumberVirtuals;
        sCalamities[1] = t.Random();
        sGoingOn[0] = (U32)sNumberVirtuals;
        sGoingOn[1] = t.Random();
        sHelper[3] = (U32)sGoingOn;
        world.mUnknownb2c = (EEPCalamityHelper *)sHelper;
        *(U32 *)0x00917cd8 = t.Random();            // the continents' checksum
        sPhysics->mUnknown80 = t.Random();
        sPhysics->mUnknownb4 = t.Random();
        sPhysics->mTicksLeft = t.Random(0, 9);
        sPhysics->mRandom = URandom(t.Random(1, 100000));
        U32 parts = t.OneIn(3) ? 0x35f : 0;
        for (i = 0; i < 5; i++)
            parts |= t.OneIn(2) ? sParts[i] : 0;
        bool isDumping = t.OneIn(20);
        t.Put((((EEPhysics *)sPhysics)->*sum)(isDumping, parts));
        if (isDumping)
            PutDump(t, directory);
        world.mUnknownb2c = NULL;
        world.RTSWorld::mUnits.mFirst = NULL;
    }
}

// --- units that become others ---------------------------------------------------

DIFFTEST(WorldReplacedUnit, "EEPhysics::FUN_00546478")
{
    S32 (EEPhysics::*find)(EEComplexUnit *);
    t.Function(find);
    while (t.Case(20000)) {
        static EEReplacedUnit sPairs[5];
        MakeWorld(t);
        S32 count = t.Random(0, 5);
        for (S32 i = 0; i < count; i++) {
            sPairs[i].mFrom = sThings[t.Random(0, kThings - 1)];
            sPairs[i].mTo = sThings[t.Random(0, kThings - 1)];
        }
        U32 *vector = (U32 *)&sPhysics->mUnknowne8;
        vector[1] = (U32)sPairs;
        vector[2] = (U32)(sPairs + count);
        for (S32 j = 0; j < kThings; j++)
            t.Put((((EEPhysics *)sPhysics)->*find)(sThings[j]));
        vector[1] = vector[2] = 0;
    }
}

// --- units come into the map's list ----------------------------------------------

static S32 IndexOf(RTSUnit *unit)
{
    for (S32 i = 0; i < kThings; i++) {
        if ((EEComplexUnit *)sThings[i] == unit)
            return i;
    }
    return -1;
}

static void __fastcall NoteClassUnit(EEUnitClass *, S32, EEUnit *unit) { Note("class", IndexOf(unit)); }
static void __fastcall NoteClassTile(EEUnitClass *, S32, EEUnit *unit) { Note("tile", IndexOf(unit)); }
static void __fastcall NoteStart(EEComplexUnit *unit) { Note("start", IndexOf(unit)); }
static void __fastcall NoteEnd(EEComplexUnit *unit) { Note("end", IndexOf(unit)); }
static void __fastcall NoteMiniMap(void *, S32, EEUnit *unit, S32 x, S32 y, S32 newX, S32 newY)
{
    Note("minimap", IndexOf(unit));
    sTest->Put(x);
    sTest->Put(y);
    sTest->Put(newX);
    sTest->Put(newY);
}
static void __fastcall NoteInfluence(void *, S32, EEUnit *unit, S32 x, S32 y)
{
    Note("influence", IndexOf(unit));
    sTest->Put(x);
    sTest->Put(y);
}

DIFFTEST(WorldNewUnits, "EEWorld::FUN_005313d6")
{
    void (EEWorld::*add)();
    static std::pair<RTSUnit *, RTSUnit *> sNew[kThings];
    static U32 sMiniMap[4], sInfluence[4];
    t.Function(add);
    sTest = &t;
    static void *sClassVirtuals[0x100];
    sClassVirtuals[0x84 / 4] = (void *)NoteClassUnit;
    sClassVirtuals[0x80 / 4] = (void *)NoteClassTile;
    Replace(t, "EEMiniMap::FUN_00515d68", (void *)NoteMiniMap);
    Replace(t, "EEInfluenceTable::FUN_004a04fd", (void *)NoteInfluence);
    Replace(t, "EEComplexUnit::FUN_005e960d", (void *)NoteStart);
    Replace(t, "EEComplexUnit::FUN_005e8f0e", (void *)NoteEnd);
    while (t.Case(20000)) {
        S32 i;
        MakeWorld(t);
        EEWorld &world = EEWorld::DAT_00918300;
        DAT_009428a8 = (EEMiniMap *)sMiniMap;
        world.mInfluence = (EEInfluenceTable *)sInfluence;
        // the first ones are in the list, by their columns, and the others are to come
        S32 old = t.Random(0, 3);
        S32 x = t.Random(0, 2);
        RTSUnit *previous = (RTSUnit *)&world.RTSWorld::mUnits;
        world.RTSWorld::mUnits.mFirst = old != 0 ? (EEComplexUnit *)sThings[0] : NULL;
        for (i = 0; i < kThings; i++) {
            *(void **)(EEComplexUnit *)sThings[i] = Original("EEComplexUnit::vftable");
            sLinks[i].mNext = sLinks[i].mPrevious = NULL;
            sThings[i]->mLink = &sLinks[i];
            sThings[i]->mTileY = t.Random(0, 8);
            sThings[i]->mUnknown2d8 = t.Random(0, 1);
            *(void ***)(EEUnitClass *)sClasses[i] = sClassVirtuals;
            sClasses[i]->mField_370 = t.Random(0, 1);
            if (i < old) {
                sThings[i]->mTileX = x;
                x += t.Random(0, 2);
                sLinks[i].mPrevious = previous;
                sLinks[i].mNext = i + 1 < old ? (EEComplexUnit *)sThings[i + 1] : NULL;
                previous = sThings[i];
            } else {
                sThings[i]->mTileX = t.Random(-1, 8);
                if (t.OneIn(6))
                    sThings[i]->mLink = NULL;
                if (t.OneIn(5))
                    sThings[i]->mTile = NULL;
                sNew[i - old].first = sThings[i];
                sNew[i - old].second = old != 0 && !t.OneIn(3) ? (EEComplexUnit *)sThings[t.Random(0, old - 1)] : NULL;
            }
        }
        U32 *vector = (U32 *)&world.mUnknown4;
        vector[1] = (U32)sNew;
        vector[2] = (U32)(sNew + kThings - old);
        (world.*add)();
        vector[1] = vector[2] = 0;
        S32 length = 0;
        for (RTSUnit *unit = world.RTSWorld::mUnits.mFirst; unit != NULL && length <= kThings; unit = unit->mLink->mNext) {
            t.Put(IndexOf(unit));
            t.Put(IndexOf(unit->mLink->mPrevious));
            length++;
        }
        world.RTSWorld::mUnits.mFirst = NULL;
        world.mInfluence = NULL;
    }
}

// --- how all have done ------------------------------------------------------------

static U32 sPersons;                        // a bit each
static U32 sDraws;

static bool __fastcall IsPerson(EEPlayer *player) { return (sPersons >> player->mPlayerNumber & 1) != 0; }
static float __fastcall Between(void *, S32, float least, float most)
{
    sDraws = sDraws * 0x343fd + 0x269ec3;
    return least + (most - least) * (sDraws >> 16 & 0x7fff) / 32767.0f;
}
static S32 __fastcall GiveString(void *, S32, S32, UWideString &text)
{
    text = "Computer";
    return 0;
}

static void PutStatistics(Test &t, EEPlayerStatistics &statistics)
{
    for (U32 kind = 0; kind < kStatisticCount; kind++) {
        EEPlayerStatistic &one = statistics.mStatistics[kind];

        t.Put(one.mHighest);
        t.Put((U32)one.mValues.size());
        for (U32 i = 0; i < one.mValues.size(); i++) {
            t.Put(one.mValues[i].mValue);
            t.Put(one.mValues[i].mTime);
        }
    }
}

DIFFTEST(WorldStatistics, "EEWorld::FUN_0052f853")
{
    const U32 kPlayers = 6;
    static const char *const sNames[] = { "Computer", "Computer", "Somebody", "Anna", "" };
    static Made<EEPlayer> sAll[kPlayers];
    static Made<EEPhysics> sPhysics;
    static Made<EEUIManager> sManager;
    static Made<EEMap> sGround;
    static Made<EEStartingResources> sStarts[3];
    static void *sVirtuals[0x80];
    void (EEWorld::*count)();
    std::vector<EEStartingResources *> *starts;
    t.Function(count);
    t.Find("EEStartingResources::DAT_008d1f90", starts);
    sVirtuals[0x74 / 4] = (void *)IsPerson;
    Replace(t, "RTSPhysics::FUN_005531a8", (void *)Between);
    Replace(*(U32 *)0x0082319c, (void *)GiveString);         // the imported UResourceFile::GetString
    new (starts) std::vector<EEStartingResources *>;
    for (U32 row = 0; row < 3; row++)
        starts->push_back(sStarts[row]);
    while (t.Case(3000)) {
        EEWorld &world = EEWorld::DAT_00918300;
        U32 i, j;

        memset(&world, 0, sizeof(world));
        sPhysics.Clear();
        sGround.Clear();
        gPhysicsThread = (EEPhysics *)sPhysics;
        gUIManager = (EEUIManager *)sManager;
        sPhysics->mTime = t.Random(1, 9000000);
        sDraws = t.Random();
        world.mMap = sGround;
        sGround->mPlayableWidth = t.Random(10, 90);
        sGround->mPlayableHeight = t.Random(10, 90);
        for (i = 0; i < 3; i++) {
            for (j = 0; j < 5; j++)
                sStarts[i]->mResources[j] = t.Random(0, 1000);
        }
        new (&world.mUnknownd8.mUnknown0) std::vector<Class_00532ba5>;
        new (&world.mUnknownd8.mUnknown10) UWideString;
        new (&world.mOptions.mField_380) UWideString;
        if (t.OneIn(2))
            world.mOptions.mField_380 = "campaign";
        world.mOptions.mField_3fc = t.Random(0, 1);
        world.mOptions.mField_409 = t.OneIn(3);
        world.mOptions.mStartingResources = t.Random(0, 2);
        for (i = 0; i < kPlayers - 1; i++)
            world.mOptions.mPlayers[i].mTeam = t.Random(0, 9);
        world.mUnknownb90 = t.Random();
        world.mUnknownb96 = t.OneIn(2);
        world.mUnknownb9f = t.OneIn(2);
        world.mPlayerCount = t.Random(2, kPlayers);
        world.mOwnPlayer = t.Random(1, world.mPlayerCount - 1);
        sPersons = t.Random(0, 63) | 2;         // without a person among them the original reads at NULL
        for (i = 0; i < kPlayers; i++) {
            EEPlayer *player = sAll[i];

            sAll[i].Clear();
            *(void ***)player = sVirtuals;
            world.mPlayers[i] = player;
            player->mPlayerNumber = i;
            new (&player->mName) UWideString(sNames[t.Random(0, 4)]);
            player->mColor = GEColor(t.RandomFloat(0.0f, 1.0f), t.RandomFloat(0.0f, 1.0f), t.RandomFloat(0.0f, 1.0f));
            player->mUnknown464 = t.Random(0, 9);
            player->mUnknown467 = i != 1 && t.OneIn(2);
            player->mUnknowna30 = t.OneIn(2) ? 0 : t.Random(1, 3);
            player->mUnknownb44 = t.OneIn(2);
            for (j = 0; j < 7; j++)
                player->mResources[j] = t.Random(0, 3000);
            new (&player->mStatistics) EEPlayerStatistics;
            player->mStatistics.mUnknown300 = t.OneIn(2) ? 0 : t.Random(1, 9000000);
            for (j = 0; j < kStatisticCount; j++) {
                EEPlayerStatistic &one = player->mStatistics.mStatistics[j];

                one.mIsWhole = t.OneIn(2);
                one.mHighest = t.OneIn(5) ? 0 : t.Random(0, 5000);
                one.mValues.resize(t.Random(1, 4));
                for (U32 k = 0; k < one.mValues.size(); k++) {
                    one.mValues[k].mValue = t.Random(0, 14);
                    one.mValues[k].mTime = t.Random(0, 9000000);
                }
            }
        }
        (world.*count)();
        t.Put(world.mUnknownd8.mUnknown24);
        t.Put(world.mUnknownd8.mUnknown28);
        t.Put(world.mUnknownd8.mUnknown2c);
        t.Put(world.mUnknownd8.mUnknown30);
        t.Put(world.mUnknownd8.mUnknown34);
        t.Put(world.mUnknownd8.mUnknown35);
        t.Put(world.mUnknownd8.mUnknown36);
        t.Put(world.mUnknownd8.mUnknown37);
        t.Put((const char *)world.mUnknownd8.mUnknown10);
        t.Put((U32)world.mUnknownd8.mUnknown0.size());
        for (i = 0; i < world.mUnknownd8.mUnknown0.size(); i++) {
            Class_00532ba5 &one = world.mUnknownd8.mUnknown0[i];

            PutStatistics(t, one.mStatistics);
            t.Put((const char *)one.mUnknown304);
            t.Put(one.mUnknown318.GetRed());
            t.Put(one.mUnknown318.GetGreen());
            t.Put(one.mUnknown318.GetBlue());
            t.Put(one.mUnknown324);
            t.Put(one.mUnknown328);
            t.Put(one.mUnknown32c);
            for (j = 2; j < 7; j++)
                t.Put(one.mUnknown330[j]);
            t.Put(one.mUnknown34c);
            t.Put(one.mUnknown350);
            t.Put(one.mUnknown354);
            t.Put(one.mUnknown358);
            t.Put(one.mUnknown35c);
            t.Put(one.mUnknown360);
            t.Put(one.mUnknown361);
            t.Put(one.mUnknown362);
        }
        for (i = 0; i < world.mPlayerCount; i++) {
            PutStatistics(t, sAll[i]->mStatistics);
            for (j = 2; j < 7; j++)
                t.Put(sAll[i]->mResources[j]);
        }
    }
}

// --- the units that have ticks -----------------------------------------------------

static void TakeUnits(Test &t, std::deque<EEComplexUnit *> &units)
{
    S32 i;

    units.clear();
    for (i = t.Random(0, 3); i > 0; i--)            // so that it doesn't begin at its first place
        units.push_back(sThings[t.Random(0, kThings - 1)]);
    for (i = t.Random(1, kThings); i > 0; i--)
        units.push_back(sThings[t.Random(0, kThings - 1)]);
    for (i = t.Random(0, 3); i > 0 && !units.empty(); i--)
        units.pop_front();
}

DIFFTEST(WorldUnitsWithTicks, "EEWorld::FUN_00530989")
{
    void (EEWorld::*collect)();
    S32 i;

    t.Function(collect);
    while (t.Case(20000)) {
        EEWorld &world = EEWorld::DAT_00918300;

        MakeWorld(t);
        world.mUnknownad0.clear();
        for (i = 0; i < kThings; i++) {
            ((U32 *)(EEComplexUnit *)sThings[i])[1] = 1000;         // references
            sThings[i]->mUnitID = t.Random(1, 40);
            sThings[i]->mLink = &sLinks[i];
            sLinks[i].mNext = i + 1 < kThings ? (EEComplexUnit *)sThings[i + 1] : NULL;
            sThings[i]->mTileX = t.OneIn(6) ? kOffTheMap : 3;
            sThings[i]->mUnknown1cc = t.OneIn(6) ? (EEComplexUnit *)sThings[0] : NULL;
            sClasses[i]->mIndex = t.OneIn(6) ? 223 : t.Random(222, 224);
            sClasses[i]->mField_36c = t.OneIn(2);
            if (t.OneIn(3))
                world.mUnknownad0[t.Random(1, 40)] = sThings[i];
        }
        TakeUnits(t, world.mUnits);
        TakeUnits(t, world.mUnknownaf0);
        TakeUnits(t, world.mUnknownb04);
        world.RTSWorld::mUnits.mFirst = t.OneIn(5) ? NULL : (EEComplexUnit *)sThings[t.Random(0, 2)];
        (world.*collect)();
        t.Put((U32)world.mUnknownaf0.size());
        t.Put((U32)world.mUnknownb04.size());
        t.Put((U32)world.mUnits.size());
        for (i = 0; i < (S32)world.mUnits.size(); i++)
            t.Put((S32)((Made<EEComplexUnit> *)world.mUnits[i] - sThings));
        for (std::map<U32, EEComplexUnit *>::iterator at = world.mUnknownad0.begin(); at != world.mUnknownad0.end(); ++at) {
            t.Put((*at).first);
            t.Put((S32)((Made<EEComplexUnit> *)(*at).second - sThings));
        }
        for (i = 0; i < kThings; i++)
            t.Put(((U32 *)(EEComplexUnit *)sThings[i])[1]);
        world.mUnits.clear();
        world.mUnknownad0.clear();
        world.RTSWorld::mUnits.mFirst = NULL;
    }
}
