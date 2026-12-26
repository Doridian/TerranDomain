#define U2DPOINT_INLINE     // the inline constructor of U2DPoint

#include "ChokePoints.h"

#include "EEAIAStarChokePointGoal.h"
#include "EEAIAStarMachine.h"
#include "EEAIContinentManager.h"
#include "EEMap.h"

#include <string.h>

typedef EEAIAStarMachine<EEAIAStarChokePointStorage, EEAIAStarChokePointGoal, EEMap> ChokePointMachine;    // (our name)

S32 *DAT_008cf568;
S32 *DAT_008cf56c;
bool *DAT_008cf570;
static S32 DAT_008cf574;                        // their size
static S32 DAT_008cf578;


void FUN_00420554(S32 *from, S32 *to, S32 width, S32 height, bool isFirst)
{
    S32 owner = 0;
    S32 right = width - 1;
    S32 bottom = height - 1;
    bool *marks = new bool[width * height];
    memcpy(marks, DAT_008cf570, width * height);
    for (S32 x = 1; x < right; x++) {
        for (S32 y = 1; y < bottom; y++) {
            bool isMarked = false;
            S32 at = x * width + y;
            if (to[at] != kObstacle) {
                S32 sum = 0;
                S32 count = 0;
                for (S32 i = x - 1; i <= x + 1; i++) {
                    for (S32 j = y - 1; j <= y + 1; j++) {
                        S32 other = i * width + j;
                        S32 value = from[other];
                        if (value != kObstacle || isFirst) {
                            sum += value;
                            count++;
                            if (value != 0) {
                                owner = DAT_008cf56c[other];
                                if (owner != 0 && DAT_008cf56c[at] != 0
                                    && (DAT_008cf570[other] || owner != DAT_008cf56c[at]))
                                    isMarked = true;
                            }
                        }
                    }
                }
                if (isMarked)
                    marks[at] = true;
                if (sum != 0 && DAT_008cf56c[at] == 0)
                    DAT_008cf56c[at] = owner;
                if (count == 0)
                    to[at] = 0;
                else
                    to[at] = sum / count;
            }
        }
    }
    memcpy(DAT_008cf570, marks, width * height);
    delete[] marks;
}

void FUN_00420711(EEMap *map, S32 distance)
{
    S32 width = map->GetSize();
    S32 height = map->GetSize();
    S32 *next = new S32[width * height];
    S32 *values = new S32[width * height];
    delete[] DAT_008cf568;
    DAT_008cf568 = NULL;
    delete[] DAT_008cf56c;
    DAT_008cf56c = new S32[width * height];
    memset(DAT_008cf56c, 0, width * height * sizeof(S32));
    delete[] DAT_008cf570;
    DAT_008cf570 = new bool[width * height];
    memset(DAT_008cf570, 0, width * height);
    FUN_00420844(map, values);
    for (S32 i = distance - 1; i > 0; i--) {
        FUN_00420844(map, next);
        FUN_00420554(values, next, width, height, i == distance - 1);
        memcpy(values, next, width * height * sizeof(S32));
    }
    DAT_008cf574 = width;
    DAT_008cf578 = height;
    FUN_00420946(map);
    delete[] values;
    delete[] next;
    delete[] DAT_008cf568;
    DAT_008cf568 = NULL;
    delete[] DAT_008cf56c;
    DAT_008cf56c = NULL;
    delete[] DAT_008cf570;
    DAT_008cf570 = NULL;
    FUN_005248d4();
}

void FUN_00420844(EEMap *map, S32 *values)
{
    S32 width = map->GetSize();
    S32 height = map->GetSize();
    if (DAT_008cf568 == NULL) {
        DAT_008cf568 = new S32[width * height];
        for (S32 x = width - 1; x >= 0; x--) {
            for (S32 y = height - 1; y >= 0; y--) {
                S32 at = x * height + y;
                S32 owner;
                if (FUN_00420a98(map->GetTile(x, y), x, y, &owner)) {
                    DAT_008cf56c[at] = owner;
                    DAT_008cf568[at] = kObstacle;
                } else {
                    DAT_008cf56c[at] = 0;
                    DAT_008cf568[at] = 0;
                }
            }
        }
    }
    memcpy(values, DAT_008cf568, width * height * sizeof(S32));
}

void FUN_00420946(EEMap *map)
{
    ChokePointMachine machine(9, map);
    std::map<S32, EEAIChokePoint *>::iterator at;
    S32 size = map->GetSize();
    machine.SetSize(size, size);
    machine.mNoCorners = false;
    for (S32 x = size - 1; x >= 0; x--) {
        for (S32 y = size - 1; y >= 0; y--) {
            S32 index = x * size + y;
            if (DAT_008cf570[index] && DAT_008cf568[index] != kObstacle && machine.GetChokePoint(x, y) == 0) {
                machine.GetGoal().mStart.SetXY(x, y);
                machine.GetGoal().mGoal.SetXY(map->GetSize(), map->GetSize());
                machine.FUN_004a4fe1();
                machine.GetGoal().FUN_00414e7b();
                machine.GetGoal().FUN_00414f0c();
            }
        }
    }
    DAT_00917bc8.mChokePoints.resize(machine.GetGoal().mNumber, NULL);
    EEAIAStarChokePointGoal &goal = machine.GetGoal();
    for (at = goal.mChokePoints.begin(); at != goal.mChokePoints.end(); ++at) {
        EEAIChokePoint *chokePoint = (*at).second;
        chokePoint->mID = DAT_00917bc8.GetNextID();
        DAT_00917bc8.FUN_00422d7b(chokePoint);
    }
}

bool FUN_00420a98(RTSTile *tile, S32 x, S32 y, S32 *owner)
{
    // no code, but less is inlined after it (docs/DECOMPILING.md)
    DAT_00917bc8.mForests.size(), DAT_00917bc8.mForests.size(), DAT_00917bc8.mForests.size(),
        DAT_00917bc8.mForests.size(), DAT_00917bc8.mForests.size(), DAT_00917bc8.mForests.size(),
        DAT_00917bc8.mForests.size(), DAT_00917bc8.mForests.size(), DAT_00917bc8.mForests.size(), DAT_00917bc8.mForests.size();
    bool result = tile == NULL;
    *owner = 0;
    if (!result) {
        EEAIContinent *continent = DAT_00917bc8.mContinents[DAT_00917bc8.FUN_00412f4c(x, y)];
        switch (continent->mKind) {
        default:
            result = true;
            *owner = continent->mID;
            break;
        case kContinentLand:
        case kContinentCliff:
            result = false;
            if (FUN_0042ca21(tile) != 0) {
                U16 number = DAT_00917bc8.FUN_006129b1(U2DPoint<S32>(x, y));
                EEAIForest *forest = DAT_00917bc8.GetForest(number);
                if (forest != NULL) {
                    if (forest->mTiles.Size() > 6)
                        *owner = forest->mID;
                    else
                        *owner = 0;
                } else
                    *owner = continent->mID;
                result = true;
            }
        }
    } else
        *owner = -1;
    return result;
}

template class EEAIAStarMachine<EEAIAStarChokePointStorage, EEAIAStarChokePointGoal, EEMap>;
