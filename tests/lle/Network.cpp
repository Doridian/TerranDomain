// The two ends of the lockstep, without a network: the plug-in is one of ours,
// which notes what it's given, and so are the functions that the game's classes
// have.
#include "../difftest/Difftest.h"

#include <float.h>

#define private public
#define protected public
#include "../../src/lle/ErrorSystem.h"
#include "../../src/lle/NEMessageManager.h"
#include "../../src/lle/NEMessages.h"
#include "../../src/lle/NEProtocol.h"
#include "../../src/lle/NESynchronousClient.h"
#include "../../src/lle/NESynchronousServer.h"

#include <stddef.h>
#include <string.h>

static Test *sTest;
static bool sAnswer;            // what the game's functions with a bool say
static S32 sResult;             // and the plug-in's

// --- the plug-in

static S32 Publish(const UString &service, const UWideString &name, U32 protocol, TSEvent *input, TSEvent *xferInput,
                   TSEvent *xferAccept, NEServer *, bool first, bool second, U32 last)
{
    sTest->Put((const char *)service);
    sTest->Put(name.GetLength());
    sTest->Put(input != xferInput && input != xferAccept && xferInput != xferAccept);
    sTest->Put(protocol);
    sTest->Put(first);
    sTest->Put(second);
    sTest->Put(last);
    return sResult;
}

static S32 SendTo(NEServer *, U32 slot, const unsigned char *data, U32 size)
{
    sTest->Put(slot);
    sTest->Put(size);
    sTest->Put(data, size);
    return sResult;
}

static S32 Send(NEConnection *, const unsigned char *data, U32 size)
{
    sTest->Put(size);
    sTest->Put(data, size);
    return sResult;
}

static void ResetClientConnection(const NEServer *, U32 slot)
{
    sTest->Put(slot);
}

static void ResetXfer(NEServer *)
{
    sTest->Put(1);
}

// the only one of that side
static NEProtocol *SetProtocol(Test &t)
{
    static NEProtocol *sProtocol[2];
    NEProtocol *&protocol = sProtocol[t.IsOriginal()];
    sTest = &t;
    if (protocol == 0) {
        std::vector<NEProtocol *> *protocols;
        protocol = (NEProtocol *)malloc(sizeof(NEProtocol));
        memset(protocol, 0, sizeof(NEProtocol));
        protocol->mPublish = Publish;
        protocol->mResetClientConnection = ResetClientConnection;
        protocol->mResetXfer = ResetXfer;
        protocol->mSendTo = SendTo;
        protocol->mSend = Send;
        t.Find("NEProtocol::sProtocols", protocols);
        protocols->push_back(protocol);
    }
    return protocol;
}

// --- the game's functions: the vtable of a server or a client with these in it

class Game {
public:
    virtual void Unused() {}
    virtual bool Ask() { return sAnswer; }
    virtual void Tell() { sTest->Put(1); }
    virtual U32 GetUISlotNumber() { return 2; }
    virtual unsigned char GetPlayerSlot(unsigned char player) { return player; }
    virtual bool AskOf(NEMessage *message) { sTest->Put((U32)message->GetType()); return true; }
    virtual void TellOf(NEMessage *message) { sTest->Put((U32)message->GetType()); }
    virtual bool IsPlayerThere(unsigned char player) { return player < 4; }
    virtual void OnLaggers(std::vector<unsigned char> &slots, bool isSerious)
    {
        sTest->Put(slots.size());
        sTest->Put(isSerious);
    }
    virtual void BootPlayer(unsigned char slot, bool wasBooted, bool other)
    {
        sTest->Put((U32)slot);
        sTest->Put(wasBooted);
        sTest->Put(other);
    }
};

enum {
    kUnused, kAsk, kTell, kGetUISlotNumber, kGetPlayerSlot, kAskOf, kTellOf, kIsPlayerThere, kOnLaggers, kBootPlayer,
    kOwn        // the class's function
};

static void SetFunctions(void *object, const char *functions, U32 count)
{
    Game game;
    void **games = *(void ***)&game;
    void **own = *(void ***)object;
    void **table = (void **)malloc((count + 1) * sizeof(void *));
    for (U32 i = 0; i < count; i++) {
#ifdef PORT
        U32 place = i == 0 ? 0 : i + 1;         // there are two destructors, the first ones
#else
        U32 place = i;
#endif
        table[place] = functions[i] == kOwn ? own[place] : games[functions[i]];
    }
    *(void ***)object = table;
}

static const char kServerFunctions[] = {
    kOwn, kUnused, kOwn, kUnused, kUnused, kOwn, kOwn, kOwn, kOwn,
    kBootPlayer, kAsk, kAsk, kTell, kTell, kUnused, kOwn, kOwn, kUnused, kUnused, kUnused, kUnused, kUnused,
    kGetPlayerSlot, kAskOf, kTellOf, kIsPlayerThere, kOnLaggers, kTellOf
};

static const char kClientFunctions[] = {
    kOwn, kUnused, kOwn, kUnused, kUnused, kOwn, kOwn, kOwn, kOwn,
    kUnused, kAsk, kUnused, kGetUISlotNumber, kOwn, kOwn, kAsk, kUnused, kTellOf, kTellOf, kTell, kUnused, kTell, kUnused
};

// --- what they leave behind

template <class Map>
static void PutSlots(Test &t, Map &map)
{
    t.Put(map.size());
    for (typename Map::iterator at = map.begin(); at != map.end(); ++at) {
        t.Put((U32)at->first);
        t.Put((U32)at->second);
    }
}

// which of its pointers are there; the first field is the empty allocator
template<class T>
static void PutQueue(Test &t, const T &queue)
{
    for (U32 field = 1; field < sizeof(queue) / 4; field++)
        t.PutOwn(((const U32 *)&queue)[field] == 0);
}

static void PutManager(Test &t, NEMessageManager *manager)
{
    t.Put(manager->mTimings.size());
    for (std::map<unsigned char, NEPlayerTiming *>::iterator at = manager->mTimings.begin();
         at != manager->mTimings.end(); ++at) {
        NEPlayerTiming *timing = at->second;
        t.Put((U32)at->first);
        t.Put(timing->mResponseTimes, sizeof(timing->mResponseTimes));
        t.Put(timing->mAverageResponseTime);
        t.Put(timing->mLastResponseTime - timing->mResponseTimes);
        t.Put(timing->mLastCTProcessed);
        t.Put((U32)timing->mPhysicsTickTime);
        t.Put(timing->mPhysicsTickTimes, sizeof(timing->mPhysicsTickTimes));
        t.Put(timing->mLastPhysicsTickTime - timing->mPhysicsTickTimes);
    }
    t.Put(manager->mXfers.size());
    for (std::map<unsigned char, std::deque<NEXferFile *> *>::iterator xfer = manager->mXfers.begin();
         xfer != manager->mXfers.end(); ++xfer) {
        t.Put((U32)xfer->first);
        t.Put(xfer->second->size());
        PutQueue(t, *xfer->second);
    }
    for (U32 i = 0; i < NEMessageManager::kSentMessages; i++) {
        NESentMessage &sent = manager->mSentMessages[i];
        PutSlots(t, sent.mAnswered);
        t.Put(sent.mMessage != 0 ? (U32)sent.mMessage->GetType() : 0);
        t.Put(sent.mTimeSent);
        t.Put((U32)sent.mUnanswered);
    }
    t.Put(manager->mCurrentMessage - manager->mSentMessages);
    t.Put(&manager->mNextXferID, BYTES_TO(manager, mNextXferID, mIsWaitingForAll));
}

static void PutServer(Test &t, NESynchronousServer *server)
{
    t.Put(server->mLastTickReceived);
    t.Put(&server->mPlayerNumber, BYTES_TO(server, mPlayerNumber, mIsMultiplayerSession));
    t.Put(server->mDebugInfo.mPlayers.size());
    for (std::map<unsigned char, NECDIPlayer>::iterator player = server->mDebugInfo.mPlayers.begin();
         player != server->mDebugInfo.mPlayers.end(); ++player)
        t.Put(&player->second, sizeof(NECDIPlayer));
    t.Put(&server->mDebugInfo.mUnused0, 13 * sizeof(U32));
    t.Put(server->mIncomingPlayerInputs.size());
    PutQueue(t, server->mIncomingPlayerInputs);
    t.Put(server->mSendToAllAndWaitQueue.size());
    PutQueue(t, server->mSendToAllAndWaitQueue);
    PutSlots(t, server->mSendToSlots);
    t.Put(server->mChecksums.size());
    for (std::map<U32, std::multimap<U32, unsigned char> >::iterator at = server->mChecksums.begin();
         at != server->mChecksums.end(); ++at) {
        t.Put(at->first);
        PutSlots(t, at->second);
    }
    t.Put(server->mOutOfSyncSlots.size());
    U32 i;
    for (i = 0; i < server->mOutOfSyncSlots.size(); i++)
        t.Put((U32)server->mOutOfSyncSlots[i]);
    t.Put(server->mLaggers.size());
    for (i = 0; i < server->mLaggers.size(); i++)
        t.Put((U32)server->mLaggers[i]);
    // the pointers: only the constructor sets them, some not when it fails
    void **end = (void **)&server->mPTRateTuning;
    for (void **pointer = (void **)&server->mMessageManager; pointer != end; pointer++)
        t.Put(*pointer == 0 ? 0 : (UPTR)*pointer == (UPTR)-1 / 0xff * 0xcd ? 1 : 2);
    t.Put(&server->mPTRateTuning, BYTES_TO(server, mPTRateTuning, mLaggingIsSerious));
}

// --- servers

typedef void (NESynchronousServer::*ConstructServer)(unsigned char, U32, unsigned char, U32, U32, float, U32, U32, U32,
                                                     U32, U32, UWideString &, bool, bool, U32);
static const char kConstructServer[] = "??0NESynchronousServer@@QAE@EKEKKMKKKKKAAVUWideString@@_N1K@Z";

static NESynchronousServer *MakeServer(Test &t, bool isAnyResult = false)
{
    ConstructServer construct;
    t.Find(kConstructServer, construct);
    SetProtocol(t);
    sResult = isAnyResult && t.OneIn(4) ? kErrorFailed : keseOK;
    gSystem.mTime = t.Random() & 0xffffff;
    UWideString name("name");
    NESynchronousServer *server = (NESynchronousServer *)operator new(sizeof(NESynchronousServer));
    U32 interval = t.Random(1, 1000);
    unsigned char ticks = (unsigned char)t.Random(1, 20);
    U32 currentCT = t.Random(0, 100);
    U32 numbers[8];
    numbers[0] = t.Random(1, 200);
    numbers[1] = t.Random(1, 100);
    numbers[2] = t.Random(1, 100);
    numbers[3] = t.Random(100, 2000);
    numbers[4] = t.Random(1, 200);
    numbers[5] = t.Random(1, 200);
    numbers[6] = t.Random();
    numbers[7] = t.Random();
    float factor = t.RandomFloat(0.5f, 2.0f);
    bool first = t.OneIn(2);
    bool second = t.OneIn(2);
    (server->*construct)((unsigned char)numbers[0], interval, ticks, numbers[1], numbers[2], factor, numbers[3],
                         numbers[4], numbers[5], currentCT, numbers[6], name, first, second, numbers[7]);
    SetFunctions(server, kServerFunctions, sizeof(kServerFunctions));
    sResult = keseOK;
    return server;
}

DIFFTEST(ServerConstruct, "??0NESynchronousServer@@QAE@EKEKKMKKKKKAAVUWideString@@_N1K@Z")
{
    while (t.Case(200)) {
        NESynchronousServer *server = MakeServer(t, true);
        PutServer(t, server);
        PutManager(t, server->mMessageManager);
    }
}

DIFFTEST(ServerCopy, "??0NESynchronousServer@@QAE@ABV0@@Z")
{
    void (NESynchronousServer::*copy)(const NESynchronousServer &);
    t.Function(copy);
    while (t.Case(200)) {
        NESynchronousServer *server = MakeServer(t);
        S32 i;
        for (i = t.Random(0, 5); i > 0; i--) {
            unsigned char from = (unsigned char)t.Random(0, 9);
            server->mSendToSlots[from] = (unsigned char)t.Random(0, 9);
        }
        for (i = t.Random(0, 5); i > 0; i--) {
            NECDIPlayer &player = server->mDebugInfo.mPlayers[(unsigned char)t.Random(0, 9)];
            memset(&player, t.Random(), sizeof(player));
        }
        for (i = t.Random(0, 9); i > 0; i--) {
            U32 tick = t.Random(0, 3);
            U32 checksum = t.Random(0, 3);
            unsigned char slot = (unsigned char)t.Random(0, 9);
            server->mChecksums[tick].insert(std::pair<const U32, unsigned char>(checksum, slot));
        }
        for (i = t.Random(0, 5); i > 0; i--)
            server->mLaggers.push_back((unsigned char)t.Random(0, 9));
        for (i = t.Random(0, 5); i > 0; i--)
            server->mOutOfSyncSlots.push_back((unsigned char)t.Random(0, 9));
        for (i = t.Random(0, 5); i > 0; i--) {
            NEPendingMessage pending;
            memset(&pending, i, sizeof(pending));
            server->mSendToAllAndWaitQueue.push_back(pending);
            server->mIncomingPlayerInputs.push_back(pending.mMessage);
        }
        for (i = 0; i < 13; i++)
            (&server->mDebugInfo.mUnused0)[i] = t.Random();
        // the pointers too: it copies them as they are
        for (void **pointer = (void **)&server->mMessageManager; pointer != (void **)&server->mPTRateTuning; pointer++)
            *pointer = (void *)(UPTR)t.Random();
        unsigned char *rest = (unsigned char *)&server->mPTRateTuning;
        for (i = BYTES_TO(server, mPTRateTuning, mLaggingIsSerious); i > 0; i--)
            *rest++ = (unsigned char)t.Random();
        // between two fields: some compilers copy that, too
        memset(&server->mGameState + 1, 0xcd, (unsigned char *)&server->mCurrentPhysicsTick - &server->mGameState - 1);
        NESynchronousServer *copied = (NESynchronousServer *)operator new(sizeof(NESynchronousServer));
        (copied->*copy)(*server);
        PutServer(t, copied);
        t.Put(memcmp(&copied->mMessageManager, &server->mMessageManager,
                     BYTES_TO(server, mMessageManager, mLaggingIsSerious)) == 0);
        t.Put(copied->mName == server->mName);
    }
}

DIFFTEST(ManagerRegisterSlot, "NEMessageManager::RegisterSlot")
{
    S32 (NEMessageManager::*registerSlot)(unsigned char);
    t.Function(registerSlot);
    while (t.Case(100)) {
        NESynchronousServer *server = MakeServer(t);
        for (S32 i = t.Random(1, 8); i > 0; i--)
            t.Put((server->mMessageManager->*registerSlot)((unsigned char)(t.OneIn(8) ? kNESlotServer
                                                                                     : t.Random(0, 9))));
        PutManager(t, server->mMessageManager);
    }
}

DIFFTEST(ServerLogChecksumResponse, "NESynchronousServer::LogChecksumResponse")
{
    void (NESynchronousServer::*log)(NEMWorldDatabaseChecksumResponse *);
    t.Function(log);
    while (t.Case(2000)) {
        NESynchronousServer *server = MakeServer(t);
        server->mNumHumanPlayers = (unsigned char)t.Random(1, 7);
        // the ticks come one after the other or mixed, and some from one twice
        S32 kinds = t.Random(1, 4);
        bool isMixed = t.OneIn(3);
        for (S32 i = 0; i < server->mNumHumanPlayers * 3; i++) {
            U32 tick = isMixed ? t.Random(0, 3) : 1 + i / server->mNumHumanPlayers;
            S32 player = t.OneIn(20) ? t.Random(0, 6) : i % server->mNumHumanPlayers;
            U32 checksum = t.OneIn(2) ? 7 : t.Random(1, kinds) * 0x70000000;
            NEMWorldDatabaseChecksumResponse response(tick, checksum);
            response.SetOriginatingSlot((unsigned char)(player == 0 ? kNESlotServer : 10 - player));
            (server->*log)(&response);
            PutServer(t, server);
        }
    }
}

// --- the ticks

// an input of the game's
class Input : public NEMessage {
public:
    Input(Test &t, unsigned char type) : NEMessage(type)
    {
        mSize = t.Random(kHeaderSize, 200);
        mFill = (unsigned char)t.Random();
        mIsAvailable = !t.OneIn(5);
        mWhilePaused = t.OneIn(2);
        mCounts = !t.OneIn(5);
        mID = 0;
    }

    virtual bool GetIsAvailableToSend() const { return mIsAvailable; }
    virtual bool GetCanSendWhilePaused() const { return mWhilePaused; }
    virtual bool GetCountsTowardsPlayerInputThrottle() const { return mCounts; }
    virtual bool GetSendToAllAndWaitMessageID(U32 &id) const { id = mID; return true; }
    virtual void SetSendToAllAndWaitMessageID(U32 id) { mID = id; }
    virtual void ExportMessage(unsigned char **payload, U32 &size)
    {
        size = mSize;
        *payload = (unsigned char *)operator new(mSize);
        memset(*payload, mFill, mSize);
        ExportHeader(*payload);
    }
    virtual U32 ExportSize() { return mSize; }
    virtual void ImportMessage(unsigned char *) {}
    virtual bool IsResponse(NEMessage *) { return false; }
    virtual void Execute() {}
    virtual char *GetMessageLabel() const { return "input"; }

    U32 mSize;
    U32 mID;
    unsigned char mFill;
    bool mIsAvailable;
    bool mWhilePaused;
    bool mCounts;
};

static void AddPlayers(Test &t, NESynchronousServer *server)
{
    S32 (NEMessageManager::*registerSlot)(unsigned char);
    t.Find("NEMessageManager::RegisterSlot", registerSlot);
    S32 players = t.Random(0, 3);
    for (S32 i = 0; i < players; i++) {
        (server->mMessageManager->*registerSlot)((unsigned char)i);
        server->mSendToSlots[(unsigned char)i] = (unsigned char)i;
        server->mNumberOfPlayers++;
    }
    server->mNumHumanPlayers = (unsigned char)(players + 1);
}

DIFFTEST(ServerSendCommunicationsTick, "NESynchronousServer::SendCommunicationsTick")
{
    static const unsigned char kStates[] = { kGameWaiting, kGameClosed, kGameRunning, kGameRunning, kGameRunning,
                                             kGamePaused };
    void (NESynchronousServer::*send)(bool, bool);
    t.Function(send);
    while (t.Case(1000)) {
        NESynchronousServer *server = MakeServer(t);
        AddPlayers(t, server);
        server->mGameState = kStates[t.Random(0, 5)];
        server->mSendInterval = t.Random(1, 1000);
        server->mIsMultiplayerSession = !t.OneIn(3);
        server->mIsPinging = t.OneIn(2);
        S32 i;
        if (t.OneIn(8)) {
            server->mIsOOS = true;
            for (i = t.Random(1, 2); i > 0; i--)
                server->mOutOfSyncSlots.push_back((unsigned char)i);
        }
        for (i = t.Random(0, 2); i > 0; i--) {
            NEPendingMessage pending;
            pending.mMessage = new Input(t, 0x50);
            pending.mWaitTime = t.Random(1, 5000);
            pending.mRetries = t.Random(1, 50);
            pending.mUnused = 0;
            server->mSendToAllAndWaitQueue.push_back(pending);
        }
        for (S32 round = t.Random(1, 6); round > 0; round--) {
            sAnswer = t.OneIn(4);
            for (i = t.Random(0, 5); i > 0; i--)
                server->mIncomingPlayerInputs.push_back(new Input(t, (unsigned char)(0x41 + i)));
            bool first = t.OneIn(2);
            bool second = t.OneIn(2);
            (server->*send)(first, second);
            PutServer(t, server);
            PutManager(t, server->mMessageManager);
            gSystem.mTime += t.Random(0, 4000);
            if (t.OneIn(2))
                server->mProcessingSendToAllAndWait = false;
        }
    }
}

// --- the thread that sends them, in this one: what its waits get is ours

static NESynchronousServer *sServer;
static S32 sWaits;
static HANDLE sExit;

// which are set, and they stay so
static void PutEvents(Test &t)
{
    TSEvent *events[] = { sServer->mChangeSendIntervalEvent, sServer->mSendThreadExitEvent,
                          sServer->mSendThreadForceCTEvent, sServer->mSendThreadStartedEvent,
                          sServer->mSendThreadFinishedEvent };
    for (U32 i = 0; i < sizeof(events) / sizeof(events[0]); i++) {
        bool isSet = WaitForSingleObject(*events[i], 0) == WAIT_OBJECT_0;
        t.Put(isSet);
        if (isSet)
            SetEvent(*events[i]);
    }
}
static DWORD Wait(DWORD count, const HANDLE *handles, BOOL all, DWORD milliseconds)
{
    Test &t = *sTest;
    t.Put(count);
    t.Put((U32)all);
    t.Put(milliseconds);
    t.PutOwn((U32)_controlfp(0, 0) & (_MCW_PC | _MCW_RC));
    if (t.OneIn(4))
        _controlfp(_PC_24, _MCW_PC);
    if (t.OneIn(4))
        _controlfp(_RC_UP, _MCW_RC);
    PutEvents(t);
    gSystem.mTime += milliseconds == INFINITE || t.OneIn(3) ? t.Random(0, 3000) : milliseconds;
    if (sWaits-- == 0) {
        sExit = handles[1];
        SetEvent(handles[1]);
        return WAIT_OBJECT_0 + 1;
    }
    switch (t.Random(0, 6)) {
    case 0:
        sServer->mSendInterval = t.OneIn(4) ? INFINITE : t.OneIn(4) ? t.Random(1, 60) : t.Random(1, 1000);
        SetEvent(handles[0]);
        return WAIT_OBJECT_0;
    case 1:
        SetEvent(handles[2]);
        sServer->mMessageManager->mIsWaitingForAll = true;
        return WAIT_OBJECT_0 + 2;
    case 2:
        return WAIT_FAILED;
    }
    return WAIT_TIMEOUT;
}

DIFFTEST(ServerSend, "NESynchronousServer::Send")
{
    U32 (*send)(void *);
    t.Function(send);
    U32 control = _controlfp(0, 0);
    while (t.Case(500)) {
        sServer = MakeServer(t);
        AddPlayers(t, sServer);
        sServer->mGameState = t.OneIn(2) ? kGameRunning : kGameWaiting;
        sServer->mIsMultiplayerSession = t.OneIn(2);
        sServer->mSendInterval = t.OneIn(5) ? INFINITE : t.Random(1, 1000);
        sServer->mNextChecksumCT = sServer->mCurrentCommunicationsTick + t.Random(0, 4);
        sServer->mMessageManager->mIsWaitingForAll = true;
        sAnswer = t.OneIn(4);
        sWaits = t.Random(0, 20);
        gSystem.mWait = Wait;
        t.Put(send(sServer));
        gSystem.mWait = 0;
        t.Put(sExit == (HANDLE)*sServer->mSendThreadExitEvent);
        _controlfp(control, _MCW_PC | _MCW_RC);
        PutEvents(t);
        PutServer(t, sServer);
        PutManager(t, sServer->mMessageManager);
    }
}

// --- the client

DIFFTEST(ClientProcessUserInputMessage, "NESynchronousClient::ProcessUserInputMessage")
{
    static const unsigned char kTypes[] = { 0x41, 0x41, 0x41, kNEMClientRequestPause, kNEMClientReconnectionRequest,
                                            kNEMClientDisconnectionNotification };
    void (NESynchronousClient::*construct)();
    S32 (NESynchronousClient::*process)(NEMessage *, unsigned char, bool);
    t.Function(process);
    t.Find("??0NESynchronousClient@@QAE@XZ", construct);
    while (t.Case(500)) {
        NEConnection connection(SetProtocol(t));
        NESynchronousClient *client = (NESynchronousClient *)operator new(sizeof(NESynchronousClient));
        gSystem.mTime = t.Random() & 0xffffff;
        (client->*construct)();
        SetFunctions(client, kClientFunctions, sizeof(kClientFunctions));
        client->mConnection = t.OneIn(5) ? 0 : &connection;
        client->mMySendToSlot = (unsigned char)t.Random(0, 9);
        client->mIsMultiplayerSession = !t.OneIn(3);
        for (S32 i = 0; i < 40; i++) {
            client->mIsGamePaused = t.OneIn(3);
            sAnswer = t.OneIn(5);
            sResult = t.OneIn(5) ? kErrorFailed : keseOK;
            Input *input = new Input(t, kTypes[t.Random(0, 5)]);
            input->Reference();
            unsigned char slot = (unsigned char)t.Random(0, 9);
            bool isOwn = t.OneIn(2);
            t.Put((client->*process)(input, slot, isOwn));
            t.Put(input->GetReferenceCount());
            t.Put((U32)input->GetForSpecificSlot());
            t.Put((U32)input->GetOriginatingSlot());
            t.Put(client->mThrottleStart);
            t.Put(client->mThrottledInputs);
            t.Put(client->mOutgoingMessages.size());
            gSystem.mTime += t.OneIn(20) ? t.Random(900, 1100) : t.Random(0, 100);
        }
    }
}
