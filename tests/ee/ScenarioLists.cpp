// The lists of a scenario, as its editor changes them: sorted by name, copied, moved, with new ones; and
// the list of the effects that wait. And what the editor writes about them when it saves the triggers alone.
#include "Watch.h"

#define private public
#define protected public
#include "../../src/lle/FSFileSpec.h"
#include "../../src/lle/FileSystem.h"
#include "../../src/ee/EEScenarioManager.h"
#include "../../src/ee/EESMArea.h"
#include "../../src/ee/EESMCondition.h"
#include "../../src/ee/EESMEffect.h"
#include "../../src/ee/EESMObject.h"
#include "../../src/ee/EESMTrigger.h"
#include "../../src/ee/EEUIEScenarioEditorEvents.h"
#undef protected
#undef private

static Made<EEScenarioManager> sScenario;
static Virtuals sTable;

static S32 __fastcall StringOf(UResourceFile *, int, U32 id, UWideString &text)
{
    text = id == 13002 ? "Copy" : id == 13003 ? "Exists" : "None";
    return 0;
}

template <class Items>
static void Drop(Items &items)
{
    items.~Items();
    memset(&items, 0, sizeof(items));
}

// what the lists' other owners are told
static void __fastcall Moved(EEScenarioManager *, int, std::map<U32, U32> &places)
{
    sTest->Put("moved");
    for (std::map<U32, U32>::iterator place = places.begin(); place != places.end(); ++place) {
        sTest->Put((*place).first);
        sTest->Put((*place).second);
    }
}

static void __fastcall Swapped(EEScenarioManager *, int, U32 place, U32 other)
{
    sTest->Put("swapped");
    sTest->Put(place);
    sTest->Put(other);
}

// Many are alike, so that it shows whether sorting keeps their order
static void MakeName(Test &t, UWideString &name)
{
    char characters[8], text[12];
    t.RandomText(characters, 3, "ab");
    if (t.OneIn(2)) {
        name = characters;
    } else {
        sprintf(text, t.OneIn(5) ? "<%s" : "<%s>", characters);
        name = text;
    }
}

static S32 Count(Test &t) { return t.OneIn(4) ? t.Random(1, 60) : t.Random(1, 7); }

static void MakeLists(Test &t)
{
    S32 i;
    EEScenarioManager *manager = sScenario;

    sTest = &t;
    Replace(*(U32 *)0x0082319c, (void *)StringOf);      // the imported UResourceFile::GetString
    memset(manager, 0, sizeof(EEScenarioManager));
    for (i = 8; i <= 0x11; i++)
        sTable.Set(i, i % 2 == 0 ? (void *)Moved : (void *)Swapped);
    sTable.Give(manager);
    manager->mShowsIDs = RandomBool(t);
    for (i = Count(t) + 2; i > 0; i--) {
        EESMArea *area = new EESMArea;
        MakeName(t, area->mName);
        area->mID = ++manager->mLastAreaID;
        manager->mAreas.push_back(area);
    }
    for (i = Count(t) + 1; i > 0; i--) {
        EESMEffect *effect = new EESMEffect;
        MakeName(t, effect->mName);
        effect->mID = ++manager->mLastEffectID;
        manager->mEffects.push_back(effect);
    }
    for (i = Count(t); i > 0; i--) {
        EESMTrigger *trigger = new EESMTrigger;
        MakeName(t, trigger->mName);
        trigger->mID = ++manager->mLastTriggerID;
        manager->mTriggers.push_back(trigger);
    }
    for (i = Count(t); i > 0; i--) {
        EESMCondition *condition = new EESMCondition;
        MakeName(t, condition->mName);
        condition->mKind = t.OneIn(2) ? 0 : t.Random(2, 7);
        condition->mID = ++manager->mLastConditionID;
        manager->mConditions.push_back(condition);
    }
    for (i = t.Random(0, 3); i > 0; i--) {
        EESMPendingEffect pending = { i, t.Random(0, 99), false, false };
        manager->mPending.push_back(pending);
    }
    S32 count = Count(t) + 1;
    for (i = 0; i < count; i++) {
        EESMObject *object = new EESMObject;
        MakeName(t, object->mName);
        object->mID = ++manager->mLastObjectID;
        manager->mObjects.push_back(object);
        if (i != 0) {
            EESMCondition *condition = new EESMCondition;
            MakeName(t, condition->mName);
            condition->mKind = 1;
            condition->mObject = i;
            condition->mID = ++manager->mLastConditionID;
            manager->mConditions.push_back(condition);
        }
    }
}

#define PUT_AND_DROP(items)                                     \
    t.Put(manager->items.size());                               \
    for (i = 0; i < manager->items.size(); i++) {               \
        t.Put(manager->items[i]->mID);                          \
        t.Put((const char *)manager->items[i]->mName);          \
    }                                                           \
    for (i = 0; i < manager->items.size(); i++)                 \
        delete manager->items[i];                               \
    Drop(manager->items)

static void PutLists(Test &t)
{
    U32 i;
    EEScenarioManager *manager = sScenario;

    for (i = 0; i < manager->mConditions.size(); i++) {
        t.Put(manager->mConditions[i]->mKind);
        t.Put(manager->mConditions[i]->mObject);
    }
    t.Put(manager->mLastAreaID);
    t.Put(manager->mLastConditionID);
    t.Put(manager->mLastEffectID);
    t.Put(manager->mLastObjectID);
    t.Put(manager->mLastTriggerID);
    t.Put(manager->mPending.size());
    Drop(manager->mPending);
    PUT_AND_DROP(mAreas);
    PUT_AND_DROP(mConditions);
    PUT_AND_DROP(mEffects);
    PUT_AND_DROP(mObjects);
    PUT_AND_DROP(mTriggers);
}

#define SORTS(name, function)                                   \
    DIFFTEST(name, function)                                    \
    {                                                           \
        void (EEScenarioManager::*sort)();                      \
        t.Function(sort);                                       \
        while (t.Case(1500)) {                                  \
            MakeLists(t);                                       \
            (sScenario->*sort)();                               \
            PutLists(t);                                        \
        }                                                       \
    }

SORTS(SortAreas, "EEScenarioManager::FUN_0059feb8")
SORTS(SortEffects, "EEScenarioManager::FUN_005a00ed")
SORTS(SortTriggers, "EEScenarioManager::FUN_005a046b")

#define MOVES(name, function)                                   \
    DIFFTEST(name, function)                                    \
    {                                                           \
        void (EEScenarioManager::*move)(U32);                   \
        t.Function(move);                                       \
        while (t.Case(1500)) {                                  \
            MakeLists(t);                                       \
            (sScenario->*move)(t.Random(0, sScenario->mObjects.size() - 1)); \
            PutLists(t);                                        \
        }                                                       \
    }

MOVES(ObjectDown, "EEScenarioManager::FUN_005a0b2e")
MOVES(ObjectUp, "EEScenarioManager::FUN_005a3cc1")

DIFFTEST(CopyArea, "EEScenarioManager::FUN_005a0ff9")
{
    EESMArea *(EEScenarioManager::*copy)(U32);
    t.Function(copy);
    while (t.Case(1500)) {
        MakeLists(t);
        EESMArea *made = (sScenario->*copy)(t.Random(0, sScenario->mAreas.size() - 1));
        t.Put(made == sScenario->mAreas.back());
        PutLists(t);
    }
}

DIFFTEST(CopyObject, "EEScenarioManager::FUN_005a1505")
{
    EESMObject *(EEScenarioManager::*copy)(U32);
    t.Function(copy);
    while (t.Case(1500)) {
        MakeLists(t);
        EEWorld::DAT_00918300.mScenarioManager = sScenario;
        EESMObject *made = (sScenario->*copy)(t.Random(0, sScenario->mObjects.size() - 1));
        t.Put(made == sScenario->mObjects.back());
        PutLists(t);
    }
}

DIFFTEST(ConditionNames, "EEScenarioManager::FUN_005a3246")
{
    void (EEScenarioManager::*list)(std::vector<UWideString> &);
    t.Function(list);
    while (t.Case(1500)) {
        std::vector<UWideString> names;
        MakeLists(t);
        (sScenario->*list)(names);
        for (U32 i = 0; i < names.size(); i++)
            t.Put((const char *)names[i]);
        PutLists(t);
    }
}

// With more than 16 of the same time a sort that isn't stable would mix them
DIFFTEST(EffectWaits, "EEScenarioManager::FUN_0059fe52")
{
    void (EEScenarioManager::*wait)(U32, U32, bool);
    t.Function(wait);
    while (t.Case(1000)) {
        U32 i;
        EEScenarioManager *manager = sScenario;
        memset(manager, 0, sizeof(EEScenarioManager));
        for (i = t.Random(1, 60); i > 0; i--)
            (manager->*wait)(i, t.Random(0, 3) * 500, RandomBool(t));
        for (i = 0; i < manager->mPending.size(); i++) {
            t.Put(manager->mPending[i].mEffect);
            t.Put(manager->mPending[i].mDue);
            t.Put(manager->mPending[i].mIsCinematic);
            t.Put(manager->mPending[i].mIsDone);
        }
        Drop(manager->mPending);
    }
}

// one of a list's places, or one behind its end
static U32 Place(Test &t, U32 count, bool isGood)
{
    return !isGood && t.OneIn(8) ? count + t.Random(0, 3) : t.Random(0, count - 1);
}

// what refers to what, few enough that some are used by nothing
static void Connect(Test &t)
{
    EEScenarioManager *manager = sScenario;
    U32 areas = manager->mAreas.size(), objects = manager->mObjects.size();
    U32 i;
    S32 left;

    for (i = 0; i < manager->mTriggers.size(); i++) {
        EESMTrigger *trigger = manager->mTriggers[i];

        if (t.OneIn(3))
            MakeName(t, trigger->mUnknown18);
        trigger->mIsEnabled = RandomBool(t);
        trigger->mRepeats = RandomBool(t);
        trigger->mHoldSeconds = t.OneIn(2) ? 0 : t.Random(1, 90);
        for (left = t.Random(0, 3); left > 0; left--) {
            EESMTConditionWrapper *part = new EESMTConditionWrapper;
            part->mIsNegated = RandomBool(t);
            part->mCondition = Place(t, manager->mConditions.size(), false);
            part->mConnective = t.Random(0, 2);
            trigger->mConditions.push_back(part);
        }
        for (left = t.Random(0, 3); left > 0; left--) {
            EESMTEffectWrapper *part = new EESMTEffectWrapper;
            part->mDelay = t.OneIn(2) ? 0 : t.Random(1, 90);
            // for one that repeats the function takes for granted that they are there
            part->mEffect = Place(t, manager->mEffects.size(), trigger->mRepeats);
            part->mConnective = t.Random(0, 2);
            trigger->mEffects.push_back(part);
        }
    }
    for (i = 0; i < manager->mEffects.size(); i++) {
        EESMEffect *effect = manager->mEffects[i];
        U32 *references[] = { &effect->mObject124, &effect->mObject130, &effect->mObjectiveList, &effect->mObject,
                              &effect->mObject168, &effect->mObject17c };
        U32 *places[] = { &effect->mArea120, &effect->mArea12c, &effect->mArea164, &effect->mArea178 };

        effect->mKind = t.Random(0, 3);
        effect->mObjectAction = t.Random(9, 12);
        effect->mPlayerAction = t.Random(4, 6);
        for (left = 0; left < 6; left++)
            *references[left] = t.OneIn(8) ? Place(t, objects, true) : 0;
        for (left = 0; left < 4; left++)
            *places[left] = t.OneIn(6) ? Place(t, areas, true) : 0;
        for (left = t.OneIn(4) ? t.Random(1, 3) : 0; left > 0; left--)
            effect->mObjects.push_back(Place(t, objects, true));
    }
    for (i = 0; i < objects; i++) {
        EESMObject *object = manager->mObjects[i];

        object->mAmongObject = t.OneIn(6) ? Place(t, objects, true) : 0;
        object->mNearObject = t.OneIn(6) ? Place(t, objects, true) : 0;
        object->mArea = t.OneIn(6) ? Place(t, areas, true) : 0;
    }
}

DIFFTEST(TriggersAsText, "EEUIESaveScenarioTriggersOnly::ProcessEvent")
{
    S32 (EEUIESaveScenarioTriggersOnly::*save)(UIForm *, UIEntity *);
    static U32 event[4];
    char directory[MAX_PATH], path[MAX_PATH + 24];
    static char text[0x10000];

    t.Function(save);
    strcpy(directory, t.EmptyDirectory());
    gStartupDirectory = UString(directory);
    gStartupVolume = UString("");
    sprintf(path, "%sScenarioTriggers.txt", directory);
    void *writes = Watch("save", "iip:v");
    while (t.Case(300)) {
        FILE *file;

        MakeLists(t);
        for (S32 i = 0; i < 8; i++)
            sTable.Set(i, writes);
        Connect(t);
        EEWorld::DAT_00918300.mScenarioManager = sScenario;
        t.Put((((EEUIESaveScenarioTriggersOnly *)event)->*save)(NULL, NULL));
        file = fopen(path, "rb");
        t.Put(file != NULL);
        if (file != NULL) {
            t.Put(text, fread(text, 1, sizeof(text), file));
            fclose(file);
            remove(path);
        }
        PutLists(t);
    }
}
