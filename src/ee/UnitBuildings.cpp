// Where buildings may stand, and what belongs to them (UnitFunctions.h): what
// is in the way of one, the farms around a granary, who builds which part of a
// wall.
#include "UnitFunctions.h"
#include "../lle/U2DPoint.h"
#include "../lle/UMath.h"
#include "EEActiveGroup.h"
#include "EEComplexUnit.h"
#include "EEPlayer.h"
#include "EETile.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEUnitGoal.h"
#include "EEUnitSet.h"
#include "EEWorld.h"
#include "UnitAIWords.h"
#include "UnitClassRows.h"

#include <map>
#include <vector>

// Both kinds of granary (our name)
inline bool IsGranary(EEUnit *unit)
{
    return unit->mClass->mIndex == 0x2ba || unit->mClass->mIndex == kGranary;
}

bool FUN_00629759(EEPlayer *player, U32 unitClass, RTSTile *tile, bool isForGood, std::vector<EEUnit *> &units)
{
    units.clear();
    for (RTSTUnitList *at = tile->mFirstUnit; at != NULL; at = at->mNext) {
        EEUnit *unit = (EEUnit *)at->mUnit;
        if (unit != NULL && FUN_0062e5d2(unit, player, unitClass, isForGood) == 2)
            units.push_back(unit);
    }
    return units.size() > 0;
}

bool FUN_006297c1(EEPlayer *player, U32 unitClass, RTSTile *tile, bool isForGood, std::vector<EEUnit *> &units)
{
    units.clear();
    for (RTSTUnitList *at = tile->mFirstUnit; at != NULL; at = at->mNext) {
        EEUnit *unit = (EEUnit *)at->mUnit;
        if (unit != NULL && FUN_0062e5d2(unit, player, unitClass, isForGood) == 1)
            units.push_back(unit);
    }
    return units.size() > 0;
}

// Whether one of them is 0
bool FUN_00629829(const std::vector<S32> &numbers)
{
    S32 count = numbers.size();
    bool result = false;

    for (S32 i = 0; !result && i < count; i++)
        result = numbers[i] == 0;
    return result;
}

// Each of the group begins at another part, the first at one end and the last
// at the other. The two go towards each other, those between them to and fro
// around where they began, until every part has somebody.
void FUN_00629859(EEActiveGroup *group, std::vector<EEUnit *> &parts)
{
    std::vector<S32> builders;              // of each part
    std::vector<S32> where;                 // each unit's part
    std::vector<S32> partCounts;            // how many each has
    std::map<U32, EEComplexUnit *> idle;
    S32 partCount = parts.size();
    S32 unitCount = group->FUN_0055d82a();
    S32 distance = 0;
    S32 i;
    S32 next;

    if (unitCount > 1)
        distance = UMCeil((KEPT)(partCount - 2) / (unitCount - 1));
    builders.resize(partCount);
    where.resize(unitCount);
    partCounts.resize(unitCount);
    for (i = 0; i < unitCount; i++) {
        where[i] = 0;
        partCounts[i] = 0;
    }
    for (i = 0; i < partCount; i++)
        builders[i] = 0;

    next = 0;
    for (i = 0; i < unitCount; i++) {
        S32 part;
        if (i == 0) {
            part = 0;
        } else if (i == unitCount - 1) {
            part = partCount - 1;
        } else {
            next += distance;
            if (next >= partCount)
                next = 0;
            part = next;
        }
        where[i] = part;
        EEComplexUnit *unit = group->FUN_0055d81b(i);
        if (unit->mCurrentGoal != NULL && unit->mCurrentGoal->mKind != kGoalBuildRepair)
            idle[unit->mUnitID] = unit;
        unit->FUN_005e8b19((EEComplexUnit *)parts[where[i]]);
        partCounts[i]++;
        builders[part]++;
    }
    while (FUN_00629829(builders)) {
        for (i = 0; i < unitCount; i++) {
            S32 old = where[i];
            S32 part;
            if (i == 0)
                part = old + 1;
            else if (i == unitCount - 1)
                part = old - 1;
            else if (partCounts[i] % 2 == 0)
                part = partCounts[i] + old;
            else
                part = old - partCounts[i];
            if (part < 0)
                part += partCount;
            if (part >= partCount)
                part -= partCount;
            where[i] = part;
            EEComplexUnit *unit = group->FUN_0055d81b(i);
            if (unit->mCurrentGoal != NULL && unit->mCurrentGoal->mKind != kGoalBuildRepair)
                idle[unit->mUnitID] = unit;
            unit->FUN_005e8b19((EEComplexUnit *)parts[where[i]]);
            partCounts[i]++;
            builders[where[i]]++;
        }
    }
    for (std::map<U32, EEComplexUnit *>::iterator at = idle.begin(); at != idle.end(); ++at) {
        EEComplexUnit *unit = (*at).second;
        unit->FUN_005eae25(0);
        unit->FUN_005efcf0(kStateIdle);
        unit->mClass->FUN_0061ad41(unit);
    }
}

bool FUN_0062c665(S32 technology, S32 other)
{
    bool result = technology == other;

    if (!result) {
        switch (technology) {
        case 0x432:
            result = other == 0x5ab;
            break;
        case 0x5ab:
            result = other == 0x432;
            break;
        }
    }
    return result;
}

// 1 for what will move away or can be driven away, 2 for what stays, 0 for what
// is in nobody's way. isForGood: as if it were the player's
unsigned char FUN_0062e5d2(EEUnit *unit, EEPlayer *player, U32 unitClass, bool isForGood)
{
    EEUnitClass *building = EEUnitClass::DAT_009418a0[unitClass];
    EEPlayer *owner = (EEPlayer *)unit->mPlayer;
    EEComplexUnit *complexUnit = unit->mComplexUnit;
    EEUnitClass *ownClass = unit->mClass;
    S32 index = ownClass->mIndex;

    if (ownClass->mField_249 || index == kWaypoint || index == kPathPoint
        || (unit->mHitPoints == 0 && ownClass->mClassType != 1))
        return 0;
    if (ownClass->mField_a8 && complexUnit != NULL
        && complexUnit->mModel.GetLocation().GetZ() > complexUnit->mTile->GetHeight())
        return 0;
    if (ownClass->Slot54() && complexUnit != NULL && complexUnit->FUN_005f3487() && player != NULL && player->Slot74()
        && owner != player)
        return 0;
    if (DAT_00917570.FUN_004a7618(index, building->mField_348))
        return 0;
    if (player == NULL)
        return 2;
    if ((isForGood || player->IsEnemy(owner)) && complexUnit != NULL && complexUnit->mCurrentPhysicsAction == 0)
        return 1;
    if ((isForGood || player->IsNoEnemy(owner)) && complexUnit != NULL && complexUnit->mUpgrade->mSpeed > 0.0f)
        return 1;
    if (ownClass->mFamily == 17 && complexUnit != NULL && complexUnit->mUpgrade->mAttack == 0.0f)
        return 1;
    return 2;
}

bool FUN_0062e8d7(EEUnit *unit, U32 unitClass, S32 x, S32 y, S32 width, S32 height, bool isForGood)
{
    bool result = true;

    for (S32 atX = x; atX < x + width && result; atX++) {
        for (S32 atY = y; atY < y + height && result; atY++)
            result = FUN_00638d2a(unit != NULL ? unit->GetPlayer() : NULL, unitClass, atX, atY, false, isForGood);
    }
    return result;
}

bool FUN_0062e940(EEPlayer *player, U32 unitClass, S32 x, S32 y, S32 width, S32 height, bool isForGood)
{
    bool result = true;

    for (S32 atX = x; atX < x + width && result; atX++) {
        for (S32 atY = y; atY < y + height && result; atY++)
            result = FUN_00638d2a(player, unitClass, atX, atY, false, isForGood);
    }
    return result;
}

bool FUN_0062fb49(EEComplexUnit *granary, std::vector<EEComplexUnit *> &granaries)
{
    std::vector<U2DPoint<S32> > tiles;
    std::vector<EEUnit *> units;
    S32 size = granary->mClass->mField_194;
    S32 x = granary->mTileX;
    S32 y = granary->mTileY;

    for (S32 atX = -size; atX <= size; atX += size) {
        for (S32 atY = -size; atY <= size; atY += size) {
            if (IsGranary(granary) || atX != 0 || atY != 0) {
                U2DPoint<S32> tile;
                tile.SetX(x + atX);
                tile.SetY(y + atY);
                tiles.push_back(tile);
            }
        }
    }
    FUN_0063646b(tiles, units);
    for (std::vector<EEUnit *>::iterator at = units.begin(); at != units.end(); ++at) {
        if (IsGranary(*at) && (*at)->mPlayer == granary->mPlayer)
            granaries.push_back((EEComplexUnit *&)*at);
    }
    return granaries.size() > 0;
}

// Nobody works at a robotic farm
#ifdef PORT
#define IS_WORKED_AT(farm) ((farm)->mClass->mIndex == kFarm)
#else
#define IS_WORKED_AT(farm) true
#endif

// The next one after a number, around the granary. isForWork: that nobody works
// at yet, one that isn't built that nobody builds
EEComplexUnit *FUN_0062fc5f(EEComplexUnit *granary, bool isForWork, S32 *distance)
{
    std::vector<U2DPoint<S32> > tiles;
    std::vector<EEUnit *> units;
    S32 at = *distance;
    U2DPoint<S32> tile;
    U2DPoint<S32> place;
    EEComplexUnit *result = NULL;
    bool isFound = false;
    S32 size;
    S32 most = FUN_00635ac6(&size);

    tile = U2DPoint<S32>(granary->mTileX, granary->mTileY);
    for (; !isFound && at <= most; at++) {
        FUN_00636c0e(tile, at, place);
        tiles.push_back(place);
        FUN_0063646b(tiles, units);
        for (U32 i = 0; !isFound && i < units.size(); i++) {
            if (units[i]->mLink != NULL) {
                EEComplexUnit *unit = units[i]->mComplexUnit;
                if (IS_FARM(unit->mClass->mIndex) && unit->mHitPoints > 0 && unit->mPlayer == granary->mPlayer
                    && (!isForWork || (unit->mUnknown340 && IS_WORKED_AT(unit) && EEWorld::DAT_00918300.FUN_0052e5f7(unit) < 1)
                        || (!unit->mUnknown340 && unit->mUnknown274 == 0))) {
                    isFound = true;
                    result = unit;
                }
            }
        }
        tiles.clear();
    }
    *distance = at;
    return result;
}

// Two tiles away from it: the numbers 1 to 8, anything else is where it is itself
void FUN_00636c0e(const U2DPoint<S32> &granary, S32 index, U2DPoint<S32> &place)
{
    S32 size = 0;
    S32 x = 0;
    S32 y = 0;

    FUN_00635ac6(&size);
    switch (index) {
    case 1:
        x = -2;
        y = 2;
        break;
    case 2:
        x = 0;
        y = 2;
        break;
    case 3:
        x = 2;
        y = 2;
        break;
    case 4:
        x = -2;
        break;
    case 5:
        x = 2;
        break;
    case 6:
        x = -2;
        y = -2;
        break;
    case 7:
        x = 0;
        y = -2;
        break;
    case 8:
        x = 2;
        y = -2;
        break;
    }
    place.SetX(granary.GetX() + x);
    place.SetY(granary.GetY() + y);
}

S32 FUN_00636c96(EEUnit *resource)
{
    S32 result = -1;

    switch (resource->mResource) {
    case 2:
        if (resource->mLink == NULL)
            return 5;
        return resource->mClass->Slot54() ? 6 : 4;
    case 3:
        result = 0;
        break;
    case 4:
        result = 1;
        break;
    case 5:
        result = 2;
        break;
    case 6:
        result = 3;
        break;
    }
    return result;
}
