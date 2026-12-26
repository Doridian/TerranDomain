#include "EEABootClientFromCanceledGame.h"

#include "../lle/UResourceFile.h"
#include "../lle/UWideString.h"
#include "Class_004ca0f5.h"
#include "EEUIManager.h"
#include "EmpireEarth.h"

void EEABootClientFromCanceledGame::FUN_0040164c()
{
    UWideString text;

    if (DAT_00919850 != NULL) {
        DAT_00919850->FUN_004ca0f5();
        DAT_00919850->FUN_004c86a0(0);
    }
    if (!mField_10)
        gUIManager->Pop();
    if (mString != 0) {
        gResource->GetString(mString, text);
        gUIManager->FUN_0065c6a9(text, 1, 0, 0, true);
    }
}
