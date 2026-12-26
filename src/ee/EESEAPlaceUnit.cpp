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

const U32 kUnitUnknown359 = 359;        // is made off the map and moved there (our name)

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
