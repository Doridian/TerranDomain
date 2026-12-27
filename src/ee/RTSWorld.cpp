#include "RTSWorld.h"

#include "../lle/ErrorSystem.h"
#include "../lle/ESChecksum.h"
// Nothing here uses these two, but the original has their lists' pools: this file is of another project
// (RTS Engine), whose precompiled header has no object of its own in the game.
#include "../lle/U2DSparseArrayPointContainerListHeader.h"
#include "../lle/GELOD.h"
#include "../lle/TSLocks.h"
#include "../lle/TSScheduler.h"
#include "../lle/UMath.h"
#include "RTSMap.h"
#include "RTSPlayer.h"

RTSWorld::RTSWorld()
{
    ES_VERIFY_AT("C:\\sssi development\\RTS Engine\\RTS Engine\\RTSWorld.cpp", 49,
                 TSScheduler::CreateReadWriteLock(this->mLock) == keseOK);
    for (S32 i = 0; i < 17; i++)
        mPlayers[i] = NULL;
    mMap = NULL;
    mGameSpeed = 1.0f;
    mUnknownc4 = 0.0f;
    mUnknownc8 = 0.0f;
    mPlayerCount = 0;
    mUnknownd0 = 800;
}

RTSWorld::~RTSWorld()
{
    TSScheduler::DestroyReadWriteLock(mLock);
    delete mMap;
}

void RTSWorld::FUN_0053b728(bool startsPlayers)
{
    U32 count = 0;
    U32 i;

    for (i = 1; i < mPlayerCount; i++) {
        if (mPlayers[i] != NULL && mPlayers[i]->FUN_00556a76() == true)
            count++;
    }
    if (count > 0)
        mUnknownd4 = mUnknownd0 / count;
    else
        mUnknownd4 = 0;
    if (startsPlayers == true) {
        for (i = 1; i < mPlayerCount; i++) {
            if (mPlayers[i] != NULL)
                mPlayers[i]->FUN_005554fb();
        }
    }
}

void RTSWorld::FUN_0053b7ab()
{
    for (S32 i = 0; i < 17; i++) {
        delete mPlayers[i];
        mPlayers[i] = NULL;
    }
    delete mMap;
    mMap = NULL;
}

void RTSWorld::FUN_0053b7e9(ESChecksum &checksum)
{
    for (U32 i = 0; i < mPlayerCount; i++) {
        if (mPlayers[i] != NULL)
            mPlayers[i]->FUN_0055fa5c(checksum);
    }
    if (mMap != NULL)
        mMap->GetChecksum(checksum);
    U32 count = mPlayerCount;
    checksum.AddChecksum("RTSWorld", count);
}

S32 RTSWorld::FUN_0053b85e(RTSPlayer *player)
{
    S32 number = -1;

    for (U32 i = 0; i < mPlayerCount; i++) {
        if (mPlayers[i] == player)
            number = i;
    }
    return number;
}

RTSUnit *RTSWorld::FUN_0053b889(U32 id)
{
    U32 player = id >> 24;

    if (player < mPlayerCount)
        return mPlayers[player]->FUN_0055fafb(id);
    return NULL;
}

void RTSWorld::FUN_0053b8ac()
{
    FUN_005313d6();
    for (U32 i = 0; i < mUnknown4.size(); i++)
        mUnknown4[i].first->FUN_004fcad3();
    mUnknown4.clear();
}

void RTSWorld::FUN_0053b8e7(RTSUnit *unit, RTSUnit *after)
{
    unit->Reference();
    mUnknown4.push_back(std::pair<RTSUnit *, RTSUnit *>(unit, after));
}

void RTSWorld::FUN_0053b90b()
{
    for (S32 i = 0; i < 17; i++) {
        if (mPlayers[i] != NULL)
            mPlayers[i]->FUN_005592bf();
    }
    delete mMap;
    mMap = NULL;
}

void RTSWorld::FUN_0053b945(const GETransformation &camera)
{
    GEVector forward(0.0f, 1.0f, 0.0f);
    GEVector direction(0.0f, 0.0f, 0.0f);
    GE3DPoint position;

    mUnknown1c = camera;
    camera.GetPosition(position);
    camera.Apply(forward, direction);
    mUnknown5c.Define(position, direction);
    mUnknownc4 = UMArcTan2(-direction.GetX(), direction.GetY());
    float pitch = UMArcCos(-direction.GetZ()) - kUMHalfPi;
    mUnknownc8 = pitch;
    Slot24(camera);
}

void RTSWorld::FUN_0053ba03(U32 number, RTSPlayer *player)
{
    if (player != mPlayers[number]) {
        delete mPlayers[number];
        mPlayers[number] = player;
    }
}

void RTSWorld::FUN_0053ba28(U32 count)
{
    mPlayerCount = count;
    FUN_0053b728(true);
}

void RTSWorld::FUN_0053ba3c(U32 limit)
{
    mUnknownd0 = limit;
}
