#include "EEAMouseClick.h"

#include "../lle/NESynchronousCommunications.h"
#include "EEComplexUnit.h"
#include "EEDoppelganger.h"
#include "EEEffect.h"
#include "EEEffectManager.h"
#include "EEGraphicEffect.h"
#include "EEHerd.h"
#include "EEMap.h"
#include "EEMessages.h"
#include "EEMouse.h"
#include "EEPlayer.h"
#include "EESelectedGroup.h"
#include "EETile.h"
#include "EEUnitClass.h"
#include "EEUnitPicker.h"
#include "EEUserInterface.h"
#include "EEWorld.h"
#include "Passable.h"
#include "UnitClassRows.h"
#include "UnitFunctions.h"
#include "EmpireEarth.h"
#ifdef PORT
#include "../../port/Comforts.h"
#include "../common/Look.h"
#endif

EEAMouseClick::EEAMouseClick() : mMessage(NULL)
{
}

void EEAMouseClick::FUN_0040164c()
{
    if (mMessage != NULL) {
        EEWorld::DAT_00918300.GetOwnPlayer()->mStatistics.FUN_0055dbcf(21, 1);
        DAT_0091984c->ProcessLocalUserInput(mMessage, kNESlotAll);
        mMessage = NULL;
    }
}

NEMessage *EEAMouseClick::FUN_00403ade(EEGroup *selection, U32 kind, U32 unitID)
{
    NEMessage *message = NULL;
    S32 classType = 30;

    if (selection != NULL) {
        switch (kind) {
        case 0x80:
            classType = 17;
            break;
        case 0x100:
            classType = 16;
            break;
        case 0x200:
            classType = 18;
            break;
        case 0x4000:
            classType = 29;
            break;
#ifdef PORT
        case 0x10000:
            classType = kClassSpaceTransport;
            break;
#endif
        }
        EEComplexUnit *transport = selection->FUN_005f658e(classType);
        if (transport != NULL) {
            U32 transportID = transport->mUnitID;
            if (transportID == unitID && transport->GetUnknown340()) {
                if (selection->FUN_0055d82a() > 1)
                    message = new EEMLoadTransport(transportID, kNoUnit, false);
            } else {
                EEUnit *unit = EEWorld::DAT_00918300.GetUnit(unitID);
                if (unit != NULL && unit->mClass == transport->mClass && selection->FUN_0055d82a() > 1
                    && unit->mLink != NULL && unit->mComplexUnit->GetUnknown340())
                    message = new EEMLoadTransport(unitID, kNoUnit, false);
                else if (transport->GetUnknown340())
                    message = new EEMLoadTransport(transportID, unitID, false);
            }
        }
    }
    return message;
}

void EEAMouseClick::FUN_00403c1e(U32 flags)
{
    NEMessage *message;
    EEUnit *unit = EEUnitPicker::DAT_009125d8.FUN_0050ec37(gMouse->mPosition, 0);

    if (unit != NULL) {
        if (flags & kAdds)
            message = new EEMAlwaysAddUnitToSelectedGroup(unit->GetUnitID());
        else if (flags & kAddsOrRemoves)
            message = new EEMAddUnitToSelectedGroup(unit->GetUnitID());
        else
            message = new EEMSelectUnit(unit->GetUnitID());
        unit->FUN_004fcad3();
    } else {
        if (flags != 0)
            return;
        message = new EEMUnselectAllUnits();
    }
    if (message != NULL) {
        mMessage = message;
        gUserInterfaceThread->FUN_0066192f(this);
    }
}

void EEAMouseClick::FUN_00403cf1(float x, float y, bool isOnMap, U32 flags, bool shouldFace, float yaw,
                                 bool useGroupMovement)
{
    std::vector<U2DPoint<S32> > tiles;
    std::vector<EEComplexUnit *> farms;
    GE3DPoint location(0.0f, 0.0f, 0.0f);
    GE2DPoint mouse(0.0f, 0.0f);
    Passable_0061e60c passable;
    EEPlayer *player = EEWorld::DAT_00918300.GetOwnPlayer();
    EEGroup *selection = player->mPredictedSelection;
    EEComplexUnit *selected = NULL;
    RTSTile *tile = NULL;
    U32 kinds = selection->mUnknown38;
    NEMessage *message = NULL;
    EEUnit *unit = NULL;
    U32 count = selection->FUN_0055d82a();
    bool isQueued = (flags & kIsQueued) != 0;
    bool isNotForced = (flags & kIsNotForced) != 0;
    bool hasCitizens = (kinds & 1) != 0;
    bool waterToo = false;
    bool isRallying = true;
    float toX;
    float toY;
    S32 tileX;
    S32 tileY;
    EEDoppelganger *doppelganger;
    U32 numDoppelgangers;
    U32 i;

    mouse = gMouse->GetLocation();
    if (count > 0) {
        if (!useGroupMovement) {
            if (selection->FUN_005f65eb(2) == count && selection->mUnknown38 == 0x10) {
                for (i = 0; i < selection->FUN_0055d82a() && isRallying; i++) {
                    EEComplexUnit *building = selection->FUN_0055d81b(i);
                    S32 index = building != NULL ? building->GetClass()->GetIndex() : 0;
                    isRallying = index == kSettlement || index == kCapitol || index == kTownCenter;
                }
                unit = EEUnitPicker::DAT_009125d8.FUN_0050ec37(mouse, hasCitizens || isRallying);
                if (unit != NULL
                    && (unit->GetPlayer()->GetPlayerNumber() != 0 || unit->GetComplexUnit() == NULL
                        || !EEHerd::FUN_0049e237(unit->GetComplexUnit()))
                    && !FUN_00631b64(unit, player, true)) {
                    if (FUN_00631ab5(unit, player)) {
                        tile = unit->GetTile();
                        if (tile != NULL) {
                            doppelganger = NULL;
                            i = 0;
                            numDoppelgangers = ((EETile *)tile)->FUN_00404c70();
                            for (; i < numDoppelgangers; i++) {
                                if (((EETile *)tile)->GetDoppelganger(i)->GetPlayer() == player) {
                                    doppelganger = ((EETile *)tile)->GetDoppelganger(i);
                                    if (doppelganger->GetUnit() == unit)
                                        goto rallyUnitKnown;
                                }
                            }
                            if (doppelganger != NULL) {
                                unit->FUN_004fcad3();
                                unit = doppelganger->GetUnit();
                                if (unit != NULL)
                                    unit->Reference();
                                goto rallyUnitKnown;
                            }
                        }
                    }
                    unit->FUN_004fcad3();
                    unit = NULL;
                }
rallyUnitKnown:
                if (selection->FUN_00404ac4(kDock) > 0)
                    waterToo = true;
                if (FUN_0066322b(mouse, tile, tileX, tileY, waterToo) && FUN_006631f5(selected)
                    && selected->GetClass()->mField_234) {
                    EEComplexUnit *building = selected->GetComplexUnit();
                    U32 targetID = unit != NULL ? unit->GetUnitID() : kNoUnit;
                    DAT_0091984c->ProcessLocalUserInput(
                        new EEMSetRallyGoal(building->GetUnitID(), GE2DPoint(x, y), targetID, isQueued), kNESlotAll);
#ifdef PORT
                    ComfortsSetRallyOfOthers(*building, GE2DPoint(x, y), targetID, isQueued);
#endif
                }
            } else {
                unit = EEUnitPicker::DAT_009125d8.FUN_0050ec37(mouse, hasCitizens);
                if (unit != NULL
                    && (unit->GetPlayer()->GetPlayerNumber() != 0 || unit->GetComplexUnit() == NULL
                        || !EEHerd::FUN_0049e237(unit->GetComplexUnit()))
                    && !FUN_00631b64(unit, player, true)) {
                    if (FUN_00631ab5(unit, player)) {
                        tile = unit->GetTile();
                        if (tile != NULL) {
                            doppelganger = NULL;
                            i = 0;
                            numDoppelgangers = ((EETile *)tile)->FUN_00404c70();
                            for (; i < numDoppelgangers; i++) {
                                if (((EETile *)tile)->GetDoppelganger(i)->GetPlayer() == player) {
                                    doppelganger = ((EETile *)tile)->GetDoppelganger(i);
                                    if (doppelganger->GetUnit() == unit)
                                        goto unitKnown;
                                }
                            }
                            if (doppelganger != NULL) {
                                unit->FUN_004fcad3();
                                unit = doppelganger->GetUnit();
                                if (unit != NULL)
                                    unit->Reference();
                                goto unitKnown;
                            }
                        }
                    }
                    unit->FUN_004fcad3();
                    unit = NULL;
                }
unitKnown:
                if (unit == NULL && hasCitizens == true && isOnMap) {
                    if (FUN_0066322b(mouse, tile, tileX, tileY, false) && tile != NULL && tile->FUN_00404a8a(player))
                        for (RTSTUnitList *at = tile->mFirstUnit; at != NULL; at = at->mNext)
                            if (((EEUnit *)at->mUnit)->GetClass()->mUnknown619) {
                                unit = (EEUnit *)at->mUnit;
                                unit->Reference();
                                break;
                            }
                }
                if (unit != NULL && unit->GetClass()->mUnknown619 && !hasCitizens) {
                    passable = selection->FUN_005f6454();
                    if (passable.mIsPassable[4] == true) {
                        unit->FUN_004fcad3();
                        unit = NULL;
                    }
                }
                if (unit != NULL && (unit->mLink == NULL || !IS_UNTOUCHABLE(unit->GetComplexUnit()))) {
                    if (EEUUGetIsUnitClassTargetable(unit->mClass)) {
                        EEPlayer *owner = unit->GetPlayer();
                        EEUnitClass *unitClass = unit->GetClass();
                        EEComplexUnit *citizen = selection->FUN_005f65b7(1);
                        EEComplexUnit *fisher = selection->FUN_005f65b7(0x40);

                        if ((citizen != NULL
                             && citizen->FUN_00616255(unit, unit->GetTileX(), unit->GetTileY(), false, false))
                            || (fisher != NULL
                                && fisher->FUN_00616255(unit, unit->GetTileX(), unit->GetTileY(), false, false))) {
                            if (owner != player)
                                message = new EEMGatherResource(unit->GetUnitID(), isQueued);
                            else if (hasCitizens && unitClass->Slot54()
                                     && unit->mHitPoints < unit->GetUpgrade()->GetHitPoints())
                                message = new EEMRepairUnit(unit->GetUnitID(), isQueued);
                            else if (unitClass->Slot54()) {
                                if (selection->FUN_0055d82a() > 1 && unit->GetClass()->GetIndex() == kFarm)
                                    FUN_0062fb49(unit->GetComplexUnit(), farms);
                                if (farms.size() == 1)
{
                                    EEUnit *farm = farms.front();
                                    message = new EEMSmartFarmers(farm->GetUnitID(), isQueued);
                                } else
                                    message = new EEMGatherResource(unit->GetUnitID(), isQueued);
                            }
                        } else if (owner != player && player->mIsEnemy[owner->GetPlayerNumber()]) {
                            if (unit->GetResource() != 0 && unit->GetPlayer()->GetPlayerNumber() == 0
                                && unit->GetResourceAmount() > 0) {
                                if (hasCitizens || unit->GetClass()->mAnimal != 1000)
                                    message = new EEMGatherResource(unit->GetUnitID(), isQueued);
                                else if (FUN_006631f5(selected)) {
#ifdef PORT
                                    if (selected->GetClass()->HoldsPlanes()
                                        && (selected->GetClass()->GetClassType() == kClassBuilding
                                            || unit->GetClass()->GetFamily() != 18))
#else
                                    if (selected->GetClass()->mIndex == kAirport
                                        || ((selected->GetClass()->GetIndex() == 126
                                             || selected->GetClass()->GetIndex() == 127)
                                            && unit->GetClass()->GetFamily() != 18))
#endif
                                        message = new EEMSetRallyGoal(selected->GetUnitID(), GE2DPoint(x, y),
                                                                      unit->GetUnitID(), isQueued);
                                    else
                                        message = new EEMPathTo(x, y, !isNotForced, shouldFace, yaw, isQueued, false);
                                }
                            } else if (unit->mHitPoints > 0)
                                message = new EEMAttackUnit(unit->GetUnitID(), isQueued);
                            else
                                message = new EEMPathTo(x, y, !isNotForced, shouldFace, yaw, isQueued, false);
                        } else if (FUN_006631f5(selected) && selected != NULL && selected->GetClass()->mIsInSet81
                                   && unit->mHitPoints > 0 && selected->mLink != NULL && unit->mLink != NULL
                                   && FUN_00630e07(selected->GetComplexUnit(), unit->GetComplexUnit())) {
                            message = new EEMHealUnit(unit->GetUnitID());
                        } else if (owner == player) {
                            if (hasCitizens && unitClass->Slot54()
                                && unit->mHitPoints < unit->GetUpgrade()->GetHitPoints())
                                message = new EEMRepairUnit(unit->GetUnitID(), isQueued);
                            else if (!unitClass->FUN_00404aee() && unitClass->GetIndex() != kDock
                                     && unitClass->GetIndex() != kNavalYard) {
                                if ((kinds & 0x80) == 0x80)
                                    message = FUN_00403ade(selection, 0x80, unit->GetUnitID());
                                else if ((kinds & 0x100) == 0x100)
                                    message = FUN_00403ade(selection, 0x100, unit->GetUnitID());
                                else if ((kinds & 0x200) == 0x200)
                                    message = FUN_00403ade(selection, 0x200, unit->GetUnitID());
                                else if ((kinds & 0x4000) == 0x4000)
                                    message = FUN_00403ade(selection, 0x4000, unit->GetUnitID());
#ifdef PORT
                                else if ((kinds & 0x10000) == 0x10000)
                                    message = FUN_00403ade(selection, 0x10000, unit->GetUnitID());
#endif
                                else if (unitClass->FUN_00404b37() && unit->mLink != NULL
                                         && unit->GetComplexUnit()->GetUnknown340())
                                    message = new EEMLoadTransport(unit->GetUnitID(), kNoUnit, false);
                                else if (unitClass->GetIndex() == kUnitPathPoint)
                                    message = new EEMPathTo(x, y, !isNotForced, shouldFace, yaw, isQueued, false);
#ifdef PORT
                                else if (unitClass->HoldsPlanes())
#else
                                else if (unitClass->GetIndex() == kAirport || unitClass->GetIndex() == 126
                                         || unitClass->GetIndex() == 127)
#endif
                                    message = new EEMReturnToBase(unit->GetUnitID(), isQueued);
                                else if (selection->FUN_005f6507(unit->GetComplexUnit()) && isOnMap)
                                    message = new EEMPathTo(x, y, !isNotForced, shouldFace, yaw, isQueued, false);
                                else {
                                    if (unit->GetComplexUnit() != NULL) {
                                        toX = unit->GetComplexUnit()->GetLocation().GetX();
                                        toY = unit->GetComplexUnit()->GetLocation().GetY();
                                    } else {
                                        toX = unit->GetTileX() + 0.5f;
                                        toY = unit->GetTileY() + 0.5f;
                                    }
                                    if (!EEWorld::DAT_00918300.GetMap()->GetTerrainMesh().GetIsValidTile((U32)toX,
                                                                                                         (U32)toY)) {
                                        toX = unit->GetTileX() + 0.5f;
                                        toY = unit->GetTileY() + 0.5f;
                                    }
                                    message = new EEMPathTo(toX, toY, !isNotForced, shouldFace, yaw, isQueued, false);
                                }
                            } else if (unitClass->GetIndex() == 698 || unitClass->GetIndex() == kGranary)
                                message = new EEMSmartFarmers(unit->GetUnitID(), isQueued);
                            else
                                message = new EEMDropoffResource(unit->GetUnitID());
                        } else {
                            if (unit->GetComplexUnit() != NULL) {
                                toX = unit->GetComplexUnit()->GetLocation().GetX();
                                toY = unit->GetComplexUnit()->GetLocation().GetY();
                            } else {
                                toX = unit->GetTileX() + 0.5f;
                                toY = unit->GetTileY() + 0.5f;
                            }
                            message = new EEMPathTo(toX, toY, !isNotForced, shouldFace, yaw, isQueued, false);
                        }
                    }
                } else if (isOnMap)
                    message = new EEMPathTo(x, y, !isNotForced, shouldFace, yaw, isQueued, false);
            }
        } else if (isOnMap)
            message = new EEMPathTo(x, y, !isNotForced, shouldFace, yaw, isQueued, useGroupMovement);

        EEGraphicEffect *effect;
        U32 id;

        if (unit == NULL
            || (unit->mHitPoints <= 0
                && (unit->GetResourceAmount() == 0 || unit->GetClass()->GetClassType() == 6
                    || unit->GetClass()->GetClassType() == 22)))
            effect = EEGraphicEffect::FUN_00404c83(209);
        else
            effect = EEGraphicEffect::FUN_00404c83(211);
        location.SetX(x);
        location.SetY(y);
        if (EEWorld::DAT_00918300.GetMap()->GetTerrainMesh().GetIsValidTile((U32)x, (U32)y))
            location.SetZ(EEWorld::DAT_00918300.GetMap()->GetTerrainMesh().GetMeshZ(x, y));
        else
            location.SetZ(0.0f);
        if (location.GetZ() < 0.0f)
            location.SetZ(0.0f);
        EEWorld::DAT_00918300.GetEffects()->FUN_004fb6d4(unit, location, effect, &id, 0);

        EEEffect *shown = EEWorld::DAT_00918300.GetEffects()->FUN_004fbe3e(id);
        U32 number = player->GetPlayerNumber();
        shown->mIsForPlayer = true;
        shown->mPlayer = number;
        shown->mIsSaved = false;
        if (unit != NULL)
            unit->FUN_004fcad3();
        if (message != NULL) {
            mMessage = message;
            gUserInterfaceThread->FUN_0066192f(this);
        }
    }
}
