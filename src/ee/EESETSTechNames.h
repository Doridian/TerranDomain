// The technologies' names in the lists of the scenario editor's page of the triggers.
#ifndef EE_EESETSTECHNAMES_H
#define EE_EESETSTECHNAMES_H

#include "../lle/UResourceFile.h"
#include "EETechTree.h"
#include "EEUnitClass.h"
#include "EmpireEarth.h"

// The name of what a technology makes, or its own (our name)
__forceinline void GetDataName(const TechData_005bd8cf *data, UWideString &name)
{
    if (data->mObject >= 0) {
        if (EEUnitClass::DAT_009418a0[data->mObject] != NULL)
            gResource->GetString(EEUnitClass::DAT_009418a0[data->mObject]->GetNameString(), name);
        else
            gResource->GetString(data->mNameString, name);
    } else {
        gResource->GetString(data->mNameString, name);
    }
}

// The same, of its number (our name)
__forceinline void GetTechName(const S32 &id, UWideString &name)
{
    EETechTreeNode *node = DAT_00917de8.FUN_004019a1(id);

    if (node != NULL)
        GetDataName(node->mData, name);
    else
        name = "";
}

// By their names (our name)
class ConditionTechLess {
public:
    bool operator()(const S32 &first, const S32 &second) const
    {
        UWideString firstName;
        UWideString secondName;

        GetTechName(first, firstName);
        GetTechName(second, secondName);
        return firstName < secondName;
    }
};

#endif
