#include "EEPhysics.h"

#include "../common/Edition.h"
#include "../common/Fixes.h"
#include "../common/Spend.h"
#include "../lle/ErrorSystem.h"
#include "../lle/ESCallerLog.h"
#include "../lle/FSFile.h"
#include "../lle/GETransformation.h"
#include "../lle/InputSystem.h"
#include "../lle/ISEntity.h"
#include "../lle/ISKeyboard.h"
#include "../lle/NEMessages.h"
#include "../lle/TMTimer.h"
#include "../lle/TSLocks.h"
#include "../lle/TSScheduler.h"
#include "../lle/TSThread.h"
#include "../lle/UFloat.h"
#include "../lle/UIBlinkingButton.h"
#include "../lle/UMath.h"
#include "../lle/UWideString.h"
#include "CivilizationBuilder.h"
#include "Class_0052aa81.h"
#include "Class_00675e7f.h"
#include "EEActiveGroup.h"
#include "EEAEManager.h"
#include "EEAIContinentManager.h"
#include "EEAirTrafficControl.h"
#include "EEArtificialIntelligence.h"
#include "EECalamityManager.h"
#include "EEContagionManager.h"
#include "EEClient.h"
#include "EEComplexUnit.h"
#include "EEEffectManager.h"
#include "EEMessages.h"
#include "EEPathManager.h"
#include "EEPlayer.h"
#include "EESelectedGroup.h"
#include "EEServer.h"
#include "EEUIManager.h"
#include "EEUnitClass.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#ifdef PORT
#include "../aoc/Powers.h"
#include "../lle/UResourceFile.h"
#include "EEUserInterface.h"
#endif
#ifdef PORT
#include "../common/Look.h"
#include "../../port/Smooth.h"
#include "../../port/OrderChecks.h"
#include "../../port/Replay.h"
#endif

#include <stdlib.h>

#define EE_VERIFY(line, condition) \
    if (!(condition)) \
        ESVerify("C:\\sssi development\\Empire Earth\\Physics Thread\\EEPhysics.cpp", line, #condition)

S32 DAT_008abc80 = 2000;
U32 DAT_008abc84 = 1;

static UString DAT_00919b58("EEPhysics Data");    // the thread's data's name

U32 DAT_00919b68;                   // how many messages of players were executed
static U32 DAT_00919b6c;            // the last checksum
static U32 DAT_00919b70;            // the losses last told
static U32 DAT_00919b74;

inline void EEComplexUnit::FUN_00547e0e()
{
    if (!mUnknown33b)
        FUN_005f0f7e();
    mClass->FUN_00604e69(this);
}

EEPhysics::EEPhysics(RTSGraphics *graphics, TMTimer *timer)
    : RTSPhysics(graphics, timer, 1, THREAD_PRIORITY_TIME_CRITICAL)
{
    EE_VERIFY(256, TSScheduler::CreateCriticalSection(this->mSaveGameLock) == keseOK);
    FUN_0054650e();
    mStartThreadMainLoop->Set();
}

EEPhysics::~EEPhysics()
{
    TSScheduler::DestroyCriticalSection(mSaveGameLock);
}

void EEPhysics::FUN_00545b79()
{
    UWideString name;

    if (DAT_00918ea8.mValues.mNumberOfAutoSaves > 0) {
        TMTime time;

        TMGetTimeOfDay(time);
        sprintf(name, "%s %4d.%02d.%02d - %02dh.%02dm.%02ds%s", "AutoSave", time.mYear, time.mMonth + 1, time.mDay,
                time.mHour, time.mMinute, time.mSecond, (const char *)DAT_00919728);
        DAT_00918ea8.mValues.mLastAutoSave = name;
        DAT_00918ea8.FUN_0052aa81();
        ((EEServer *)DAT_0091984c)->SendToAllAndWait(
            new EEMLoadOrSaveGame(name, TMGetTime(), false, true,
                                  DAT_0091984c->GetNumberOfCTsProcessedInPhysics(), true),
            15000, 12);
    }
}

void EEPhysics::FUN_00545c3d()
{
    mServerMessageQueueLock->Enter();
    while (mServerMessageQueue.size() > 0) {
        NEMessage *message = mServerMessageQueue.front();
        mServerMessageQueue.pop_front();
        message->Dereference();
    }
    mServerMessageQueueLock->Leave();
}

void EEPhysics::FUN_00545c8f()
{
    U32 count = EEWorld::DAT_00918300.mPlayerCount;
    U32 i;

    EEWorld::DAT_00918300.FUN_0053b8ac();
    for (i = 0; i < count; i++) {
        if (EEWorld::DAT_00918300.mPlayers[i] != NULL)
            EEWorld::DAT_00918300.mPlayers[i]->FUN_0055f8bb(false, true);
    }
    FUN_00547025();
    for (i = 0; i < count; i++) {
        if (EEWorld::DAT_00918300.mPlayers[i] != NULL)
            EEWorld::DAT_00918300.mPlayers[i]->FUN_0055f947();
    }
}

void EEPhysics::FUN_00545cee()
{
    if (mTicksLeft == 0)
        FUN_005470b0();
    while (mTicksLeft > 0) {
        FUN_00546c63();
        if (mTicksLeft == 0)
            FUN_005470b0();
    }
}

void EEPhysics::FUN_00545d2a(bool isWon)
{
    Class_00675e7f campaigns;
    EEPlayerOptions options;

    DAT_009128c9 = true;
    for (U32 i = 1; i < EEWorld::DAT_00918300.mPlayerCount; i++) {
        if (!EEWorld::DAT_00918300.mPlayers[i]->mUnknown467) {
            EEWorld::DAT_00918300.FUN_0052e2b7(isWon, i);
            EEWorld::DAT_00918300.GetPlayer(i)->FUN_0055bcea(isWon == true ? 1 : 2);
        }
    }
    if (EEWorld::DAT_00918300.mOptions.mField_380.GetLength() > 0 && EEWorld::DAT_00918300.mOptions.mField_3fc > 0
        && EEWorld::DAT_00918300.GetOwnPlayer()->mUnknowna30 == 1) {
        S32 result = campaigns.FUN_0067650f(UWideString(DAT_00919b48), EEWorld::DAT_00918300.mOptions.mField_380,
                                            EEWorld::DAT_00918300.mOptions.mField_3fc, true);
        if (result == 0)
            campaigns.FUN_006769f7(UWideString(DAT_00919b48), EEWorld::DAT_00918300.mOptions.mField_380,
                                   EEWorld::DAT_00918300.mOptions.mField_394,
                                   EEWorld::DAT_00918300.mOptions.mField_3fc);
    }
    if (EEWorld::DAT_00918300.GetOwnPlayer()->mUnknowna30 != 0) {
        FUN_00667a8a(false);
        if (dynamic_cast<EEUIFMainGame *>(gUIManager->GetCurrentForm()) != NULL)
            ((UIBlinkingButton *)gUIManager->mUnknown12c->GetControl(3))->SetIsBlinking(true);
    }
    EEWorld::DAT_00918300.mTeams.clear();
    if (DAT_0091984c->IsServer() == true)
        ((EEServer *)DAT_0091984c)->PauseGame();
    mUnknowne6 = true;
}

U32 EEPhysics::FUN_00545ebf(bool isDumping, U32 parts)
{
    UWideString name;
    U32 checksum = 0;
    U32 i;
    U32 j;
    RTSUnit *unit;

    TMGetTime();
    if (isDumping == true) {
        TMTime time;
        FILE *theFile;

        TMGetTimeOfDay(time);
        sprintf(name, "OOS %4d.%02d.%02d - %02dh.%02dm.%02ds.log", time.mYear, time.mMonth + 1, time.mDay, time.mHour,
                time.mMinute, time.mSecond);
        theFile = fopen((const char *)name, "w");
        EE_VERIFY(519, theFile != NULL);
        for (i = 0; i < EEWorld::DAT_00918300.mPlayerCount; i++) {
            EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(i);

            fprintf(theFile, "\n");
            fprintf(theFile, "OUT OF SYNCH DUMP:  **************  Player Number: %d  *************\n",
                    player->mPlayerNumber);
            EEGroup *selection = player->mSelection;
            if (selection != NULL) {
                fprintf(theFile, "\n");
                fprintf(theFile, "OUT OF SYNCH DUMP:  **************  Selected Group Count: %d  *************\n",
                        selection->FUN_0055d82a());
                for (j = 0; j < selection->FUN_0055d82a(); j++) {
                    U32 id = selection->FUN_0055d81b(j)->GetUnitID();
                    fprintf(theFile, "OUT OF SYNCH DUMP: Unit #%d has an id of %d(%08x)\n", j, id, id);
                }
            }
            fprintf(theFile, "\n");
            fprintf(theFile, "OUT OF SYNCH DUMP:  **************  Active Group Count: %d  *************\n",
                    player->FUN_00547df5());
            for (j = 0; j < player->FUN_00547df5(); j++) {
                EEGroup *group = player->mUnknown834[j];

                fprintf(theFile, "\n");
                fprintf(theFile, "OUT OF SYNCH DUMP:  Active Group #%d has a unit count of %d\n", j,
                        group->FUN_0055d82a());
                for (U32 k = 0; k < group->FUN_0055d82a(); k++) {
                    U32 id = group->FUN_0055d81b(k)->GetUnitID();
                    fprintf(theFile, "OUT OF SYNCH DUMP: Unit #%d has an id of %d(%08x)\n", k, id, id);
                }
            }
            player->mAirTrafficControls[0]->DumpOOSInformation(theFile);
            player->mAirTrafficControls[1]->DumpOOSInformation(theFile);
        }
        DAT_00917d00.FUN_004a1065(theFile);
        if (parts & 4)
            EEWorld::DAT_00918300.GetMap()->FUN_00512928(theFile);
        if (parts & 0x10) {
            EECalamityManager::Instance()->FUN_004a8f79(theFile);
            EEWorld::DAT_00918300.FUN_0052e5ed()->FUN_004af4dc(theFile);
        }
        for (unit = EEWorld::DAT_00918300.RTSWorld::mUnits.mFirst; unit != NULL; unit = unit->mLink->mNext)
            ((EEUnit *)unit)->FUN_005eb579(theFile, parts);
        fprintf(theFile, "OUT OF SYNCH DUMP: ******* Dumped on PT %ld *******\n", (long)mUnknownb4);
        fprintf(theFile, "OUT OF SYNCH DUMP: ******* Current PT %ld *******\n", (long)mUnknown80);
        fprintf(theFile, "OUT OF SYNCH DUMP: ******* Continent Manager Checksum: %ld *******\n",
                (long)DAT_00917bc8.mUnknown110);
        fprintf(theFile, "OUT OF SYNCH DUMP: ******* Overall Checksum: %ld *******\n", 0L);
        fprintf(theFile, "OUT OF SYNCH DUMP: ******* this->mRandomNumberGenerator.GetSeed(): %ld *******\n",
                (long)mRandom.GetSeed());
        fprintf(theFile, "OUT OF SYNCH DUMP: ******* Number of user-input messages processed: %ld *******\n",
                (long)DAT_00919b68);
        fprintf(theFile, "OUT OF SYNCH DUMP: ******* Number of Messages in Server Queue: %d *******\n",
                (U32)gPhysicsThread->mServerMessageQueue.size());
        fprintf(theFile, "OUT OF SYNCH DUMP: ******* Number of CT Physics Ticks To Process: %d *******\n",
                gPhysicsThread->mTicksLeft);
        fclose(theFile);
        ESEndRecording();
    }
    for (unit = EEWorld::DAT_00918300.RTSWorld::mUnits.mFirst; unit != NULL; unit = unit->mLink->mNext)
        checksum += ((EEUnit *)unit)->FUN_00616808(parts);
    for (i = 0; i < EEWorld::DAT_00918300.mPlayerCount; i++) {
        EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(i);

        if (parts & 0x200) {
            EEGroup *selection = player->mSelection;
            if (selection != NULL) {
                for (j = 0; j < selection->FUN_0055d82a(); j++)
                    checksum += selection->FUN_0055d81b(j)->GetUnitID() * player->mPlayerNumber;
            }
        }
        if (parts & 0x40) {
            checksum += player->mAirTrafficControls[0]->FUN_005432d3();
            checksum += player->mAirTrafficControls[1]->FUN_005432d3();
        }
    }
    checksum += mUnknown80 + mRandom.GetSeed() + DAT_00919b68;
    if (parts & 4)
        checksum += EEWorld::DAT_00918300.GetMap()->FUN_00511de6();
    if (parts & 0x100)
        checksum += DAT_00917bc8.mUnknown110;
    if (parts & 0x10)
        checksum += EECalamityManager::Instance()->FUN_004a9085();
    TMGetTime();
    DAT_00919b6c = checksum;
    return checksum;
}

UWideString EEPhysics::FUN_005462e4()
{
    UWideString text;
    S32 hour = EEWorld::DAT_00918300.GetHour();
    float day = EEWorld::DAT_00918300.mTimeOfDay;
    U32 wholeHours = EEWorld::DAT_00918300.GetHour();
    S32 minute = URound(day * 24.0f - wholeHours * 60.0f);
    float time = gPhysicsThread->mUnknown94;
    U32 hours;
    U32 minutes = 0;
    U32 seconds;

    if (time >= 3600000.0f)
        hours = UMFloorUnsigned(time * (float)(1.0f / 3600000.0f));
    else
        hours = 0;
    if (time >= 60000.0f)
        minutes = ((U32)time - hours * 3600000) / 60000;
    seconds = ((U32)time - hours * 3600000 - minutes * 60000) / 1000;
    if (hours < 100)
        sprintf(text, "%03.2f %02d:%02d:%02d", EEWorld::DAT_00918300.mGameSpeed, hours, minutes, seconds);
    else
        sprintf(text, "%03.2f %03d:%02d:%02d", EEWorld::DAT_00918300.mGameSpeed, hours, minutes, seconds);
    return text;
}

void EEPhysics::FUN_00546433(U32 &minutes, U32 &seconds, U32 time)
{
    if (time == 0)
        time = mTime;
    minutes = time / 1000 / 60;
    seconds = (time - minutes * 60000) / 1000;
}

S32 EEPhysics::FUN_00546478(EEComplexUnit *unit)
{
    S32 result = 0;

    for (S32 i = mUnknowne8.size() - 1; i >= 0; i--) {
        if (mUnknowne8[i].mFrom == unit)
            result = mUnknowne8[i].mFrom->GetPlayer() != mUnknowne8[i].mTo->GetPlayer() ? 2 : 1;
        else if (mUnknowne8[i].mTo == unit)
            result = mUnknowne8[i].mFrom->GetPlayer() != mUnknowne8[i].mTo->mPlayer ? 4 : 3;
    }
    return result;
}

#ifdef PORT
// The Art of Conquest tells soldiers from citizens, too (aoc:005526d2): 5 for what was a citizen and becomes something else, 6 the other
// way round, in place of 1; 7 and 8 in place of 3
S32 EEPhysics::GetReplacing(EEComplexUnit *unit)
{
    S32 result = FUN_00546478(unit);

    if (!IsConquest() || (result != 1 && result != 3))
        return result;
    for (size_t i = 0; i < mUnknowne8.size(); i++)          // the first is the one that counts
        if (mUnknowne8[i].mFrom == unit || mUnknowne8[i].mTo == unit) {
            bool wasCitizen = mUnknowne8[i].mFrom->mUnknown347;
            bool isCitizen = mUnknowne8[i].mTo->mUnknown347;
            if (wasCitizen != isCitizen)
                return result == 1 ? (wasCitizen ? 5 : 6) : (wasCitizen ? 7 : 8);
            break;
        }
    return result;
}
#endif

void EEPhysics::FUN_0054650e()
{
    mField_84 = 0.0f;
    mUnknown88 = 0.0f;
    mUnknown80 = 0;
    mUnknown8c = 0.0f;
    mUnknownb4 = 0;
    mUnknown90 = 0.0f;
    mTime = 0;
    mUnknownb0 = 0;
    mTickTime = 0.0f;
    mUnknown94 = 0.0f;
    mUnknowna8 = TMGetTime();
    mUnknownac = TMGetTime();
    mUnknown9c = 0.0f;
    mTickMilliseconds = 0;
    mUnknowna0 = 0.0f;
    mTicksLeft = 0;
    mUnknownbc = 0;
    mUnknownc0 = 0;
    mUnknownc4 = 0;
    mUnknownc8 = 0;
    mUnknownd8 = 0;
    mUnknowndc = 0;
    mUnknownd4 = NULL;
    mUnknowne0 = false;
    mUnknowne1 = false;
    mUnknowne2 = false;
    mUnknowne3 = true;
    mUnknowne4 = false;
    mUnknowne5 = false;
#ifdef PORT
    mConqueste8 = true;
#endif
    mUnknowne6 = false;
    mUnknowne7 = false;
    FUN_00545c3d();
    mSaveGameLock->Enter();
    for (U32 i = 0; i < mUnknown6c.size(); i++)
        mUnknown6c[i]->Dereference();
    mUnknown6c.clear();
    mSaveGameLock->Leave();
    DAT_00919b68 = 0;
    KEPT interval = mInterval;
    FUN_00553663(interval);
}

#define READ(field) \
    result = file.Read(field); \
    if (result == keseOK)

S32 EEPhysics::FUN_0054664b(U32 major, U32 minor, FSFile &file)
{
    S32 result;
    U32 value = 0;

    if (major == 0 && minor <= 206) {
        result = RTSPhysics::FUN_0054664b(major, minor, file);
        if (result == keseOK) {
            READ(mUnknown80) READ(mField_84) READ(mUnknown88) READ(mUnknown8c) READ(mUnknown90) {
                result = file.Read(mTickTime);
                mTickMilliseconds = (U32)mTickTime;
                if (result == keseOK) {
                    READ(mUnknowna8) READ(mUnknownac) READ(mUnknownb4) READ(mTicksLeft) READ(mUnknownbc)
                    READ(mUnknownc0) READ(mUnknownc4) READ(mUnknownc8) {
                        result = file.Read(mUnknown94);
                        mTime = (U32)mUnknown94;
                        if (result == keseOK) {
                            result = file.Read(value);
                            mUnknownd8 = value;
                            if (result == keseOK) {
                                result = file.Read(value);
                                mUnknowndc = value;
                                if (result == keseOK) {
                                    READ(mUnknowne0) READ(mUnknown9c) READ(mUnknowne3) READ(mUnknowne4)
                                        result = file.Read(mUnknowne5);
                                }
                            }
                        }
                    }
                }
            }
            mUnknowne6 = false;
        }
    } else {
        result = RTSPhysics::FUN_0054664b(major, minor, file);
        if (result == keseOK) {
            READ(mUnknown80) READ(mField_84) READ(mUnknown88) READ(mUnknown8c) READ(mUnknown90) {
                result = file.Read(mTickTime);
                mTickMilliseconds = (U32)mTickTime;
                if (result == keseOK) {
                    READ(mUnknowna8) READ(mUnknownac) READ(mUnknownb4) READ(mTicksLeft) READ(mUnknownbc)
                    READ(mUnknownc0) READ(mUnknownc4) READ(mUnknownc8) {
                        result = file.Read(mUnknown94);
                        mTime = (U32)mUnknown94;
                        if (result == keseOK) {
                            result = file.Read(value);
                            mUnknownd8 = value;
                            if (result == keseOK) {
                                result = file.Read(value);
                                mUnknowndc = value;
                                if (result == keseOK) {
                                    READ(mUnknowne0) READ(mUnknown9c) READ(mUnknowne3) READ(mUnknowne4)
                                    READ(mUnknowne5)
                                        result = file.Read(mUnknowne6);
                                }
                            }
                        }
                    }
                }
            }
        }
#ifdef PORT
        if (result == keseOK && major == 0 && minor >= 250)
            result = file.Read(mConqueste8);
#endif
    }
    return result;
}

void EEPhysics::FUN_00546b0a()
{
    EEWorld::DAT_00918300.mLock->WriteLock();
}

void EEPhysics::FUN_00546b16(NEMessage *message)
{
    mServerMessageQueue.push_back(message);
}

void EEPhysics::FUN_00546b26(U32 message, void *first, void *second)
{
    switch (message) {
    case kPhysicsToggleDayNight:
        mUnknowne0 = !mUnknowne0;
        break;
    case kPhysicsSnapToDaylight:
        mUnknowne0 = false;
        EEWorld::DAT_00918300.mLock->WriteLock();
        EEWorld::DAT_00918300.FUN_00531292(0.35f);
        EEWorld::DAT_00918300.mLock->WriteUnlock();
        break;
    case kPhysicsStart:
        mUnknowna8 = TMGetTime();
        mUnknownac = mUnknowna8;
        RTSPhysics::FUN_00546b26(message, first, second);
        break;
    case kPhysicsEndCinematic:
        if (EEWorld::DAT_00918300.mScenarioManager != NULL)
            EEWorld::DAT_00918300.mScenarioManager->FUN_005a45ca();
        break;
    case kPhysicsClear:
        FUN_0054650e();
        break;
    case kPhysicsAutoSave:
        FUN_00545b79();
        break;
    case kPhysicsLoadOrSave:
        mUnknown6c.push_back((EEMLoadOrSaveGame *)first);
        break;
    case kPhysicsUnknown50c:
        mUnknownd4 = first;
        mUnknowne7 = true;
        break;
    default:
        RTSPhysics::FUN_00546b26(message, first, second);
        break;
    }
}

void EEPhysics::FUN_00546c3b()
{
    if (DAT_0091986c == true) {
        FUN_00546b0a();
#ifdef PORT                                     // the game may be ending: the connection goes first
        if (DAT_0091984c == NULL) {
            FUN_00547736();
            return;
        }
#endif
        FUN_005470b0();
        FUN_00545c8f();
        FUN_00547736();
    }
}

#ifdef PORT
void EEPhysics::FUN_00546c63()
{
    if (gReplay != NULL)
        gReplay->Tick(*this);
    else
        PlayTick();
}

void EEPhysics::PlayTick()
#else
void EEPhysics::FUN_00546c63()
#endif
{
#ifdef PORT
    if (gLook.mIsSmooth)
        SmoothTick(mIntervalMilliseconds);
    if (gReplay == NULL)
#endif
    FUN_00547365();
    if (mTicksLeft == 0) {
#ifdef PORT
        if (gReplay != NULL)
            gReplay->Take(*this);
        else
#endif
        FUN_005470b0();
        FUN_005478bb();
    }
    if (mTicksLeft != 0 || DAT_0091984c->GetIsGamePaused() || mUnknowne6 == true
        || EEWorld::DAT_00918300.mCamera.mUnknownd0 == NULL)
        EEWorld::DAT_00918300.mCamera.FUN_0051ee75(mInterval);
    if (mTicksLeft > 0) {
        KEPT time = mUnknown94 + mTickTime;
        mUnknown94 = time;
        mTime = (U32)time;
        mUnknownb0 = URound(mRandom.Generate());
        mUnknownac = mUnknowna8;
        mUnknowna8 = TMGetTime();
        mTicksLeft--;
        if (!mUnknowne6) {
            U32 before;
            U32 result;

            EEWorld::DAT_00918300.FUN_0053066a();
            if (mUnknowne3)
                FUN_0054778a();
#ifdef PORT
            if (IsConquest() && mConqueste8 && mUnknown94 >= GetHurryTime()) {
                const S32 kStringHurryNow = 0x7c93;

                mConqueste8 = false;
                if (EEWorld::DAT_00918300.mOptions.mGameVariant == 4
                    && HasPower(EEWorld::DAT_00918300.GetOwnPlayer(), kPowerJustInTimeManufacturing)
                    && gUserInterfaceThread != NULL) {
                    UWideString text;

                    gResource->GetString(kStringHurryNow, text);
                    gUserInterfaceThread->FUN_00661f79(text, 0);
                }
            }
#endif
            FUN_00547b6b();
            DAT_00917d00.FUN_004a396b();
            FUN_00547742();
            FUN_00547a03();
            FUN_00547aad();
            EEWorld::DAT_00918300.mEffects->FUN_004fc94e();
            EECalamityManager::Instance()->FUN_004a920d(mTickTime);
            gArtificialIntelligence->FUN_0042f395();
            before = EEWorld::DAT_00918300.GetResult();
            EEWorld::DAT_00918300.mScenarioManager->FUN_005a1ed2();
            result = EEWorld::DAT_00918300.GetResult();
            if (result == 0) {
                if (!EEWorld::DAT_00918300.mUnknownba0) {
                    result = EEWorld::DAT_00918300.FUN_00531913();
                    if (result != 0) {
                        EEWorld::DAT_00918300.mScenarioManager->mUnknown200 = result;
                        FUN_00545d2a(result == 1);
                    }
                }
            } else if (before == 0) {
                FUN_00545d2a(result == 1);
            }
            FUN_00545c8f();
            S32 now = mUnknowna8;
            mUnknownc4 += TMGetTime() - now;
            mUnknownc8++;
            if (mUnknownc4 >= 1000) {
                mUnknownd8 = mUnknownc4 / mUnknownc8;
                mUnknownc4 = 0;
                mUnknownc8 = 0;
            }
            mUnknownbc += now - mUnknownac;
            mUnknownc0++;
            if (mUnknownbc >= 1000) {
                mUnknowndc = mUnknownbc / mUnknownc0;
                mUnknownbc = 0;
                mUnknownc0 = 0;
            }
            mUnknownb4++;
            if (mUnknowne1) {
                mUnknowne1 = false;
                if ((EEWorld::DAT_00918300.mOptions.mField_380.GetLength() > 0
                     && EEWorld::DAT_00918300.mOptions.mField_3fc > 0)
                    || EEWorld::DAT_00918300.mOptions.mField_409) {
                    if (EEWorld::DAT_00918300.GetOwnPlayer()->mUnknown468.FUN_004aab0a() > 0)
                        FUN_00667a8a(true);
                }
            }
            if (DAT_0091984c->IsServer() == true && DAT_00918ea8.mValues.mAutoSaveInMilliseconds > 0) {
                mUnknowncc += mIntervalMilliseconds;
                if (mUnknowncc > DAT_00918ea8.mValues.mAutoSaveInMilliseconds && !EEWorld::DAT_00918300.mUnknownba0
                    && !EEWorld::DAT_00918300.mScenarioManager->mUnknown237) {
                    mUnknowncc = 0;
                    gPhysicsThread->FUN_00547676();
                    DAT_0091984c->GetCurrentCommunicationsTick();
                    DAT_0091984c->GetCurrentCommunicationsTick();
                }
            }
        }
    }
}

void EEPhysics::FUN_00546f57(EEMLoadOrSaveGame *message)
{
    mSaveGameLock->Enter();
    mUnknown6c.push_back(message);
    message->Reference();
    mSaveGameLock->Leave();
}

void EEPhysics::FUN_00546f84(EEComplexUnit *unit, EEComplexUnit *other)
{
    if (EEWorld::DAT_00918300.mCamera.GetUnknownd4() == unit && EEWorld::DAT_00918300.mCamera.GetUnknownd0() == unit) {
        EEWorld::DAT_00918300.mCamera.FUN_0051f23f(other, EEWorld::DAT_00918300.mCamera.GetUnknownfd(), 1.0f,
                                                   EEWorld::DAT_00918300.mCamera.GetUnknownec(), EEWorld::DAT_00918300.mCamera.GetUnknownf0());
    } else {
        if (EEWorld::DAT_00918300.mCamera.GetUnknownd0() == unit)
            EEWorld::DAT_00918300.mCamera.FUN_0051ee2e();
        if (EEWorld::DAT_00918300.mCamera.GetUnknownd4() == unit)
            EEWorld::DAT_00918300.mCamera.FUN_0051ee45();
    }
    EEWorld::DAT_00918300.FUN_0052e5ed()->FUN_004af7da(unit, other);
    EEWorld::DAT_00918300.mScenarioManager->FUN_005a2fd4(unit->GetUnitID(), other->GetUnitID());
    EEWorld::DAT_00918300.mEffects->FUN_004fc92e(unit, other);
}

void EEPhysics::FUN_00547025()
{
    if (mUnknowne8.size() > 0) {
        for (U32 i = 1; i < EEWorld::DAT_00918300.mPlayerCount; i++)
            EEWorld::DAT_00918300.GetPlayer(i)->FUN_00558fa5(mUnknowne8);
        for (std::vector<EEReplacedUnit>::iterator each = mUnknowne8.begin();
             each != mUnknowne8.end(); each++) {
            EEComplexUnit *unit = each->mFrom;
            EEComplexUnit *other = each->mTo;

            FUN_00546f84(unit, other);
            unit->FUN_004fcad3();
            other->FUN_004fcad3();
        }
        mUnknowne8.clear();
    }
}

void EEPhysics::FUN_005470b0()
{
    mServerMessageQueueLock->Enter();
    while (mServerMessageQueue.size() > 0) {
        if (mTicksLeft != 0 && mIsRunning)
            break;
        NEMessage *message = *mServerMessageQueue.begin();
        if (message->GetType() == kNEMPhysicsTick) {
            NEMPhysicsTick *tick = (NEMPhysicsTick *)message;

            mServerMessageQueue.pop_front();
            if (tick->GetGenerateChecksum() == true
                && (DAT_0091984c->IsServer() == true
                    || (DAT_0091984c->IsClient() == true && ((EEClient *)DAT_0091984c)->mUnknowne0 == 0))) {
                bool isDumping = tick->GetDumpTheWorld();
                U32 checksum = FUN_00545ebf(isDumping, 1);

                if (!isDumping) {
                    U32 ticks = DAT_0091984c->GetNumberOfCTsProcessedInPhysics();
                    NEMWorldDatabaseChecksumResponse *response = new NEMWorldDatabaseChecksumResponse(ticks, checksum);

                    response->SetOriginatingSlot(EEWorld::DAT_00918300.GetOwnPlayer()->mUnknown464);
                    if (DAT_0091984c->IsClient()) {
                        DAT_0091984c->ProcessLocalUserInput(response, kNESlotAll);
                    } else {
                        ((EEServer *)DAT_0091984c)->LogChecksumResponse(response);
                        response->Dereference();
                    }
                }
            }
            DAT_0091984c->IncrementNumberOfCTsProcessedInPhysics();
            DAT_0091984c->SetAveragePhysicsUpdateTime(mUnknownd8);
            DAT_0091984c->SetAverageTimeBetweenPhysicsTicks(mUnknowndc);
            mUnknown80 += tick->GetPhysicsTicksToPerform();
            mTicksLeft = tick->GetPhysicsTicksToPerform();
            FUN_00553663(1.0f / tick->GetPhysicsTicksPerSecond());
            U32 count = tick->GetNumberOfPlayerInputs();
            tick->Dereference();
            DAT_0091984c->GetNumberOfCTsProcessedInPhysics();
            for (U32 i = 0; i < count; i++) {
                message = mServerMessageQueue.front();
                mServerMessageQueue.pop_front();
                message->GetMessageLabel();
                if (message->GetForSpecificSlot() == kNESlotAll)
                    DAT_00919b68++;
#ifdef PORT
                if (IsFixed(kFixOrdersAreChecked)) {
                    EEMessage *checked = dynamic_cast<EEMessage *>(message);

                    if (checked != NULL && !IsOrderAllowed(*checked)) {
                        message->Dereference();
                        continue;
                    }
                }
#endif
                switch (message->GetType()) {
                case kNEMRemovePlayer: {
                    NEMRemovePlayer *remove = (NEMRemovePlayer *)message;
                    DAT_0091984c->DrawDebugInfo(remove->GetPlayerIndex(), remove->GetWasBooted(),
                                                remove->GetPlayerIsOOS(), remove->GetGameIsExiting());
                    break;
                }
                case kEEMSelectUnit:
                case kEEMAddUnitToSelectedGroup:
                case kEEMRemoveUnitFromSelectedGroup:
                case kEEMUnselectAllUnits:
                case kEEMSelectUnits:
                case kEEMAddUnitsToSelectedGroup:
                case kEEMAddAndRemoveUnitsFromSelectedGroup:
                case kEEMAlwaysAddUnitToSelectedGroup:
                case kEEMSavedGroupAddSelection:
                case kEEMSavedGroupSelect:
                case kEEMSelectTheseUnits:
                    dynamic_cast<EEMessage *>(message)->FUN_004b18c5();
                    break;
#ifdef PORT
                case kEEMEndDialog:                 // whatever the player has selected by now
                    message->Execute();
                    break;
#endif
                default: {
                    EEMessage *order = dynamic_cast<EEMessage *>(message);
                    if (order != NULL)
                        order->FUN_004b1a29();
                    else
                        message->Execute();
                    break;
                }
                }
                message->Dereference();
            }
        }
    }
    mServerMessageQueueLock->Leave();
}

void EEPhysics::FUN_00547365()
{
    static U32 last = TMGetTime();
    static bool isFirst = true;
    static U32 interval;
    U32 now = TMGetTime();

    if (isFirst) {
        isFirst = false;
        srand(TMGetTime());
        interval = (U32)rand() % 2500 + 2500;
    }
    if (now - last > interval) {
        EEPlayer *player = EEWorld::DAT_00918300.GetOwnPlayer();
        U32 first;
        U32 second;

        last = now;
        first = player->mStatistics.FUN_0055dcd3(20);
        second = player->mStatistics.FUN_0055dcd3(21);
        if (first != DAT_00919b70 || second != DAT_00919b74) {
            DAT_00919b70 = first;
            DAT_00919b74 = second;
            DAT_0091984c->ProcessLocalUserInput(new EEMReportStatistics(first, second), kNESlotAll);
        }
    }
}

void EEPhysics::FUN_00547446()
{
    FUN_00534d27();
}

S32 EEPhysics::FUN_0054744b(U32 major, U32 minor, FSFile &file)
{
    U32 value;
    S32 result;

#define WRITE(field) \
    result = file.Write(field); \
    if (result == keseOK)

    result = RTSPhysics::FUN_0054744b(major, minor, file);
    if (result == keseOK) {
        WRITE(mUnknown80) WRITE(mField_84) WRITE(mUnknown88) WRITE(mUnknown8c) WRITE(mUnknown90) WRITE(mTickTime)
        WRITE(mUnknowna8) WRITE(mUnknownac) WRITE(mUnknownb4) WRITE(mTicksLeft) WRITE(mUnknownbc) WRITE(mUnknownc0)
        WRITE(mUnknownc4) WRITE(mUnknownc8) WRITE(mUnknown94) {
            value = mUnknownd8;
            WRITE(value) {
                value = mUnknowndc;
                WRITE(value)
                WRITE(mUnknowne0) WRITE(mUnknown9c) WRITE(mUnknowne3) WRITE(mUnknowne4) WRITE(mUnknowne5)
                    result = file.Write(mUnknowne6);
#ifdef PORT
                if (result == keseOK && IsConquestFile(major, minor))
                    result = file.Write(mConqueste8);
#endif
            }
        }
    }
    return result;
}

S32 EEPhysics::FUN_00547676()
{
    return Post(kPhysicsAutoSave);
}

S32 EEPhysics::FUN_0054768f()
{
    return Post(kPhysicsEndCinematic);
}

S32 EEPhysics::FUN_005476a8()
{
    return Post(kPhysicsClear);
}

void EEPhysics::FUN_005476c1()
{
    KEPT ticks = mTicksPerSecond / EEWorld::DAT_00918300.GetGameSpeed();
    mUnknown88 = ticks;
    KEPT seconds = 1.0f / ticks;
    mUnknown8c = seconds;
    mTickTime = seconds * 1000.0f;
    mTickMilliseconds = URound(mTickTime);
}

void EEPhysics::FUN_0054770c(EEComplexUnit *unit, EEComplexUnit *other)
{
    unit->Reference();
    other->Reference();
    mUnknowne8.push_back(EEReplacedUnit(unit, other));
}

void EEPhysics::FUN_00547736()
{
    EEWorld::DAT_00918300.mLock->WriteUnlock();
}

void EEPhysics::FUN_00547742()
{
    KEPT time = mUnknown9c + mTickTime;
    mUnknown9c = time;
    if (time >= 2000.0f) {
        DAT_00917548.FUN_00663dbd(2000.0f);
        mUnknown9c -= 2000.0f;
    }
}

void EEPhysics::FUN_0054778a()
{
    if (DAT_0091984c != NULL && DAT_0091984c->IsServer()) {
        if (EEWorld::DAT_00918300.mOptions.FUN_00524ebb()) {
            EEMessage *message;

            if (mUnknownc8 == 0 && !EEWorld::DAT_00918300.GetOwnPlayer()->mUnknownb46
                && !EEWorld::DAT_00918300.GetOwnPlayer()->mUnknown467)
                FUN_00667a8a(true);
            if (mTime > FUN_00667d48()) {
                mUnknowne3 = false;
                message = new EEMCivTimerExpired(false);
            } else if (mTime > FUN_00667d54() && !mUnknowne5) {
                mUnknowne5 = true;
                message = new EEMCivTimerExpired(true);
            } else if (mTime > FUN_00667d4e() && !mUnknowne4) {
                mUnknowne4 = true;
                message = new EEMCivTimerExpired(true);
            } else {
                return;
            }
            if (message != NULL)
                DAT_0091984c->ProcessLocalUserInput(message, kNESlotAll);
        } else {
            mUnknowne3 = false;
        }
    } else {
        mUnknowne3 = false;
        if (EEWorld::DAT_00918300.mOptions.FUN_00524ebb()
            && !EEWorld::DAT_00918300.GetOwnPlayer()->mUnknownb46
            && !EEWorld::DAT_00918300.GetOwnPlayer()->mUnknown467)
            FUN_00667a8a(true);
    }
}

void EEPhysics::FUN_005478bb()
{
    mSaveGameLock->Enter();
    if (mUnknown6c.size() > 0) {
        if (mTicksLeft == 0) {
            U32 id = 0;

            for (U32 i = 0; i < mUnknown6c.size(); i++) {
                id = mUnknown6c[i]->FUN_004b890f();
                mUnknown6c[i]->Dereference();
                mUnknown6c[i] = NULL;
            }
            mUnknown6c.clear();
            EEMLoadOrSaveGameResponse *response = new EEMLoadOrSaveGameResponse(id);
            response->SetOriginatingSlot(EEWorld::DAT_00918300.GetOwnPlayer()->mUnknown464);
            if (DAT_0091984c->IsServer()) {
                ((EEServer *)DAT_0091984c)->LogResponse(response);
                response->Dereference();
            } else {
#ifdef PORT
                ((EEClient *)DAT_0091984c)->mSaved = id;
#endif
                DAT_0091984c->ProcessLocalUserInput(response, kNESlotServer);
            }
        } else {
            U32 processed = DAT_0091984c->GetNumberOfCTsProcessedInPhysics();
            DAT_0091984c->GetCurrentCommunicationsTick();
        }
    }
    mSaveGameLock->Leave();
    SPEND(1, mUnknowne8.size());
}

void EEPhysics::FUN_00547a03()
{
    KEPT time = mUnknowna0 + mTickTime;
    mUnknowna0 = time;
    if (time >= 4000.0f) {
        mUnknowna0 = time - 4000.0f;
        if (EEWorld::DAT_00918300.GetOwnPlayer()->mUnknownb49) {
            ISKeyboard *keyboard = gISKeyboard;
            ISEntity *key;

            if (keyboard != NULL && keyboard->GetEntity(ISKeyboard::kShiftKey, key) == keseOK && key->GetValue() == 0)
                DAT_0091984c->ProcessLocalUserInput(new EEMExitShiftMode(mTime), kNESlotAll);
        }
    }
}

U32 EEPhysics::FUN_00547aad()
{
    U32 count = EEWorld::DAT_00918300.mUnits.size();
    U32 most = DAT_008abc80;
    U32 playerCount = EEWorld::DAT_00918300.mPlayerCount;
    U32 i;

    DAT_008abc84 = UMCeilUnsigned((KEPT)count / most);
    if (DAT_008abc84 == 0)
        DAT_008abc84 = 1;
    for (i = 0; i < playerCount; i++) {
        if (EEWorld::DAT_00918300.mPlayers[i] != NULL)
            EEWorld::DAT_00918300.GetPlayer(i)->FUN_0055c802();
    }
    for (S32 j = EEWorld::DAT_00918300.mUnits.size() - 1; j >= 0; j--)
        EEWorld::DAT_00918300.mUnits[j]->FUN_00547e0e();
    return count;
}

void EEPhysics::FUN_00547b6b()
{
    GETransformation transformation;
    GEVector north(0.0f, 0.001f, 0.0f);
    GEVector wind(0.0f, 0.0f, 0.0f);

    if (mUnknowne0) {
        KEPT passed = mUnknown8c * (float)(1.0f / 600.0f) + mUnknown90;
        if (passed >= 0.0f) {
            KEPT time = EEWorld::DAT_00918300.GetTimeOfDay() + passed;
            if (time >= 1.0f)
                time = 0.0f;
            EEWorld::DAT_00918300.FUN_00531292(time);
            passed = 0.0f;
        }
        mUnknown90 = passed;
    }
    EEWorld::DAT_00918300.mWindDirection = EEWorld::DAT_00918300.GetWindDirection()
                                           + gPhysicsThread->GetRandom(mTickTime) * 0.005f;
    transformation.SetOrientationYPR(EEWorld::DAT_00918300.GetWindDirection(), 0.0f, 0.0f);
    transformation.Apply(north, wind);
    EEWorld::DAT_00918300.mWind = wind;
    EEWorld::DAT_00918300.mEnvironment->FUN_00547f25(mTime);
}

UString DAT_00919b48("default");
