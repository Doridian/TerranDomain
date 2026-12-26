// EEUISCIFormManager: the form with a scenario's hints, history and instructions. (From RTTI.)
#ifndef EE_EEUISCIFORMMANAGER_H
#define EE_EEUISCIFORMMANAGER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UIFormManager.h"

class EEUISCIFormManager : public UIFormManager {
public:
    static EEUISCIFormManager *FUN_005d6904();              // the form's, made when it's first needed
    void FUN_005d6cfe(bool isBlinking);                     // the main form's button for it
};

#endif
