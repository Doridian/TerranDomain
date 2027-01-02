#define U2DPOINT_INLINE     // the inline constructor of U2DPoint
#include "EEUCGate.h"

#include "../common/Spend.h"
#include "../lle/GEColor.h"
#include "../lle/GETransformation.h"
#include "../lle/U2DPoint.h"
#include "../lle/UFloat.h"
#include "../lle/UMath.h"
#include "EEComplexUnit.h"
#include "EEMap.h"
#include "EEPlayer.h"
#include "EEPlayerOrders.h"
#include "EESoundObject.h"
#include "EETechTree.h"
#include "EEUIManager.h"
#include "EEUnitClassUpgrade.h"
#include "EEUnitSet.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "Points.h"
#include "RTSTile.h"
#include "UnitAIWords.h"
#include "UnitFunctions.h"

#include <algorithm>
#ifdef PORT
#include "../aoc/EEE3DEnergyWall.h"
#endif

const float kOpen = 1.0f;
const float kClosed = 0.0f;
const float kOpeningStep = 0.2f;            // each tick
const float kSpace = 1.0f;                  // between it and who it opens for
const float kSearchRadius = 2.5f;
const float kSteepest = 0.6f;
const U32 kGateSound = 481;
const U32 kSet98 = 98;

// (our names)
#define MAX(first, second) ((first) > (second) ? (first) : (second))
#define MIN(first, second) ((first) < (second) ? (first) : (second))

const GEColor DAT_009416e0(0.0f, 1.0f, 0.0f);
const GEColor DAT_009416d0(1.0f, 1.0f, 1.0f);

KEPT EEMap::FUN_006040f1(U32 x, U32 y)
{
    if (GetTile(x, y) == NULL)
        return -1.0f;
    GETerrainMesh &mesh = GetTerrainMesh();
    return MAX(mesh.GetZ(x, y), MAX(mesh.GetZ(x + 1, y), MAX(mesh.GetZ(x, y + 1), mesh.GetZ(x + 1, y + 1))));
}

KEPT EEMap::FUN_0060427f(U32 x, U32 y)
{
    if (GetTile(x, y) == NULL)
        return -1.0f;
    GETerrainMesh &mesh = GetTerrainMesh();
    return MIN(mesh.GetZ(x, y), MIN(mesh.GetZ(x + 1, y), MIN(mesh.GetZ(x, y + 1), mesh.GetZ(x + 1, y + 1))));
}

// One of a vector, which all are whole units (our name)
inline EEComplexUnit *UnitAt(std::vector<EEComplexUnit *> &units, U32 index)
{
    return At(units, index);
}

// A gate becomes another class's (a new one of the other): its parts, too
void EEUCGate::FUN_00601fc5(EEUnit *gate, EEUnit *unit)
{
    std::vector<EEUnit *> units;
    EEUnitClass *unitClass = unit->mClass;
    U32 direction = unit->GetComplexUnit()->mUnknown270;
    GETransformation place(true);

    units.resize(kGateParts);
    units[2] = unit;
    for (S32 i = 0; i <= 4; i++) {
        if (i != 2) {
            EEComplexUnit *part = FUN_00602af1(gate->GetComplexUnit(), i);
            EEComplexUnit *made =
                (EEComplexUnit *)FUN_0062f192(part, unit->GetPlayer()->GetPlayerNumber(), unitClass);
            place = made->mModel.GetLocation();
            S32 animation = FUN_006029ef(place, direction, i);
            made->FUN_005f043b(place, true);
            made->FUN_005efd6d(animation, -1, false);
            made->SetUnknown270(direction);
            units[i] = made;
        }
    }
    units[4]->GetComplexUnit()->FUN_005f0533(units[0]->GetComplexUnit());
    units[0]->GetComplexUnit()->FUN_005f0533(units[3]->GetComplexUnit());
    units[3]->GetComplexUnit()->FUN_005f0533(units[1]->GetComplexUnit());
    units[1]->GetComplexUnit()->FUN_005f0533(units[2]->GetComplexUnit());
    units[4]->GetComplexUnit()->FUN_005efcf0(kStateIdle);
    units[0]->GetComplexUnit()->FUN_005efcf0(kStateIdle);
    units[3]->GetComplexUnit()->FUN_005efcf0(units[2]->GetComplexUnit()->GetState());
    units[1]->GetComplexUnit()->FUN_005efcf0(units[2]->GetComplexUnit()->GetState());
}

// Puts a gate where walls are, as healthy as the worst of them
void FUN_006022e3(const Class_00409914 &tile, U32 player, S32 technology, S32 direction)
{
    EEUnitClass *unitClass;
    U32 i;
    std::vector<U2DPoint<S32> > tiles;
    std::vector<EEUnit *> units;
    std::vector<EEUnit *> walls;
    std::vector<EEUnit *> parts;
    GE3DPoint end(0.0f, 0.0f, 0.0f);
    EEPlayer *owner = EEWorld::DAT_00918300.GetPlayer(player);
    U2DPoint<S32> middle;
    GE3DPoint start(0.0f, 0.0f, 0.0f);
    float health = 1.0f;
    unitClass = EEUnitClass::FUN_005e7c16(owner->GetTechTree()->FUN_004019a1(technology)->mData->mObject);
    GETransformation place(true);

    middle.SetXY(tile.x, tile.y);
    SPEND(6, units.size());
    FUN_00602b38(middle, direction, tiles);
    FUN_0063646b(tiles, units);
    for (i = 0; i < units.size(); i++)
        if (units[i]->mClass->mIsInSet9)
            walls.push_back(units[i]);
    S32 part = 0;
    for (std::vector<EEUnit *>::iterator wall = walls.begin(); 4 >= part && wall != walls.end(); part++, ++wall) {
        health = MIN(health, (KEPT)(*wall)->mHitPoints / (*wall)->mUpgrade->mHitPoints);
        EEComplexUnit *made =
            (EEComplexUnit *)FUN_0062f192((EEComplexUnit *)*wall, owner->GetPlayerNumber(), unitClass);
        place = made->mModel.GetLocation();
        S32 animation = FUN_006029ef(place, direction, part);
        made->FUN_005f043b(place, true);
        made->FUN_005efd6d(animation, -1, false);
        made->SetUnknown270(direction);
        parts.push_back(made);
    }
    parts[4]->GetComplexUnit()->FUN_00616b0c(end);
    parts[0]->GetComplexUnit()->FUN_00616b0c(start);
    // on the ground of the lower end
    KEPT z = MIN(EEWorld::DAT_00918300.GetMap()->GetTerrainMesh().GetMeshZ(end.GetX(), end.GetY()),
                  EEWorld::DAT_00918300.GetMap()->GetTerrainMesh().GetMeshZ(start.GetX(), start.GetY()));
    end.SetZ(z);
    start.SetZ(z);
    parts[4]->GetComplexUnit()->FUN_005f033a(end, true);
    parts[0]->GetComplexUnit()->FUN_005f033a(start, true);
    parts[4]->GetComplexUnit()->FUN_005f0533(parts[0]->GetComplexUnit());
    parts[0]->mComplexUnit->FUN_005f0533(parts[3]->GetComplexUnit());
    parts[3]->GetComplexUnit()->FUN_005f0533(parts[1]->GetComplexUnit());
    parts[1]->GetComplexUnit()->FUN_005f0533(parts[2]->GetComplexUnit());
    parts[4]->GetComplexUnit()->FUN_005efcf0(kStateIdle);
    parts[0]->GetComplexUnit()->FUN_005efcf0(kStateIdle);
    parts[3]->GetComplexUnit()->FUN_005efcf0(kStateClosed);
    parts[1]->GetComplexUnit()->FUN_005efcf0(kStateClosed);
    parts.begin()[2]->GetComplexUnit()->FUN_005efcf0(kStateClosed);
    parts[2]->FUN_00616f30(URound(parts[2]->mUpgrade->mHitPoints * health));
    if (gUIManager->mUnknown13c && !EEWorld::DAT_00918300.mUnknownb97) {
        EEWorld::DAT_00918300.FUN_0053b8ac();
        owner->FUN_0055f8bb(false, true);
        owner->FUN_0055f947();
    }
#ifdef PORT
    ShowGateEnergy(parts[2]->GetComplexUnit());
#endif
}

EEUnit *EEUCGate::FUN_0061eb9d(const GETransformation &transformation, U32 player, bool isPreloading, EEUnit *after)
{
    return EEUCBuilding::FUN_0061eb9d(transformation, player, isPreloading, after);
}

EEUnit *EEUCGate::FUN_0061ed60(S32 x, S32 y, U32 player, bool isPreloading, EEUnit *after)
{
    return EEUCBuilding::FUN_0061ed60(x, y, player, isPreloading, after);
}

// The tiles around all its parts, but not where it stays open
void EEUCGate::FUN_00620a1c(EEUnit *unit, std::vector<U2DPoint<S32> > *tiles, bool isPastWalls, bool add)
{
    if (!add)
        tiles->clear();
    EEComplexUnit *part = unit->mComplexUnit;
    while (part->mUnknown1cc != NULL)
        part = part->mUnknown1cc;
    for (; part != NULL; part = part->mUnknown1d0)
        if (!FUN_00602d37(part))
            EEUnitClass::FUN_00620a1c(part, tiles, isPastWalls, true);
    FUN_00603883(*tiles, std::less<U2DPoint<S32> >(), EqualTo<U2DPoint<S32> >());
}

bool FUN_006028df(EEUnit *unit, S32 direction, U32 set, std::vector<EEUnit *> &units)
{
    std::vector<U2DPoint<S32> > tiles;
    std::vector<EEUnit *> others;
    bool result = true;

    FUN_00602b38(U2DPoint<S32>(unit->mTileX, unit->mTileY), direction, tiles);
    FUN_0063665f(tiles, set, units);
    for (std::vector<EEUnit *>::iterator i = units.begin(); result && i != units.end(); ++i)
        result = (*i)->mComplexUnit->mUnknown340 && (*i)->mHitPoints > 0;
    if (result && units.size() == kGateParts)
        result = FUN_006036c7(tiles);
    else {
        units.clear();
        result = false;
    }
    return result;
}

EEComplexUnit *FUN_006029a9(EEComplexUnit *unit)
{
    while (unit->mUnknown1cc != NULL)
        unit = unit->mUnknown1cc;
    return unit;
}

EEUnit *FUN_006029bc(std::vector<EEUnit *> &units)
{
    U32 index = units.size() / 2;

    if (units.size() % 2 == 0)
        index--;
    return units[index];
}

S32 FUN_006029ef(GETransformation &place, S32 direction, S32 part)
{
    S32 animation = 11;

    switch (part) {
    case 0:
        switch (direction) {
        case kGateAlongX:
            place.SetOrientationYPR(-1.5707964f, 0.0f, 0.0f);
            animation = 9;
            break;
        case kGateAlongY:
            place.SetOrientationYPR(0.0f, 0.0f, 0.0f);
            animation = 9;
            break;
        case kGateDownwards:
            place.SetOrientationYPR(0.7853982f, 0.0f, 0.0f);
            animation = 10;
            break;
        case kGateUpwards:
            place.SetOrientationYPR(-0.7853982f, 0.0f, 0.0f);
            animation = 10;
            break;
        }
        break;
    case 1:
    case 2:
    case 3:
        animation = 11;
        break;
    case 4:
        switch (direction) {
        case kGateAlongX:
            place.SetOrientationYPR(1.5707964f, 0.0f, 0.0f);
            animation = 9;
            break;
        case kGateAlongY:
            place.SetOrientationYPR(3.1415927f, 0.0f, 0.0f);
            animation = 9;
            break;
        case kGateDownwards:
            place.SetOrientationYPR(-2.3561945f, 0.0f, 0.0f);
            animation = 10;
            break;
        case kGateUpwards:
            place.SetOrientationYPR(2.3561945f, 0.0f, 0.0f);
            animation = 10;
            break;
        }
        break;
    }
    return animation;
}

EEComplexUnit *EEUCGate::FUN_00602af1(EEComplexUnit *unit, S32 part)
{
    EEComplexUnit *result = NULL;

    switch (part) {
    case 0:
        result = FUN_006030ea(unit);
        break;
    case 1:
        result = FUN_006030fc(unit);
        break;
    case 2:
        result = unit;
        break;
    case 3:
        result = FUN_00603123(unit);
        break;
    case 4:
        result = FUN_0060310e(unit);
        break;
    }
    return result;
}

void FUN_00602b38(const U2DPoint<S32> &middle, S32 direction, std::vector<U2DPoint<S32> > &tiles)
{
    S32 x = middle.GetX();
    S32 y = middle.GetY();

    switch (direction) {
    case kGateAlongX:
        tiles.push_back(U2DPoint<S32>(x - 2, y));
        tiles.push_back(U2DPoint<S32>(x - 1, y));
        tiles.push_back(U2DPoint<S32>(x, y));
        tiles.push_back(U2DPoint<S32>(x + 1, y));
        tiles.push_back(U2DPoint<S32>(x + 2, y));
        break;
    case kGateAlongY:
        tiles.push_back(U2DPoint<S32>(x, y - 2));
        tiles.push_back(U2DPoint<S32>(x, y - 1));
        tiles.push_back(U2DPoint<S32>(x, y));
        tiles.push_back(U2DPoint<S32>(x, y + 1));
        tiles.push_back(U2DPoint<S32>(x, y + 2));
        break;
    case kGateDownwards:
        tiles.push_back(U2DPoint<S32>(x + 2, y - 2));
        tiles.push_back(U2DPoint<S32>(x + 1, y - 1));
        tiles.push_back(U2DPoint<S32>(x, y));
        tiles.push_back(U2DPoint<S32>(x - 1, y + 1));
        tiles.push_back(U2DPoint<S32>(x - 2, y + 2));
        break;
    case kGateUpwards:
        tiles.push_back(U2DPoint<S32>(x - 2, y - 2));
        tiles.push_back(U2DPoint<S32>(x - 1, y - 1));
        tiles.push_back(U2DPoint<S32>(x, y));
        tiles.push_back(U2DPoint<S32>(x + 1, y + 1));
        tiles.push_back(U2DPoint<S32>(x + 2, y + 2));
        break;
    }
}

// Whether it's in the way
bool EEUCGate::FUN_00602d37(EEUnit *unit)
{
    return !FUN_00414bea((EEComplexUnit *)unit) && FUN_006029a9((EEComplexUnit *)unit)->GetState() != kStateClosed;
}

bool EEUCGate::FUN_00602d70(EEComplexUnit *unit)
{
    std::vector<EEComplexUnit *> units;
    GE3DPoint location(0.0f, 0.0f, 0.0f);
    EEUnitSet *set = DAT_00917570.FUN_0040dd73(kSet98);
    bool result = false;
    EEPlayer *player = unit->GetPlayer();

    unit->FUN_00616b0c(location);
    EEComplexUnit *next = unit->mUnknown1d0;
    EEComplexUnit *last = next->mUnknown1d0;
    FUN_00635f39(location, kSearchRadius, units);
    for (S32 i = units.size() - 1; i >= 0 && !result; i--) {
        EEComplexUnit *other = UnitAt(units, i);
        if (!set->FUN_0052bfa4(other->GetClass()->GetIndex()) || other->mHitPoints <= 0
            || player == other->GetPlayer() || !other->GetPlayer()->mIsEnemy[player->mPlayerNumber])
            result = false;
        else {
            float distance = other->mClass->mInnerCollisionSphere * 0.5f + kSpace;
            result = unit->FUN_00406d5e(other) <= distance || next->FUN_00406d5e(other) <= distance
                || last->FUN_00406d5e(other) <= distance;
        }
    }
    return result;
}

bool EEUCGate::FUN_00602ecd(EEComplexUnit *unit)
{
    std::vector<EEComplexUnit *> units;
    GE3DPoint location(0.0f, 0.0f, 0.0f);
    EEUnitSet *set = DAT_00917570.GetSet(kSet98);
    EEPlayer *player = unit->GetPlayer();
    bool result = false;

    unit->FUN_00616b0c(location);
    EEComplexUnit *next = unit->mUnknown1d0;
    EEComplexUnit *last = next->mUnknown1d0;
    FUN_00635f39(location, kSearchRadius, units);
    for (S32 i = units.size() - 1; i >= 0 && !result; i--) {
        EEComplexUnit *other = UnitAt(units, i);
        bool isFriend = other->GetPlayer() == player || !player->GetIsEnemy(other->GetPlayer()->GetPlayerNumber());
        if (other->mHitPoints <= 0
            || !(isFriend ? other->mUpgrade->mSpeed > 0.0f && (other->mClass->mTerrain & kUnitOnLand)
                          : set->FUN_0052bfa4(other->mClass->mIndex)))
            result = false;
        else {
            float distance = other->mClass->mInnerCollisionSphere * 0.5f + kSpace;
            result = unit->FUN_00406d5e(other) <= distance || next->FUN_00406d5e(other) <= distance
                || last->FUN_00406d5e(other) <= distance;
        }
    }
    return result;
}

bool FUN_00603069(const U2DPoint<S32> &tile, U32 &direction)
{
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    bool isFound = false;
    RTSTile *there = map->GetTile(tile.GetX(), tile.GetY());

    if (there != NULL)
        for (RTSTileUnit *i = there->mFirstUnit; i != NULL && !isFound; i = i->mNext) {
            EEUnit *unit = (EEUnit *)i->mUnit;
            if (unit != NULL && unit->mClass->mIsInSet9 && unit->mHitPoints > 0 && unit->mLink != NULL
                && unit->mComplexUnit->mUnknown33d) {
                isFound = true;
                direction = unit->mComplexUnit->mUnknown270;
            }
        }
    return isFound;
}

EEComplexUnit *EEUCGate::FUN_006030ea(EEComplexUnit *unit)
{
    return FUN_0060310e(unit)->mUnknown1cc;
}

EEComplexUnit *EEUCGate::FUN_006030fc(EEComplexUnit *unit)
{
    return FUN_00603123(unit)->mUnknown1cc;
}

EEComplexUnit *EEUCGate::FUN_0060310e(EEComplexUnit *unit)
{
    while (unit->mUnknown1d0 != NULL)
        unit = unit->mUnknown1d0;
    return unit;
}

EEComplexUnit *EEUCGate::FUN_00603123(EEComplexUnit *unit)
{
    return FUN_006030ea(unit)->mUnknown1cc;
}

void FUN_00603135(EEPlayer *player, U32 set)
{
    std::vector<EEUnit *> units;

    FUN_006363cd(set, player->mPlayerNumber, units);
    for (std::vector<EEUnit *>::iterator i = units.begin(); i != units.end(); ++i) {
        EEComplexUnit *unit = (*i)->mComplexUnit;
        if (unit != NULL) {
            unit->FUN_004ad296(DAT_009416d0);
            unit->SetUnknown33d(false);
            unit->SetUnknown270(0);
        }
    }
}

void EEUCGate::FUN_0061ad41(EEComplexUnit *unit)
{
    float volume;
    float pan;
    float pitch;

    switch (unit->GetState()) {
    case kStateOpen:
        unit->mUnknown1d0->FUN_005efcf0(kStateOpen);
        unit->mUnknown1d0->mUnknown1d0->FUN_005efcf0(kStateOpen);
        break;
    case kStateClosed:
        unit->mUnknown1d0->FUN_005efcf0(kStateClosed);
        unit->mUnknown1d0->mUnknown1d0->FUN_005efcf0(kStateClosed);
        break;
    case kStateOpening: {
        EESoundObject *sound = EESoundObject::FUN_00405a58(kGateSound);
        if (sound != NULL) {
            FUN_0061e737(unit, sound, &volume, &pan, &pitch);
            sound->FUN_004d4a69(volume, pan, pitch);
        }
        unit->mUnknown1d0->FUN_005efcf0(kStateOpening);
        unit->mUnknown1d0->mUnknown1d0->FUN_005efcf0(kStateOpening);
        break;
    }
    case kStateClosing: {
        EESoundObject *sound = EESoundObject::FUN_00405a58(kGateSound);
        if (sound != NULL) {
            FUN_0061e737(unit, sound, &volume, &pan, &pitch);
            sound->FUN_004d4a69(volume, pan, pitch);
        }
        unit->mUnknown1d0->FUN_005efcf0(kStateClosing);
        unit->mUnknown1d0->mUnknown1d0->FUN_005efcf0(kStateClosing);
        break;
    }
    default:
        EEUCBuilding::FUN_0061ad41(unit);
        break;
    }
}

void EEUCGate::FUN_0062113b(EEComplexUnit *unit)
{
    EEUCBuilding::FUN_0062113b(unit);
    EEUCGate *gate = dynamic_cast<EEUCGate *>(unit->mClass);
    if (unit->mUnknown1cc == NULL && unit->mUnknown1d0 != NULL) {
        unit->FUN_005efcf0(kStateClosed);
        FUN_0061ad41(unit);
    }
}

void FUN_0060331e(EEPlayer *player, U32 set)
{
    std::vector<EEUnit *> walls;
    std::vector<EEUnit *> alongX;
    std::vector<EEUnit *> alongY;
    std::vector<EEUnit *> downwards;
    std::vector<EEUnit *> upwards;

    FUN_00603135(player, set);
    FUN_006363cd(set, player->mPlayerNumber, walls);
    for (std::vector<EEUnit *>::iterator i = walls.begin(); i != walls.end(); ++i) {
        bool isAlongX = FUN_006028df(*i, kGateAlongX, set, alongX);
        bool isAlongY = FUN_006028df(*i, kGateAlongY, set, alongY);
        bool isDownwards = FUN_006028df(*i, kGateDownwards, set, downwards);
        bool isUpwards = FUN_006028df(*i, kGateUpwards, set, upwards);
        if (isAlongX ^ isAlongY ^ isDownwards ^ isUpwards) {
            if (isAlongX) {
                EEComplexUnit *unit = FUN_006029bc(alongX)->mComplexUnit;
                if (!unit->mUnknown33d) {
                    unit->FUN_004ad296(DAT_009416e0);
                    unit->SetUnknown33d(true);
                    unit->SetUnknown270(kGateAlongX);
                }
            } else if (isAlongY) {
                EEComplexUnit *unit = FUN_006029bc(alongY)->mComplexUnit;
                if (!unit->mUnknown33d) {
                    unit->FUN_004ad296(DAT_009416e0);
                    unit->SetUnknown33d(true);
                    unit->SetUnknown270(kGateAlongY);
                }
            } else if (isDownwards) {
                EEComplexUnit *unit = FUN_006029bc(downwards)->mComplexUnit;
                if (!unit->mUnknown33d) {
                    unit->FUN_004ad296(DAT_009416e0);
                    unit->SetUnknown33d(true);
                    unit->SetUnknown270(kGateDownwards);
                }
            } else if (isUpwards) {
                EEComplexUnit *unit = FUN_006029bc(upwards)->mComplexUnit;
                if (!unit->mUnknown33d) {
                    unit->FUN_004ad296(DAT_009416e0);
                    unit->SetUnknown33d(true);
                    unit->SetUnknown270(kGateUpwards);
                }
            }
        }
        alongX.clear();
        alongY.clear();
        downwards.clear();
        upwards.clear();
    }
}

S32 EEUCGate::FUN_0061b677(EEComplexUnit *unit, U32 trigger)
{
    S32 result = 0;
    bool isTrue = false;

    switch (trigger) {
    case kTriggerIsOpen:
        isTrue = unit->mUnknown228 == kOpen;
        break;
    case kTriggerIsClosed:
        isTrue = unit->mUnknown228 == 0.0f;
        break;
    case kTriggerLocked:
        isTrue = unit->mUnknown33c;
        break;
    case kTriggerNotLocked:
        isTrue = !unit->mUnknown33c;
        break;
    case kTriggerSpecialUnitInOpeningRange:
        isTrue = FUN_00602d70(unit);
        break;
    case kTriggerSpecialUnitNotInOpeningRange:
        isTrue = !FUN_00602d70(unit);
        break;
    case kTriggerUnitInOpeningRange:
        isTrue = FUN_00602ecd(unit);
        break;
    case kTriggerUnitNotInOpeningRange:
        isTrue = !FUN_00602ecd(unit);
        break;
    default:
        result = EEUCBuilding::FUN_0061b677(unit, trigger);
        break;
    }
    if (isTrue)
        result = 1;
    return result;
}

bool FUN_006036c7(const std::vector<U2DPoint<S32> > &tiles)
{
    bool result = false;
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    float lowest = 100.0f;
    float highest = -100.0f;
    bool canBuild = true;

    for (std::vector<U2DPoint<S32> >::const_iterator i = tiles.begin(); canBuild && i != tiles.end(); ++i) {
        S32 why = map->FUN_00517c10(i->GetX(), i->GetY());
        if (map->FUN_0040dd00(*i) != NULL) {
            KEPT z = map->FUN_0060427f(i->GetX(), i->GetY());
            if (lowest >= z)
                lowest = z;
            z = map->FUN_006040f1(i->GetX(), i->GetY());
            if (highest <= z)
                highest = z;
            canBuild = why == 0 || why == 2;
        } else
            canBuild = false;
    }
    if (canBuild)
        result = highest - lowest <= kSteepest;
    return result;
}

void EEUCGate::FUN_00604e69(EEComplexUnit *unit)
{
    U32 state = unit->GetState();

    if (unit->mUnknown1cc == NULL && unit->mUnknown1d0 != NULL
        && (state == kStateOpening || state == kStateClosing)) {
        double opening = unit->mUnknown228;     // a float here is stored on the way
        if (state == kStateOpening) {
            opening += kOpeningStep;
            if (kOpen < opening)
                opening = kOpen;
        } else {
            opening -= kOpeningStep;
            if (kClosed > opening)
                opening = kClosed;
        }
        float all = (KEPT)opening;
        unit->SetUnknown228(all);
        FUN_006030ea(unit)->SetUnknown228(all);
        FUN_0060310e(unit)->SetUnknown228(all);
    }
    EEUCBuilding::FUN_00604e69(unit);
}

bool EEUCGate::FUN_00414c14(EEComplexUnit *unit)
{
    EEComplexUnit *next = unit->mUnknown1d0;

    return next != NULL && next->mUnknown1d0 == NULL && unit->mUnknown1cc != NULL;
}

bool EEUCGate::FUN_00414bea(EEComplexUnit *unit)
{
    return (unit->mUnknown1d0 == NULL && unit->mUnknown1cc != NULL) || FUN_00414c14(unit);
}
