#include "EESEADeleteUnit.h"

#include "../lle/GETransformation.h"
#include "EEAirTrafficControl.h"
#include "EEComplexUnit.h"
#include "EEMessages.h"
#include "EEPlayer.h"
#include "EESEUnit.h"
#include "EEUIFScenarioEditor.h"
#include "EEUIManager.h"
#include "EEUnitClass.h"
#include "EEUserInterface.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

#include <algorithm>
#include <vector>

// The compiler inlines so much in a function, and no more: the original has something that is gone
// but counts (docs/GAMECODE.md)
#define SPEND4(items) (items).size(), (items).size(), (items).size(), (items).size()

EESEADeleteUnit::EESEADeleteUnit(U32 player, bool isAll)
{
    mUnitID = kNoUnit;
    mAreCarriedShown = false;
    mIsAll = isAll;
    mPlayer = player;
    gUserInterfaceThread->FUN_0066192f(this);
}

EESEADeleteUnit::EESEADeleteUnit(U32 unitID)
{
    EEUnit *unit = EEWorld::DAT_00918300.GetUnit(unitID);
    if (unit != NULL) {
        mUnitID = unitID;
        mPlayer = unit->GetPlayer()->GetPlayerNumber();
        mAreCarriedShown = false;
        gUserInterfaceThread->FUN_0066192f(this);
    }
}

void EESEADeleteUnit::FUN_00596913(EEComplexUnit *unit)
{
    EEPlayer *player = unit->GetPlayer();
    if (unit != NULL) {
        if (unit->GetClass()->Slot54() && unit->GetClass()->mField_344 != 0)
            player->GetAirTrafficControl(unit->GetClass()->mField_344)->FUN_00543a92(unit);
        while (unit != NULL) {
            if (unit->FUN_0042e347() > 0) {
                unit->FUN_005eb000();
                if (unit->mUnknown29)
                    mAreCarriedShown = true;
            }
            FUN_00596b48(unit);
            unit->FUN_00616c31(false, false, false);
            player->FUN_0055fd76(unit, false);
            unit = unit->mUnknown1d0;
        }
    }
}

// Path points come first (our name)
struct PathPointsFirst {
    bool operator()(EEUnit *left, EEUnit *right) const
    {
        return left->GetClass()->mIndex == kUnitPathPoint && right->GetClass()->mIndex != kUnitPathPoint;
    }
};

void EESEADeleteUnit::FUN_0040164c()
{
    std::vector<EEUnit *> units;
    EEUIFScenarioEditor *editor = gUIManager->GetScenarioEditor();
    EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(mPlayer);
    U32 count = editor->FUN_005604a1();
    EEUnit *unit;

    SPEND4(units), SPEND4(units), SPEND4(units);
    mAreCarriedShown = false;
    if (mUnitID != kNoUnit) {
        unit = (EEUnit *)player->FUN_0055fafb(mUnitID);
        units.push_back(unit);
        if (unit->mUnknown29)
            editor->FUN_0058f753(unit);
    } else if (count > 0) {
        if (mIsAll) {
            for (U32 i = 0; i < count; i++) {
                unit = editor->mSelection[i];
                if (unit != NULL)
                    units.push_back(unit);
            }
            editor->FUN_0058f623();
        } else {
            unit = editor->FUN_00597169();
            if (unit != NULL)
                units.push_back(unit);
            editor->FUN_0058f688();
        }
    }
    std::sort(units.begin(), units.end(), PathPointsFirst());
    for (U32 i = 0; i < units.size(); i++) {
        unit = units[i];
        if (unit->mLink != NULL) {
            FUN_00596913((EEComplexUnit *)unit);
        } else {
            if (unit->GetClass()->GetClassType() == kClassResource)
                unit->SetResourceAmount(0);
            unit->FUN_00616c31(false, false, false);
            unit->GetPlayer()->FUN_0055fd76(unit, false);
        }
    }
    if (mAreCarriedShown)
        gUIManager->GetScenarioEditor()->FUN_00405a81()->FUN_0058c1df();
}

void EESEADeleteUnit::FUN_00596b48(EEComplexUnit *unit)
{
    GETransformation location;
    EEComplexUnit *carrier = unit->GetUnknown1d8();
    if (carrier != NULL) {
        for (U32 i = 0; i < carrier->FUN_0042e347(); i++) {
            if (carrier->GetPassenger(i) == unit) {
                location = carrier->GetLocation();
                carrier->FUN_005eed30(i, location);
                if (carrier->mUnknown29)
                    mAreCarriedShown = true;
            }
        }
    }
}
