// A player from a saved game. The loaders of its parts are replaced on both sides:
// each says which part it was called for, and may fail.
#include "ScriptedFile.h"
#include "Watch.h"

#include "../../src/ee/EEAirTrafficControl.h"
#include "../../src/ee/EEHerd.h"
#include "../../src/ee/EEPlayer.h"
#include "../../src/ee/EEPPatrolGroup.h"
#include "../../src/ee/EESavedGroup.h"
#include "../../src/ee/EESelectedGroup.h"
#include "../../src/ee/EETechTree.h"
#include "../../src/ee/EEWUnitsOffMapInfo.h"

static Made<EEPlayer> sLoaded;
static Virtuals sPartFunctions;             // of the parts that are called by their tables
static U32 sParts[kSavedGroupCount + 3][4];
static Made<EEUnitClassUpgrade> sOwnUpgrades[2];

static S32 LoadPart(S32 what, U32 major, U32 minor, FSFile &file)
{
    sTest->Put(major);
    sTest->Put(minor);
    return ((ScriptedFile &)file).Part(what);
}
static S32 __fastcall LoadUpgrade(EEUnitClassUpgrade *upgrade, void *, U32 major, U32 minor, FSFile &file)
{
    S32 own = (S32)((Made<EEUnitClassUpgrade> *)upgrade - sOwnUpgrades);

    return LoadPart(100 + (own == 0 || own == 1 ? own : 2), major, minor, file);
}
static S32 __fastcall LoadBase(RTSPlayer *, void *, U32 major, U32 minor, FSFile &file)
{
    return LoadPart(110, major, minor, file);
}
static S32 __fastcall LoadTree(EETechTree *tree, void *, U32 major, U32 minor, FSFile &file)
{
    sTest->Put(tree->mOwner == sLoaded);
    sTest->Put(tree->mPlayer);
    return LoadPart(111, major, minor, file);
}
static S32 __fastcall LoadPatrol(EEPPatrolGroup *, void *, U32 major, U32 minor, FSFile &file)
{
    return LoadPart(112, major, minor, file);
}
static S32 __fastcall LoadCivilization(Class_0052198c *, void *, U32 major, U32 minor, FSFile &file)
{
    return LoadPart(113, major, minor, file);
}
static S32 __fastcall LoadHerd(EEHerd *, void *, U32 major, U32 minor, FSFile &file)
{
    return LoadPart(114, major, minor, file);
}
static S32 __fastcall LoadEvents(EEPPlayerEventList *, void *, U32 major, U32 minor, FSFile &file)
{
    return LoadPart(115, major, minor, file);
}
static S32 __fastcall LoadUnitsOffMap(EEWUnitsOffMapInfo *, void *, U32 major, U32 minor, FSFile &file)
{
    return LoadPart(116, major, minor, file);
}
// by its table: the statistics, the selection, a saved group or the airports
static S32 __fastcall LoadByTable(void *part, void *, U32 major, U32 minor, FSFile &file)
{
    if (part == &sLoaded->mStatistics)
        return LoadPart(120, major, minor, file);
    return LoadPart(121 + (S32)((U32(*)[4])part - sParts), major, minor, file);
}
static void WrongFunction() { sTest->Put("another virtual function"); }

template <class T>
static void PutAll(Test &t, const std::vector<T> &numbers)
{
    t.Put((U32)numbers.size());
    for (U32 i = 0; i < numbers.size(); i++)
        t.Put((U32)numbers[i]);
}

DIFFTEST(PlayerLoads, "EEPlayer::FUN_0055fc01")
{
    static const U32 kVersions[] = { 0, 214, 215, 224, 225, 226, 300 };
    S32 (EEPlayer::*load)(U32, U32, FSFile &);
    EEUnitClass **classes;
    U32 *lastGoal;
    U32 i;

    t.Function(load);
    t.Find("EEUnitClass::DAT_009418a0", classes);
    t.Find("EEUnitGoal::DAT_009424d8", lastGoal);
    sTest = &t;
    Replace(t, "EEUnitClassUpgrade::FUN_00627c45", LoadUpgrade);
    Replace(t, "RTSPlayer::FUN_0055fc01", LoadBase);
    Replace(t, "EETechTree::FUN_005bc1f2", LoadTree);
    Replace(t, "EEPPatrolGroup::FUN_005529cd", LoadPatrol);
    Replace(t, "Class_0052198c::FUN_00521b50", LoadCivilization);
    Replace(t, "EEHerd::FUN_0049e277", LoadHerd);
    Replace(t, "EEPPlayerEventList::FUN_0055f047", LoadEvents);
    Replace(t, "EEWUnitsOffMapInfo::FUN_00553b72", LoadUnitsOffMap);
    sPartFunctions.Fill((void *)WrongFunction);
    sPartFunctions.Set(1, (void *)LoadByTable);
    sPartFunctions.Set(0x1c / 4, (void *)LoadByTable);
    while (t.Case(1500)) {
        EEPlayer *player = sLoaded;
        // most come to the end
        ScriptedFile file(t, t.OneIn(3) ? t.Random(0, 140) : 2000, t.OneIn(3) ? t.Random(0, 140) : 0);
        U32 major = t.OneIn(8);
        U32 minor = kVersions[t.Random(0, 6)];

        file.SetMost(2);
        MakeWorld(t);
        sLoaded.Clear();
        player->mPlayerNumber = 3;
        classes[0] = NULL;
        classes[1] = t.OneIn(2) ? (EEUnitClass *)sClasses[0] : NULL;
        classes[2] = sClasses[1];
        new (&player->mUnknown7ac) UString;
        player->mUpgrades.resize(kUnitClassCount, NULL);
        player->mUpgrades[0] = sOwnUpgrades[0];
        player->mUpgrades[2] = sOwnUpgrades[1];
        sPartFunctions.Give(&player->mStatistics);
        for (i = 0; i < kSavedGroupCount + 3; i++)
            sPartFunctions.Give(&sParts[i]);
        for (i = 0; i < kSavedGroupCount; i++)
            player->mSavedGroups[i] = (EESavedGroup *)sParts[i];
        player->mSelection = (EESelectedGroup *)sParts[i++];
        player->mAirTrafficControls[0] = (EEAirTrafficControl *)sParts[i++];
        player->mAirTrafficControls[1] = (EEAirTrafficControl *)sParts[i];
        player->mPatrolGroups.resize(t.Random(0, 2), NULL);
        player->mHerds.resize(t.Random(0, 2), NULL);
        *lastGoal = 77;
        new (&player->mQueuedImprovements) std::map<U32, EEQueuedImprovement>;
        t.Put((player->*load)(major, minor, file));
        t.Put(file.GetCount());
        t.Put(*lastGoal);
        t.Put(player->mTechTree != NULL);
        t.Put((const char *)player->mUnknown7ac);
        t.Put((U32)player->mUnknown7bc.size());
        t.Put((U32)player->mHerds.size());
        for (i = 0; i < player->mHerds.size(); i++)
            t.Put(player->mHerds[i] != NULL);
        t.Put((U32)player->mPatrolGroups.size());
        PutAll(t, player->mUnknown8b8);
        PutAll(t, player->mUnknown90c);
        t.Put((U32)player->mQueuedImprovements.size());
        for (std::map<U32, EEQueuedImprovement>::iterator at = player->mQueuedImprovements.begin();
             at != player->mQueuedImprovements.end(); ++at) {
            t.Put((*at).first);
            t.Put((*at).second.mUnknown0);
            PutAll(t, (*at).second.mUnknown4);
        }
        t.Put(&player->mUnknown9e0, (char *)(player + 1) - (char *)&player->mUnknown9e0);
        player->mUnknown7ac.~UString();
    }
}

// a list of numbers, which goes behind what is there already
DIFFTEST(SavedList, "FUN_0047bc46")
{
    S32 (*load)(FSFile &, std::vector<U32> &, UString);

    t.Function(load);
    while (t.Case(1000)) {
        ScriptedFile file(t, t.OneIn(3) ? t.Random(0, 12) : 2000, t.OneIn(3) ? t.Random(1, 12) : 0);
        std::vector<U32> items;

        items.resize(t.Random(0, 3), 1234);
        file.SetMost(t.OneIn(20) ? 0 : 20);
        t.Put(load(file, items, UString("List")));
        t.Put(file.GetCount());
        PutAll(t, items);
    }
}
