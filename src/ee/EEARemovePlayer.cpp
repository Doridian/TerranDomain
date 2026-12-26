#include "EEARemovePlayer.h"

#include "../lle/NESynchronousServer.h"
#include "EmpireEarth.h"

void EEARemovePlayer::FUN_0040164c()
{
    if (DAT_0091984c->IsServer() == true)
        ((NESynchronousServer *)DAT_0091984c)->BootPlayer(mSlot, mWasBooted, mUnknowne);
}
