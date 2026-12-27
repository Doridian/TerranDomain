// EECivilizationManager: the civilizations, and what a player's own is made of
// (RTTI; no more than the program's start needs yet).
#ifndef EE_EECIVILIZATIONMANAGER_H
#define EE_EECIVILIZATIONMANAGER_H

#include "../common/Types.h"

class FSFileSpec;

class EECivilizationManager {
public:
    EECivilizationManager();
    virtual ~EECivilizationManager();

    S32 FUN_00669292(FSFileSpec &file);         // reads dbpremadecivs.dat
    S32 FUN_0066932b(FSFileSpec &file);         // reads the other table
};

extern EECivilizationManager DAT_00913bd8;

#endif
