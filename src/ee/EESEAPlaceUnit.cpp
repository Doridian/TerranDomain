#include "EESEAPlaceUnit.h"

#include "../lle/GEOrientation.h"
#include "../lle/TSLocks.h"
#include "EEComplexUnit.h"
#include "EEGhostUnit.h"
#include "EEMap.h"
#include "EEMessages.h"
#include "EEPlayer.h"
#include "EESEUnit.h"
#include "EEUIFScenarioEditor.h"
#include "EEUIManager.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEUserInterface.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "RTSTile.h"
#include "UnitFunctions.h"

// The compiler inlines so much in a function, and no more: the original has something that is gone
// but counts (docs/GAMECODE.md)
#define SPEND4(items) (items).size(), (items).size(), (items).size(), (items).size()
#define SPEND16(items) SPEND4(items), SPEND4(items), SPEND4(items), SPEND4(items)
#define SPEND96(items) SPEND16(items), SPEND16(items), SPEND16(items), SPEND16(items), SPEND16(items), SPEND16(items)

const U32 kUnitUnknown359 = 359;        // is made off the map and moved there (these are our names)
const U32 kUnitUnknown698 = 698;        // with kUnitUnknown52: of these none is placed if one can't be
const U32 kUnitUnknown52 = 52;

void EESEAPlaceUnit::FUN_0040164c()
{
    GEOrientation orientation;
    EEPlacedUnit placed;
    float pitch = 0.0f;

    while (!mUnits.empty()) {
        placed = mUnits.back();
        EEUnitClass *unitClass = EEUnitClass::DAT_009418a0[placed.mClass];
        EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(placed.mPlayer);
        EEUnit *unit;
        if (unitClass->mField_1c8)
            pitch = EEWorld::DAT_00918300.GetMap()->FUN_0051216a(placed.mLocation);
        placed.mLocation.ConvertToOrientation(orientation);
        placed.mLocation.SetOrientationYPR(orientation.GetYaw(), pitch, 0.0f);
        if (unitClass->mIndex != kUnitUnknown359) {
            if (placed.mCarrier != NULL)
            {
                float nowhere = DAT_0082c730;
                placed.mLocation.SetX(nowhere), placed.mLocation.SetY(nowhere);
            }
            unit = unitClass->FUN_0061eb9d(placed.mLocation, placed.mPlayer, false, NULL);
        } else {
            S32 x;
            S32 y;
            unit = unitClass->FUN_0061eb9d(EEWorld::DAT_00918300.mUnknown1c, placed.mPlayer, false, NULL);
            unit->GetComplexUnit()->SetUnknown339(true);
            unit->GetComplexUnit()->SetUnknown33a(true);
            GE3DPoint point(placed.mLocation);
            EEWorld::DAT_00918300.GetMap()->FUN_005185ca(point, x, y);
            unit->SetTile(x, y);
            unit->FUN_00628f47(EEWorld::DAT_00918300.GetMap());
        }
        player->FUN_0055c0a2(unitClass->mIndex);
        if (unit->mLink != NULL) {
            if (unitClass->Slot54()) {
                unit->GetComplexUnit()->FUN_005eff65(true, false, true);
                unit->GetComplexUnit()->FUN_005efd6d(placed.mAnimation, -1, false);
            }
            if (unit->mLink != NULL && unit->GetUpgrade()->GetPower() > 0)
                unit->GetComplexUnit()->SetPower(unit->GetUpgrade()->GetPower());
        }
        if (placed.mCarrier != NULL) {
            placed.mCarrier->FUN_005e8715(unit->GetComplexUnit(), false);
            if (!placed.mCarrier->mUnknown29)
                gUIManager->GetScenarioEditor()->FUN_0058e1e7(placed.mCarrier);
            gUIManager->GetScenarioEditor()->FUN_00405a81()->FUN_0058c1df();
            placed.mCarrier->FUN_004fcad3();
        }
        mUnits.pop_back();
    }
}

bool EESEAPlaceUnit::FUN_0059972a(U32 player)
{
    EEPlacedUnit placed;
    SPEND96(EEWorld::DAT_00918300.mUnknown9c0);
    bool isPlaced = false;

    EEWorld::DAT_00918300.mUnknownb18->Enter();
    for (U32 i = 0; i < EEWorld::DAT_00918300.mUnknown9c0.size(); i++) {
        EEGhostUnit *ghost = EEWorld::DAT_00918300.mUnknown9c0[i];
        if (ghost->mCanBeThere) {
            EEUnitClass *unitClass = EEUnitClass::DAT_009418a0[ghost->mClass->mIndex];
            if (unitClass != NULL) {
                placed.mPlayer = player;
                placed.mClass = ghost->mClass->mIndex;
                placed.mCarrier = NULL;
                const GETransformation &location = ghost->mLocation;
                placed.mLocation = location;
                GE2DPoint at;
                float z;
                if (unitClass->mField_194 <= 1 && !unitClass->Slot54()) {
                    at.SetX(location.GetX());
                    at.SetY(location.GetY());
                    z = location.GetZ();
                } else {
                    S32 half = (S32)(ghost->mClass->mField_194 * 0.5f);
                    at.SetX((U32)(ghost->mTileX - half) + 0.5f);
                    at.SetY((U32)(ghost->mTileY - half) + 0.5f);
                    z = EEWorld::DAT_00918300.GetMap()->FUN_004039ac((S32)at.GetX(), (S32)at.GetY())->GetHeight();
                }
                placed.mLocation.SetPosition(at.GetX(), at.GetY(), z);
                placed.mAnimation = ghost->mAnimation;
                EEWorld::DAT_00918300.GetMap()->FUN_004039ac(ghost->mTileX, ghost->mTileY);
                U32 unitID = gUIManager->GetScenarioEditor()->FUN_00405a81()->mUnitUnderMouse;
                if (unitID != kNoUnit) {
                    EEUnit *unit = EEWorld::DAT_00918300.GetUnit(unitID);
                    if (unit != NULL) {
                        EEComplexUnit *carrier = unit->GetComplexUnit();
                        if (carrier != NULL && carrier->GetPlayer() == EEWorld::DAT_00918300.GetPlayer(player)
                            && unit->GetClass()->mField_1b0 > 0 && carrier->mUnknown2a4 >= unitClass->mField_1ac
                            && unitClass->FUN_0061e3e7(carrier->GetClass())) {
                            placed.mCarrier = carrier;
                            carrier->Reference();
                        }
                    }
                }
                EEWorld::DAT_00918300.GetPlayer(placed.mPlayer)->FUN_00558cb6(unitClass->mIndex, 0x7f);
                mUnits.push_back(placed);
                isPlaced = true;
                if (placed.mClass == kUnitAirport)
                    break;
            }
        } else {
            EEUnitClass *unitClass = ghost->mClass;
            if (unitClass->mIndex == kUnitUnknown698 || unitClass->mIndex == kUnitUnknown52) {
                if (EEWorld::DAT_00918300.FUN_004dd727() > 1) {
                    mUnits.clear();
                    isPlaced = false;
                    goto done;
                }
            }
        }
    }
done:
    if (isPlaced)
        gUserInterfaceThread->FUN_0066192f(this);
    EEWorld::DAT_00918300.mUnknownb18->Leave();
    return isPlaced;
}
