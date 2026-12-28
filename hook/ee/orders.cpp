// Orders at random (docs/REPLAY.md, "At random"): what a person's machine could
// send, for units, places and technologies that are there. What only the
// interface keeps from crashing the original (docs/BUGS.md) isn't sent.

#include <windows.h>
#include "replay.h"
#include "../../src/ee/EEButtonObject.h"
#include "../../src/ee/EEComplexUnit.h"
#include "../../src/ee/EEMap.h"
#include "../../src/ee/EEMessage.h"
#include "../../src/ee/EEPlayer.h"
#include "../../src/ee/EESavedGroup.h"
#include "../../src/ee/EETechTree.h"
#include "../../src/ee/EEUnit.h"
#include "../../src/ee/EEUnitClass.h"
#include "../../src/ee/EEWorld.h"

static const U32 MOST = 512;            // own units looked at

static U32 g_random;                    // the generator
static bool g_begun;
static RandomOrder *g_order;            // the one that's being written
static RandomOrder *g_end;
static const bool *g_without;
static EEUnit *g_own[MOST];
static U32 g_ownCount;

static U32 below(U32 count)
{
    g_random = g_random * 1103515245 + 12345;
    return count ? (g_random >> 8) % count : 0;
}

static bool chance(U32 percent) { return below(100) < percent; }

static void put_byte(U32 value) { g_order->bytes[g_order->size++] = (unsigned char)value; }

static void put_long(U32 value)
{
    *(U32 *)(g_order->bytes + g_order->size) = value;
    g_order->size += 4;
}

static void put_float(float value) { put_long(*(U32 *)&value); }

static bool begin(U32 type)
{
    if (g_order == g_end || g_without[type])
        return false;
    g_order->size = 0;
    put_byte(0);
    put_byte(type);
    put_byte(0xff);
    put_byte(0xfe);
    put_byte(0);              // the selection's serial: whoever sends it knows
    return true;
}

static void done() { g_order++; }

static void plain(U32 type)
{
    if (begin(type))
        done();
}

static void byte_order(U32 type, U32 value)
{
    if (begin(type)) {
        put_byte(value);
        done();
    }
}

static void number(U32 type, U32 value)
{
    if (begin(type)) {
        put_long(value);
        done();
    }
}

static void unit_flag(U32 type, U32 unit, bool flag)
{
    if (begin(type)) {
        put_long(unit);
        put_byte(flag);
        done();
    }
}

// Not a shot in flight, which is one, too, but which nobody can select
static bool is_shot(S32 type)
{
    return type == kClassProjectile || type == kClassBomb || type == kClassMissile || type == kClassTorpedo;
}

static bool alive(const EEUnit *unit)
{
    return unit && unit->mComplexUnit && unit->mHitPoints > 0 && !unit->mIsQueuedForDeletion && unit->mTile
        && unit->mComplexUnit->GetAction()       // made in this tick, it has none yet
        && !is_shot(unit->mClass->GetClassType());
}

static bool is_building(const EEUnit *unit)
{
    S32 type = unit->mClass->GetClassType();
    return type == kClassBuilding || type == kClassBuilding19 || type == kClassNavalBuilding;
}

static bool is_citizen(const EEUnit *unit)
{
    S32 type = unit->mClass->GetClassType();
    return type == kClassLandCitizen || type == kClassNavalCitizen;
}

static EEUnit *own() { return g_ownCount ? g_own[below(g_ownCount)] : NULL; }

// Somebody else's: any other player's
static EEUnit *others(U32 player)
{
    EEWorld &world = EEWorld::DAT_00918300;
    U32 number = 1 + below(world.mPlayerCount - 1), count = 0;
    EEUnit *unit;
    if (number == player || world.mPlayerCount < 3 && chance(50))
        return NULL;
    for (unit = (EEUnit *)world.GetPlayer(number)->mFirstUnit; unit; unit = (EEUnit *)unit->mNext)
        count += alive(unit);
    count = below(count);
    for (unit = (EEUnit *)world.GetPlayer(number)->mFirstUnit; unit; unit = (EEUnit *)unit->mNext)
        if (alive(unit) && !count--)
            return unit;
    return NULL;
}

// A tree, a mine, an animal
static EEUnit *natures()
{
    for (U32 i = 0; i < 50; i++) {
        EEUnit *unit = EEWorld::DAT_00918300.GetUnit(below(1500));
        if (unit && unit->mTile && unit->mResourceAmount > 0)
            return unit;
    }
    return NULL;
}

// A place on the map near a unit
static void place(const EEUnit *unit, U32 around, float &x, float &y)
{
    x = unit->mTileX + 0.5f;
    y = unit->mTileY + 0.5f;
    for (U32 i = 0; i < 20; i++) {
        S32 toX = unit->mTileX + (S32)below(2 * around + 1) - (S32)around;
        S32 toY = unit->mTileY + (S32)below(2 * around + 1) - (S32)around;
        if (toX >= 0 && toY >= 0 && EEWorld::DAT_00918300.GetMap()->GetTile(toX, toY)) {
            x = toX + 0.5f;
            y = toY + 0.5f;
            return;
        }
    }
}

// Whether a button shows it: scaffolding, foundations and the like have a blank one, and the original
// crashes if a citizen is to build them
static bool is_shown(EEPlayer *player, S32 id)
{
    const S32 BLANK = 11;               // dbtechtree.button
    EETechTreeNode *node = player->mTechTree->FUN_004019a1(id);
    return node && node->mButton && node->mButton != EEButtonObject::FUN_005bb037(BLANK);
}

// Something the unit's kind may make or find out; mostly what it can have now
static bool technology(EEPlayer *player, const EEUnit *unit, S32 &id)
{
    bool any = chance(5);
    for (U32 i = 0; i < 4000; i++) {
        id = (1 + below(14)) * 1000 + below(100);
        EETechTreeNode *node = player->mTechTree->FUN_004019a1(id);
        if (is_shown(player, id) && node->FUN_005befcb(unit->mClass->GetIndex()) && (any || node->FUN_005be746()))
            return true;
    }
    return false;
}

static void building_order(EEPlayer *player, EEUnit *unit, bool isLate)
{
    float x, y;
    S32 id;
    U32 what = below(100);
    EEUnit *target;
    if (what < 55) {
        if (technology(player, unit, id) && begin(kEEMResearchTechnology)) {
            put_long(unit->mUnitID);
            put_long(id);
            put_byte(chance(10));
            done();
        }
    } else if (what < 70) {
        if (isLate && chance(90))           // a crash if the building is gone by then
            return;
        target = chance(60) ? NULL : chance(50) ? natures() : chance(50) ? own() : others(player->mPlayerNumber);
        place(target ? target : unit, 12, x, y);
        if (begin(kEEMSetRallyGoal)) {
            put_float(x);
            put_float(y);
            put_long(target ? target->mUnitID : 0xffffffff);
            put_long(unit->mUnitID);
            put_byte(chance(20));
            done();
        }
    } else if (what < 75) {
        if (technology(player, unit, id) && begin(kEEMRemoveTechnology)) {
            put_long(unit->mUnitID);
            put_long(id);
            put_byte(chance(50));
            put_byte(chance(20));
            done();
        }
    } else if (what < 82) {
        place(unit, 10, x, y);
        if (begin(kEEMUnloadTransport)) {
            put_long(0);
            put_long((S32)x);
            put_long((S32)y);
            done();
        }
    } else if (what < 90) {
        target = others(player->mPlayerNumber);
        if (unit->mClass->GetIndex() != kUnitAirport)
            return;
        place(target ? target : unit, 20, x, y);
        if (begin(kEEMSetAirportCommand)) {
            put_float(x);
            put_float(y);
            put_long(8 + below(8));
            put_long(target && chance(50) ? target->mUnitID : 0xffffffff);
            put_byte(chance(30));
            done();
        }
    } else if (what < 93) {
        unit_flag(kEEMSmartFarmers, unit->mUnitID, chance(20));
    } else if (what < 96) {
        number(kEEMReplantFarms, unit->mUnitID);
    } else if (what < 98) {
        plain(kEEMSelfDestruct);
    } else {
        byte_order(kEEMKillUnit, 0);
    }
}

static void citizen_order(EEPlayer *player, EEUnit *unit)
{
    float x, y;
    S32 id;
    U32 what = below(100);
    EEUnit *target;
    if (what < 40) {
        if (!technology(player, unit, id))
            return;
        place(unit, 14, x, y);
        if (player->mTechTree->GetKindOf(id) == kTechWall) {
            if (begin(kEEMBuildWall)) {
                put_float(x);
                put_float(y);
                place(unit, 14, x, y);
                put_float(x);
                put_float(y);
                put_long(id);
                put_long(player->mPlayerNumber);
                done();
            }
        } else if (begin(kEEMBuildUnit)) {
            put_float(x);
            put_float(y);
            put_long(id);
            put_byte(chance(20));
            done();
        }
    } else if (what < 75) {
        target = natures();
        if (target)
            unit_flag(kEEMGatherResource, target->mUnitID, chance(20));
    } else if (what < 90) {
        target = own();
        if (is_building(target))
            unit_flag(kEEMRepairUnit, target->mUnitID, chance(20));
    } else {
        target = own();
        if (is_building(target))
            number(kEEMDropoffResource, target->mUnitID);
    }
}

static void army_order(EEPlayer *player, EEUnit *unit)
{
    float x, y;
    S32 id;
    U32 what = below(100);
    S32 type = unit->mClass->GetClassType();
    EEUnit *target = others(player->mPlayerNumber);
    if (chance(8)) {
        U32 points = below(4);
        for (; points; points--) {
            place(unit, 15, x, y);
            if (begin(kEEMAddPatrolPoint)) {
                put_float(x);
                put_float(y);
                done();
            }
        }
        if (chance(50))
            number(kEEMPatrol, 0xffffffff);         // the nearest of the town's
    } else if (type == kClassAirplane && chance(30)) {
        place(target ? target : unit, 10, x, y);
        if (begin(kEEMScrambleAircraft)) {
            put_long((S32)x);
            put_long((S32)y);
            put_long(unit->mUnitID);
            done();
        }
    } else if (what < 35) {
        if (target)
            unit_flag(kEEMAttackUnit, target->mUnitID, chance(25));
    } else if (what < 45) {
        place(target ? target : unit, 6, x, y);
        if (begin(kEEMAttackGround)) {
            put_float(x);
            put_float(y);
            done();
        }
    } else if (what < 50) {
        plain(kEEMExplore);
    } else if (what < 58) {
        if (begin(kEEMChangeFormation)) {
            put_long(below(8));
            put_byte(chance(50));
            done();
        }
    } else if (what < 66) {
        number(kEEMSetUnitBehavior, below(6));
    } else if (what < 76) {
        target = own();
        if (!is_building(target) && begin(kEEMLoadTransport)) {
            put_long(target->mUnitID);
            put_long(0xffffffff);
            put_byte(0);
            done();
        }
    } else if (what < 82) {
        place(unit, 15, x, y);
        if (begin(kEEMUnloadTransport)) {
            put_long(0);
            put_long((S32)x);
            put_long((S32)y);
            done();
        }
    } else if (what < 87) {
        number(kEEMHealUnit, own()->mUnitID);
    } else if (what < 94) {
        if (type == kClassAirplane || type == kClassHelicopter) {
            target = own();
            unit_flag(kEEMReturnToBase, target->mUnitID, chance(50));
        } else if (technology(player, unit, id)) {        // what a priest or prophet does
            if (!target)
                target = own();
            if (begin(kEEMCastCalamity)) {
                put_long(unit->mUnitID);
                put_long(chance(60) ? target->mUnitID : 0xffffffff);
                put_long(target->mTileX);
                put_long(target->mTileY);
                put_long(id);
                done();
            }
        }
    } else if (what < 97) {
        plain(kEEMDisband);
    } else {
        byte_order(kEEMKillUnit, chance(20));
    }
}

static void any_order(EEPlayer *player, EEUnit *unit)
{
    float x, y;
    U32 i, what = below(100);
    EEUnit *target;
    if (what < 45) {
        target = chance(80) ? unit : others(player->mPlayerNumber);
        place(target ? target : unit, chance(70) ? 12 : 50, x, y);
        if (begin(kEEMPathTo)) {
            put_float(below(628) * 0.01f);
            put_float(x);
            put_float(y);
            for (i = 0; i < 4; i++)
                put_byte(chance(i == 3 ? 80 : 20));
            done();
        }
    } else if (what < 50) {
        plain(kEEMHaltSelectedGroup);
    } else if (what < 55) {
        plain(kEEMStopActiveGroup);
    } else if (what < 60) {
        byte_order(kEEMSavedGroupCreate, below(10));
    } else if (what < 61) {
        byte_order(kEEMSavedGroupClear, below(10));
    } else if (what < 62) {
        if (!is_building(unit))             // a rally order for an empty selection is a crash
            number(kEEMRemoveUnitFromSelectedGroup, unit->mUnitID);
    } else if (what < 70) {
        target = own();
        if (begin(kEEMLoadGarrison)) {
            put_long(target->mUnitID);
            put_long(0);
            put_byte(0);
            done();
        }
    } else if (what < 80) {
        if (begin(kEEMImproveUnit)) {
            put_long(unit->mUnitID);
            put_long(below(12));
            done();
        }
    } else if (what < 82) {
        if (begin(kEEMRemoveImprovement)) {
            put_long(unit->mUnitID);
            put_long(below(12));
            done();
        }
    } else if (what < 86) {
        number(kEEMEnterShiftMode, 0);
    } else if (what < 94) {
        number(kEEMExitShiftMode, 0);
    } else if (what < 96) {
        if (begin(kEEMSetDiplomaticStance)) {
            i = 1 + below(EEWorld::DAT_00918300.mPlayerCount - 1);
            put_long(i == player->mPlayerNumber ? 1 + i % (EEWorld::DAT_00918300.mPlayerCount - 1) : i);
            put_long(below(2));
            done();
        }
    } else {
        if (begin(kEEMSendFlare)) {
            put_long(unit->mTileX);
            put_long(unit->mTileY);
            done();
        }
    }
}

// A unit or building out of nothing, near one of the player's
static void new_unit(EEPlayer *player, const EEUnit *near_)
{
    float x, y;
    for (U32 i = 0; i < 100; i++) {
        U32 kind = below(kUnitClassCount);
        EEUnitClass *unitClass = EEUnitClass::DAT_009418a0[kind];
        if (!unitClass)
            continue;
        S32 type = unitClass->GetClassType();
        bool swims = type == kClassNaval || type == kClassSubmergedNaval || type == kClassNavalPriest
            || type == kClassNavalTransport || type == kClassNavalCitizen;
        if (type == kClassAmbient || type == kClassResource || is_shot(type)
            || type > kClassNavalCitizen || !is_shown(player, unitClass->mTech))
            continue;
        place(near_, 20, x, y);
        if (EEWorld::DAT_00918300.FUN_004ac74e((U32)x, (U32)y) != (swims || type == kClassNavalBuilding))
            continue;
        if (begin(kEEMHackANewUnit)) {
            put_long(kind);
            put_float(x);
            put_float(y);
            put_byte(player->mPlayerNumber);
            done();
        }
        return;
    }
}

unsigned random_orders(unsigned seed, const bool *without, bool isLate, RandomOrder *out, unsigned room)
{
    EEPlayer *player = EEWorld::DAT_00918300.GetOwnPlayer();
    EEUnit *unit;
    U32 i;
    if (!g_begun) {
        g_begun = true;
        g_random = seed * 7919 + player->mPlayerNumber * 104729;
    }
    g_order = out;
    g_end = out + room;
    g_without = without;
    g_ownCount = 0;
    for (unit = (EEUnit *)player->mFirstUnit; unit && g_ownCount < MOST; unit = (EEUnit *)unit->mNext)
        if (alive(unit))
            g_own[g_ownCount++] = unit;
    if (!g_ownCount)
        return 0;
    if (chance(2) && begin(kEEMAddRemoveResources)) {
        put_long(5000);
        put_long(player->mPlayerNumber);
        put_long(2 + below(5));
        put_byte(1);
        done();
    }
    if (chance(6))
        new_unit(player, own());
    if (chance(5))
        byte_order(kEEMSavedGroupAddSelection, below(10));
    if (chance(1) && begin(kEEMPayTribute)) {
        for (i = 0; i < 5; i++)
            put_long(chance(40) ? below(200) : 0);
        i = 1 + below(EEWorld::DAT_00918300.mPlayerCount - 1);
        put_byte(i);
        done();
    }
    EEUnit *first = own();
    bool isSaved = false;
    if (isLate || begin(kEEMSelectTheseUnits)) {
        U32 ids[24], count = 0, most = chance(40) ? 1 : 1 + below(isLate ? 8 : 24);
        bool mixed = chance(15);
        ids[count++] = first->mUnitID;
        for (i = 0; i < g_ownCount && count < most; i++)
            if (g_own[i] != first && (mixed ? !is_building(g_own[i]) && !is_building(first) : g_own[i]->mClass == first->mClass))
                ids[count++] = g_own[i]->mUnitID;
        U32 group = below(10);
        isSaved = chance(8) && player->mSavedGroups[group]->FUN_0055d82a() > 0;
        if (isSaved) {                  // one that was saved, in its place. An empty one crashes the panel
            if (begin(kEEMSavedGroupSelect)) {
                put_byte(group);
                put_byte(chance(30));
                done();
            }
        } else if (isLate) {                   // these look whether the unit is still there
            for (i = 0; i < count; i++)
                number(i ? kEEMAlwaysAddUnitToSelectedGroup : kEEMSelectUnit, ids[i]);
        } else {
            put_long(count);
            for (i = 0; i < count; i++)
                put_long(ids[i]);
            done();
        }
    }
    for (i = 1 + below(3); i; i--) {
        if (isSaved || chance(25))
            any_order(player, first);
        else if (is_building(first))
            building_order(player, first, isLate);
        else if (is_citizen(first))
            citizen_order(player, first);
        else
            army_order(player, first);
    }
    return g_order - out;
}
