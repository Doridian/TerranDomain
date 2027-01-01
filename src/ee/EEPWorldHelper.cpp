#include "EEPWorldHelper.h"

#include "../common/Edition.h"
#include "../lle/FSFile.h"
#include "../lle/UString.h"
#include "Class_005c2cc2.h"
#include "EEGameState.h"
#include "EEMap.h"
#include "EEScenarioManager.h"
#include "EEUIFMainGame.h"
#include "EEUIManager.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

UString EEPWorldHelper::DAT_00919ad8("EEWorldHelper-The Scenario Manager");
UString EEPWorldHelper::DAT_00919ac0("EEPWorldHelper-The Teams");
UString EEPWorldHelper::DAT_00919ab0("EEPWorldHelper-The Number Of Wonders To Win");
UString EEPWorldHelper::DAT_00919aa0("EEPWorldHelper-The Time Of Day");
UString EEPWorldHelper::DAT_00919a90("EEPWorldHelper-The Water Level");
UString EEPWorldHelper::DAT_00919a80("EEPWorldHelper-The Zoom");
UString EEPWorldHelper::DAT_00919a70("EEPWorldHelper-The Population Limit");
UString EEPWorldHelper::DAT_00919a60("EEPWorldHelper-The Game Speed");
UString EEPWorldHelper::DAT_00919a50("EEPWorldHelper-The Victory Enabled");
UString EEPWorldHelper::DAT_00919a38("EEPWorldHelper-The Unit Improvements Allowed");
UString EEPWorldHelper::DAT_00919a28("EEPWorldHelper-The Teams Locked");
UString EEPWorldHelper::DAT_00919a18("EEPWorldHelper-The Cheat Codes Allowed");
UString EEPWorldHelper::DAT_00919a08("EEPWorldHelper-TownID Counter");
UString EEPWorldHelper::DAT_009199f8("EEPWorldHelper-HerdID Counter");

S32 FUN_0053ff94(U32 major, U32 minor, FSFile *file, std::vector<EETeam> &teams);
S32 FUN_0053ffe5(U32 major, U32 minor, FSFile *file, const std::vector<EETeam> &teams);

EEPWorldHelper::EEPWorldHelper()
    : FSPersistent(7)
{
    mScenarioManager = NULL;
    mTimeOfDay = 0.0f;
    mPopulationLimit = 0;
    mZoom = 0.0f;
    mWondersToWin = 0;
    mWaterLevel = 0;
    mIsVictoryEnabled = false;
    mLastTown = 0;
    mGameSpeed = 0.0f;
    mLastHerd = 0;
#ifdef PORT
    mConquest3b = false;
#endif
    mAreImprovementsAllowed = true;
    mAreTeamsLocked = true;
    mAreCheatCodesAllowed = true;
}

EEPWorldHelper::EEPWorldHelper(const EEWorld &world) : FSPersistent(7)
{
    mScenarioManager = NULL;
    mTimeOfDay = world.GetTimeOfDay();
    mZoom = EEWorld::DAT_00918300.mCamera.GetZoom();
    mGameSpeed = world.GetGameSpeed();
    mPopulationLimit = world.mUnknownd0;
    mWondersToWin = world.mUnknownb88;
    mWaterLevel = 0;
    mTeams = world.mTeams;
    mIsVictoryEnabled = world.mUnknownb96;
    mAreImprovementsAllowed = world.mUnknownb9b;
    mAreTeamsLocked = world.mUnknownb9f;
    mAreCheatCodesAllowed = world.mUnknownb9a;
    mLastTown = world.mLastTown;
    mLastHerd = world.mLastHerd;
#ifdef PORT
    mConquest3b = world.mConquestba4;
#endif
}

FSPersistent *EEPWorldHelper::CreateDefault() const
{
    return new EEPWorldHelper;
}

// Nothing here looks whether the reading worked
S32 EEPWorldHelper::Load(U32 major, U32 minor, FSFile *file)
{
#ifdef PORT
    S32 result = FUN_0053ff94(major, minor, file, mTeams);

#define READ(value) if (result == keseOK) result = file->Read(value)
    READ(mWondersToWin);
    READ(mTimeOfDay);
    READ(mWaterLevel);
    READ(mZoom);
    READ(mPopulationLimit);
    READ(mGameSpeed);
    READ(mIsVictoryEnabled);
    READ(mAreImprovementsAllowed);
    READ(mAreTeamsLocked);
    READ(mAreCheatCodesAllowed);
    READ(mLastTown);
    READ(mLastHerd);
    if (IsConquestFile(major, minor)) {
        READ(mConquest3b);
    }
#undef READ
    if (result != keseOK)
        return result;
#else
    FUN_0053ff94(major, minor, file, mTeams);
    file->Read(mWondersToWin);
    file->Read(mTimeOfDay);
    file->Read(mWaterLevel);
    file->Read(mZoom);
    file->Read(mPopulationLimit);
    file->Read(mGameSpeed);
    file->Read(mIsVictoryEnabled);
    file->Read(mAreImprovementsAllowed);
    file->Read(mAreTeamsLocked);
    file->Read(mAreCheatCodesAllowed);
    file->Read(mLastTown);
    file->Read(mLastHerd);
#endif
    FUN_005c2c10(major, minor, *file);
    return ((EEUIManager *)gUIManager)->mUnknown12c->FUN_0064f69a(major, minor, *file);
}

void EEPWorldHelper::FUN_0053fe1f(EEGameState &state)
{
    if (mScenarioManager != NULL)
        state.FUN_0053e51c(mScenarioManager);
    state.SetTeams(mTeams);
    state.SetWonders(mWondersToWin);
    state.SetTimeOfDay(mTimeOfDay);
    state.SetWaterLevel(mWaterLevel);
    state.SetZoom(mZoom);
    state.SetUnitLimit(mPopulationLimit);
    state.SetGameSpeed(mGameSpeed);
    state.SetVictoryAllowed(mIsVictoryEnabled);
    state.SetUnknown4ff(mAreImprovementsAllowed);
    state.SetCheatCodes(mAreCheatCodesAllowed);
    state.SetUnknown4fe(mAreTeamsLocked);
    state.SetLastTown(mLastTown);
    state.SetLastHerd(mLastHerd);
#ifdef PORT
    state.mConquest500 = mConquest3b;
#endif
}

S32 EEPWorldHelper::Save(U32 major, U32 minor, FSFile *file)
{
    FUN_0053ffe5(major, minor, file, mTeams);
    file->Write(mWondersToWin);
    file->Write(mTimeOfDay);
    file->Write(mWaterLevel);
    file->Write(mZoom);
    file->Write(mPopulationLimit);
    file->Write(mGameSpeed);
    file->Write(mIsVictoryEnabled);
    file->Write(mAreImprovementsAllowed);
    file->Write(mAreTeamsLocked);
    file->Write(mAreCheatCodesAllowed);
    file->Write(mLastTown);
    file->Write(mLastHerd);
#ifdef PORT
    if (IsConquestFile(major, minor))
        file->Write(mConquest3b);
#endif
    FUN_005c2ce9(major, minor, *file);
    return ((EEUIManager *)gUIManager)->mUnknown12c->FUN_0064f6e0(major, minor, *file);
}

S32 FUN_0053ff94(U32 major, U32 minor, FSFile *file, std::vector<EETeam> &teams)
{
    U32 count;
    S32 result = file->Read(count);
    teams.resize(count);
    for (std::vector<EETeam>::iterator i = teams.begin(); i != teams.end() && result == keseOK; ++i)
        result = i->Load(major, minor, file);
    return result;
}

S32 FUN_0053ffe5(U32 major, U32 minor, FSFile *file, const std::vector<EETeam> &teams)
{
    U32 count = teams.size();
    S32 result = file->Write(count);
    for (std::vector<EETeam>::const_iterator i = teams.begin(); i != teams.end() && result == keseOK; ++i)
        result = const_cast<EETeam &>(*i).Save(major, minor, file);
    return result;
}
