#include "NELagLossSimulator.h"

#include "ErrorSystem.h"
#include "TMTimer.h"
#include "TSScheduler.h"
#include "TSThread.h"
#include "UMath.h"

#include <float.h>

#define VERIFY(line, condition) \
    if (!(condition)) \
        ESVerify(ES_SOURCE("Network Engine\\NELagLossSimulator.cpp"), line, #condition)

NELagLossSimulator::NELagLossSimulator(ReceiveCallback inReceiveCallbackFunction,
                                       SendCallback inSendCallbackFunction, void *argument)
{
    VERIFY(41, inReceiveCallbackFunction != NULL && inSendCallbackFunction != NULL);
    mReceiveCallback = inReceiveCallbackFunction;
    mSendCallback = inSendCallbackFunction;
    mCallbackArgument = argument;
    mLagThread = NULL;
    mLagQueueChanged = NULL;
    mLagThreadExit = NULL;
    mLagThreadStarted = NULL;
    mLagThreadFinished = NULL;
    mLaggedMessageListLock = NULL;
    mReceiveLossPercentage = 0.0f;
    mSendLossPercentage = 0.0f;
    mLagMinimum = 0;
    mLagMaximum = 0;
    mIsLagEnabled = false;
    mIsReceiveLossEnabled = false;
    mIsSendLossEnabled = false;
    mDeliverRemaining = false;
    mRandom.SetSeed(TMGetTime());
    VERIFY(63, TSScheduler::CreateCriticalSection(this->mLaggedMessageListLock) == keseOK);
}

NELagLossSimulator::~NELagLossSimulator()
{
    if (mIsLagEnabled)
        DisableLag();
    TSScheduler::DestroyCriticalSection(mLaggedMessageListLock);
}

void NELagLossSimulator::EnableLag(U32 minimum, U32 maximum)
{
    mLagMinimum = minimum;
    mLagMaximum = maximum;
    mIsLagEnabled = true;
    VERIFY(97, TSScheduler::CreateEvent(this->mLagQueueChanged) == keseOK);
    VERIFY(98, TSScheduler::CreateEvent(this->mLagThreadExit) == keseOK);
    VERIFY(99, TSScheduler::CreateEvent(this->mLagThreadStarted) == keseOK);
    VERIFY(100, TSScheduler::CreateEvent(this->mLagThreadFinished) == keseOK);
    TSScheduler::CreateThread(mLagThread, LagThreadFunction, this);
    mLagThreadStarted->Wait(INFINITE);
    mLagThread->SetName(UString("CommLagLoss"));
}

void NELagLossSimulator::DisableLag(bool deliverRemaining)
{
    if (mIsLagEnabled) {
        mDeliverRemaining = deliverRemaining;
        mLagThreadExit->Set();
        mLagQueueChanged->Set();
        mLagThreadFinished->Wait(INFINITE);
        TSScheduler::DestroyEvent(mLagQueueChanged);
        TSScheduler::DestroyEvent(mLagThreadExit);
        TSScheduler::DestroyEvent(mLagThreadFinished);
        TSScheduler::DestroyEvent(mLagThreadStarted);
        mLagQueueChanged = NULL;
        mLagThreadExit = NULL;
        mLagThreadFinished = NULL;
        mLagThreadStarted = NULL;
        mIsLagEnabled = false;
        TSScheduler::DestroyThread(mLagThread);
        mLagThread = NULL;
    }
}

U32 NELagLossSimulator::LagThreadFunction(void *inArgument)
{
    U32 timeToWait = INFINITE;
    bool isExiting = false;
    bool isRunning = true;
    NELagLossSimulator *simulator = (NELagLossSimulator *)inArgument;
    VERIFY(176, inArgument != NULL);
    simulator->mLagThreadStarted->Set();
    UMSetFloatingPointPrecision(_PC_53);
    while (isRunning) {
        if (UMGetFloatingPointPrecision() != _PC_53)
            UMSetFloatingPointPrecision(_PC_53);
        if (UMGetFloatingPointRoundingMode() != _RC_NEAR)
            UMSetFloatingPointRoundingMode(_RC_NEAR);
        S32 result = simulator->mLagQueueChanged->Wait(timeToWait);
        if (result == keseOK) {
            simulator->mLagQueueChanged->Clear();
            if (simulator->mLagThreadExit->Wait(0) == keseOK) {
                simulator->mLagThreadExit->Clear();
                isExiting = true;
                isRunning = false;
            }
        } else if (result == kErrorTimeout) {
            simulator->mLaggedMessageListLock->Enter();
            if (simulator->mLaggedMessageList.size() > 0) {
                NETimestampedMessage *message = simulator->mLaggedMessageList.front();
                simulator->mLaggedMessageList.erase(simulator->mLaggedMessageList.begin());
                if (message->GetMessage() != NULL) {
                    message->GetMessage()->Reference();
                    simulator->mReceiveCallback(message->GetMessage(), simulator->mCallbackArgument);
                }
                delete message;
            }
            simulator->mLaggedMessageListLock->Leave();
        } else {
            isRunning = false;
        }

        simulator->mLaggedMessageListLock->Enter();
        if (simulator->mLaggedMessageList.size() > 0) {
            U32 due = simulator->mLaggedMessageList.front()->GetTimestamp();
            U32 now = TMGetTime();
            if (due < now)
                timeToWait = 0;
            else
                timeToWait = due - now;
        } else {
            timeToWait = INFINITE;
        }
        simulator->mLaggedMessageListLock->Leave();
    }
    if (isExiting && simulator->mDeliverRemaining) {
        simulator->mLaggedMessageListLock->Enter();
        while (simulator->mLaggedMessageList.size() > 0) {
            NETimestampedMessage *message = simulator->mLaggedMessageList.front();
            simulator->mLaggedMessageList.erase(simulator->mLaggedMessageList.begin());
            if (message->GetMessage() != NULL) {
                message->GetMessage()->Reference();
                simulator->mReceiveCallback(message->GetMessage(), simulator->mCallbackArgument);
            }
            delete message;
        }
        simulator->mLaggedMessageListLock->Leave();
    }
    simulator->mLagThreadFinished->Set();
    return 0;
}

S32 NELagLossSimulator::Process(NEMessage *message)
{
    if (message != NULL) {
        if (mIsReceiveLossEnabled && mRandom.Generate(1.0f, 100.0f) < mReceiveLossPercentage) {
            message->GetMessageLabel();
            message->Dereference();
        } else if (mIsLagEnabled) {
            U32 due;
            if (mLagMinimum == mLagMaximum)
                due = TMGetTime() + mLagMaximum;
            else {
                float minimum = (float)mLagMinimum;
                float maximum = (float)mLagMaximum;
                float lag = mRandom.Generate(minimum, maximum);
                due = TMGetTime() + (U32)lag;
            }
            NETimestampedMessage *timestamped = new NETimestampedMessage(message, due);
            mLaggedMessageListLock->Enter();
            std::vector<NETimestampedMessage *>::iterator i;
            for (i = mLaggedMessageList.begin(); i != mLaggedMessageList.end(); ++i)
                if (timestamped->GetTimestamp() < (*i)->GetTimestamp())
                    break;
            mLaggedMessageList.insert(i, timestamped);
            mLaggedMessageListLock->Leave();
            mLagQueueChanged->Set();
        } else {
            mReceiveCallback(message, mCallbackArgument);
        }
    }
    return keseOK;
}

S32 NELagLossSimulator::Send(NEMessage *message)
{
    S32 result = keseOK;
    if (message != NULL) {
        if (mIsSendLossEnabled && mRandom.Generate(1.0f, 100.0f) < mSendLossPercentage) {
            message->GetMessageLabel();
            message->Dereference();
        } else {
            result = mSendCallback(message, mCallbackArgument);
        }
    }
    return result;
}
