#include "EESEAMoveUnit.h"

#include "../lle/GEOrientation.h"
#include "../lle/TSLocks.h"
#include "EEComplexUnit.h"
#include "EEGhostUnit.h"
#include "EEMap.h"
#include "EEMessages.h"
#include "EEMouse.h"
#include "EEPlayer.h"
#include "EESEADeleteUnit.h"
#include "EESEUnit.h"
#include "EEUCBuilding.h"
#include "EEUIFScenarioEditor.h"
#include "EEUIManager.h"
#include "EEUnitClass.h"
#include "EEUserInterface.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

// The compiler inlines so much in a function, and no more: the original has something that is gone
// but counts (docs/GAMECODE.md)
#define SPEND4(items) (items).size(), (items).size(), (items).size(), (items).size()

const S32 kOffMap = -10000;             // (our name)

EESEAMoveUnit::EESEAMoveUnit() : mIsMoving(false)
{
}

void EESEAMoveUnit::FUN_0040164c()
{
    GEOrientation orientation;
    GETransformation unused;
    EEMovedUnit moved;
    SPEND4(mUnits), mUnits.size();
    float yaw = 0.0f;
    float z = 0.0f;

    EEWorld::DAT_00918300.mUnknownb18->Enter();
    if (mIsMoving) {
        for (std::vector<EEMovedUnit>::iterator i = mUnits.begin(); i != mUnits.end(); i++) {
            moved = *i;
            moved.mUnit->FUN_00616f9d(kOffMap, kOffMap, true);
        }
        moved = *mUnits.begin();
        EEWorld::DAT_00918300.FUN_0052e1ad();
        if (moved.mUnit->GetComplexUnit() != NULL) {
            moved.mUnit->GetComplexUnit()->GetLocation().ConvertToOrientation(orientation);
            yaw = orientation.GetYaw();
        }
        FUN_005f4608(gMouse->GetLocation(), moved.mUnit->GetClass()->mIndex, moved.mUnit->GetPlayer(), yaw, true);
    } else {
        while (!mUnits.empty()) {
            moved = mUnits.back();
            EEComplexUnit *unit = moved.mUnit->GetComplexUnit();
            if (unit != NULL) {
                if (moved.mCarrier != NULL) {
                    moved.mCarrier->FUN_005e8715(unit, false);
                    if (!moved.mCarrier->mUnknown29)
                        gUIManager->GetScenarioEditor()->FUN_0058e1e7(moved.mCarrier);
                    gUIManager->GetScenarioEditor()->FUN_00405a81()->FUN_0058c1df();
                    moved.mCarrier->FUN_004fcad3();
                } else {
                    moved.mLocation.ConvertToOrientation(orientation);
                    float pitch = !moved.mUnit->GetClass()->FUN_006264ed() && moved.mUnit->GetClass()->mField_1c8
                        ? EEWorld::DAT_00918300.GetMap()->FUN_0051216a(moved.mLocation) : 0.0f;
                    moved.mLocation.SetOrientationYPR(orientation.GetYaw(), pitch, 0.0f);
                    unit->FUN_00616f9d(moved.mTileX, moved.mTileY, true);
                    unit->mModel.SetLocation(moved.mLocation);
                    if (unit->GetClass()->mIndex == kUnitAirport) {
                        unit->SetUnknown26c(((EEUCBuilding *)unit->GetClass())->FUN_00600f4c(unit));
                        for (EEComplexUnit *part = unit->mUnknown1d0; part != NULL; part = part->mUnknown1d0) {
                            part->SetUnknown26c(unit->mUnknown26c);
                            GETransformation other(false);
                            other = part->GetLocation();
                            part->GetClass()->FUN_0061d80b(EEWorld::DAT_00918300.GetMap()->mTerrainMesh, part->mTileX,
                                                           part->mTileY, z);
                        }
                    }
                    if (unit->GetClass()->Slot54() && unit->GetClass()->mIndex != 359) {
                        z = moved.mLocation.GetZ();
                        unit->GetClass()->FUN_0061d80b(EEWorld::DAT_00918300.GetMap()->mTerrainMesh, moved.mTileX,
                                                       moved.mTileY, z);
                        moved.mLocation.SetZ(z);
                        unit->mModel.SetLocation(moved.mLocation);
                    }
                }
            } else {
                GE2DPoint at(moved.mLocation.GetX(), moved.mLocation.GetY());
                moved.mUnit->FUN_00616f9d((S32)at.GetX(), (S32)at.GetY(), true);
            }
            moved.mUnit->FUN_004fcad3();
            mUnits.pop_back();
        }
        mUnits.clear();
        EEWorld::DAT_00918300.FUN_0052e1ad();
    }
    EEWorld::DAT_00918300.mUnknownb18->Leave();
}

void EESEAMoveUnit::FUN_005977a3(U32 unitID)
{
    EEMovedUnit moved;
    if (unitID != kNoUnit) {
        EEUnit *unit = EEWorld::DAT_00918300.GetUnit(unitID);
        if (unit != NULL) {
            EEComplexUnit *part = unit->GetComplexUnit();
            if (part != NULL) {
                do {
                    moved.mUnit = part;
                    part->Reference();
                    moved.mCarrier = NULL;
                    part = part->mUnknown1d0;
                    mUnits.push_back(moved);
                } while (part != NULL);
            } else {
                moved.mUnit = unit;
                unit->Reference();
                moved.mCarrier = NULL;
                mUnits.push_back(moved);
            }
            mIsMoving = true;
            gUserInterfaceThread->FUN_0066192f(this);
        }
    }
}

void EESEAMoveUnit::FUN_00597826()
{
    U32 index = 0;
    GEOrientation orientation;

    EEWorld::DAT_00918300.mUnknownb18->Enter();
    if (EEWorld::DAT_00918300.GetGhost(0)->mCanBeThere) {
        mIsMoving = false;
        for (std::vector<EEMovedUnit>::iterator i = mUnits.begin(); i != mUnits.end(); i++) {
            EEGhostUnit *ghost = EEWorld::DAT_00918300.GetGhost(index);
            (*i).mCarrier = NULL;
            EEWorld::DAT_00918300.GetMap()->FUN_004039ac(ghost->mTileX, ghost->mTileY);
            EEUnitClass *unitClass = EEUnitClass::DAT_009418a0[ghost->mClass->mIndex];
            (*i).mLocation = ghost->mLocation;
            if (unitClass->FUN_006264ed() == true)
                (*i).mLocation.SetZ(unitClass->mField_1d4);
            if (unitClass->mField_194 <= 1 && !unitClass->Slot54()) {
                (*i).mTileX = ghost->mTileX;
                (*i).mTileY = ghost->mTileY;
            } else {
                (*i).mTileX = (S32)((U32)(ghost->mTileX - (S32)(ghost->mClass->mField_194 * 0.5f)) + 0.5f);
                (*i).mTileY = (S32)((U32)(ghost->mTileY - (S32)(ghost->mClass->mField_194 * 0.5f)) + 0.5f);
            }
            ghost->mLocation.ConvertToOrientation(orientation);
            (*i).mYaw = orientation.GetYaw();
            U32 unitID = gUIManager->GetScenarioEditor()->FUN_00405a81()->mUnitUnderMouse;
            if (unitID != kNoUnit) {
                EEUnit *unit = EEWorld::DAT_00918300.GetUnit(unitID);
                if (unit != NULL) {
                    EEComplexUnit *carrier = unit->GetComplexUnit();
                    if (carrier != NULL && carrier->GetPlayer() == (*i).mUnit->GetPlayer()
                        && unit->GetClass()->mField_1b0 > 0 && carrier->mUnknown2a4 >= unitClass->mField_1ac
                        && unitClass->FUN_0061e3e7(carrier->GetClass())) {
                        (*i).mCarrier = carrier;
                        carrier->Reference();
                    }
                }
            }
            index++;
        }
        gUserInterfaceThread->FUN_0066192f(this);
    }
    EEWorld::DAT_00918300.mUnknownb18->Leave();
}

void EESEAMoveUnit::FUN_00597a17()
{
    EEMovedUnit moved;
    if (mIsMoving) {
        moved = mUnits.front();
        if (mIsMoving) {
            new EESEADeleteUnit(moved.mUnit->GetUnitID());
            moved.mUnit->FUN_004fcad3();
            mUnits.erase(mUnits.begin());
        }
        while (!mUnits.empty()) {
            moved = mUnits.back();
            if (moved.mCarrier != NULL)
                moved.mCarrier->FUN_004fcad3();
            moved.mUnit->FUN_004fcad3();
            mUnits.pop_back();
        }
        mIsMoving = false;
        mUnits.clear();
    }
}
