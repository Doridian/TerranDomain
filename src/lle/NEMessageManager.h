// NEMessageManager: what a NESynchronousServer sends, and keeps until everyone
// has answered it; how fast the players answer; and the files on their way to
// them. lle doesn't export it: the class's name is the source file's, which
// ESVerify gets, those of its members are ours.
#ifndef LLE_NEMESSAGEMANAGER_H
#define LLE_NEMESSAGEMANAGER_H

#include "../common/StaticAssert.h"
#include "FSFileSpec.h"
#include "NESynchronousCommunications.h"

#include <deque>
#include <map>

class NEMessage;
class NESynchronousServer;
class TSCriticalSection;

// How a player keeps up. The two rings begin with their last one, so that the
// first value goes to the first
struct NEPlayerTiming {
    enum { kResponseTimes = 10, kPhysicsTickTimes = 240 };

    U32 mResponseTimes[kResponseTimes];         // milliseconds, all of them
    U32 mAverageResponseTime;
    U32 *mLastResponseTime;
    U32 mLastCTProcessed;
    unsigned short mPhysicsTickTime;
    unsigned short mPhysicsTickTimes[kPhysicsTickTimes];
    unsigned short *mLastPhysicsTickTime;
};

// A message that was sent, and who has answered it
struct NESentMessage {
    NEMessage *mMessage;
    std::map<unsigned char, bool> mAnswered;    // by slot
    U32 mTimeSent;
    unsigned char mUnanswered;
};

// A file on its way to a player
struct NEXferFile {
    NEXferFile(const FSFileSpec &file, unsigned char slot, bool isUnknown)
    {
        mFile = file;
        mSent = 0;
        mState = 0;
        mLength = 0;
        mSlot = slot;
        mUnknown = isUnknown;
        mXferID = 0xffffffff;
        mIsAborted = false;
        mLastStatusTime = 0;
        mFileID = 0;
        mRetries = 0;
    }

    FSFileSpec mFile;
    U32 mSent;
    U32 mLength;
    U32 mState;                 // 0: not begun, 1: on its way
    U32 mXferID;
    U32 mLastStatusTime;
    U32 mFileID;
    U32 mRetries;               // of the beginning
    unsigned char mSlot;
    bool mUnknown;              // what XferFileToClient gets, and nothing reads
    bool mIsAborted;
};

class NEMessageManager {
public:
    NEMessageManager(NESynchronousServer *server);
    ~NEMessageManager();

    S32 RegisterSlot(unsigned char slot);       // a player's, kErrorFailed if it's there
    void UnregisterSlot(unsigned char slot);

    // These return the message's number, by which the others know it, or -1. A
    // guaranteed one counts as unanswered until it's answered.
    U32 SendToAll(NEMessage *message, bool isGuaranteed);
    U32 SendTo(NEMessage *message, unsigned char slot, bool isGuaranteed);
    U32 SendToAllAndWait(NEMessage *message, U32 waitTime, U32 retries);
    S32 Resend(U32 number);                     // to those who haven't answered

    S32 LogResponse(NEMessage *message);
#ifdef PORT
    bool HasAnswered(NEMessage *response);      // that slot, and the same message, before
#endif
    void LogTimes(unsigned char slot, U32 lastCTProcessed, unsigned short physicsTickTime);
    unsigned char CountUnanswered(U32 number);
    // who hasn't answered; knessPlayerSlotNotAvailable after the last
    unsigned char GetFirstUnanswered(U32 number);
    unsigned char GetNextUnanswered(unsigned char slot, U32 number);

    unsigned short GetSlowestPhysicsTickTime();
    U32 GetSlowestResponseTime();
    unsigned char GetSlowestResponder();
    U32 GetLowestCTProcessed();
    void SetLowestCTs(U32 tick);

    S32 QueueXfer(const FSFileSpec &file, U32 fileID, unsigned char slot, U32 &xferID, bool isUnknown);
    void AbortXfer(U32 xferID);
    // a step of the first file of each player; false when there is none left
    bool ProcessXfers();

private:
    friend class NESynchronousServer;

    enum { kSentMessages = 50 };

    NESentMessage *FindMessage(U32 number);
    U32 Store(NEMessage *message, unsigned char slot, bool isGuaranteed);
    void ProcessLocally(NEMessage *message);    // the host's own player answers here

    std::map<unsigned char, NEPlayerTiming *> mTimings;
    std::map<unsigned char, std::deque<NEXferFile *> *> mXfers;
    NESentMessage mSentMessages[kSentMessages];
    NESentMessage *mCurrentMessage;
    TSCriticalSection *mMessagesLock;
    TSCriticalSection *mXfersLock;
    NESynchronousServer *mServer;
    U32 mNextXferID;
    U32 mNextMessageNumber;
    U32 mUnused4e0;             // 50: the number of messages, never read
    unsigned char mNumberOfSlots;
    bool mIsWaitingForAll;
};

ASSERT_SIZE(NEPlayerTiming, 0x21c);
ASSERT_SIZE(NESentMessage, 0x18);
ASSERT_SIZE(NEXferFile, 0x68);
ASSERT_SIZE(NEMessageManager, 0x4e8);

#endif
