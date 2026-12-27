// What the game does with a random map's heights (EERandomMap): on a whole map
// (WholeMap.h), with a generator's result that is made up here.
#include "../difftest/Difftest.h"
#include "WholeMap.h"
#include "Watch.h"
#include "../../src/ee/EERandomMap.h"
#include "../../src/lle/FileSystem.h"
#include "../../src/lle/PIMModule.h"
#include "../../src/lle/UResourceFile.h"

// the object, without its constructor, which wants a plug-in
class RandomMapSide : public MapSide {
public:
    RandomMapSide(Test &t) : MapSide(t)
    {
        static U32 room[(sizeof(EERandomMap) + 3) / 4];

        mRandomMap = (EERandomMap *)room;
        new (&mRandomMap->mMap) RandomMap;
    }

    void MakeRandomMap()
    {
        Make(false);

        RandomMap &map = mRandomMap->mMap;
        S32 size = mMap->GetSize();
        S32 kind = mTest.Random(0, 2);

        mRandomMap->mGameMap = mMap;
        map.width = size - mTest.Random(0, 2);
        map.size = size;
        map.height = size + 1;
        map.minIntElevation = -mTest.Random(1, 10);
        map.maxIntElevation = mTest.Random(1, 20);
        map.heightMapSmoothness = mTest.RandomFloat(0.0f, 4.0f);
        map.heights.resize(size + 1);
        map.valid.resize(size + 1);

        float sea = -((float)map.minIntElevation / (float)(map.maxIntElevation - map.minIntElevation));
        for (S32 x = 0; x <= size; x++) {
            map.heights[x].resize(size + 1);
            map.valid[x].resize(size + 1);
            for (S32 y = 0; y <= size; y++) {
                map.valid[x][y] = mMap->GetTerrainMesh().GetIsValidPoint(x, y);
                map.heights[x][y] = kind == 0      ? mTest.RandomFloat(-0.2f, 1.2f)
                                    : kind == 1    ? sea + mTest.RandomFloat(-0.05f, 0.05f)
                                    : mTest.OneIn(2) ? sea : sea + mTest.RandomFloat(-0.0002f, 0.0002f);
            }
        }
    }

    EERandomMap *mRandomMap;
};

DIFFTEST(RandomMapSmoothing, "EERandomMap::FUN_0066cca2")
{
    void (EERandomMap::*smooth)();
    t.Function(smooth);
    RandomMapSide side(t);
    while (t.Case(300)) {
        side.MakeRandomMap();
        (side.mRandomMap->*smooth)();

        RandomMap &map = side.mRandomMap->mMap;
        for (U32 x = 0; x <= map.size; x++)
            for (U32 y = 0; y <= map.size; y++)
                t.Put(map.heights[x][y]);
    }
}

DIFFTEST(RandomMapHeights, "EERandomMap::FUN_0066f59d")
{
    void (EERandomMap::*set)();
    t.Function(set);
    RandomMapSide side(t);
    while (t.Case(300)) {
        side.MakeRandomMap();
        (side.mRandomMap->*set)();
        side.Put();
    }
}

const S32 kStartKinds = 6;              // the kinds of units that a script names here
const S32 kStartPlayers = 4;            // the world's first

static Made<EEUnitClass> sStartKinds[kStartKinds];
static Made<EEUnit> sSimpleUnit;
static EEMap *sStartMap;
static Made<EEComplexUnit> sWholeUnit;

static S32 StartKind(void *unitClass)
{
    S32 i;
    for (i = 0; i < kStartKinds && (void *)(EEUnitClass *)sStartKinds[i] != unitClass; i++)
        ;
    return i;
}

// makes nothing, a resource (or what looks like one), or a unit that is more
static EEUnit *__fastcall MakeStartUnit(EEUnitClass *unitClass, int, EEPlayer *player, float x, float y, EEMap *map, float yaw)
{
    Test &t = *sTest;
    t.Put("unit");
    t.Put(StartKind(unitClass));
    t.Put(player->mPlayerNumber);
    t.Put(x);
    t.Put(y);
    t.Put(yaw);
    t.Put(map == sStartMap);
    if (t.OneIn(8))
        return NULL;
    if (t.OneIn(4)) {
        sWholeUnit->mComplexUnit = sWholeUnit;
        sWholeUnit->mUnknown338 = t.OneIn(2);
        sWholeUnit->mResource = t.Random(2, 6);
        sWholeUnit->mResourceAmount = 1;
        return sWholeUnit;
    }
    sSimpleUnit->mComplexUnit = NULL;
    sSimpleUnit->mResource = t.Random(0, 8);
    sSimpleUnit->mResourceAmount = t.OneIn(3) ? t.Random(-1, 1) : t.Random(1, 300);
    return sSimpleUnit;
}

static void __fastcall PaintStart(EEMap *map, int, S32 x, S32 y, U32 terrain)
{
    Test &t = *sTest;
    t.Put("ground");
    t.Put(map == sStartMap);
    t.Put(x);
    t.Put(y);
    t.Put(terrain);
}

// a place, often a tile's corner
static float StartPlace(Test &t, float low, float high)
{
    float place = t.RandomFloat(low, high);
    return t.OneIn(3) ? (float)(S32)place : place;
}

static void __fastcall MakeStartWall(EERandomMap *, int, EEUnitClass *unitClass, const GE2DPoint &from, const GE2DPoint &to,
                                     EEPlayer *player)
{
    Test &t = *sTest;
    t.Put("wall");
    t.Put(StartKind(unitClass));
    t.Put(&from, sizeof(from));
    t.Put(&to, sizeof(to));
    t.Put(player->mPlayerNumber);
}

// what a script names: a kind, one that the game doesn't have, or none at all
static S32 StartUnitId(Test &t)
{
    return t.OneIn(10) ? -1 : t.OneIn(10) ? kUnitClassCount : t.OneIn(10) ? kUnitClassCount - 1 : t.Random(0, kStartKinds - 1);
}

// a vector on an array of the test's: nobody has written these ones' insert
template <class T>
static void PointVector(std::vector<T> &vector, T *items, U32 count)
{
    U32 *words = (U32 *)&vector;                // behind the allocator
    words[1] = (U32)items;
    words[2] = words[3] = (U32)(items + count);
}

DIFFTEST(RandomMapStartUnits, "EERandomMap::FUN_0066b921")
{
    static Virtuals plain;
    static Virtuals citizens;
    static Made<EEPlayer> room[kStartPlayers + 1];
    static EEPlayer *pointers[kStartPlayers + 1];           // the last is one too many
    static RandomMapLandArea areas[4];
    static RandomMapUnit starts[10];
    static RandomMapWall walls[3];
    void (EERandomMap::*place)();
    EEUnitClass **classes;
    std::vector<EEPlayer *> players;
    S32 i;

    sTest = &t;
    t.Function(place);
    t.Find("EEUnitClass::DAT_009418a0", classes);
    RandomMapSide side(t);
    plain.Copy("EEUnitClass::vftable", 60);
    citizens.Copy("EEUCLandCitizen::vftable", 55);
    plain.Set(0x3c / 4, (void *)MakeStartUnit);
    citizens.Set(0x3c / 4, (void *)MakeStartUnit);
    for (i = 0; i < kStartKinds; i++) {
        if (i < 2)
            citizens.Give((EEUnitClass *)sStartKinds[i]);
        else
            plain.Give((EEUnitClass *)sStartKinds[i]);
        classes[i] = sStartKinds[i];
    }
    classes[kUnitClassCount - 1] = NULL;
    for (i = 0; i <= kStartPlayers; i++) {
        room[i]->mPlayerNumber = i;
        pointers[i] = room[i];
    }
    PointVector(players, pointers, kStartPlayers);
    Watch(t, "EEComplexUnit::FUN_005eff65", "bbb:v");
    Replace(t, "EEMap::FUN_00512d13", PaintStart);
    Replace(t, "EERandomMap::FUN_0066c8ea", MakeStartWall);

    RandomMap &map = side.mRandomMap->mMap;
    side.mRandomMap->mPlayers = &players;
    while (t.Case(600)) {
        side.MakeRandomMap();
        sStartMap = side.mMap;
        S32 size = map.size;
        S32 x;

        sWholeUnit->mUnknown338 = false;
        map.random.SetSeed(t.Random(1, 0x7fffffff));
        map.maxLoopCount = t.OneIn(6) ? 0 : t.Random(1, 12);
        for (i = 0; i < kResourceTypes; i++)
            map.resourceTerrainTexture[i] = t.OneIn(4) ? -1 : t.Random(0, 100);
        map.occupied.resize(size + 1);
        for (x = 0; x <= size; x++) {
            map.occupied[x].resize(size + 1);
            for (S32 y = 0; y <= size; y++)
                map.occupied[x][y] = t.OneIn(8);
        }
        for (i = 0; i < kStartKinds; i++) {
            sStartKinds[i]->mField_194 = t.Random(0, 2);
            sStartKinds[i]->mIsInSet9 = t.OneIn(2);
            for (S32 type = 0; type < 17; type++)
                sStartKinds[i]->mCanEnter[type] = !t.OneIn(4);
        }
        for (i = 0; i < kStartPlayers; i++)
            room[i]->mUnknowna6c = t.Random(0, 3);

        PointVector(map.areas, areas, t.Random(0, 4));
        for (i = 0; i < (S32)map.areas.size(); i++) {
            RandomMapLandArea &area = areas[i];
            area.position.SetXY(StartPlace(t, -1.0f, size + 1.0f), StartPlace(t, -1.0f, size + 1.0f));
            if (!t.OneIn(4))
                area.position.SetXY(StartPlace(t, size * 0.3f, size * 0.7f), StartPlace(t, size * 0.3f, size * 0.7f));
            area.number = t.Random(1, kStartPlayers - 1);
            area.isNeutral = t.OneIn(4);
        }
        map.units.clear();
        for (i = 0; i < 6; i++) {
            RandomMapUnitName name;
            name.id = StartUnitId(t);
            name.size = 1;
            map.units.push_back(name);
        }
        PointVector(map.startUnits, starts, t.Random(0, 10));
        for (i = 0; i < (S32)map.startUnits.size(); i++) {
            RandomMapUnit &start = starts[i];
            start.angle = StartPlace(t, -3.0f, 3.0f);
            start.unit = t.Random(0, 5);
            start.field_10 = 0;
            start.isWorlds = t.OneIn(3);
            start.isInRing = t.OneIn(3);
            start.isAbsolute = t.OneIn(3);
            start.x = start.isAbsolute ? StartPlace(t, -1.0f, size + 1.0f) : StartPlace(t, -3.0f, 3.0f);
            start.y = start.isAbsolute ? StartPlace(t, -1.0f, size + 1.0f) : StartPlace(t, -3.0f, 3.0f);
            if (start.isInRing && !start.isAbsolute) {
                start.x = t.RandomFloat(0.0f, 2.0f);
                start.y = start.x + t.RandomFloat(0.0f, 5.0f);
            }
        }
        PointVector(map.walls, walls, t.Random(0, 3));
        for (i = 0; i < (S32)map.walls.size(); i++) {
            RandomMapWall &wall = walls[i];
            wall.fromX = t.Random(-4, 4);
            wall.fromY = t.Random(-4, 4);
            wall.toX = t.Random(-4, 4);
            wall.toY = t.Random(-4, 4);
            wall.unit = t.Random(0, 5);
        }

        (side.mRandomMap->*place)();
        t.Put(sWholeUnit->mUnknown338);
        t.Put(map.random.GetSeed());
        for (x = 0; x <= size; x++)
            for (S32 y = 0; y <= size; y++)
                t.Put((bool)map.occupied[x][y]);
    }
    PointVector(players, (EEPlayer **)NULL, 0);
}

DIFFTEST(RandomMapTeams, "EERandomMap::FUN_0066c616")
{
    static Made<EEPlayer> room[kPlayerCount];
    static EEPlayer *pointers[kPlayerCount];
    void (EERandomMap::*collect)();
    std::vector<EEPlayer *> players;
    S32 i;
    S32 j;

    t.Function(collect);
    for (i = 0; i < kPlayerCount; i++)
        pointers[i] = room[i];
    RandomMapSide side(t);
    side.mRandomMap->mPlayers = &players;
    std::vector<RandomMapTeam> &teams = side.mRandomMap->mMap.teams;    // each case starts with the last one's
    while (t.Case(1000)) {
        S32 friends = t.Random(0, 4);

        PointVector(players, pointers, t.Random(1, kPlayerCount));
        ((EEPlayer ***)&players)[3] = pointers + kPlayerCount;      // there's room for more
        for (i = 0; i < kPlayerCount; i++) {
            room[i]->mPlayerNumber = t.OneIn(4) ? t.Random(0, kPlayerCount - 1) : i;
            for (j = 0; j < kPlayerCount; j++)
                room[i]->mIsEnemy[j] = t.Random(0, 4) < friends ? 0 : t.Random(1, 2);
        }
        (side.mRandomMap->*collect)();
        t.Put(teams.size());
        for (i = 0; i < (S32)teams.size(); i++) {
            t.Put(teams[i].players.size());
            t.Put(teams[i].positions.size());
            for (j = 0; j < (S32)teams[i].players.size(); j++)
                t.Put(teams[i].players[j]);
            for (j = 0; j < (S32)teams[i].positions.size(); j++) {
                t.Put(teams[i].positions[j].GetX());
                t.Put(teams[i].positions[j].GetY());
            }
        }
    }
    PointVector(players, (EEPlayer **)NULL, 0);
}

// The plug-ins of a directory, without their DLLs
static S32 sPlugins;                    // how many there still are
static UString *sPluginNames[3];
static U32 *sPluginType;                // which kind is looked for

static const UString &NameOfPlugin() { return *sPluginNames[sPlugins]; }

static S32 NextPlugin(bool isFirst, PIMModule *&module)
{
    sTest->Put("plug-in");
    sTest->Put(isFirst);
    sTest->Put(*sPluginType);
    module = NULL;
    if (sPlugins == 0)
        return kErrorNoMoreFiles;
    sPlugins--;
    module = (PIMModule *)operator new(sizeof(PIMModule));      // Unload deletes it
    module->mGetName = NameOfPlugin;
    return keseOK;
}

static void __fastcall UnloadPlugin(PIMModule *, int) { sTest->Put("unload"); }

static S32 __fastcall ScriptsName(UResourceFile *, int, S32 id, UWideString &text)
{
    char name[16];

    sTest->Put(id);
    if (id % 4 == 0)
        return kErrorNotFound;
    sprintf(name, "%d", id * 7919 % 100);
    text = UWideString(name);
    return keseOK;
}

static void FailedCheck(const char *, U32 line, const char *condition)
{
    sTest->Put(line);
    sTest->Put(condition);
}

static void WatchEngine(const char *mangled, void *by)
{
    Replace((U32)GetProcAddress(GetModuleHandle("Low-Level Engine.dll"), mangled), by);
}

DIFFTEST(RandomMapScripts, "EERandomMap::Initialize")
{
    static const char *sNames[] = { "Default", "Other", "default", "Third" };
    static const char *sLines[] = {
        "", "#include \"nothing\"", "UseMapGenerator", "UseMapGenerators \"Default\"", "StringTableID", "StringTableID ()",
        "StringTableID some", "// StringTableID 3", "NumberOf(1, 2, 3)", "Use \"Default\""
    };
    static U32 strings;
    S32 (*initialize)(const FSFileSpec &);
    std::vector<EERandomMapGenerator> *generators;
    char directory[MAX_PATH];
    char paths[4][MAX_PATH + 64];
    S32 i;

    sTest = &t;
    t.Function(initialize);
    t.Find("EERandomMap::sRandomMapGenerators", generators);
    strcpy(directory, t.EmptyDirectory());
    gStartupVolume = UString("");
    gStartupDirectory = UString(directory);
    gResource = (UResourceFile *)&strings;
    sprintf(paths[0], "%sData", directory);
    CreateDirectoryA(paths[0], NULL);
    sprintf(paths[0], "%sData\\Random Map Scripts", directory);
    CreateDirectoryA(paths[0], NULL);
    sPluginType = (U32 *)GetProcAddress(GetModuleHandle("Low-Level Engine.dll"), "?sType@PIMModule@@0KA");
    WatchEngine("?GetModule@PIMModule@@CAJ_NAAPAV1@@Z", NextPlugin);
    WatchEngine("??1PIMModule@@AAE@XZ", UnloadPlugin);
    WatchEngine("?GetString@UResourceFile@@QAEJJAAVUWideString@@@Z", ScriptsName);
    WatchEngine("?ESVerify@@YAXPBDK0@Z", FailedCheck);
    while (t.Case(120)) {
        S32 files = t.Random(0, 4);

        sPlugins = t.Random(0, 3);
        for (i = 0; i < 3; i++)
            sPluginNames[i] = new UString(sNames[t.Random(0, 3)]);
        for (i = 0; i < files; i++) {
            sprintf(paths[i], "%sData\\Random Map Scripts\\%s %d.%s", directory, t.OneIn(2) ? "Large Map" : "small", i,
                    t.OneIn(8) ? "txt" : t.OneIn(4) ? "RMV" : "rmv");
            FILE *file = fopen(paths[i], "wb");
            for (S32 lines = t.Random(0, 6); lines > 0; lines--) {
                if (t.OneIn(3))
                    fprintf(file, "UseMapGenerator \"%s\"", sNames[t.Random(0, 3)]);
                else if (t.OneIn(2))
                    fprintf(file, t.OneIn(3) ? "StringTableID (%d)" : "StringTableID\t\t%d", t.Random(1, 30));
                else
                    fprintf(file, "%s", sLines[t.Random(0, 9)]);
                if (lines > 1 || t.OneIn(2))
                    fprintf(file, "\r\n");
            }
            fclose(file);
        }
        t.Put(initialize(FSFileSpec(UString(directory))));
        t.Put(generators->size());
        for (i = 0; i < (S32)generators->size(); i++) {
            EERandomMapGenerator &generator = (*generators)[i];
            t.Put(UString(generator.mFile));
            t.Put(UString(generator.mName));
            t.Put(generator.mPlugin);
        }
        for (i = 0; i < files; i++)
            remove(paths[i]);
        for (i = 0; i < 3; i++)
            delete sPluginNames[i];
    }
}
