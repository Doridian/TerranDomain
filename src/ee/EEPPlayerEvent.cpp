#include "EEPPlayerEvent.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FSFile.h"
#include "EEMap.h"
#include "EEMiniMap.h"
#include "EEPlayer.h"
#include "EEWorld.h"
#include "RTSUnit.h"

EEPPlayerEvent::EEPPlayerEvent(const U2DPoint<S32> &where, const U2DPoint<S32> &from, S32 kind, float time, S32 value)
{
    FUN_0055e8e1();
    mTime = time;
    mWhere = where;
    mFrom = from;
    mKind = kind;
    mValue = value;
}

EEPPlayerEvent::~EEPPlayerEvent()
{
}

void EEPPlayerEvent::FUN_0055e8e1()
{
    mKind = 0;
    mTime = 0.0f;
    mWhere.SetXY(kOffTheMap, kOffTheMap);
    mFrom.SetXY(kOffTheMap, kOffTheMap);
    mIsSeen = false;
    mValue = -1;
}

void EEPPlayerEvent::FUN_0055e904(EEPlayer *player)
{
    U2DPoint<S32> from = mFrom;

    if (player != NULL) {
        bool isShown;

        if (EEWorld::DAT_00918300.GetOwnPlayer() == player
            || (EEWorld::DAT_00918300.GetOwnPlayer()->FUN_00513b62(player)
                && EEWorld::DAT_00918300.GetOwnPlayer()->mUnknownb3f && player->mUnknownb3f))
            isShown = true;
        else
            isShown = false;
        if (mKind == 1 && mIsSeen == true) {
            player->FUN_00555f79(from);
            if (isShown) {
                DAT_009428a8->FUN_005141e9(from.GetX(), from.GetY());
                EEWorld::DAT_00918300.GetMap()->GetTerrainMesh().DereferenceTile(from.GetX(), from.GetY());
            }
            mIsSeen = false;
        }
    } else
        mIsSeen = false;
}

float EEPPlayerEvent::FUN_0055e9c5(S32 kind)
{
    switch (kind) {
    case 1:
        return 15000.0f;
    case 2:
        return 5000.0f;
    case 3:
        return 15000.0f;
    default:
        return 15000.0f;
    }
}

void EEPPlayerEvent::FUN_0055e9de(EEPlayer *player)
{
    mIsSeen = false;
    FUN_0055ea8b(player);
}

S32 EEPPlayerEvent::FUN_0055e9ee(U32 major, U32 minor, FSFile &file)
{
    S32 x;
    S32 y;
    S32 result = file.Read(x);

    if (result == keseOK) {
        result = file.Read(y);
        mWhere.SetXY(x, y);
        if (result == keseOK) {
            result = file.Read(mKind);
            if (result == keseOK) {
                result = file.Read(mTime);
                if (result == keseOK) {
                    result = file.Read(mIsSeen);
                    if (result == keseOK) {
                        result = file.Read(x);
                        if (result == keseOK) {
                            result = file.Read(y);
                            mFrom.SetXY(x, y);
                            if (result == keseOK)
                                result = file.Read(mValue);
                        }
                    }
                }
            }
        }
    }
    return result;
}

void EEPPlayerEvent::FUN_0055ea8b(EEPlayer *player)
{
    U2DPoint<S32> from = mFrom;
    bool isShown;

    if (EEWorld::DAT_00918300.GetOwnPlayer() == player
        || (EEWorld::DAT_00918300.GetOwnPlayer()->FUN_00513b62(player)
            && EEWorld::DAT_00918300.GetOwnPlayer()->mUnknownb3f && player->mUnknownb3f))
        isShown = true;
    else
        isShown = false;
    if (mKind == 1) {
        player->FUN_0055921b(from);
        if (isShown) {
            DAT_009428a8->FUN_0051426e(from.GetX(), from.GetY());
            EEWorld::DAT_00918300.GetMap()->GetTerrainMesh().ReferenceTile(from.GetX(), from.GetY());
        }
        mIsSeen = true;
    }
}

S32 EEPPlayerEvent::FUN_0055eb4f(U32 major, U32 minor, FSFile &file)
{
    S32 result = file.Write(mWhere.GetX());

    if (result == keseOK) {
        result = file.Write(mWhere.GetY());
        if (result == keseOK) {
            result = file.Write(mKind);
            if (result == keseOK) {
                result = file.Write(mTime);
                if (result == keseOK) {
                    result = file.Write(mIsSeen);
                    if (result == keseOK) {
                        result = file.Write(mFrom.GetX());
                        if (result == keseOK) {
                            result = file.Write(mFrom.GetY());
                            if (result == keseOK)
                                result = file.Write(mValue);
                        }
                    }
                }
            }
        }
    }
    return result;
}

void EEPPlayerEvent::FUN_0055ec02(EEPlayer *player, float time)
{
    if (mKind == 1) {
        float limit = FUN_0055e9c5(1) - 5000.0f;

        if (mTime > limit && mTime - time < limit)
            FUN_0055e904(player);
    }
    if (mTime >= 0.0f)
        mTime -= time;
    if (mKind == 1 && mTime <= 0.0f && mIsSeen)
        FUN_0055e904(player);
}

// the same code as others, which the linker folds
S32 EEPPlayerEvent::FUN_00628e89(U32, U32)
{
    return keseOK;
}
