// Class_005f84f0: what a player sees by the tiles in circles around a unit. The file
// lies between EEGroup's and EEOrbital's; its name isn't known.
#include <math.h>
#include <vector>

#include "../lle/UFloat.h"
#include "../lle/UMath.h"
#include "EEMap.h"
#include "EEMiniMap.h"
#include "EEPlayer.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "UnitFunctions.h"

const float kMostSight = 32.0f;                     // (our name)

struct Offset_005f84f0 {                            // where a tile is, from the middle
    float mX;                                       // (our names)
    float mY;
};

class Class_005f84f0 {
public:
    static std::vector<Offset_005f84f0> DAT_00941490[33]; // the tiles as far as that, rounded up, from the middle
    static bool DAT_009416a0;                       // it's filled
};

std::vector<Offset_005f84f0> Class_005f84f0::DAT_00941490[33];
bool Class_005f84f0::DAT_009416a0;

#define IS_SHOWN(player) \
    (EEWorld::DAT_00918300.GetOwnPlayer() == (player) \
        || (EEWorld::DAT_00918300.GetOwnPlayer()->FUN_00513b62(player) \
            && EEWorld::DAT_00918300.GetOwnPlayer()->mUnknownb3f && (player)->mUnknownb3f))

void FUN_005f8554(float x, float y, float radius, EEPlayer *player)
{
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    S32 last = URound(radius);
    bool isShown = IS_SHOWN(player);

    if (last > URound(kMostSight))
        last = URound(kMostSight);
    for (S32 i = 0; i <= last; i++) {
        std::vector<Offset_005f84f0> &circle = Class_005f84f0::DAT_00941490[i];
        S32 count = circle.size();

        for (S32 j = 0; j < count; j++) {
            Offset_005f84f0 point = circle[j];
            float pointX = point.mX + x;
            float pointY = point.mY + y;
            S32 tileX = UMFloor(pointX);
            S32 tileY = UMFloor(pointY);
            RTSTile *tile = map->GetTile(tileX, tileY);

            if (tile != NULL) {
                player->FUN_00559153(tile, tileX, tileY);
                if (isShown) {
                    DAT_009428a8->FUN_0051426e(tileX, tileY);
                    map->mTerrainMesh.ReferenceTile(tileX, tileY);
                }
            }
        }
    }
}

// Those of the last two circles around the new place that weren't seen from the old one
void FUN_005f86f4(float x, float y, float newX, float newY, float radius, EEPlayer *player)
{
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    bool isShown = IS_SHOWN(player);

    radius = radius > kMostSight ? kMostSight : radius;
    S32 last = URound(radius);
    float distance = (float)last * (float)last;

    for (S32 i = last - 1; i <= last; i++) {
        if (i >= 0) {
            std::vector<Offset_005f84f0> &circle = Class_005f84f0::DAT_00941490[i];
        S32 count = circle.size();

            for (S32 j = 0; j < count; j++) {
                Offset_005f84f0 point = circle[j];
                float pointX = point.mX + newX;
                float pointY = point.mY + newY;
                S32 tileX = UMFloor(pointX);
                S32 tileY = UMFloor(pointY);
                RTSTile *tile = map->GetTile(tileX, tileY);

                if (tile != NULL) {
                    float dx = pointX - x;
                    float dy = pointY - y;

                    if (dx * dx + dy * dy > distance) {
                        player->FUN_00559153(tile, tileX, tileY);
                        if (isShown) {
                            DAT_009428a8->FUN_0051426e(tileX, tileY);
                            map->mTerrainMesh.ReferenceTile(tileX, tileY);
                        }
                    }
                }
            }
        }
    }
}

void FUN_005f88cf()
{
    for (S32 x = -32; x <= 32; x++) {
        for (S32 y = -32; y <= 32; y++) {
            float distance = sqrt((float)(x * x + y * y));
            S32 circle = UMFloor(distance);

            if (distance != circle)
                circle++;
            if (circle <= 32) {
                Offset_005f84f0 point;

                point.mX = (float)x;
                point.mY = (float)y;
                Class_005f84f0::DAT_00941490[circle].push_back(point);
            }
        }
    }
    Class_005f84f0::DAT_009416a0 = true;
}

void FUN_005f896f(float x, float y, float radius, EEPlayer *player)
{
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    S32 last = URound(radius);
    bool isShown = IS_SHOWN(player);

    if (last > URound(kMostSight))
        last = URound(kMostSight);
    for (S32 i = 0; i <= last; i++) {
        std::vector<Offset_005f84f0> &circle = Class_005f84f0::DAT_00941490[i];
        S32 count = circle.size();

        for (S32 j = 0; j < count; j++) {
            Offset_005f84f0 point = circle[j];
            float pointX = point.mX + x;
            float pointY = point.mY + y;
            S32 tileX = UMFloor(pointX);
            S32 tileY = UMFloor(pointY);
            RTSTile *tile = map->GetTile(tileX, tileY);

            if (tile != NULL) {
                player->FUN_00555ef7(tile);
                if (isShown) {
                    DAT_009428a8->FUN_005141e9(tileX, tileY);
                    map->mTerrainMesh.DereferenceTile(tileX, tileY);
                }
            }
        }
    }
}

// and those around the old one that aren't from the new one
void FUN_005f8afc(float x, float y, float newX, float newY, float radius, EEPlayer *player)
{
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    bool isShown = IS_SHOWN(player);

    radius = radius > kMostSight ? kMostSight : radius;
    S32 last = URound(radius);
    float distance = (float)last * (float)last;

    for (S32 i = last - 1; i <= last; i++) {
        if (i >= 0) {
            std::vector<Offset_005f84f0> &circle = Class_005f84f0::DAT_00941490[i];
        S32 count = circle.size();

            for (S32 j = 0; j < count; j++) {
                Offset_005f84f0 point = circle[j];
                float pointX = point.mX + x;
                float pointY = point.mY + y;
                S32 tileX = UMFloor(pointX);
                S32 tileY = UMFloor(pointY);
                RTSTile *tile = map->GetTile(tileX, tileY);

                if (tile != NULL) {
                    float dx = pointX - newX;
                    float dy = pointY - newY;

                    if (dx * dx + dy * dy > distance) {
                        player->FUN_00555ef7(tile);
                        if (isShown) {
                            DAT_009428a8->FUN_005141e9(tileX, tileY);
                            map->mTerrainMesh.DereferenceTile(tileX, tileY);
                        }
                    }
                }
            }
        }
    }
}

void FUN_005f8cc4(float x, float y, float newX, float newY, float radius, EEPlayer *player)
{
    float dx = x - newX;
    float dy = y - newY;

    if (dx >= -1.0f && dx <= 1.0f && dy >= -1.0f && dy <= 1.0f) {
        FUN_005f86f4(x, y, newX, newY, radius, player);
        FUN_005f8afc(x, y, newX, newY, radius, player);
    } else {
        FUN_005f8554(newX, newY, radius, player);
        FUN_005f896f(x, y, radius, player);
    }
}
