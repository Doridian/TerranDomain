#include "EEHumanPlayer.h"

EEHumanPlayer::EEHumanPlayer()
{
    mUnknownb4c = "";
    mHumanPlayer = dynamic_cast<EEHumanPlayer *>(this);
}

EEHumanPlayer::EEHumanPlayer(const UWideString &name, U32 number)
    : EEPlayer(name, number)
{
    mUnknownb4c = "";
    mHumanPlayer = dynamic_cast<EEHumanPlayer *>(this);
}

S32 EEHumanPlayer::FUN_0055fc01(U32 major, U32 minor, FSFile &file)
{
    return EEPlayer::FUN_0055fc01(major, minor, file);
}

S32 EEHumanPlayer::FUN_0055fd9b(U32 major, U32 minor)
{
    return EEPlayer::FUN_0055fd9b(major, minor);
}

S32 EEHumanPlayer::FUN_0055fdc0(U32 major, U32 minor, FSFile &file)
{
    return EEPlayer::FUN_0055fdc0(major, minor, file);
}
