// Functions of src/ee's headers that some sources only have the declaration of: VC6's code for these sources says that the
// original's hadn't more, either. In VC6 any object with a copy will do; here this one has it.
#include "../src/ee/EEActiveGroup.h"
#include "../src/ee/EETechTreeUpgrades.h"
#include "../src/ee/EEWorld.h"
#include "../src/ee/UnitFunctions.h"

__attribute__((used)) static KEPT (EEComplexUnit::*const kGetSpeed)() = &EEComplexUnit::FUN_0046123f;
__attribute__((used)) static void (EEComplexUnit::*const kSetVelocity)(float) = &EEComplexUnit::FUN_0054a55b;
__attribute__((used)) static EEGameVariant *(EEWorld::*const kGetVariant)() const = &EEWorld::FUN_005be772;

template void FUN_00440311(const std::vector<U32>::iterator &, const std::vector<U32>::iterator &);
