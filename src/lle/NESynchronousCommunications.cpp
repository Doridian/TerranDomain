#include "NESynchronousCommunications.h"

#include "ErrorSystem.h"
#include "NEProtocol.h"
#include "TMTimer.h"
#include "TSScheduler.h"

#define VERIFY(line, condition) \
    if (!(condition)) \
        ESVerify(ES_SOURCE("Network Engine\\NESynchronousCommunications.cpp"), line, #condition)

NESynchronousCommunications::NESynchronousCommunications(U32 numberOfCTsProcessed)
{
    mNumberOfCTsProcessedInPhysics = numberOfCTsProcessed;
    mLastTickReceived = kNotConnected;
    mAveragePhysicsUpdateTime = 0;
    mAverageTimeBetweenPhysicsTicks = 0;
    mIsGamePaused = false;
    mNumHumanPlayers = 0;
    mPlayerNumber = 0;
    mIsMultiplayerSession = false;
    mLastBytesReceived = 0;
    mLastBytesSent = 0;
    mLastBytesReceivedTime = mLastBytesSentTime = TMGetTime();
    VERIFY(41, TSScheduler::CreateCriticalSection(this->mDebugInfoLock) == keseOK);
}

NESynchronousCommunications::~NESynchronousCommunications()
{
    TSScheduler::DestroyCriticalSection(mDebugInfoLock);
}

U32 NESynchronousCommunications::GetCurrentReceiveBytesPerSec()
{
    NEProtocol *protocol = NULL;
    NEProtocol::GetProtocol(0, protocol);
    U32 now = TMGetTime();
    U32 received = protocol->GetBytesReceived();
    U32 bytes = received - mLastBytesReceived;
    U32 elapsed = now - mLastBytesReceivedTime;
    mLastBytesReceived = received;
    mLastBytesReceivedTime = now;
    return bytes * 1000 / elapsed;
}

U32 NESynchronousCommunications::GetCurrentSendBytesPerSec()
{
    NEProtocol *protocol = NULL;
    NEProtocol::GetProtocol(0, protocol);
    U32 now = TMGetTime();
    U32 sent = protocol->GetBytesSent();
    U32 bytes = sent - mLastBytesSent;
    U32 elapsed = now - mLastBytesSentTime;
    mLastBytesSent = sent;
    mLastBytesSentTime = now;
    return bytes * 1000 / elapsed;
}
