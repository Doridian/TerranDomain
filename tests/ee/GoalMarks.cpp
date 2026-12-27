// The marks for the orders of the units that a player has selected: which there
// are, where they begin and end, and which effects are started and ended for
// them. The effects and the ground give way to notes.
#include "Replace.h"
#include "SmallWorld.h"

#define private public
#include "../../src/ee/EEEffect.h"
#include "../../src/ee/EEEffectManager.h"
#include "../../src/ee/EEGraphicalGoal.h"
#include "../../src/ee/EEPlayer.h"
#include "../../src/ee/EESelectedGroup.h"
#include "../../src/ee/EETechTree.h"
#include "../../src/ee/EEUGAttackUnit.h"
#include "../../src/ee/EEUGLoadGarrison.h"
#include "../../src/ee/EEUGLocation.h"
#undef private

const S32 kQueues = 4;
const S32 kOrders = 60;

static Test *sNotes;
static U32 sEffects;                        // how many there have been
static Made<EEEffect> sEffect;

static S32 __fastcall NoteAtPlace(void *, int, const GE3DPoint &location, EEGraphicEffect *, U32 *id)
{
    sNotes->Put("flag");
    sNotes->Put(&location, sizeof(location));
    *id = ++sEffects;
    return 0;
}

static S32 __fastcall NoteBetween(void *, int, const GE3DPoint &from, const GE3DPoint &to, EEGraphicEffect *, U32 *id)
{
    sNotes->Put("line");
    sNotes->Put(&from, sizeof(from));
    sNotes->Put(&to, sizeof(to));
    *id = ++sEffects;
    return 0;
}

static EEGraphicEffect *__cdecl NoteRow(U32 index)
{
    sNotes->Put(index);
    return NULL;
}

static EEEffect *__fastcall FindEffect(void *, int, U32 id) { return id % 3 == 0 ? NULL : (EEEffect *)sEffect; }

static S32 __fastcall NoteEnd(void *, int, U32 id)
{
    sNotes->Put("end");
    sNotes->Put(id);
    return 0;
}

static void __fastcall NoteGround(void *, int, const GE3DPoint &point, GE3DPoint &ground)
{
    ground = point;
    ground.SetZ(point.GetX() - point.GetY());
}

static bool __fastcall IsBuildingClass(EEUnitClass *unitClass) { return unitClass->mUnknown619; }

DIFFTEST(GoalMarks, "EEGraphicalGoalManager::FUN_004fcdf9")
{
    void (EEGraphicalGoalManager::*show)(U32);
    static Made<EEGraphicalGoalManager> manager;
    static Made<EESelectedGroup> group;
    static Made<EETechTree> tree;
    static Made<EEUGLoadGarrison> orders[kOrders];      // the biggest of them
    static U32 queues[kThings][kQueues * sizeof(EEGoalQueueContainer) / 4];
    static U32 classVirtuals[0x80];
    static RTSUnitLink link;

    t.Function(show);
    sNotes = &t;
    Replace(t, "EEEffectManager::FUN_004fb842", NoteAtPlace);
    Replace(t, "EEEffectManager::FUN_004fbc68", NoteBetween);
    Replace(t, "EEGraphicEffect::FUN_00404c83", NoteRow);
    Replace(t, "EEEffectManager::FUN_004fbe3e", FindEffect);
    Replace(t, "EEEffectManager::FUN_004fbeb2", NoteEnd);
    Replace(t, "EEMap::FUN_004c0201", NoteGround);
    classVirtuals[0x54 / 4] = (U32)IsBuildingClass;
    group.Clear();                          // the other side has left it something
    *(void **)(EESelectedGroup *)group = Original("EESelectedGroup::vftable");
    while (t.Case(6000)) {
        S32 i, j;
        S32 used = 0;

        sEffects = 0;
        sEffect.Clear();
        memcpy(&manager->mGoals, new EEGraphicalGoalManager::Players, sizeof(manager->mGoals));
        for (S32 tick = 0; tick < 3; tick++) {
            U32 player = t.Random(0, 2);

            used = 0;
            MakeWorld(t);
            tree->mCurrentEpoch = t.Random(8, 11);
            sPlayers[player]->mTechTree = tree;
            sPlayers[player]->mPredictedSelection = group;
            sPlayers[player]->mUnknownb49 = t.OneIn(2);
            group->mUnits.clear();
            for (i = 0; i < kThings; i++) {
                static const U32 sKinds[] = { kUnitAirport, 126, 127, 7, 7, 7 };
                EEComplexUnit *thing = sThings[i];

                *(U32 **)(EEUnitClass *)sClasses[i] = classVirtuals;
                sClasses[i]->mUnknown619 = t.OneIn(2);
                sClasses[i]->mIndex = sKinds[t.Random(0, 5)];
                sClasses[i]->mClassType = t.OneIn(3) ? kClassBuilding : t.OneIn(4) ? kClassAirplane : kClassLand;
                thing->mComplexUnit = thing;
                thing->mLink = t.OneIn(4) ? NULL : &link;
                thing->mTile = t.OneIn(4) ? NULL : thing->mTile;
                thing->mUnknown1d8 = t.OneIn(3) ? NULL : (EEComplexUnit *)sThings[t.Random(0, kThings - 1)];
                thing->mUnknown1cc = i > 0 && t.OneIn(3) ? (EEComplexUnit *)sThings[i - 1] : NULL;
                thing->mModel.mLocation = GETransformation();
                thing->mModel.mLocation.SetPosition(t.RandomFloat(-1.0f, 10.0f), t.RandomFloat(-1.0f, 10.0f),
                                                    t.RandomFloat(-1.0f, 2.0f));
                memset(queues[i], 0, sizeof(queues[i]));
                for (j = 0; j < kQueues; j++) {
                    EEGoalQueueContainer *queue = (EEGoalQueueContainer *)queues[i] + j;

                    for (S32 k = t.Random(0, 3); k > 0 && used < kOrders; k--) {
                        EEUGLoadGarrison *order = orders[used];
                        GE3DPoint place(t.RandomFloat(-1.0f, 10.0f), t.RandomFloat(-1.0f, 10.0f),
                                        t.RandomFloat(-1.0f, 2.0f));

                        orders[used++].Clear();
                        switch (t.Random(0, 3)) {
                        case 0:
                            *(void **)order = Original("EEUGAttackUnit::vftable");
                            order->mKind = kGoalAttackUnit;
                            ((EEUGAttackUnit *)(void *)order)->mActualDestination = place;
                            ((EEUGAttackUnit *)(void *)order)->mTargetUnit
                                = t.OneIn(4) ? NULL : (EEUnit *)(EEComplexUnit *)sThings[t.Random(0, kThings - 1)];
                            break;
                        case 1:
                            *(void **)order = Original("EEUGLoadGarrison::vftable");
                            order->mKind = kGoalLoadGarrison;
                            order->mActualDestination = place;
                            order->mContainer
                                = t.OneIn(4) ? NULL : (EEComplexUnit *)sThings[t.Random(0, kThings - 1)];
                            break;
                        default:
                            *(void **)order = Original("EEUGLocation::vftable");
                            order->mKind = (unsigned char)(t.OneIn(4) ? kGoalExplore : kGoalLocation);
                            ((EEUGLocation *)(void *)order)->mLocation = place;
                            ((EEUGLocation *)(void *)order)->mIsAutoWaypoint = t.OneIn(4);
                            break;
                        }
                        queue->mGoals.push_back(order);
                    }
                }
                ((U32 *)&thing->mGoalQueues)[1] = (U32)queues[i];
                ((U32 *)&thing->mGoalQueues)[2] = ((U32 *)&thing->mGoalQueues)[3]
                    = (U32)((EEGoalQueueContainer *)queues[i] + t.Random(0, kQueues));
            }
            for (i = t.Random(0, 3); i > 0; i--)
                group->mUnits.push_back(sThings[t.Random(0, kThings - 1)]);
            (manager->*show)(player);
            for (EEGraphicalGoalManager::Players::iterator of = manager->mGoals.begin(); of != manager->mGoals.end(); of++) {
                t.Put((*of).first);
                for (EEGraphicalGoalManager::Kinds::iterator kind = (*of).second.begin(); kind != (*of).second.end();
                     kind++) {
                    std::vector<EEGraphicalGoal> &goals = (*kind).second;

                    t.Put((*kind).first);
                    t.Put((U32)goals.size());
                    for (j = 0; j < (S32)goals.size(); j++) {
                        t.Put(&goals[j].mFrom, sizeof(GE3DPoint));
                        t.Put(&goals[j].mTo, sizeof(GE3DPoint));
                        t.Put(goals[j].mEffect);
                        t.Put(goals[j].mKind);
                        t.Put(goals[j].mHasMoved);
                        goals[j].mHasMoved = false;
                    }
                }
            }
            t.Put(&sEffect->mIsForPlayer, 2);
            t.Put(sEffect->mPlayer);
            for (i = 0; i < kThings; i++)
                for (j = 0; j < kQueues; j++)
                    ((EEGoalQueueContainer *)queues[i] + j)->mGoals.clear();
        }
    }
}
