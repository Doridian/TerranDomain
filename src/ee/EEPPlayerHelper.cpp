#include "EEPPlayerHelper.h"

#include "../lle/ErrorSystem.h"
#include "../lle/ESChecksum.h"
#include "../lle/FSFile.h"
#include "../lle/UString.h"
#include "EEComputerPlayer.h"
#include "EEHumanPlayer.h"
#include "EEPlayer.h"
#include "EEWorld.h"

#define VERIFY(line, condition) \
    if (!(condition)) \
        ESVerify("C:\\sssi development\\Empire Earth\\Persistent\\EEPPlayerHelper.cpp", line, #condition)

UString EEPPlayerHelper::DAT_00919990("EEPPlayerHelper-PlayerCount");
UString EEPPlayerHelper::DAT_00919978("EEPPlayerHelper-PlayerNum");
UString EEPPlayerHelper::DAT_00919968("EEPPlayerHelper-PlayerCode");
UString EEPPlayerHelper::DAT_00919958("EEPPlayerHelper-ScenarioPlayerIndex");

EEPPlayerHelper::EEPPlayerHelper()
    : FSPersistent(5), mLocalPlayerIndex(0), mIsLoaded(false)
{
    mIsForLoading = true;
    mCount = 3;
}

EEPPlayerHelper::EEPPlayerHelper(const EEWorld &world) : FSPersistent(5)
{
    for (U32 i = 0; i < 17; i++) {
        EEPlayer *player = world.GetPlayer(i);
        if (player != NULL)
            mPlayers.push_back(player);
    }
    mIsForLoading = false;
    mLocalPlayerIndex = world.mOwnPlayer;
    mIsLoaded = false;
    mCount = world.mUnknownb8c;
}

FSPersistent *EEPPlayerHelper::CreateDefault() const
{
    return new EEPPlayerHelper;
}

void EEPPlayerHelper::GetChecksum(ESChecksum &checksum) const
{
    for (U32 i = 0; i < mPlayers.size(); i++)
        mPlayers[i]->FUN_0055fa5c(checksum);
    UString name("EEPPlayerHelper::mLocalPlayerIndex");
    checksum.AddChecksum(name, mLocalPlayerIndex);
}

S32 EEPPlayerHelper::FUN_0053ef87(U32 &localPlayer)
{
    S32 result = 13;
    if (mIsForLoading && mIsLoaded) {
        localPlayer = mLocalPlayerIndex;
        result = keseOK;
    }
    return result;
}

S32 EEPPlayerHelper::FUN_0053efa4(std::vector<EEPlayer *> &players)
{
    S32 result = 13;
    if (mIsForLoading && mIsLoaded) {
        players = mPlayers;
        result = keseOK;
    }
    return result;
}

S32 EEPPlayerHelper::Load(U32 major, U32 minor, FSFile *file)
{
    S32 result = keseOK;
    EEPlayer *player = NULL;
    U32 count = 0;
    S32 kind = 0;

    if (mIsForLoading) {
        result = file->Read(count);
        if (result == keseOK)
            result = file->Read(mCount);
        if (result == keseOK)
            result = file->Read(mLocalPlayerIndex);
        if (result == keseOK) {
            for (U32 i = 0; i < count && result == keseOK; i++) {
                result = file->Read(kind);
                if (result == keseOK) {
                    player = FUN_0053f10d(kind);
                    result = player->FUN_0055fc01(major, minor, *file);
                    if (result == keseOK)
                        mPlayers.push_back(player);
                }
                mIsLoaded = true;
            }
        }
    }
    // who shares what he sees with his friends
    for (U32 i = 0; i < mPlayers.size(); i++) {
        for (U32 j = 0; j < mPlayers.size(); j++) {
            if (j != i && mPlayers[j]->FUN_00513b62(mPlayers[i]) && mPlayers[j]->GetSharesSight() == true)
                mPlayers[j]->AddAlly(mPlayers[i]);
        }
    }
    return result;
}

EEPlayer *EEPPlayerHelper::FUN_0053f10d(S32 kind)
{
    EEPlayer *player = NULL;
    switch (kind) {
    case 0:
        player = new EEHumanPlayer;
        break;
    case 1:
        player = new EEComputerPlayer;
        break;
    case 3:
        VERIFY(0xf8, false);
        break;
    }
    return player;
}

S32 EEPPlayerHelper::FUN_0053f16d(EEPlayer *player)
{
    bool theIsComputerPlayer = player->mComputerPlayer != NULL;
    bool theIsHumanPlayer = player->mHumanPlayer != NULL;

    VERIFY(0x10f, theIsComputerPlayer || theIsHumanPlayer);
    if (theIsComputerPlayer && theIsHumanPlayer)
        return 3;
    if (theIsHumanPlayer)
        return 0;
    return 1;
}

S32 EEPPlayerHelper::Save(U32 major, U32 minor, FSFile *file)
{
    S32 result;

    if (!mIsForLoading && mPlayers.size() > 0) {
        U32 count = mPlayers.size();
        result = file->Write(count);
        if (result == keseOK)
            result = file->Write(mCount);
        if (result == keseOK)
            result = file->Write(mLocalPlayerIndex);
        if (result == keseOK) {
            for (U32 i = 0; i < count && result == keseOK; i++) {
                const std::vector<EEPlayer *> &players = mPlayers;
                EEPlayer *player = players[i];
                S32 kind = FUN_0053f16d(player);
                result = file->Write(kind);
                if (result == keseOK)
                    result = player->FUN_0055fdc0(major, minor, *file);
            }
        }
    } else
        result = 9;
    return result;
}

void EEPPlayerHelper::FUN_006048ab(EEGameState &state)
{
}
