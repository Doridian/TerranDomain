#include "EECPPlayerInteractionManager.h"

#include "../lle/UResourceFile.h"
#include "../lle/UWideString.h"
#include "EEComputerPlayer.h"
#include "EEPhysics.h"
#include "EEUserInterface.h"
#include "EmpireEarth.h"
#include "EEWorld.h"

const S32 kVariants = 10;               // (our name)

void EECPPlayerInteractionManager::Said::FUN_00484dcd()
{
    mUntil = 0;
    mPlayer = 0;
    mUnknown0 = 0;
    mUnknownc = 0;
    mUnknown10 = 0;
    mUnknown14 = 0;
    mUnknown18 = 0;
    mUnknown1c = 0;
    mUnknown20 = 0;
}

EECPPlayerInteractionManager::Said::Said(const Said &other)
{
    FUN_00484dea(other);
}

EECPPlayerInteractionManager::Said &EECPPlayerInteractionManager::Said::operator=(const Said &other)
{
    FUN_00484dea(other);
    return *this;
}

void EECPPlayerInteractionManager::Said::FUN_00484dea(const Said &other)
{
    mUntil = other.mUntil;
    mUnknownc = other.mUnknownc;
    mUnknown10 = other.mUnknown10;
    mUnknown14 = other.mUnknown14;
    mUnknown18 = other.mUnknown18;
    mUnknown1c = other.mUnknown1c;
    mUnknown20 = other.mUnknown20;
    mPlayer = other.mPlayer;
    mUnknown0 = other.mUnknown0;
}

EECPPlayerInteractionManager::EECPPlayerInteractionManager(EEComputerPlayer *player)
{
    mPlayer = player;
    mUnknown24 = player->mUnknownca0;
    mUnknown28 = true;
    mVariants.resize(8, -1);
}

EECPPlayerInteractionManager::~EECPPlayerInteractionManager()
{
}

inline S32 GetKindOf(S32 message)       // (our name)
{
    switch (message) {
    case 12000:
        return 1;
    case 12100:
    case 12200:
        return 2;
    case 12300:
    case 12330:
    case 12360:
        return 3;
    case 12400:
        return 4;
    case 12500:
        return 5;
    }
    return 0;
}

inline bool EECPPlayerInteractionManager::CanSay(const std::map<S32, Said>::iterator &said)
{
    if (said == mSaid.end())
        return true;
    return (*said).second.mUntil < gPhysicsThread->mTime;
}

bool EECPPlayerInteractionManager::FUN_00484eb3(S32 message, U32 pause)
{
    UWideString text;
    bool result = false;

    std::map<S32, Said>::iterator said = mSaid.find(message);

    if (CanSay(said)) {
        U32 kind = GetKindOf(message);
        S32 variant = (gPhysicsThread->mTime + mUnknown24) % kVariants;

        if (kind < mVariants.size() && mVariants[kind] == variant)
            variant = (variant + 1) % kVariants;
        if (kind < mVariants.size())
            mVariants[kind] = variant;
        gResource->GetString(variant + message, text);
        if (text.GetLength() > 0)
            result = FUN_00484fd8(message, pause, text);
    }
    return result;
}

bool EECPPlayerInteractionManager::FUN_00484fd8(S32 message, U32 pause, UWideString &text)
{
    Said said;

    if (text.GetLength() > 0) {
        gUserInterfaceThread->FUN_00661e91(mPlayer->mColor, mPlayer->mName, text, pause, 0);
        said.mPlayer = EEWorld::DAT_00918300.mOwnPlayer;
        said.mUntil = gPhysicsThread->mTime + 5000;
        mSaid[message] = said;
    }
    return true;
}
