// The reader of the unit AI scripts: every script of the player's game, and
// scripts made up here, with the mistakes that a reader has to get over.
#include "../difftest/Difftest.h"

#include "../../src/ee/EEUnitAction.h"
#include "../../src/ee/EEUnitTrigger.h"
#include "../../src/ee/EmpireEarth.h"

#include <map>
#include <set>
#define private public
#include "../../src/lle/FSPath.h"
#undef private

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Members of the maps that are one function in the original for all of them, and
// so have a name in config/ee/symbols.tsv for one at most
#define MEMBER(tree, name, address) \
    void tree::name() { ((void(__fastcall *)(void *))address)(this); }
typedef std::tree<UString, std::pair<const UString, U32>, std::less<UString>,
    std::allocator<std::pair<const UString, U32> > > ByName;
typedef std::tree<U32, std::pair<const U32, UString>, std::less<U32>,
    std::allocator<std::pair<const U32, UString> > > ByNumber;
typedef std::tree<UString, std::pair<const UString, EEUnitActionMap *>, std::less<UString>,
    std::allocator<std::pair<const UString, EEUnitActionMap *> > > Scripts;
MEMBER(ByName, Init, 0x0061aaa6)
MEMBER(ByNumber, Init, 0x0061aaa6)
MEMBER(Scripts, Init, 0x0061aaa6)

static const char *sStates[] = { "Idle", "Fly", "AttackEnemyUnit", "Dying", "NoSuchState", "PrepareToMove" };
static const char *sConditions[] = { "AlwaysTrue", "AmIUnderAttack", "GarrisonUpgrade", "LoadableUnitLoaded",
    "ArrivedAtLocation", "nosuchtrigger" };
static const char *sSpaces[] = { " ", "\r\n", "\t", "  \r\n\t", " // more \"words\" {\r\n ", "\n" };

static const char *State(Test &t) { return sStates[t.Random(0, 5)]; }
static const char *Condition(Test &t) { return sConditions[t.Random(0, 5)]; }
static const char *Space(Test &t) { return sSpaces[t.Random(0, 5)]; }

// The archive's scripts. lle's own list of files never ends (docs/BUGS.md).
struct FATNode {
    FATNode *mLeft;
    FATNode *mParent;
    FATNode *mRight;
    std::pair<const UString, FSArchive::ArchivedFile> mValue;
    bool mIsBlack;
    bool mIsNil;
};

static const UString *sFiles[200];
static U32 sFileCount;

static void FindScripts(FATNode *node)
{
    if (node->mIsNil)
        return;
    FindScripts(node->mLeft);
    if (node->mValue.first.Find(".tai") < node->mValue.first.GetLength() && sFileCount < 200)
        sFiles[sFileCount++] = &node->mValue.first;
    FindScripts(node->mRight);
}

static void WriteScript(Test &t, FILE *file)
{
    for (S32 i = t.Random(0, 5); i > 0; i--) {
        if (t.OneIn(4)) {
            fprintf(file, "#include(\"made%lu.tai\")%s%s", t.Random(1, 4), t.OneIn(6) ? ";" : "", Space(t));
            continue;
        }
        fprintf(file, "%s%s{%s", State(t), Space(t), Space(t));
        for (S32 j = t.OneIn(8) ? 0 : t.Random(1, 4); j > 0; j--) {
            S32 kind = t.Random(0, 3);
            if (kind < 2) {
                fprintf(file, "%s%s", Condition(t), Space(t));
            } else {
                const char *space = t.OneIn(3) ? " " : "";
                fprintf(file, "%s(%s%s", kind == 2 ? "anyof" : "allof", space, Condition(t));
                for (S32 k = t.Random(0, 3); k > 0; k--)
                    fprintf(file, ",%s%s", space, Condition(t));
                fprintf(file, "%s)%s", space, Space(t));
            }
            if (t.OneIn(5))
                fprintf(file, "remove()%s", Space(t));
            if (!t.OneIn(4))
                fprintf(file, "true(%s)%s", State(t), Space(t));
            if (t.OneIn(3))
                fprintf(file, "false(%s)%s", State(t), Space(t));
        }
        fprintf(file, "}%s", Space(t));
    }
}

static void PutText(Test &t, const UString &text) { t.Put((const char *)text, text.GetLength() + 1); }

static void PutActions(Test &t, EEUnitActionMap *actions)
{
    t.Put((U32)actions->size());
    for (EEUnitActionMap::iterator it = actions->begin(); it != actions->end(); ++it) {
        EEUnitAction *action = it->second;
        t.Put(it->first);
        t.Put(action->mState);
        PutText(t, action->mName);
        t.Put((U32)action->mTriggers.size());
        for (U32 i = 0; i < action->mTriggers.size(); i++) {
            EEUnitTrigger *trigger = action->mTriggers[i];
            t.Put((U32)trigger->mNames.size());
            for (U32 j = 0; j < trigger->mNames.size(); j++)
                PutText(t, trigger->mNames[j]);
            t.Put((U32)trigger->mConditions.size());
            for (U32 k = 0; k < trigger->mConditions.size(); k++)
                t.Put(trigger->mConditions[k]);
            t.Put(trigger->mTrueState);
            t.Put(trigger->mFalseState);
            t.Put(trigger->mTrueAction == NULL ? 0 : trigger->mTrueAction == (*actions)[trigger->mTrueState] ? 1 : 2);
            t.Put(trigger->mFalseAction == NULL ? 0 : trigger->mFalseAction == (*actions)[trigger->mFalseState] ? 1 : 2);
            t.Put(trigger->mUnknown34);
            t.Put(trigger->mUnknown38);
            t.Put(trigger->mIsAnyOf);
            t.Put(trigger->mIsAllOf);
        }
    }
}

DIFFTEST(UnitScripts, "EEUnitAction::FUN_00619b9d")
{
    void (*read)(const UString &, EEUnitActionMap *&);
    void (*resolve)(EEUnitActionMap *);
    EEUnitActionMap *(*get)(const UString &);
    void (*deleteAll)();
    char path[MAX_PATH];
    char made[MAX_PATH];

    t.Function(read);
    t.Find("EEUnitAction::FUN_00619a84", resolve);
    t.Find("EEUnitAction::FUN_00619ac0", get);
    t.Find("EEUnitAction::FUN_0061a020", deleteAll);
    DAT_0091978c = new FSPath;

    // the player's own: the test's first argument is the game's executable
    strcpy(path, __argv[1]);
    strcpy(strrchr(path, '\\') + 1, "Data\\data.ssa");
    FSArchive archive((FSFileSpec(UString(path))));
    S32 opened = archive.Open();
    DAT_0091978c->AddArchive(archive, true);
    sFileCount = 0;
    FSArchive::FAT::iterator end = archive.mFAT.end();
    FindScripts((*(FATNode **)&end)->mParent);
    if (sFileCount == 0) {
        printf("no scripts in %s: %ld\n", path, opened);
        exit(1);
    }
    U32 next = 0;
    bool isMade = false;

    strcpy(made, t.EmptyDirectory());
    DAT_0091978c->AddDirectory(FSFileSpec(UString(made)), false);
    sprintf(path, "%sUnit AI Scripts", made);
    CreateDirectory(path, NULL);
    while (t.Case(300)) {
        UString name;
        if (next < sFileCount) {
            const UString &file = *sFiles[next++];
            const char *start = strrchr(file, '\\') + 1;
            name.Copy(start, 0, strlen(start) - 4, 0, true);
            PutText(t, name);
        } else {
            deleteAll();
            for (S32 i = 4; i >= 0; i--) {
                // files are slow: those that it includes stay for some cases. The fourth is never there
                if (i == 0 || (i != 3 && (!isMade || t.OneIn(8)))) {
                    sprintf(path, "%sUnit AI Scripts\\made%ld.tai", made, i);
                    FILE *script = fopen(path, "wb");
                    if (i == 0)
                        WriteScript(t, script);
                    else
                        fprintf(script, "%s { %s true(%s) %s remove() }\r\n", State(t), Condition(t), State(t), Condition(t));
                    fclose(script);
                }
            }
            isMade = true;
            name = "made0";
        }
        EEUnitActionMap *actions = new EEUnitActionMap;
        read(name, actions);
        PutActions(t, actions);
        resolve(actions);
        PutActions(t, actions);
        actions = get(name);            // which has Idle in any case
        t.Put(actions == get(name));
        PutActions(t, actions);
    }
    t.Put(sFileCount);
}
