#include "EEWorld.h"

#include "../common/Fixes.h"
#include "../common/Spend.h"
#include "../lle/ESChecksum.h"
#include "../lle/FSFileSpec.h"
#include "../lle/FSMemoryFile.h"
#include "../lle/GE2DPoint.h"
#include "../lle/GEModelManager.h"
#include "../lle/GERasterizer.h"
#include "../lle/GETextureManager.h"
#include "../lle/GEViewport.h"
#include "../lle/NESynchronousServer.h"
#include "../lle/SESoundManager.h"
#include "../lle/TSLocks.h"
#include "../lle/TSScheduler.h"
#include "../lle/UResourceFile.h"
#include "../lle/UShutdown.h"
#include "Class_0052aa81.h"
#include "EEAIContinentManager.h"
#include "EEWonNet.h"
#include "EEAmbientSoundManager.h"
#include "Class_00675e7f.h"
#include "EEArtificialIntelligence.h"
#include "EEGhostUnit.h"
#include "EEGraphics.h"
#include "EEMusicManager.h"
#include "EECBEditableCivilization.h"
#include "EEAEManager.h"
#include "EEButtonObject.h"
#include "EECalamityManager.h"
#include "EEContagionManager.h"
#include "EEClient.h"
#include "EEE2DLightGlow.h"
#include "EEEffectManager.h"
#include "EEColorTable.h"
#include "EEComputerPlayer.h"
#include "EEGameState.h"
#include "EEGameVariant.h"
#include "EEGraphicEffect.h"
#include "EEGraphicObject.h"
#include "EEHumanPlayer.h"
#include "EEInfluenceTable.h"
#include "EEMessage.h"
#include "EEMiniMap.h"
#include "EEPathManager.h"
#include "EEPhysics.h"
#include "EEPPatrolGroup.h"
#include "EEServer.h"
#include "EESoundObject.h"
#include "EEStartingResources.h"
#include "EETechTree.h"
#include "EETerrainTable.h"
#include "EEUIMiniMap.h"
#include "EEUIFScenarioEditor.h"
#include "EEUIManager.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEUnitPicker.h"
#include "EEUserInterface.h"
#include "EEWorldTable.h"
#include "EmpireEarth.h"
#ifdef PORT
#include "../common/Edition.h"
#include "EECampaignFormManager.h"
#include "../common/Look.h"
#include "../common/RandomMap.h"
#include "../../port/Smooth.h"
#endif

#include <algorithm>
#include <map>
#include <stdio.h>

const S32 kAlliedWonder = 4;                // the wonder that lets allies have more units
const U32 kMaxPlayers = 17;

EEWorld EEWorld::DAT_00918300;

EEVoting::EEVoting()
{
    mEdict = 0;
    mUnknown6 = 0;
    mUnknowna = false;
    mUnknown8 = false;
}

EEVoting::~EEVoting()
{
}

S32 EEVoting::FUN_0052cca1(unsigned short edict, unsigned short unknown6)
{
    S32 result = 1;

    if (mEdict == 0) {
        mUnknown6 = unknown6;
        mEdict = edict;
        mUnknowna = false;
        mUnknown8 = false;
        result = 0;
    }
    return result;
}

EEWorld::EEWorld()
    : mWindDirection(0.0f)
{
    mEffects = NULL;
    mUnknownb80 = 0;
    mEnvironment = NULL;
    mUnknownb2c = NULL;
    FUN_00531292(0.35f);
    TSScheduler::CreateCriticalSection(mUnknownb18);
    for (U32 i = 0; i < 10; i++)
        mUnknownb30[i] = 1;
    mUnknownb70 = 0.0f;
    mUnknownb58 = 2;
    mOwnPlayer = 0;
    mUnknownb88 = 1;
    mInfluence = NULL;
    mScenarioManager = NULL;
    mUnknownb97 = false;
    mUnknownb8c = 3;
    mUnknownb98 = false;
    mUnknownb9b = true;
    mUnknownb9a = true;
    mUnknownb9f = false;
    mLastTown = 0;
    mLastHerd = 0;
#ifdef PORT
    mUsesCarbon = false;
#endif
    mUnknownb99 = false;
    mUnknownb90 = 0;
    mField_b94 = 0;
    mUnknownba3 = false;
    mUnknownba2 = false;
    mUnknownba0 = false;
    mUnknownb9c = false;
    mUnknownb9d = true;
    mUnknownba1 = false;
    mField_b7c = 15;
    mField_b9e = false;
    mUnknownd8.FUN_0055e261();
}

EEWorld::~EEWorld()
{
    TSScheduler::DestroyCriticalSection(mUnknownb18);
    delete mInfluence;
    delete mEffects;
    for (std::vector<EEGhostUnit *>::iterator each = mUnknown9c0.begin(); each != mUnknown9c0.end(); ++each)
        delete *each;
    mUnknown9c0.clear();
    delete mScenarioManager;
    delete mEnvironment;
    delete mUnknownb2c;
}

// Something of a debug build, going by where it's called: after each change of the teams.
void EEEnvironmentManager::FUN_005248d4()
{
}

void EEWorld::FUN_005248d4()
{
}

void EEWorld::FUN_0052d062(EEGhostUnit *ghost)
{
    mUnknown9c0.push_back(ghost);
}

void EEWorld::FUN_0052d075(const std::vector<U32> &players)
{
    EETeam team(players);

    for (U32 i = 0; i < mTeams.size(); i++) {
        bool isAllied = true;

        for (U32 j = 0; j < mTeams[i].GetPlayerCount() && isAllied; j++) {
            EEPlayer *player = GetPlayer(mTeams[i].GetPlayer(j));

            if (player != NULL) {
                for (U32 k = 0; k < team.GetPlayerCount(); k++) {
                    if ((mPlayers[team.GetPlayer(k)] != NULL
                         && GetPlayer(team.GetPlayer(k))->GetIsEnemy(player->GetPlayerNumber()) != 0)
                        || player->mIsEnemy[team.GetPlayer(k)] != 0) {
                        isAllied = false;
                        break;
                    }
                }
            }
        }
        if (isAllied) {
            team.FUN_0052bc6c(mTeams[i]);
            mTeams.erase(mTeams.begin() + i);
            i--;
        }
    }
    mTeams.push_back(team);
    SPEND(3, mTeams.size());
}

void EEWorld::FUN_0052d27f(U32 player, U32 other)
{
    EETeam team(player, other);
    EETeam existing;

    for (U32 i = 0; i < mTeams.size(); i++) {
        existing = mTeams[i];
        EEPlayer *first = GetPlayer(player);
        EEPlayer *second = GetPlayer(other);
        U32 j;

        for (j = 0; j < existing.GetPlayerCount(); j++) {
            EEPlayer *member = GetPlayer(existing.GetPlayer(j));

            if (first->mIsEnemy[member->mPlayerNumber] != 0 || member->mIsEnemy[player] != 0
                || second->mIsEnemy[member->mPlayerNumber] != 0 || member->mIsEnemy[other] != 0)
                goto next;
        }
        team.FUN_0052bc6c(mTeams[i]);
        mTeams.erase(mTeams.begin() + i);
        i--;
    next:;
    }
    mTeams.push_back(team);
    FUN_005248d4();
    SPEND(5, mTeams.size());
}

// The kind of wonder, or the end (our name).
inline const S32 *FindWonder(const S32 *first, const S32 *last, S32 kind)
{
    for (; first != last; ++first) {
        if (*first == kind)
            break;
    }
    return first;
}

void EEWorld::FUN_0052d3fe()
{
    for (U32 i = 1; i < mPlayerCount; i++) {
        EEPlayer *player = GetPlayer(i);
        S32 sign = 0;
        U32 j;

        if (player != NULL) {
            if (FindWonder(&*player->mUnknown8e8.begin(), &*player->mUnknown8e8.end(), kAlliedWonder) != &*player->mUnknown8e8.end()) {
                for (j = 1; j < mPlayerCount; j++) {
                    if (j != i && mPlayers[j] != NULL && player->mIsEnemy[j] == 1
                        && FindWonder(&*GetPlayer(j)->mUnknown8e8.begin(), &*GetPlayer(j)->mUnknown8e8.end(), kAlliedWonder) != &*GetPlayer(j)->mUnknown8e8.end())
                        goto next;
                }
                sign = 1;
            } else {
                for (j = 1; j < mPlayerCount; j++) {
                    if (j != i && mPlayers[j] != NULL) {
                        if (player->mIsEnemy[j] == 0) {
                            if (FindWonder(&*GetPlayer(j)->mUnknown8e8.begin(), &*GetPlayer(j)->mUnknown8e8.end(), kAlliedWonder) != &*GetPlayer(j)->mUnknown8e8.end()) {
                                if (sign < 0)
                                    goto next;
                                sign = 1;
                            }
                        } else if (player->mIsEnemy[j] == 1
                            && FindWonder(&*GetPlayer(j)->mUnknown8e8.begin(), &*GetPlayer(j)->mUnknown8e8.end(), kAlliedWonder) != &*GetPlayer(j)->mUnknown8e8.end()) {
                            if (sign > 0) {
                                sign = 0;
                                break;
                            }
                            sign = -1;
                        }
                    }
                }
            }
            if (sign > 0)
                player->SetPopulationBonus(player->GetPopulationBonus() + (S32)(DAT_00917bb0.GetField_0(36) * DAT_00918300.mUnknownd4));
            else if (sign < 0)
                player->mUnknownb1c -= (S32)(DAT_00917bb0.GetField_4(36) * DAT_00918300.mUnknownd4);
        }
    next:;
    }
    SPEND(3, mTeams.size());
}

void EEWorld::FUN_00530d4b()
{
    for (U32 i = 1; i < mPlayerCount; i++) {
        EEPlayer *player = GetPlayer(i);
        S32 sign = 0;
        U32 j;

        if (player != NULL) {
            if (FindWonder(&*player->mUnknown8e8.begin(), &*player->mUnknown8e8.end(), kAlliedWonder) != &*player->mUnknown8e8.end()) {
                for (j = 1; j < mPlayerCount; j++) {
                    if (j != i && mPlayers[j] != NULL && player->mIsEnemy[j] == 1
                        && FindWonder(&*GetPlayer(j)->mUnknown8e8.begin(), &*GetPlayer(j)->mUnknown8e8.end(), kAlliedWonder) != &*GetPlayer(j)->mUnknown8e8.end())
                        goto next;
                }
                sign = 1;
            } else {
                for (j = 1; j < mPlayerCount; j++) {
                    if (j != i && mPlayers[j] != NULL) {
                        if (player->mIsEnemy[j] == 0) {
                            if (FindWonder(&*GetPlayer(j)->mUnknown8e8.begin(), &*GetPlayer(j)->mUnknown8e8.end(), kAlliedWonder) != &*GetPlayer(j)->mUnknown8e8.end()) {
                                if (sign < 0)
                                    goto next;
                                sign = 1;
                            }
                        } else if (player->mIsEnemy[j] == 1
                            && FindWonder(&*GetPlayer(j)->mUnknown8e8.begin(), &*GetPlayer(j)->mUnknown8e8.end(), kAlliedWonder) != &*GetPlayer(j)->mUnknown8e8.end()) {
                            if (sign > 0) {
                                sign = 0;
                                break;
                            }
                            sign = -1;
                        }
                    }
                }
            }
            if (sign > 0)
                player->SetPopulationBonus(player->GetPopulationBonus() - (S32)(DAT_00917bb0.GetField_0(36) * DAT_00918300.mUnknownd4));
            else if (sign < 0)
                player->mUnknownb1c += (S32)(DAT_00917bb0.GetField_4(36) * DAT_00918300.mUnknownd4);
        }
    next:;
    }
    SPEND(3, mTeams.size());
}

void EEWorld::FUN_0052d5d7(U32 player, U32 other, U32 isEnemy)
{
    EEPlayer *first = GetPlayer(player);
    EEPlayer *second = GetPlayer(other);
    bool wasFriend = first->mIsEnemy[other] == 0;

    first->FUN_0055b8e1(second, isEnemy, mMap);
    if (isEnemy == 0) {
        if (!wasFriend && second->mIsEnemy[player] == 0)
            FUN_0052d27f(player, other);
    } else if (wasFriend && second->mIsEnemy[player] == 0) {
        FUN_00530f24(player, other);
    }
}

void EEWorld::FUN_0053b7ab()
{
    mUnknownb99 = true;
    if (!UShutdownInProgress() && mMap != NULL) {
        FUN_0052f853();
        EEUnitPicker::DAT_009125d8.mLock->Enter();
        EEUnitPicker::DAT_009125d8.FUN_0050f663();
        EEUnitPicker::DAT_009125d8.mLock->Leave();
    }
    if (gUIManager != NULL && gUIManager->mUnknown130 != NULL)
        gUIManager->mUnknown130->FUN_0058f623();
    if (mOptions.mField_380.GetLength() > 0 && mOptions.mField_3fc > 0 && !mUnknownb98)
        FUN_00534f42();
    FUN_005316d1();
    DAT_00918300.mUnknownb18->Enter();
    FUN_0052e1ad();
    DAT_00918300.mUnknownb18->Leave();
    if (mEnvironment != NULL) {
        mEnvironment->FUN_005244a9(false);
        delete mEnvironment;
        mEnvironment = NULL;
    }
    DAT_00917d00.FUN_004a0c11();
    if (mEffects != NULL)
        mEffects->FUN_004fbe75();
    FUN_0052e0d2();
    DAT_00917548.FUN_00663955();
    EEScenarioManager *&scenarioManager = mScenarioManager;
    delete scenarioManager;
    scenarioManager = NULL;
    mTeams.clear();
    EECalamityManager::Instance()->FUN_004a8aa4();
    for (U32 i = 1; i < mPlayerCount; i++) {
        if (mPlayers[i] != NULL && GetPlayer(i)->mUnknowna2c < kUnitClassCount) {
            for (U32 j = 1; j < mPlayerCount; j++) {
                if (mPlayers[j] != NULL) {
                    GetPlayer(j)->FUN_0055c0a2(GetPlayer(i)->mUnknowna2c);
                    GetPlayer(j)->FUN_0055c07f(GetPlayer(i)->mUnknowna2c);
                }
            }
            GetPlayer(i)->FUN_0055bbe0(kUnitClassCount);
        }
    }
    RTSWorld::FUN_0053b7ab();
    if (gUserInterfaceThread != NULL)
        gUserInterfaceThread->FUN_00661b3f();
    FUN_00535c1f();
    delete DAT_009428a8;
    DAT_009428a8 = NULL;
    DAT_00917d00.FUN_004a332b();
    EEMessage::DAT_008cfa04 = false;

    std::map<U32, EEComplexUnit *>::iterator known;
    std::deque<EEComplexUnit *>::iterator each;
    for (each = mUnknownaf0.begin(); each != mUnknownaf0.end(); each++)
        (*each)->FUN_004fcad3();
    for (each = mUnknownb04.begin(); each != mUnknownb04.end(); each++)
        (*each)->FUN_004fcad3();
    for (each = mUnits.begin(); each != mUnits.end(); each++)
        (*each)->FUN_004fcad3();
    for (known = mUnknownad0.begin(); known != mUnknownad0.end(); ++known)
        known->second->FUN_004fcad3();
    mUnknownaf0.clear();
    mUnknownb04.clear();
    mUnits.clear();
    mUnknownad0.clear();
    EEPPatrolGroup::FUN_00552bcb();
    FUN_00499a65();
    DAT_008abc80 = 2000;
    EEPCalamityHelper *&calamities = mUnknownb2c;
    delete calamities;
    calamities = NULL;
    EEInfluenceTable *&influence = mInfluence;
    delete influence;
    influence = NULL;
    mField_b94 = 0;
    if (gSoundManager != NULL)
        gSoundManager->SetIsMuted(false);
    if (DAT_00919850 != NULL)
        DAT_00919850->FUN_004ca0f5();
    delete DAT_00943518;
    DAT_00943518 = NULL;
    mUnknownb99 = false;
}

void EEWorld::FUN_0052d9e8()
{
    for (RTSUnit *unit = RTSWorld::mUnits.mFirst; unit != NULL; unit = unit->mLink->mNext)
        unit->FUN_005f3467();
    GetOwnPlayer()->FUN_0055bc4e();
}

void EEWorld::FUN_0052da13(U32 number, U32 major, U32 minor, RTSMap *map)
{
    FSMemoryFile file(1000, true, 1);
    EEPlayer *old = GetPlayer(number);
    U32 i, j;

    FUN_0053b8ac();
    EEHumanPlayer *player = new EEHumanPlayer;
    old->EEPlayer::FUN_0055fdc0(major, minor, file);
    file.SetPosition(0, 0, false);
    player->EEPlayer::FUN_0055fc01(major, minor, file);
    EEUnit *next;
    for (EEUnit *gone = (EEUnit *)old->mFirstUnit; gone != NULL; gone = next) {
        next = (EEUnit *)gone->mNext;
        if (gone->mComplexUnit != NULL)
            gone->mComplexUnit->FUN_005331a9();
        gone->FUN_00616c31(false, false, false);
        old->FUN_0055fd76(gone, false);
    }
    old->FUN_0055f947();
    old->FUN_0055fa26();
#ifdef PORT
    if (IsFixed(kFixPlayersLeaveWithTheirUnits)) {          // path points aren't in the player's list, only in the world's
        RTSUnit *following;
        for (RTSUnit *left = RTSWorld::mUnits.mFirst; left != NULL; left = following) {
            following = left->mLink->mNext;
            if (left->mPlayer == old)
                left->FUN_00628b8e();
        }
    }
#endif
    for (i = 0; i < mUnknown4.size(); i++)
        ((EEComplexUnit *)mUnknown4[i].first)->FUN_004fcad3();
    mUnknown4.clear();
    for (i = 0; i < mPlayerCount; i++) {
        if (old != mPlayers[i]) {
            for (j = 0; j < GetPlayer(i)->mAllies.size(); j++) {
                if (GetPlayer(i)->mAllies[j] == old) {
                    GetPlayer(i)->FUN_0055940d(old);
                    GetPlayer(i)->mAllies.push_back(player);
                }
            }
        } else {
            for (j = 0; j < GetPlayer(i)->mAllies.size(); j++)
            {
                EEPlayer *ally = old->mAllies[j];
                player->mAllies.push_back(ally);
            }
        }
    }
    if (!mUnknownba1 && old->mPlayerNumber > 0) {
        old->GetUpgrade(310)->FUN_00628285(old);
        old->GetUpgrade(306)->FUN_00628285(old);
        old->GetUpgrade(307)->FUN_00628285(old);
        old->GetUpgrade(360)->FUN_00628285(old);
        old->GetUpgrade(717)->FUN_00628285(old);
        old->GetUpgrade(32)->FUN_00628285(old);
        old->GetUpgrade(480)->FUN_00628285(old);
    }
    FUN_0053ba03(number, player);
    EETechTree *techTree = player->mTechTree;
    techTree->FUN_005bc93e(player);
    for (i = 0; i < player->GetWaitingCount(); i++) {
        RTSUnit *unit = player->FUN_0055fad7(i);

        unit->FUN_00628f47(map);
        FUN_0053b8e7(unit, NULL);
    }
    player->FUN_0055fa26();
    techTree->FUN_005bc173(DAT_00918300.mUnknownb98, true);
    if (!mUnknownba1 && player->mPlayerNumber > 0) {
        player->GetUpgrade(310)->FUN_00627d0f(player, 127);
        player->GetUpgrade(306)->FUN_00627d0f(player, 127);
        player->GetUpgrade(307)->FUN_00627d0f(player, 127);
        player->GetUpgrade(360)->FUN_00627d0f(player, 127);
        player->GetUpgrade(717)->FUN_00627d0f(player, 127);
        player->GetUpgrade(32)->FUN_00627d0f(player, 127);
        player->GetUpgrade(480)->FUN_00627d0f(player, 127);
    }
    for (EEUnit *unit = (EEUnit *)player->mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext) {
        unit->FUN_00616bf5(unit->FUN_005f3487());
        if (unit->mClass->Slot54() && unit->mComplexUnit->mUnknown340 == true)
            ((EEPlayer *)unit->mPlayer)->FUN_00558c93(unit->mClass->mIndex);
    }
    player->FUN_0055fd9b(major, minor);
    SPEND(10, mTeams.size());
}

void EEWorld::FUN_0052df23()
{
    EETeam team;
    EEPlayer *world = GetPlayer(0);
    std::vector<U32> unused;
    U32 i;

    mTeams.clear();
    if (mTeams.size() == 0) {
        for (i = 1; i < mPlayerCount; i++) {
            if (!mPlayers[i]->mUnknown467) {
                team.FUN_0052bca0(i);
                mTeams.push_back(team);
                team.mPlayers.clear();
            }
        }
    }
    for (i = 1; i < mPlayerCount; i++) {
        if (!mPlayers[i]->mUnknown467) {
            for (U32 j = i + 1; j < mPlayerCount; j++) {
                if (!mPlayers[j]->mUnknown467
                    && (mPlayers[j] == mPlayers[i] || GetPlayer(i)->mIsEnemy[mPlayers[j]->mPlayerNumber] == 0))
                    FUN_0052d27f(i, j);
            }
        }
    }
    for (i = 1; i < mPlayerCount; i++)
        world->FUN_0055b8e1(GetPlayer(i), 1, mMap);
    for (i = 1; i < mPlayerCount; i++) {
        if (mPlayers[i] != NULL)
            GetPlayer(i)->FUN_0055b8e1(GetPlayer(0), 1, mMap);
    }
    FUN_005248d4();
}

void EEWorld::FUN_0052e0aa(EEUnit *unit)
{
    std::map<EEUnit *, U32>::iterator found = mUnknown9a4.find(unit);

    if (found->second > 0)
        found->second--;
}

void EEWorld::FUN_0052e0d2()
{
    bool isEnding = false;
    U32 i;

    if (!mUnknownb99) {
        mUnknownb99 = true;
        isEnding = true;
    }
    U32 count = mPlayerCount;
    for (i = 0; i < count; i++) {
        EEPlayer *player = GetPlayer(i);

        if (player != NULL) {
            player->FUN_0055f8bb(false, true);
            EEUnit *next;
            for (EEUnit *unit = (EEUnit *)player->mFirstUnit; unit != NULL; unit = next) {
                next = (EEUnit *)unit->mNext;
                if (unit->mComplexUnit != NULL)
                    unit->mComplexUnit->FUN_005331a9();
                unit->FUN_00616c31(false, false, false);
                player->FUN_0055fd76(unit, false);
            }
            player->FUN_0055f947();
            player->FUN_0055fa26();
        }
    }
    for (i = 0; i < mUnknown4.size(); i++)
        mUnknown4[i].first->FUN_004fcad3();
    mUnknown4.clear();
    RTSWorld::mUnits.mFirst = NULL;
    if (isEnding)
        mUnknownb99 = false;
}

void EEWorld::FUN_0052e1ad()
{
    DAT_00918300.mUnknownb18->Enter();
    while (mUnknown9c0.size() > 0) {
        EEGhostUnit *ghost = mUnknown9c0.back();

        mUnknown9c0.pop_back();
        delete ghost;
    }
    DAT_00918300.mUnknownb18->Leave();
}

void EEWorld::FUN_0052e203(FSFileSpec &file, bool leaksToo)
{
    UWideString unused;

    for (U32 i = 0; i < mPlayerCount; i++) {
        if (mPlayers[i] != NULL)
            GetPlayer(i)->FUN_00555fda(file);
        fprintf(file, "\n\n");
    }
    EEGraphicEffect::FUN_004d1488(file);
    EEGraphicObject::FUN_004d1f02(file);
    EESoundObject::FUN_004d4947(file);
    EEButtonObject::FUN_004cfd6e(file);
    EETerrainTable::FUN_004d5723(file);
    gTextureManager->DumpAllLoadedMedia(file);
    gModelManager->DumpAllLoadedMedia(file);
    if (leaksToo == true) {
        EEComplexUnit::FUN_005eb368(file);
        UReferenceCounter::DumpAllLeakedReferences(file);
    }
}

void EEWorld::FUN_0052e2b7(unsigned char result, U32 number)
{
    EEPlayer *player = GetPlayer(number);

    FUN_00531233(number);
    FUN_00530c2f(number);
    if (!mOptions.mField_409 || result == 1)
        player->mUnknown465 = true;
    player->mStatistics.mUnknown300 = gPhysicsThread->mTime;
    DAT_00918300.mScenarioManager->FUN_005a18d0();
    if (player == GetOwnPlayer()) {
        DAT_009428a8->FUN_005150f2();
        EEMessage::DAT_008cfa04 = true;
    }
}

void EEWorld::FUN_0052e329(EEGameState *state)
{
    UWideString name;
    bool isUsed[kMaxPlayers];
    U32 i, color;

    memset(isUsed, 0, sizeof(isUsed));
    for (i = 0; i < state->FUN_005334fa(); i++) {
        for (color = 0; color <= kNumPlayerOptions; color++) {
            if (EEColorTable::FUN_00526b85(color) == mPlayers[i]->mColor) {
                isUsed[color] = true;
                break;
            }
        }
    }
    state->FUN_005334fa();                      // twice, as the original
    for (i = state->FUN_005334fa(); i <= kNumPlayerOptions; i++) {
        if (mPlayers[i] == NULL) {
            gResource->GetString(30241, name);
            EEPlayer *player = new EEComputerPlayer(name, i);

            for (color = 0; color <= kNumPlayerOptions; color++) {
                if (!isUsed[color]) {
                    player->FUN_00526b3a(EEColorTable::FUN_00526b85(color));
                    isUsed[color] = true;
                    break;
                }
            }
            player->FUN_0055b8bb(999999);
            FUN_0053ba03(i, player);
            if (!mUnknownba1 && i > 0) {
                player->GetUpgrade(310)->FUN_00627d0f(player, 127);
                player->GetUpgrade(306)->FUN_00627d0f(player, 127);
                player->GetUpgrade(307)->FUN_00627d0f(player, 127);
                player->GetUpgrade(360)->FUN_00627d0f(player, 127);
                player->GetUpgrade(717)->FUN_00627d0f(player, 127);
                player->GetUpgrade(32)->FUN_00627d0f(player, 127);
                player->GetUpgrade(480)->FUN_00627d0f(player, 127);
            }
        }
    }
    SPEND(1, mTeams.size());
}

void EEWorld::FUN_0052e577(const GETransformation &camera, bool always)
{
    if (always || mScenarioManager == NULL || !mScenarioManager->mUnknown235) {
        RTSWorld::FUN_0053b945(camera);
        DAT_00919470.SetCamera(camera);
#ifdef PORT
        if (gLook.mIsSmooth)
            SmoothSetCamera(camera, false);
#endif
    }
}

void EEWorld::FUN_0053b7e9(ESChecksum &checksum)
{
    RTSWorld::FUN_0053b7e9(checksum);
    U32 seed = gUserInterfaceThread->mSeed;
    checksum.AddChecksum("EEWorld", seed);
}

EEContagionManager *EEWorld::FUN_0052e5ed()
{
    return mUnknownb2c->mUnknownc;
}

U32 EEWorld::FUN_0052e5f7(EEUnit *resource)
{
    std::map<EEUnit *, U32>::iterator found = mUnknown9a4.find(resource);
    U32 count = 0;

    if (found == mUnknown9a4.end())
        mUnknown9a4[resource] = count;
    else
        count = found->second;
    return count;
}

void EEWorld::FUN_0052e64e(const GE2DPoint &screen, GE3DPoint &direction)
{
    KEPT scale = 1.0f / DAT_00919470.GetHalfWidth();
    float half = DAT_00919470.GetOrthographicRectangle().GetWidth() * 0.5f;
    GE2DPoint point((screen.GetX() - DAT_00919470.GetXCenter()) * scale, (screen.GetY() - DAT_00919470.GetYCenter()) * scale);

    direction.SetX(point.GetX() * half);
    direction.SetY(0.0f);
    direction.SetZ(-(point.GetY() * half));
}

void EEWorld::FUN_0052e6b0(std::vector<EEPlayer *> &players)
{
    players.resize(mUnknownb8c);
    for (U32 i = 0; i < mUnknownb8c; i++)
        players[i] = GetPlayer(i);
}

EEPlayer *EEWorld::FUN_0052e6ef(unsigned char slot)
{
    EEPlayer *player = NULL;

    for (U32 i = 1; i < mPlayerCount; i++) {
        if (mPlayers[i]->mUnknown464 == slot) {
            player = GetPlayer(i);
            break;
        }
    }
    return player;
}

EEUnit *EEWorld::FUN_0052e728(S32 x, S32 y, U32 unitID)
{
    EEUnit *found = NULL;

    for (std::vector<std::pair<RTSUnit *, RTSUnit *> >::iterator each = mUnknown4.begin(); each != mUnknown4.end(); each++) {
        EEUnit *unit = (EEUnit *)each->first;

        if (unit != NULL && unit->GetTileX() == x && unit->GetTileY() == y && unit->mClass->mIndex == 260
            && unit->mHitPoints == (S32)unitID) {
            found = unit;
            break;
        }
    }
    return found;
}

void EEWorld::FUN_0052e772(EEUnit *unit)
{
    std::map<EEUnit *, U32>::iterator found = mUnknown9a4.find(unit);

    if (found == mUnknown9a4.end())
        mUnknown9a4[unit] = 1;
    else
        found->second++;
}

void EEWorld::FUN_0052e7c8(EEGameState *state, bool isLocked)
{
    Class_00675e7f campaigns;
    EEPlayerOptions options;
    UWideString name;
    UWideString ownName;
    U32 ownPlayer = 0;
    bool isLoaded = state->mIsLoaded;
    bool isOther = false;                       // it's another player's view than the state's
    U32 i;

    if (!isLocked)
        DAT_00918300.mLock->WriteLock();
    mUnknownd8.FUN_0055e261();
    state->ReadLock();
    gUserInterfaceThread->FUN_006620a1(0.5f);
    mOptions = DAT_00917588.mOptions;
    EEComplexUnit::DAT_008b0fa8 = false;
    gUserInterfaceThread->mSeed = state->mSeed;
    FUN_0053229a(state->mMap);
    gGraphicsThread->FUN_004ffd92();
    FUN_005334a1(state->mEffects);
    if (state->mUnknown4fd == true)
        FUN_0053ba28(kMaxPlayers);
    else
        FUN_0053ba28(state->FUN_005334fa());
    gUserInterfaceThread->FUN_006620a1(16.0f / 30.0f);
    mUnknownba0 = false;
    mUnknownb70 = 0.0f;
    mUnknownb8c = state->mUnknown4f0;
    mLastTown = state->mUnknown4f4;
    mLastHerd = state->mUnknown4f8;
#ifdef PORT
    mUsesCarbon = state->mConquest500 || (IsConquest() && (GetMap()->mUnknown181730 & kMarsMap) != 0);
#endif
    DAT_008cf760 = 0;
    FUN_0052f26a(mMap);
    gUserInterfaceThread->FUN_006620a1(17.0f / 30.0f);
    if (DAT_0091984c->GetNumHumanPlayers() > 1) {
        if (DAT_00919850 != NULL)
            ownName = DAT_00918ea8.mValues.mSierraUserID;
        else
            ownName = DAT_00918ea8.mValues.mPlayerName;
        for (i = 0; i < state->FUN_005334fa(); i++) {
            if (state->mPlayers[i]->mName == ownName) {
                ownPlayer = i;
                if (state->mOwnPlayer != i)
                    isOther = true;
                break;
            }
        }
    } else
        ownPlayer = state->mOwnPlayer;
    mOwnPlayer = ownPlayer;
    DAT_0091984c->SetPlayerNumber(ownPlayer);
    FUN_0053ba3c(state->mOptions.mGameUnitLimit);
    gUserInterfaceThread->FUN_006620a1(18.0f / 30.0f);
    FUN_00530659();
    gUserInterfaceThread->FUN_006620a1(19.0f / 30.0f);
    FUN_0052f29a(state);
    gUserInterfaceThread->FUN_006620a1(20.0f / 30.0f);
    FUN_0052f327(state);
    gUserInterfaceThread->FUN_006620a1(21.0f / 30.0f);
    if (state->mUnknown4fd == true)
        FUN_0053ba28(kMaxPlayers);
    else
        FUN_0053ba28(state->FUN_005334fa());
    for (i = 0; i < mPlayerCount; i++) {
        EEPlayer *player = GetPlayer(i);

        player->mUnknown468.FUN_00521da5(player, state->mMajor, state->mMinor);
    }
    gArtificialIntelligence->FUN_0042f30a();
    gUserInterfaceThread->FUN_006620a1(22.0f / 30.0f);
    if (state->FUN_00533513() > 0) {
        for (i = 0; i < state->FUN_00533513(); i++)
            mTeams.push_back(state->mTeams[i]);
        for (i = mPlayerCount; i <= kNumPlayerOptions; i++) {
            if (mPlayers[i] == NULL)
                FUN_00530c2f(i);
        }
    } else
        FUN_0052df23();
    mUnknownb88 = state->mOptions.mWondersForVictory;
    mUnknownb96 = state->mOptions.mVictoryAllowed;
    FUN_00531292(state->mTimeOfDay);
    DAT_00918300.SetGameSpeed(state->mGameSpeed);
    EEMessage::DAT_008cfa04 = DAT_00918300.GetOwnPlayer()->mUnknown467;
    FUN_005334dc(state->mScenarioManager);
    FUN_00531191(state->mEnvironment);
    mUnknownb9f = state->mOptions.mLockTeams;
    mUnknownb9b = state->mUnknown4ff;
    mUnknownb9a = state->mOptions.mCheatCodes;
    mCamera.FUN_0051ee45();
    mCamera.FUN_0051ee2e();
    mCamera.FUN_0051cc0a();
    mCamera.FUN_0051e790();
    if (isOther == true)
        mCamera.FUN_0051ec85(GE3DPoint(mMap->GetSize() * 0.5f, mMap->GetSize() * 0.5f, 0.0f), true, true);
    else
        mCamera.FUN_0051ec85(state->mCamera, false, true);
    mCamera.FUN_0051ee1d();
    state->FUN_0052586e();
    gUserInterfaceThread->FUN_006620a1(23.0f / 30.0f);
    EEComplexUnit::DAT_008b0fa8 = true;
    if (isLoaded)
        FUN_0053bb63("Game loaded.", false, &state->mChecksum);
    else
        FUN_0053bb63("Game initialized.", false, NULL);
    if (mPlayerCount != GetMap()->mPlayerCount)
        GetMap()->FUN_00511694(mPlayerCount);
    DAT_009428a8->mPlayer = GetPlayer(mOwnPlayer);
    if (state->mUnknown501 == true) {
        for (S32 y = 0; y < mMap->GetSize(); y++) {
            for (S32 x = 0; x < mMap->GetSize(); x++) {
                RTSTile *tile = mMap->GetTile(x, y);

                if (tile != NULL) {
                    mMap->GetTerrainMesh().ReferenceTile(x, y);
                    mMap->GetTerrainMesh().DereferenceTile(x, y);
                    for (i = 1; i < mPlayerCount; i++) {
                        GetPlayer(i)->FUN_00559241(tile, x, y);
                        GetPlayer(i)->FUN_00555f97(tile);
                    }
                }
            }
        }
    }
    DAT_009428a8->FUN_00515a8e();
    DAT_009428a8->FUN_005150f2();
    DAT_009428a8->FUN_00515611();
    FUN_0052d9e8();
    DAT_009428a8->FUN_00515a8e();
    DAT_009428a8->FUN_005150f2();
    DAT_009428a8->FUN_00515611();
    gUserInterfaceThread->FUN_006620a1(24.0f / 30.0f);
    DAT_00917bc8.FUN_00427d42(mMap);
    DAT_00917d00.FUN_004a332b();
    gUserInterfaceThread->FUN_006620a1(25.0f / 30.0f);
    if (mEnvironment != NULL)
#ifdef PORT
        mEnvironment->FUN_005244a9((mOptions.mDifficultyLevel & kRuleWeather) != 0
                                   || (DAT_00918ea8.mValues.mUnknown5b9 && !DAT_0091984c->GetIsMultiplayerSession()));
    if (DAT_0091984c->IsServer())
        ((EEServer *)DAT_0091984c)->SetHasFineTicks((mOptions.mDifficultyLevel & kRuleFineTicks) != 0);
#else
        mEnvironment->FUN_005244a9(DAT_00918ea8.mValues.mUnknown5b9 && !DAT_0091984c->GetIsMultiplayerSession());
#endif
    if (mEnvironment != NULL)
        mEnvironment->FUN_005248d4();
    FUN_0053115b(state->mCalamities);
    if (mUnknownb2c->mUnknown8 != NULL)
        EECalamityManager::Instance()->FUN_004a90dd(state->mMajor, state->mMinor, mUnknownb2c->mUnknown8);
    gUserInterfaceThread->FUN_006620a1(26.0f / 30.0f);
    state->ReadUnlock();
    gMusicManager->FUN_0052723c(1);
    gMusicManager->FUN_005272b5();
    DAT_009174e0.FUN_0051ae6a(DAT_00918ea8.mValues.mAmbientSounds);
    DAT_009174e0.FUN_0051af3c();
    gGraphicsThread->FUN_004ffd92();
    gGraphicsThread->FUN_004ffd4f();
    EEUnitPicker::DAT_009125d8.mLock->Enter();
    EEUnitPicker::DAT_009125d8.FUN_0050f663();
    EEUnitPicker::DAT_009125d8.mLock->Leave();
    DAT_009428a8->FUN_00515611();
    DAT_00917d00.FUN_004a3136(mMap);
    gUserInterfaceThread->FUN_006620a1(27.0f / 30.0f);
    for (i = 1; i < mPlayerCount; i++) {
        EEPlayer *player = DAT_00918300.GetPlayer(i);

        if (player != NULL) {
            if (player->mComputerPlayer != NULL)
                player->mComputerPlayer->FUN_0043d74b();
            else
                player->FUN_0055c7c0();
        }
    }
    gPhysicsThread->mUnknowne1 = true;
    gPhysicsThread->mUnknowncc = 0;
    if (state->mMajor == 0 && state->mMinor <= 152) {
        for (i = 1; i < mPlayerCount; i++) {
            options = mOptions.mPlayers[i - 1];
            options.mColor = EEColorTable::FUN_004d063f(GetPlayer(i)->mColor);
            mOptions.mPlayers[i - 1] = options;
        }
    }
#ifdef PORT
    // a saved game of The Art of Conquest's own campaigns doesn't open their scenarios (aoc:0068f56d)
    if (!(IsConquest() && EECampaignFormManager::FUN_00675bfd(state->mOptions.mField_380) != 0))
#endif
    if (EEWorld::DAT_00918300.mUnknown51c.mField_380.GetLength() > 0 && EEWorld::DAT_00918300.mUnknown51c.mField_3fc > 0)
        campaigns.FUN_00675f8a(UWideString(DAT_009139a8), state->mOptions.mField_380, state->mOptions.mField_394,
                               state->mOptions.mField_3fc);
    if (EEWorld::DAT_00918300.mUnknown51c.FUN_00524e74(name))
        GetPlayer(mOwnPlayer)->mUnknown468.FUN_00521eb4(name);
    if (state->mOptions.mGameType == 0 || state->mOptions.mGameType == 3)
        FUN_005c2bfa();
    FUN_0052f727();
    gUserInterfaceThread->FUN_006620a1(28.0f / 30.0f);
    if (!gUIManager->mUnknown13c)
        mScenarioManager->FUN_005a26ac();
    mScenarioManager->FUN_005a2659();
    gUserInterfaceThread->FUN_006620a1(29.0f / 30.0f);
    FUN_00530989();
    if (gUIManager->mUnknown13c == true && mUnknownb97 == true)
        FUN_0053ba28(state->mUnknown4f0);
    if (state->mIsLoaded == true)
        FUN_00531079(state->mMajor, state->mMinor);
    for (i = 0; i < mPlayerCount; i++) {
        if (GetPlayer(i) != NULL) {
            GetPlayer(i)->FUN_00559117();
            GetPlayer(i)->FUN_0055c631();
        }
    }
    mUnknownba3 = true;
    for (i = 0; i < mPlayerCount; i++) {
        if (GetPlayer(i) != NULL)
            GetPlayer(i)->FUN_00557585();
    }
    mUnknownba3 = false;
    mUnknownba2 = false;
    mField_b94 = 0;
    if (!isLocked)
        DAT_00918300.mLock->WriteUnlock();
    EEWorld::DAT_00918300.mUnknown51c.FUN_00525521();
}

void EEWorld::FUN_0052f26a(RTSMap *map)
{
    FUN_005334bf(new EEInfluenceTable(map, mPlayerCount));
}

void EEWorld::FUN_0052f29a(EEGameState *state)
{
    delete DAT_009428a8;
    DAT_009428a8 = new EEMiniMap(GERasterizer::GetActiveRasterizer()->GetScreen(DAT_00918ea8.mValues.mScreenID), NULL, state->mPlayers[state->mOwnPlayer]);
    DAT_009428a8->FUN_00514536(GetMap());
    EEUIMiniMap::FUN_0065ec44(DAT_009428a8);
}

void EEWorld::FUN_0052f327(EEGameState *state)
{
    U32 i, j;

    for (i = 0; i < state->FUN_005334fa(); i++) {
        EEPlayer *player = state->GetPlayer(i);

        FUN_0053ba03(i, player);
        EETechTree *techTree = player->mTechTree;
        techTree->FUN_005bc93e(player);
        if (!techTree->GetUnknown4fc())
            techTree->FUN_005bc8f6(state->mOptions.mStartingEpoch, state->mOptions.mEndingEpoch);
        for (j = 0; j < player->GetWaitingCount(); j++) {
            RTSUnit *unit = player->FUN_0055fad7(j);

            unit->FUN_00628f47(state->mMap);
            if (!state->mIsLoaded && unit->mLink != NULL)
                ((EEComplexUnit *)unit)->FUN_005f17af();
            FUN_0053b8e7(unit, NULL);
        }
        if (state->mIsLoaded)
            player->FUN_0055fa26();
        else
            player->FUN_0055f8bb(false, true);
        if (state->mIsLoaded && player->mPlayerNumber < state->mMap->mPlayerCount)
            state->mMap->FUN_00519022(player);
#ifdef PORT
        if (IsConquest()) {                     // what a map without water or without space has no use for. aoc:0056c249
            static const S32 kOfWater[] = { 2023, 10007, 3047, 1022 };      // docks, the lighthouse, hurricanes
            static const S32 kOfSpace[] = { 15000, 15009, 15029, 1089 };    // docks, turrets, the station, meteors

            if (GetMap()->mUnknown181730 & kMarsMap)
                for (S32 technology : kOfWater)
                    techTree->FUN_004019a1(technology)->mUnknown1d = false;
            if (!DAT_00917bc8.HasSpace())
                for (S32 technology : kOfSpace)
                    techTree->FUN_004019a1(technology)->mUnknown1d = false;
        }
#endif
        techTree->FUN_005bc173(DAT_00918300.mUnknownb98, true);
        for (j = 0; j < kUnitClassCount; j++) {
            EEUnitClassUpgrade *upgrade = player->mUpgrades[j];

            if (upgrade != NULL) {
                S32 unitClass = upgrade->mUnitClass->mIndex;

                FUN_00638c1b(upgrade, unitClass, EEGameVariant::Get(mOptions.mGameVariant)->FUN_0040f834(unitClass), player);
            }
        }
        if (!mUnknownba1 && i > 0) {
            player->GetUpgrade(310)->FUN_00627d0f(player, 127);
            player->GetUpgrade(306)->FUN_00627d0f(player, 127);
            player->GetUpgrade(307)->FUN_00627d0f(player, 127);
            player->GetUpgrade(360)->FUN_00627d0f(player, 127);
            player->GetUpgrade(717)->FUN_00627d0f(player, 127);
            player->GetUpgrade(32)->FUN_00627d0f(player, 127);
            player->GetUpgrade(480)->FUN_00627d0f(player, 127);
        }
        for (EEUnit *unit = (EEUnit *)player->mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext) {
            unit->FUN_00616bf5(unit->FUN_005f3487());
            if (unit->mClass->Slot54() && unit->mComplexUnit->mUnknown340 == true)
                ((EEPlayer *)unit->mPlayer)->FUN_00558c93(unit->mClass->mIndex);
        }
    }
    FUN_0053b728(false);
    if (state->mIsLoaded) {
        for (i = 0; i < state->FUN_005334fa(); i++) {
            EEPlayer *player = state->GetPlayer(i);

            player->FUN_0055fd9b(state->mMajor, state->mMinor);
            if (player->mComputerPlayer != NULL && player->mComputerPlayer->mUnknownf03 == true)
                FUN_0052da13(i, state->mMajor, state->mMinor, state->mMap);
        }
    }
    FUN_0053b8ac();
    if (state->mUnknown4fd == true)
        FUN_0052e329(state);
    for (i = 0; i < state->mUnknown490.size(); i++) {
        state->mUnknown490[i]->FUN_0055fd9b(state->mMajor, state->mMinor);
        delete state->mUnknown490[i];
    }
    SPEND(15, mTeams.size());
}

void EEWorld::FUN_0052f727()
{
    if (!mUnknownba1) {
        EEGraphicEffect::FUN_00404c83(184)->FUN_004d15a2(false);
        EEGraphicEffect::FUN_00404c83(185)->FUN_004d15a2(false);
        EEGraphicEffect::FUN_00404c83(186)->FUN_004d15a2(false);
        EEGraphicEffect::FUN_00404c83(188)->FUN_004d15a2(false);
        EEGraphicEffect::FUN_00404c83(86)->FUN_004d15a2(false);
        EEGraphicEffect::FUN_00404c83(96)->FUN_004d15a2(false);
        EEGraphicEffect::FUN_00404c83(98)->FUN_004d15a2(false);
        EEGraphicEffect::FUN_00404c83(210)->FUN_004d15a2(false);
        EESoundObject::FUN_00405a58(519)->FUN_004d49a6();
        EESoundObject::FUN_00405a58(520)->FUN_004d49a6();
        mUnknownba1 = true;
    }
}

S32 EEWorld::FUN_0052f7f6()
{
    S32 result = 0;

    if (DAT_0091984c->IsServer() && DAT_0091984c->GetNumberOfCTsProcessedInPhysics() > 0
        && !DAT_0091984c->GetIsMultiplayerSession()) {
        EEServer *server = dynamic_cast<EEServer *>(DAT_0091984c);

        if (!server->GetIsGamePaused()) {
            server->PauseGame();
            gUserInterfaceThread->FUN_00661c5e(true);
        } else {
            result = 2;
        }
    }
    return result;
}

// What a computer player has gathered is made up: from what the best person has.
void EEWorld::FUN_0052f853()
{
    SPEND(56, mTeams.size());

    std::multimap<S32, U32, std::greater<S32> >::iterator at;
    std::multimap<S32, U32, std::greater<S32> > scores;
    std::map<U32, Class_00532ba5> results;
    Class_00532ba5 result;
    UWideString unused;
    UWideString computerName;
    std::vector<U32> players;
    bool isOwnMissing = false;
    U32 persons = 0;
    U32 i;

    mUnknownd8.mUnknown24 = mUnknownb90;
    mUnknownd8.mUnknown30 = GetMap()->FUN_00513ae5();
    mUnknownd8.mUnknown35 = mUnknownb96;
    mUnknownd8.mUnknown34 = mUnknownb9f;
    mUnknownd8.mUnknown36 = mOptions.mField_409 || (mOptions.mField_380.GetLength() > 0 && mOptions.mField_3fc > 0);
    mUnknownd8.mUnknown37 = mOptions.mField_380.GetLength() > 0 && mOptions.mField_3fc > 0;
    mUnknownd8.mUnknown2c = gPhysicsThread->mTime;
    if (mUnknownd8.mUnknown37)
        mUnknownd8.mUnknown10 = mOptions.mField_380;
    players.clear();
    for (i = 0; i < mPlayerCount; i++) {
        EEPlayer *player = GetPlayer(i);

        if (player->mUnknown467 && player->mUnknowna30 == 0) {
            if (GetPlayer(mOwnPlayer) == player)
                isOwnMissing = true;
            if (!player->mUnknownb44)
                continue;
        }
        players.push_back(i);
    }

    U32 computers = 0;

    scores.clear();
    for (i = 0; i < players.size(); i++) {
        EEPlayer *player = GetPlayer(players[i]);

        if (!player->Slot74()) {
            gResource->GetString(30241, computerName);
            if (player->mName.Equals(computerName))
                sprintf(result.mUnknown364, " #%d", ++computers);
            else
                result.mUnknown364 = "";
            for (U32 resource = 2; resource < 7; resource++) {
                S32 start = EEStartingResources::FUN_00526bc1(mOptions.mStartingResources)->mResources[resource - 2];
                U32 statistic;

                switch (resource) {
                case 2:
                    statistic = 7;
                    break;
                case 3:
                    statistic = 8;
                    break;
                case 4:
                    statistic = 10;
                    break;
                case 5:
                    statistic = 9;
                    break;
                case 6:
                    statistic = 11;
                    break;
                default:
                    continue;
                }

                EEPlayer *best = NULL;

                for (U32 j = 0; j < players.size(); j++) {
                    EEPlayer *other = GetPlayer(players[j]);

                    if (other->Slot74()) {
                        if (best == NULL || other->mStatistics.FUN_0055dcc5(statistic) > best->mStatistics.FUN_0055dcc5(statistic))
                            best = other;
                    }
                }

#ifdef PORT                                     // nobody but computer players
                if (best == NULL)
                    continue;
#endif
                S32 most = best->mStatistics.FUN_0055dcc5(statistic);
                S32 mostUsed = most - best->mResources[resource] + start;
                U32 isEnemy;

                if (player != best)
                    isEnemy = best->mIsEnemy[player->mPlayerNumber];

                float factor = gPhysicsThread->FUN_005531a8(0.5f, 1.5f);
                U32 gathered;
                U32 used;

                if (most > 0) {
                    gathered = URound(most * factor);
                    used = URound(mostUsed * factor);
                } else {
                    used = player->mStatistics.FUN_0055dcc5(statistic);
                    gathered = used;
                }

                S32 missing = used - start - gathered;

                if (missing > 0)
                    gathered += missing;
                used -= URound(gPhysicsThread->FUN_005531a8(0.03f, 0.06f) * used);
                if (gathered > player->mStatistics.FUN_0055dcc5(statistic))
                    player->mStatistics.FUN_0055dc0d(statistic, gathered);
                else
                    gathered = player->mStatistics.FUN_0055dcc5(statistic);
                player->mResources[resource] = start - used + gathered;
            }
        } else {
            result.mUnknown364 = "";
        }

        S32 economy = 0;
        S32 epochs = 0;
        S32 fighting = 0;
        S32 society = 0;
        S32 gathered = 0;
        S32 start = 0;
        S32 left = 0;
        S32 score;

        if (player->mPlayerNumber != 0) {
            player->mStatistics.FUN_0055e022();
            for (S32 kind = 0; kind < (S32)kStatisticCount; kind++) {
                U32 highest = player->mStatistics.FUN_0055dcc5(kind);
                U32 count = player->mStatistics.GetStatistic(kind).mValues.size();

                switch (kind) {
                case 1:
                    fighting += highest * -15;
                    break;
                case 2:
                    fighting += highest * 50;
                    break;
                case 3:
                case 5:
                    fighting += highest * 20;
                    break;
                case 4:
                    fighting += highest * -5;
                    break;
                case 7:
                    gathered += highest;
                    economy += highest / 10;
                    left += player->mResources[2];
                    start += EEStartingResources::FUN_00526bc1(mOptions.mStartingResources)->mResources[0];
                    break;
                case 8:
                    gathered += highest;
                    economy += highest / 10;
                    left += player->mResources[3];
                    start += EEStartingResources::FUN_00526bc1(mOptions.mStartingResources)->mResources[1];
                    break;
                case 9:
                    gathered += highest;
                    economy += highest / 8;
                    left += player->mResources[5];
                    start += EEStartingResources::FUN_00526bc1(mOptions.mStartingResources)->mResources[3];
                    break;
                case 10:
                    gathered += highest;
                    economy += highest / 10;
                    left += player->mResources[4];
                    start += EEStartingResources::FUN_00526bc1(mOptions.mStartingResources)->mResources[2];
                    break;
                case 11:
                    gathered += highest;
                    economy += highest / 8;
                    left += player->mResources[6];
                    start += EEStartingResources::FUN_00526bc1(mOptions.mStartingResources)->mResources[4];
                    break;
                case kStatisticEpoch: {
                    U32 first;

                    if (player->mStatistics.GetStatistic(kind).mValues.size() <= 1)
                        first = 0;
                    else
                        first = player->mStatistics.GetStatistic(kind).mValues[1].mValue;

                    for (U32 j = 0; j < count; j++) {
                        U32 time = player->mStatistics.GetStatistic(kind).mValues[j].mTime + 1;
                        U32 epoch = player->mStatistics.GetStatistic(kind).mValues[j].mValue;

                        if (epoch < first)
                            epoch = first;
                        epochs += (S32)((double)mUnknownd8.mUnknown2c / time * (epoch - first) * 100.0 + 0.5);
                    }
                    break;
                }
                case kStatisticMilitary:
                    fighting += highest * 10;
                    break;
                case kStatisticCitizens:
                    society += highest * 10;
                    break;
                case kStatisticHeroes:
                    society += player->mStatistics.FUN_0055dd02(kind) * 100;
                    break;
                case kStatisticWonders:
                    society += highest * 500;
                    break;
                case kStatisticTributeReceived:
                    gathered += highest;
                    break;
                case kStatisticTechnologies:
                    society += highest * 2;
                    break;
                }
            }

            S32 used = (gathered - left + start) / 4;
            S32 least = mUnknownd8.mUnknown36 ? left : 0;

            economy += used > least ? used : least;
            score = society + fighting + epochs + economy;
        } else {
            score = 0x7fffffff;
        }
        result.mUnknown350 = economy;
        result.mUnknown354 = epochs;
        result.mUnknown358 = fighting;
        result.mUnknown35c = society;
        result.mUnknown34c = score;
        scores.insert(std::pair<const S32, U32>(score, players[i]));
        results.insert(std::pair<U32, Class_00532ba5>(players[i], result));
    }
    mUnknownd8.mUnknown0.clear();
    mUnknownd8.mUnknown0.resize(scores.size());

    U32 mostSeen = 0;

    for (i = 0, at = scores.begin(); at != scores.end(); ++at, ++i) {
        EEPlayer *player = GetPlayer(at->second);
        std::map<U32, Class_00532ba5>::iterator found = results.find(at->second);

        player->mStatistics.FUN_0055dc0d(kStatisticCitizens, player->mStatistics.FUN_0055dcd3(kStatisticCitizens));
        player->mStatistics.FUN_0055dc0d(kStatisticMilitary, player->mStatistics.FUN_0055dcd3(kStatisticMilitary));
        mUnknownd8.mUnknown0[i].mUnknown34c = found->second.mUnknown34c;
        mUnknownd8.mUnknown0[i].mUnknown350 = found->second.mUnknown350;
        (*(mUnknownd8.mUnknown0.begin() + i)).mUnknown354 = found->second.mUnknown354;
        (*(mUnknownd8.mUnknown0.begin() + i)).mUnknown358 = found->second.mUnknown358;
        (*(mUnknownd8.mUnknown0.begin() + i)).mUnknown35c = found->second.mUnknown35c;
        (*(mUnknownd8.mUnknown0.begin() + i)).mUnknown318 = player->mColor;
        (*(mUnknownd8.mUnknown0.begin() + i)).mUnknown304 = player->mName + found->second.mUnknown364;
        (*(mUnknownd8.mUnknown0.begin() + i)).mStatistics = player->mStatistics;
        (*(mUnknownd8.mUnknown0.begin() + i)).mUnknown360 = player->mUnknown464;
        (*(mUnknownd8.mUnknown0.begin() + i)).mUnknown324 = player->mUnknowna30;
        (*(mUnknownd8.mUnknown0.begin() + i)).mUnknown32c = player->mStatistics.mUnknown300 != 0 ? player->mStatistics.mUnknown300 : mUnknownd8.mUnknown2c;
        if (player->mPlayerNumber > 0)
            (*(mUnknownd8.mUnknown0.begin() + i)).mUnknown328 = mOptions.mPlayers[player->mPlayerNumber - 1].mTeam;
        else
            (*(mUnknownd8.mUnknown0.begin() + i)).mUnknown328 = 0;
        for (U32 resource = 2; resource < 7; resource++)
            (*(mUnknownd8.mUnknown0.begin() + i)).mUnknown330[resource] = player->mResources[resource];
        if (player->mPlayerNumber == mOwnPlayer) {
            (*(mUnknownd8.mUnknown0.begin() + i)).mUnknown361 = true;
            mUnknownd8.mUnknown28 = i;
        } else if (isOwnMissing) {
            isOwnMissing = false;
            (*(mUnknownd8.mUnknown0.begin() + i)).mUnknown361 = true;
            mUnknownd8.mUnknown28 = i;
        } else {
            (*(mUnknownd8.mUnknown0.begin() + i)).mUnknown361 = false;
        }
        if (player->Slot74()) {
            (*(mUnknownd8.mUnknown0.begin() + i)).mUnknown362 = true;
            if (i > 0)
                persons++;
            if ((*(mUnknownd8.mUnknown0.begin() + i)).mStatistics.FUN_0055dcc5(kStatisticTilesSeen) > mostSeen)
                mostSeen = (*(mUnknownd8.mUnknown0.begin() + i)).mStatistics.FUN_0055dcc5(kStatisticTilesSeen);
        } else {
            (*(mUnknownd8.mUnknown0.begin() + i)).mUnknown362 = false;
        }
    }
    for (i = 0, at = scores.begin(); at != scores.end(); ++at, ++i) {
        EEPlayer *player = GetPlayer(at->second);

        if (!player->Slot74()) {
            U32 state = player->mUnknowna30;
            U32 seen;

            if (state == 1)
                seen = (U32)(gPhysicsThread->FUN_005531a8(0.75f, 0.9f) * mostSeen + 0.5f);
            else if (state == 2)
                seen = (U32)(gPhysicsThread->FUN_005531a8(0.6f, 0.75f) * mostSeen + 0.5f);
            else
                seen = (U32)(gPhysicsThread->FUN_005531a8(0.6f, 0.9f) * mostSeen + 0.5f);
            (*(mUnknownd8.mUnknown0.begin() + i)).mStatistics.FUN_0055dc0d(kStatisticTilesSeen, seen);
        }
    }    if (persons > 1 && mUnknownd8.mUnknown36 == true)
        mUnknownd8.mUnknown36 = false;
}

void EEWorld::FUN_00530659()
{
    DAT_00917bc8.FUN_00426a47(mMap);
}

void EEWorld::FUN_0053066a()
{
    std::deque<EEComplexUnit *>::iterator found;
    std::deque<EEComplexUnit *>::iterator each;

    if (mUnknownaf0.size() != 0) {
        for (each = mUnknownaf0.begin(); each != mUnknownaf0.end(); each++) {
            std::map<U32, EEComplexUnit *>::iterator known = mUnknownad0.find((*each)->GetUnitID());

            if (known == mUnknownad0.end()) {
                mUnits.push_back(*each);
                (*each)->Reference();
                (*each)->Reference();
                mUnknownad0[(*each)->GetUnitID()] = *each;
            }
            (*each)->FUN_004fcad3();
        }
        mUnknownaf0.clear();
    }
    if (mUnknownb04.size() != 0) {
        for (each = mUnknownb04.begin(); each != mUnknownb04.end(); each++) {
            std::map<U32, EEComplexUnit *>::iterator known = mUnknownad0.find((*each)->GetUnitID());

            if (known != mUnknownad0.end()) {
                found = std::find(mUnits.begin(), mUnits.end(), *each);

                if (found != mUnits.end()) {
                    (*each)->FUN_004fcad3();
                    (*each)->FUN_004fcad3();
                    mUnits.erase(found);
                    mUnknownad0.erase(known);
                }
            }
            (*each)->FUN_004fcad3();
        }
        mUnknownb04.clear();
    }
}

void EEWorld::FUN_00530896(EEComplexUnit *unit)
{
    if (unit != NULL && unit->GetUnitID() != (U32)-1 && unit->mClass->mIndex != 223) {
        std::deque<EEComplexUnit *>::iterator found = std::find(mUnknownaf0.begin(), mUnknownaf0.end(), unit);

        if (found == mUnknownaf0.end()) {
            unit->Reference();
            mUnknownaf0.push_back(unit);
        }
    }
}

void EEWorld::FUN_00530913(EEComplexUnit *unit)
{
    if (unit->mClass->mIndex != 223) {
        std::deque<EEComplexUnit *>::iterator found = std::find(mUnknownb04.begin(), mUnknownb04.end(), unit);

        if (found == mUnknownb04.end()) {
            mUnknownb04.push_back(unit);
            unit->Reference();
        }
    }
}

void EEWorld::FUN_00530989()
{
    EEComplexUnit *complexUnit;
    RTSUnit *unit = DAT_00918300.RTSWorld::mUnits.mFirst;
    std::map<U32, EEComplexUnit *>::iterator known;

    std::deque<EEComplexUnit *>::iterator each = mUnknownaf0.begin();
    for (; each != mUnknownaf0.end(); each++)
        (*each)->FUN_004fcad3();
    for (each = mUnknownb04.begin(); each != mUnknownb04.end(); each++)
        (*each)->FUN_004fcad3();
    for (each = mUnits.begin(); each != mUnits.end(); each++)
        (*each)->FUN_004fcad3();
    for (known = mUnknownad0.begin(); known != mUnknownad0.end(); ++known)
        known->second->FUN_004fcad3();
    mUnknownaf0.clear();
    mUnknownb04.clear();
    mUnits.clear();
    mUnknownad0.clear();
    for (; unit != NULL; unit = unit->mLink->mNext) {
        complexUnit = ((EEUnit *)unit)->mComplexUnit;

        if (complexUnit != NULL && complexUnit->mUnknown1cc == NULL && complexUnit->mTileX != kOffTheMap
            && complexUnit->mClass->mIndex != 223
            && (!((EEUnit *)unit)->mClass->mField_36c || complexUnit->mHitPoints <= 0)) {
            mUnits.push_back(complexUnit);
            mUnknownad0[complexUnit->GetUnitID()] = complexUnit;
            complexUnit->Reference();
            complexUnit->Reference();
        }
    }
}

void EEWorld::FUN_0053b90b()
{
    mEffects->FUN_004fbe75();
    EECalamityManager::Instance()->FUN_004a8aa4();
    FUN_0053115b(new EEPCalamityHelper);
    FUN_0052e0d2();
    EEScenarioManager *&scenarioManager = mScenarioManager;
    delete scenarioManager;
    scenarioManager = NULL;
    EEEnvironmentManager *&environment = mEnvironment;
    delete environment;
    environment = NULL;
    RTSWorld::FUN_0053b90b();
}

void EEWorld::FUN_00530bcd()
{
    for (RTSUnit *unit = RTSWorld::mUnits.mFirst; unit != NULL; unit = unit->mLink->mNext)
        unit->FUN_005f34b5();
    GetOwnPlayer()->FUN_0055bc4e();
}

void EEWorld::FUN_00530bf8(U32 number)
{
    EEPlayer *player = GetPlayer(number);

    if (!player->mUnknown467)
        player->mUnknownb44 = true;
    FUN_00530c2f(number);
    DAT_00918300.FUN_00531233(number);
    player->mUnknown464 = -1;
}

void EEWorld::FUN_00530c2f(U32 player)
{
    std::vector<std::vector<U32> > rests;
    std::vector<U32> rest;
    U32 i;

    for (i = 0; i < mTeams.size(); i++) {
        if (mTeams[i].FUN_004413d0(player)) {
            mTeams[i].FUN_0052bcfb(player, rest);
            rests.push_back(rest);
            mTeams.erase(mTeams.begin() + i);
            i--;
        }
    }
    for (i = 0; i < rests.size(); i++)
        FUN_0052d075(rests[i]);
    FUN_005248d4();
}

void EEWorld::FUN_00530f24(U32 player, U32 other)
{
    std::vector<std::vector<U32> > rests;
    std::vector<U32> rest;
    U32 i;

    for (i = 0; i < mTeams.size(); i++) {
        if (mTeams[i].FUN_0052bd63(player, other)) {
            mTeams[i].FUN_0052bcfb(player, rest);
            rests.push_back(rest);
            mTeams[i].FUN_0052bcfb(other, rest);
            rests.push_back(rest);
            mTeams.erase(mTeams.begin() + i);
            i--;
        }
    }
    for (U32 j = 0; j < rests.size(); j++)
        FUN_0052d075(rests[j]);
    FUN_005248d4();
}

void EEWorld::FUN_00531079(U32 major, U32 minor)
{
    for (U32 i = 0; i < mPlayerCount; i++) {
        if (mPlayers[i] != NULL)
            GetPlayer(i)->FUN_0055a06c(major, minor);
    }
}

// Its neighbours are the units between which its column lies.
void EEWorld::FUN_005310b3(RTSUnit *moved)
{
    EEComplexUnit *unit = ((EEUnit *)moved)->mComplexUnit;

    if (unit == NULL)
        return;
    RTSUnit *previous = unit->mLink->mPrevious;
    RTSDummyUnit *head = AsHead((EEUnit *)previous);
    RTSUnit *next = unit->mLink->mNext;
    if (head != NULL && next == NULL)
        return;
    unit->FUN_00628e29();
    if (head != NULL)
        previous = next;
    else if (next == NULL)
        next = previous;
    head = NULL;
    while (next != NULL && (previous->GetTileX() > unit->GetTileX() || next->GetTileX() < unit->GetTileX())) {
        if (previous->GetTileX() > unit->GetTileX()) {
            next = previous;
            previous = previous->mLink->mPrevious;
            head = AsHead((EEUnit *)previous);
        } else {
            previous = next;
            next = next->mLink->mNext;
        }
        if (head != NULL)
            break;
    }
    unit->FUN_00628d34(previous);
}

void EEWorld::FUN_0053115b(EEPCalamityHelper *calamities)
{
    if (calamities != mUnknownb2c) {
        delete mUnknownb2c;
        mUnknownb2c = calamities;
    }
}

void EEWorld::FUN_0053b945(const GETransformation &camera)
{
    FUN_0052e577(camera, false);
}

void EEWorld::FUN_00531191(EEEnvironmentManager *environment)
{
    delete mEnvironment;
    mEnvironment = environment;
}

void EEWorld::FUN_0053ba3c(U32 limit)
{
    RTSWorld::FUN_0053ba3c(limit);
    for (U32 i = 1; i < kMaxPlayers; i++) {
        if (mPlayers[i] != NULL) {
            GetPlayer(i)->mUnknownb1c = 0;
            GetPlayer(i)->mUnknown468.FUN_00521cd2();
        }
    }
    DAT_00918300.FUN_0052d3fe();
}

void EEWorld::FUN_0053ba28(U32 count)
{
    RTSWorld::FUN_0053ba28(count);
    for (U32 i = 1; i < kMaxPlayers; i++) {
        if (mPlayers[i] != NULL) {
            GetPlayer(i)->mUnknownb1c = 0;
            GetPlayer(i)->mUnknown468.FUN_00521cd2();
        }
    }
    DAT_00918300.FUN_0052d3fe();
}

void EEWorld::FUN_00531233(U32 player)
{
    EEPlayerOptions options;

    mPlayers[player]->mUnknown467 = true;
    if (player > 0)
        options = DAT_00918300.mOptions.mPlayers[player - 1];
    options.mType = 2;
    DAT_00918300.mOptions.mPlayers[player - 1] = options;
}

// The sun goes round once a day, and the two lights come from it and against it.
void EEWorld::FUN_00531292(float timeOfDay)
{
    GETransformation transformation;
    GEVector start(-1.0f, 0.0f, 0.0f);
    GEVector sun;
    GEVector opposite;
    GEVector turnedSun;
    GEVector turnedOpposite;

    mTimeOfDay = timeOfDay;
    transformation.SetOrientationYPR(0.0f, 0.0f, timeOfDay * 6.2831855f);
    transformation.Apply(start, sun);
    sun.Scale(-1.0f, opposite);
    transformation.SetOrientationYPR(0.0f, 0.62831855f, 0.0f);
    transformation.Apply(sun, turnedSun);
    transformation.Apply(opposite, turnedOpposite);
    transformation.SetOrientationYPR(0.7853982f, 0.0f, 0.0f);
    transformation.Apply(turnedSun, mUnknown98c);
    transformation.Apply(turnedOpposite, mUnknown980);
}

// The last from here on that is left of a column (our name).
inline RTSUnit *FindPlace(RTSUnit *previous, RTSUnit *next, S32 x)
{
    while (next != NULL && x > next->mTileX) {
        previous = next;
        next = next->mLink->mNext;
    }
    return previous;
}

void EEWorld::FUN_005313d6()
{
    U32 count = mUnknown4.size();

    for (U32 i = 0; i < count; i++) {
        EEUnit *unit = (EEUnit *)mUnknown4[i].first;
        EEUnit *after = (EEUnit *)mUnknown4[i].second;
        S32 x = unit->mTileX;

        unit->mClass->FUN_00621259(unit);
        DAT_009428a8->FUN_00515d68(unit, kOffTheMap, kOffTheMap, unit->mTileX, unit->mTileY);
        if (unit->mLink == NULL)
            continue;
        if (unit->mTile != NULL) {
            unit->mClass->FUN_006211ec(unit);
            if (unit->mClass->mField_370 != 0)
                mInfluence->FUN_004a04fd(unit, unit->mTileX, unit->mTileY);
        }
        if (after == NULL) {
            RTSUnit *previous = (RTSUnit *)&(RTSWorld::mUnits);
            RTSUnit *next = RTSWorld::mUnits.mFirst;

            if (next != NULL && x > next->mTileX) {
                previous = next;
                previous = FindPlace(previous, next, x);
            }
            unit->FUN_00628d34(previous);
        } else {
            if (x != after->mTileX) {
                if (x < after->mTileX) {
                    bool isFound = false;

                    after = (EEUnit *)after->mLink->mPrevious;
                    do {
                        if (AsHead(after) == NULL && x < after->mTileX)
                            after = (EEUnit *)after->mLink->mPrevious;
                        else
                            isFound = true;
                    } while (!isFound);
                } else {
                    after = (EEUnit *)FindPlace(after, after->mLink->mNext, x);
                }
            }
            unit->FUN_00628d34(after);
        }
        if (unit->mHitPoints > 0 && ((EEComplexUnit *)unit)->mUnknown2d8 != 0) {
            ((EEComplexUnit *)unit)->FUN_005e960d();
            ((EEComplexUnit *)unit)->FUN_005e8f0e();
        }
    }
}

void EEWorld::FUN_0053153e(unsigned char oldSlot, unsigned char slot, unsigned char number, const UWideString &name, S32)
{
    EEUnit *volatile last = NULL;               // never read: volatile keeps what the original keeps
    EEPlayer *old = DAT_00918300.FUN_0052e6ef(oldSlot);
    UWideString oldName;

    if (number < DAT_00918300.mPlayerCount) {
        EEPlayer *player = DAT_00918300.GetPlayer(number);
        unsigned char playersSlot = player->mUnknown464;

        if (player->Slot74())
            oldName = ((EEHumanPlayer *)player)->FUN_004a0243();
        player->mUnknown464 = slot;
        if (player->Slot74())
            ((EEHumanPlayer *)player)->FUN_004a024a(name);
        if (slot == DAT_00918300.GetOwnPlayer()->mUnknown464) {
            DAT_00918300.mOwnPlayer = number;
            EEPlayer *own = DAT_00918300.GetOwnPlayer();
            for (EEUnit *unit = (EEUnit *)own->mFirstUnit; unit != NULL && unit->mClass->mIndex != 35; unit = (EEUnit *)unit->mNext) {
                if (unit->mTile != NULL || (unit->mComplexUnit != NULL && unit->mComplexUnit->mUnknown1d8 != NULL))
                    last = unit;
            }
            DAT_009428a8->mPlayer = own;
            DAT_009428a8->FUN_005150f2();
            DAT_009428a8->FUN_00515611();
            player->FUN_0055bc4e();
            player->mTechTree->FUN_005bc95a(true);
            gUserInterfaceThread->FUN_00661b3f();
            DAT_009128cb = false;
        }
        old->mUnknown464 = playersSlot;
        if (DAT_0091984c->IsServer())
            ((EEServer *)DAT_0091984c)->mOwnSelectionSerial = ((EEServer *)DAT_0091984c)->GetSelectionSerial((unsigned char)player->mPlayerNumber);
        else
            ((EEClient *)DAT_0091984c)->mOwnSelectionSerial = ((EEClient *)DAT_0091984c)->GetSelectionSerial((unsigned char)player->mPlayerNumber);
        if (old->Slot74())
            ((EEHumanPlayer *)old)->FUN_004a024a(oldName);
    }
}

void EEWorld::FUN_005316d1()
{
    if (mUnknownba1 == true) {
        for (U32 i = 1; i < kMaxPlayers; i++) {
            if (mPlayers[i] != NULL) {
                GetPlayer(i)->GetUpgrade(310)->FUN_00628285(GetPlayer(i));
                GetPlayer(i)->GetUpgrade(306)->FUN_00628285(GetPlayer(i));
                GetPlayer(i)->GetUpgrade(307)->FUN_00628285(GetPlayer(i));
                GetPlayer(i)->GetUpgrade(360)->FUN_00628285(GetPlayer(i));
                GetPlayer(i)->GetUpgrade(717)->FUN_00628285(GetPlayer(i));
                GetPlayer(i)->GetUpgrade(32)->FUN_00628285(GetPlayer(i));
                GetPlayer(i)->GetUpgrade(480)->FUN_00628285(GetPlayer(i));
            }
        }
        EEGraphicEffect::FUN_00404c83(184)->FUN_004d164b();
        EEGraphicEffect::FUN_00404c83(185)->FUN_004d164b();
        EEGraphicEffect::FUN_00404c83(186)->FUN_004d164b();
        EEGraphicEffect::FUN_00404c83(188)->FUN_004d164b();
        EEGraphicEffect::FUN_00404c83(96)->FUN_004d164b();
        EEGraphicEffect::FUN_00404c83(98)->FUN_004d164b();
        EEGraphicEffect::FUN_00404c83(210)->FUN_004d164b();
        EEGraphicEffect::FUN_00404c83(86)->FUN_004d164b();
        EESoundObject::FUN_00405a58(519)->FUN_004d4aee();
        EESoundObject::FUN_00405a58(520)->FUN_004d4aee();
        EEE2DLightGlow::FUN_004db772(true);
        mUnknownba1 = false;
    }
}

S32 EEWorld::FUN_005318c3()
{
    if (DAT_0091984c->IsServer() && DAT_0091984c->GetNumberOfCTsProcessedInPhysics() > 0
        && !DAT_0091984c->GetIsMultiplayerSession()) {
        dynamic_cast<EEServer *>(DAT_0091984c)->UnpauseGame();
        gUserInterfaceThread->FUN_00661c5e(false);
    }
    return 0;
}

U32 EEWorld::FUN_00531913()
{
    std::vector<std::pair<U32, U32> > ended;    // the players, and how it ended for them
    EEPlayerOptions options;                    // for nothing
    U32 result = 0;
    U32 humans = 0;
    U32 i, j;

    if (mUnknownb96) {
        for (i = 0; i < mTeams.size(); i++) {
            U32 won = mTeams[i].FUN_0052be5d();

            if (won != 0) {
                for (j = 0; j < mTeams[i].GetPlayerCount(); j++)
                    ended.push_back(std::pair<U32, U32>(mTeams[i].GetPlayer(j), won));
                result = 2;
            }
        }
    }
    if (result == 0) {
        for (i = 1; i < mPlayerCount; i++) {
            if (mPlayers[i] != NULL) {
                if (!mPlayers[i]->mUnknown467) {
                    if (mUnknownb96 && GetPlayer(i)->mUnknownb14 <= 0) {
                        FUN_0052e2b7(false, i);
                        GetPlayer(i)->FUN_0055bcea(2);
                    }
                    if (GetPlayer(i)->Slot74())
                        humans++;
                }
                if (GetPlayer(i)->mUnknowna30 == 1)
                    result = 2;
            }
        }
        if (result == 0) {
            if (humans == 0) {
                result = 1;
                for (i = 1; i < mPlayerCount; i++) {
                    if (mPlayers[i] != NULL && GetPlayer(i)->mUnknowna30 == 1) {
                        result = 2;
                        break;
                    }
                }
            } else {
                if (!mUnknownb96 || mTeams.size() > 1 || mTeams.size() <= 0)
                    goto end;
                result = 2;
                for (j = 0; j < mTeams[0].GetPlayerCount(); j++)
                    ended.push_back(std::pair<U32, U32>(mTeams[0].GetPlayer(j), 1));
            }
        }
    }
    for (i = 0; i < ended.size(); i++) {
        if (mPlayers[ended[i].first] != NULL && GetPlayer(ended[i].first)->mUnknowna30 == 0) {
            FUN_0052e2b7(ended[i].second == 1, ended[i].first);
            GetPlayer(ended[i].first)->FUN_0055bcea(ended[i].second);
        }
    }
    for (i = 1; i < mPlayerCount; i++) {
        if (mPlayers[i] != NULL && GetPlayer(i)->mUnknowna30 == 0) {
            FUN_0052e2b7(result == 1, i);
            GetPlayer(i)->FUN_0055bcea(result);
        }
    }
    SPEND(13, mTeams.size());
end:
    return result;
}

void EEWorld::FUN_00531d18()
{
    gPhysicsThread->FUN_005476c1();
}

UString DAT_009139a8("default");
U32 DAT_008cf760;
