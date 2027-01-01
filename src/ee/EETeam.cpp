// EETeam: players that are allied for good, with what they win by.
#include "EETeam.h"

#include "../lle/FSFile.h"

void EETeam::FUN_0052bc6c(const EETeam &other)
{
    for (U32 i = 0; i < other.mPlayers.size(); i++)
        FUN_0052bca0(other.mPlayers[i]);
}

void EETeam::FUN_0052bca0(U32 player)
{
    if (std::find(mPlayers.begin(), mPlayers.end(), player) == mPlayers.end())
        mPlayers.push_back(player);
}

void EETeam::FUN_0052bcfb(U32 player, std::vector<U32> &others)
{
    others = mPlayers;

    std::vector<U32>::iterator found = std::find(others.begin(), others.end(), player);

    if (found != others.end())
        others.erase(found);
}

bool EETeam::FUN_0052bd63(U32 player, U32 other) const
{
    bool isIn = std::find(mPlayers.begin(), mPlayers.end(), player) != mPlayers.end();

    if (isIn)
        isIn = std::find(mPlayers.begin(), mPlayers.end(), other) != mPlayers.end();
    return isIn;
}

S32 EETeam::Load(U32 major, U32 minor, FSFile *file)
{
    U32 count;
    S32 result = file->Read(count);

    mPlayers.resize(count, 0);
    for (U32 i = 0; i < count; i++) {
        if (result == 0)
            result = file->Read(mPlayers[i]);
    }
#ifdef PORT
    if (result != 0)
        return result;
#endif
    return mVictoryCondition->FUN_0052c559(major, minor, file);     // the list's result is lost
}

S32 EETeam::Save(U32, U32, FSFile *file)
{
    U32 count = mPlayers.size();
    S32 result = file->Write(count);

    for (U32 i = 0; i < count; i++) {
        if (result == 0)
            result = file->Write(mPlayers[i]);
    }
    return result;
}

U32 EETeam::FUN_0052be5d()
{
    return mVictoryCondition->FUN_0052c5cf();
}

void EETeam::GetChecksum(ESChecksum &) const
{
}
