// NELagLossSimulator: loses and delays a client's messages, to try out bad
// networks (lle's exports). What the client sends goes through Send, what it
// has received through Process; without lag and loss they only call back.
#ifndef LLE_NELAGLOSSSIMULATOR_H
#define LLE_NELAGLOSSSIMULATOR_H

#include "NETimestampedMessage.h"
#include "URandom.h"

#include <vector>

class TSCriticalSection;
class TSEvent;
class TSThread;

class LLE_API NELagLossSimulator {
public:
    typedef void (*ReceiveCallback)(NEMessage *message, void *argument);
    typedef S32 (*SendCallback)(NEMessage *message, void *argument);

    NELagLossSimulator(ReceiveCallback receiveCallback, SendCallback sendCallback, void *argument);
    ~NELagLossSimulator();

    // milliseconds. Only received messages are delayed
    void EnableLag(U32 minimum, U32 maximum);
    // what still waits is delivered at once or, by default, never
    void DisableLag(bool deliverRemaining = false);
    void GetLagRange(U32 &minimum, U32 &maximum) { minimum = mLagMinimum; maximum = mLagMaximum; }
    void SetLagRange(U32 minimum, U32 maximum) { mLagMinimum = minimum; mLagMaximum = maximum; }

    void EnableReceiveLoss(float percentage) { mReceiveLossPercentage = percentage; mIsReceiveLossEnabled = true; }
    void DisableReceiveLoss() { mIsReceiveLossEnabled = false; }
    float GetReceiveLossPercentage() { return mReceiveLossPercentage; }
    void SetReceiveLossPercentage(float percentage) { mReceiveLossPercentage = percentage; }

    void EnableSendLoss(float percentage) { mSendLossPercentage = percentage; mIsSendLossEnabled = true; }
    void DisableSendLoss() { mIsSendLossEnabled = false; }
    float GetSendLossPercentage() { return mSendLossPercentage; }
    void SetSendLossPercentage(float percentage) { mSendLossPercentage = percentage; }

    // both take the caller's reference
    S32 Process(NEMessage *message);
    S32 Send(NEMessage *message);

protected:
    static U32 LagThreadFunction(void *argument);

private:
    std::vector<NETimestampedMessage *> mLaggedMessageList;     // by the time they're due
    URandom mRandom;
    ReceiveCallback mReceiveCallback;
    SendCallback mSendCallback;
    TSThread *mLagThread;
    TSEvent *mLagQueueChanged;
    TSEvent *mLagThreadExit;
    TSEvent *mLagThreadStarted;
    TSEvent *mLagThreadFinished;
    TSCriticalSection *mLaggedMessageListLock;
    void *mCallbackArgument;
    float mReceiveLossPercentage;
    float mSendLossPercentage;
    U32 mLagMinimum;
    U32 mLagMaximum;
    bool mIsLagEnabled;
    bool mIsReceiveLossEnabled;
    bool mIsSendLossEnabled;
    bool mDeliverRemaining;     // when the thread ends
};

ASSERT_SIZE(NELagLossSimulator, 0x58);

#endif
