#include "EEALasso.h"

#include "../lle/NESynchronousCommunications.h"
#include "EEAMouseClick.h"
#include "EEMessages.h"
#include "EEUnitClass.h"
#include "EEUserInterface.h"
#include "EmpireEarth.h"

void EEALasso::FUN_0040164c()
{
    if (mMessage != NULL) {
        DAT_0091984c->ProcessLocalUserInput(mMessage, kNESlotAll);
        mMessage = NULL;
    }
}

void EEALasso::FUN_0040337d(const GERectangle &rectangle, U32 flags, U32 kinds, U32 unitID)
{
    if (kinds < kUnitClassCount - 1) {
        if (kinds == 0xdf)
            mMessage = new EEMSelectPatrolGroup(unitID);
        else if (flags == 0)
            mMessage = new EEMSelectUnits(rectangle, kinds, kEEMSelectUnits);
        else if (flags & EEAMouseClick::kAddsOrRemoves)
            mMessage = new EEMAddAndRemoveUnitsFromSelectedGroup(rectangle, kinds);
        else if (flags & EEAMouseClick::kAdds)
            mMessage = new EEMAddUnitsToSelectedGroup(rectangle, kinds);
        else
            mMessage = new EEMSelectUnits(rectangle, kinds, kEEMSelectUnits);
    } else {
        if (flags == 0)
            mMessage = new EEMSelectUnits(rectangle, 0, kEEMSelectUnits);
        else if (flags & EEAMouseClick::kAddsOrRemoves)
            mMessage = new EEMAddAndRemoveUnitsFromSelectedGroup(rectangle, 0);
        else if (flags & EEAMouseClick::kAdds)
            mMessage = new EEMAddUnitsToSelectedGroup(rectangle, 0);
        else
            mMessage = new EEMSelectUnits(rectangle, 0, kEEMSelectUnits);
    }
    gUserInterfaceThread->FUN_0066192f(this);
}
