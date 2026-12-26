#include "EEASaveGame.h"

#include "../lle/TMTimer.h"
#include "EEUIManager.h"
#include "EEUserInterface.h"
#include "EmpireEarth.h"
#include "SavedGames.h"

EEASaveGame::EEASaveGame(const UString &name, bool unknown2c, UString text)
{
    mName = name;
    mUnknown2c = unknown2c;
    mUnknown1c = text;
}

void EEASaveGame::FUN_0040164c()
{
    S32 error = FUN_00540aca(mName, TMGetTime(), mUnknown2c, mUnknown1c);

    if (error == 0)
        gUserInterfaceThread->FUN_00661db4(NULL);
    else
        gUIManager->FUN_0065c6a9(DAT_00919ae8, 1, 0, 0, true);
}
