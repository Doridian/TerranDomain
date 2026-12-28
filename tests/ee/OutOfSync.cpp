// What is written about a unit when a game has gone out of step: every number of it,
// of its class and of its upgrade, its goals and waypoints.
#include "Watch.h"

#include "../../src/ee/EEActiveGroup.h"
#include "../../src/ee/EEAreaEffect.h"
#include "../../src/ee/EEGoalQueueContainer.h"
#include "../../src/ee/EEUGLocation.h"
#include "../../src/ee/EEUnitAction.h"

typedef std::vector<EEAreaEffect *> Effects;

const S32 kGoals = 4;

static Made<EEUGLocation> sGoals[kGoals];
static Made<EEActiveGroup> sGroup;
static Made<EEUnitAction> sAction;
static U32 sEffects[3][4];
static Virtuals sGoalFunctions;
static Virtuals sEffectFunctions;

static S32 GoalNumber(void *goal) { return (S32)((Made<EEUGLocation> *)goal - sGoals); }
static void __fastcall DumpGoal(EEUnitGoal *goal, void *, FILE *file) { fprintf(file, "goal %d\n", (int)GoalNumber(goal)); }
static void __fastcall GoalPlace(EEUnitGoal *goal, void *, GE3DPoint &location)
{
    location.SetXYZ(GoalNumber(goal) + 0.5f, GoalNumber(goal) + 10.25f, GoalNumber(goal) + 20.0f);
}
static void __fastcall DumpEffect(void *effect, void *, FILE *file)
{
    fprintf(file, "effect %d\n", (int)((U32(*)[4])effect - sEffects));
}
static void WrongFunction() { sTest->Put("another virtual function"); }

// numbers that print as something, whether they are integers, floats or bools
static void Numbers(Test &t, void *from, const void *to)
{
    for (U32 *number = (U32 *)from; number < to; number++)
        switch (t.Random(0, 2)) {
        case 0:
            *number = t.Random(0, 999);
            break;
        case 1:
            *(float *)number = t.Random(-999, 999) * 0.25f;
            break;
        case 2:
            *number = t.Random(0, 1) | t.Random(0, 1) << 8 | t.Random(0, 1) << 16 | t.Random(0, 1) << 24;
            break;
        }
}

DIFFTEST(UnitOutOfSync, "EEComplexUnit::FUN_005eb579")
{
    void (EEComplexUnit::*dump)(FILE *, S32);
    char path[MAX_PATH];
    static char sText[0x8000];
    S32 i;
    S32 j;

    t.Function(dump);
    sTest = &t;
    sprintf(path, "%sunit.txt", t.EmptyDirectory());
    FILE *file = fopen(path, "w+b");
    sGoalFunctions.Fill((void *)WrongFunction);
    sGoalFunctions.Set(0x14 / 4, (void *)DumpGoal);
    sGoalFunctions.Set(0x28 / 4, (void *)GoalPlace);
    sEffectFunctions.Fill((void *)WrongFunction);
    sEffectFunctions.Set(0x10 / 4, (void *)DumpEffect);
    while (t.Case(150)) {
        EEComplexUnit *unit = sThings[0];
        EEUnitClass *unitClass = sClasses[0];
        EEUnitClassUpgrade *upgrade = sUpgrades[0];

        MakeWorld(t);
        Numbers(t, (U32 *)unitClass + 1, unitClass + 1);
        Numbers(t, (U32 *)upgrade + 1, upgrade + 1);
        Numbers(t, &unit->mProjectileStart, &unit->mUnknown194);
        Numbers(t, &unit->mCollisionTile, &unit->mUnknown1ac);
        Numbers(t, &unit->mCruiseAltitude, unit + 1);
        unit->mTileX = t.Random(0, 99);
        unit->mTileY = t.Random(0, 99);
        unit->mUnitID = t.Random();
        unit->mIsQueuedForDeletion = RandomBool(t);
        unit->mComplexUnit = unit;
        sGroup->mUnknown6c = t.Random(0, 9999);
        sAction->mState = t.Random(0, 9999);
        unit->mActiveGroup = t.OneIn(3) ? NULL : (EEActiveGroup *)sGroup;
        unit->mAction = t.OneIn(3) ? NULL : (EEUnitAction *)sAction;
        for (i = 0; i < kGoals; i++) {
            sGoals[i].Clear();
            sGoalFunctions.Give((EEUGLocation *)sGoals[i]);
            sGoals[i]->mKind = (unsigned char)(t.OneIn(2) ? kGoalLocation : t.Random(0, 9));
            sGoals[i]->mIsAutoWaypoint = RandomBool(t);
        }
        for (i = 0; i < 3; i++)
            sEffectFunctions.Give(&sEffects[i]);
        unit->mCurrentGoal = t.OneIn(3) ? NULL : (EEUnitGoal *)sGoals[t.Random(0, kGoals - 1)];
        std::vector<EEGoalQueueContainer> &queues = *new (&unit->mGoalQueues) std::vector<EEGoalQueueContainer>;
        std::deque<EEWaypoint> &waypoints = *new (&unit->mWaypoints) std::deque<EEWaypoint>;
        std::deque<EEComplexUnit *> &builders = *new (&unit->mCitizenBuildQueue) std::deque<EEComplexUnit *>;
        new (&unit->mBuildingQueue) std::vector<S32>;
        Effects &own = *new (&unit->mUnknowne4.mItems) Effects;
        Effects &others = *new (&unit->mUnknownf8.mItems) Effects;
        queues.resize(t.Random(0, 3), EEGoalQueueContainer(unit));
        for (i = 0; i < (S32)queues.size(); i++)
            for (j = t.Random(0, 3); j > 0; j--)
                queues[i].mGoals.push_back(sGoals[t.Random(0, kGoals - 1)]);
        for (i = t.Random(0, 3); i > 0; i--) {
            EEWaypoint waypoint;

            waypoint.mLocation.SetXYZ(t.Random(0, 99) * 0.5f, t.Random(0, 99) * 0.5f, t.Random(0, 99) * 0.5f);
            waypoints.push_back(waypoint);
        }
        for (i = t.Random(0, 3); i > 0; i--)
            builders.push_back(unit);
        unit->mBuildingQueue.resize(t.Random(0, 3), 0);
        for (i = t.Random(0, 2); i > 0; i--)
            own.push_back((EEAreaEffect *)sEffects[t.Random(0, 2)]);
        for (i = t.Random(0, 2); i > 0; i--)
            others.push_back((EEAreaEffect *)sEffects[t.Random(0, 2)]);
        rewind(file);
        (unit->*dump)(file, 0);
        long length = ftell(file);
        rewind(file);
        length = length < (long)sizeof(sText) ? length : (long)sizeof(sText);
        t.Put((S32)length);
        t.Put(sText, fread(sText, 1, length, file));
        for (i = 0; i < (S32)queues.size(); i++)        // the goals aren't theirs
            queues[i].mGoals.clear();
        queues.~vector();
        waypoints.~deque();
        builders.~deque();
        unit->mBuildingQueue.~vector();
        own.~vector();
        others.~vector();
    }
    fclose(file);
}
