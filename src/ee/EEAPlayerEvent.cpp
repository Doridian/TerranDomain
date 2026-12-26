#include "EEAPlayerEvent.h"

#include "EEMap.h"
#include "EEMiniMap.h"
#include "EEPlayer.h"
#include "EEPPlayerEvent.h"
#include "EEPPlayerEventList.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

void EEAPlayerEvent::FUN_0040164c()
{
    GE3DPoint location;
    EEPPlayerEvent *event = EEWorld::DAT_00918300.GetOwnPlayer()->mEvents.FUN_0055eff2();

    if (event != NULL) {
        U2DPoint<S32> tile = event->GetWhere();
        if (tile.GetX() != kOffTheMap && tile.GetY() != kOffTheMap) {
            float x = tile.GetX() + 0.5f;
            float y = tile.GetY() + 0.5f;
            location = GE3DPoint(x, y, EEWorld::DAT_00918300.GetMap()->GetTerrainMesh().GetMeshZ(x, y));
            EEWorld::DAT_00918300.GetCamera().FUN_0051ee1d();
            EEWorld::DAT_00918300.GetCamera().FUN_0051ec85(location, false, true);
            DAT_009428a8->FUN_00515611();
            DAT_009128cb = false;
        }
    }
}
