#define U2DPOINT_INLINE

#include "EEUCFortress.h"

#include "EEComplexUnit.h"
#include "EEPlayer.h"
#include "UnitAIWords.h"
#include "UnitFunctions.h"
#ifdef PORT
#include "UnitClassRows.h"
#endif

#define SQUARE(value) ((value) * (value))

void EEUCFortress::FUN_00608e30(std::vector<EEUnit *> *units, EEUnit *container, U2DPoint<S32> *containerAt,
                                U2DPoint<S32> *unitsAt)
{
    EEUCTransport::FUN_00608e30(units, container, containerAt, unitsAt);
}

void EEUCFortress::FUN_00608e52(EEUnit *container, const U2DPoint<S32> *toward, U2DPoint<S32> *containerAt,
                                U2DPoint<S32> *unitsAt, U2DPoint<S32> *place)
{
    *containerAt = *unitsAt = *place = container->GetTilePoint();
}

// The player has more room when it's full: what's in it doesn't count
void EEUCFortress::Slot14(EEUnit *container, EEUnit *unit)
{
    container->GetPlayer()->AddUnknownb10(unit->GetClass()->FUN_00605692());
}

void EEUCFortress::Slot1c(EEUnit *container, EEUnit *unit)
{
    container->GetPlayer()->AddUnknownb10(unit->GetClass()->FUN_00605692());
}

void EEUCFortress::FUN_00601e22(EEUnit *container, EEUnit *unit)
{
    container->GetPlayer()->RemoveUnknownb10(unit->GetClass()->FUN_00605692());
}

// Whether one of the units in it may come out: there's room for it
bool EEUCFortress::FUN_00601e40(EEUnit *container, EEUnit *unit)
{
    EEPlayer *player = container->GetPlayer();
    EEUnitClass *unitClass = unit->mClass;

    bool result = player->FUN_00556e11(false, false) + unitClass->FUN_00605692() <= player->FUN_00556ebc(0);

    return result;
}

bool EEUCFortress::FUN_0060a15b(EEUnit *container, U32 x, U32 y)
{
    GE2DPoint point((S32)x + 0.5f, (S32)y + 0.5f);
    EEComplexUnit *complexUnit = (EEComplexUnit *)container;

    if (complexUnit->FUN_005ffec0(point) <= SQUARE(container->GetClass()->GetField_3a8())
        && EEUCLandTransport::FUN_0060a15b(container, x, y))
        return true;
    return false;
}

void EEUCFortress::FUN_0062113b(EEComplexUnit *unit)
{
    unit->FUN_005eff65(false, true, true);
    EEUnitClass::FUN_0062113b(unit);
    unit->SetUnknown290(1000);
}

S32 EEUCFortress::FUN_0061b677(EEComplexUnit *unit, U32 trigger)
{
    S32 result = 0;

    switch (trigger) {
    case kTriggerDyingAnimationFinished:
        if (unit->mModel.GetLocation().GetZ() < -2.0f)
            result = 1;
        break;
    default:
        result = EEUnitClass::FUN_0061b677(unit, trigger);
        break;
    }
    return result;
}

void EEUCFortress::FUN_00604e69(EEComplexUnit *unit)
{
#ifdef PORT
    if (IsConquest() && mIndex == kTeleporter)
        unit->RechargePower();
#endif
    EEUCTransport::FUN_00604e69(unit);
}

// The linker keeps one of all the functions with the same code: these are others' too
bool EEUCFortress::Slot54()
{
    return true;
}

void EEUCFortress::FUN_006211ec(EEUnit *unit)
{
    FUN_006368f4(unit);
}

void EEUCFortress::FUN_00621259(EEUnit *unit)
{
    FUN_00636b26(unit);
}

void EEUCFortress::FUN_00622544(EEUnit *unit)
{
    FUN_006377b0(unit);
}

void EEUCFortress::FUN_006225d3(EEUnit *unit)
{
    FUN_0063797d(unit);
}

void EEUCFortress::FUN_00606844(EEComplexUnit *)
{
}

S32 EEUCFortress::FUN_006264e7()
{
    return 31801;
}
