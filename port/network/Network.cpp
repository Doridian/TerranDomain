// The engine's network plug-in (src/lle/NEProtocol.h) over datagrams (docs/NETWORK.md, "The port's transport"). The
// engine would do with messages that are lost or come twice, but takes its time: it waits for two rounds and more before it
// asks again, and everybody with it. Here they come once and in order, sent again as soon as one is missed. What else this
// adds is who a datagram is from, games that are found on the local network, and files in order and whole.
#include "Network.h"

#include "Sockets.h"

#include <atomic>
#include <chrono>
#include <algorithm>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <stdlib.h>
#include <string>
#include <string.h>
#include <thread>
#include <vector>

#include "../platform/Modules.h"
#include "../../src/lle/ErrorSystem.h"
#include "../../src/lle/NEMessages.h"
#include "../../src/lle/NEPacket.h"
#include "../../src/lle/NEProtocol.h"
#include "../../src/lle/NEProtocolConfiguration.h"
#include "../../src/lle/NESynchronousServer.h"
#include "../../src/lle/TSLocks.h"
#include "../../src/lle/UString.h"

typedef std::vector<unsigned char> Bytes;
typedef std::chrono::steady_clock Clock;

static U16 sPort = 33334;                           // the original's; tests have others
static bool sIsPortTaken = false;
static U32 sLoss;                                   // of 100 datagrams so many are lost, for tests, and as many come twice
static const U32 kLargest = 1400;                   // of a datagram
static const U32 kMostWaiting = 1024;               // messages that nobody has taken: more are dropped
static const U32 kWindow = 32;                      // pieces of files on their way at once
static const U32 kMostPieces = 256;                 // that wait: then who sends does, too
static const U32 kBeforeMessage = 12;                // bytes after the client's number
static const U32 kMostAhead = 32;                   // messages after one that is missing, which are kept and told of
static const std::chrono::milliseconds kAgain(200); // for a piece, or for "I am ready for files"
static const std::chrono::milliseconds kSearchEvery(1000), kForgetAfter(3500), kNameSearch(400);
static const std::chrono::milliseconds kLinger(300); // for the last messages, before a socket goes

// Every datagram: "TD", kVersion, a kind. All numbers are little-endian
enum { kVersion = 3 };
enum Kind {
    kSearch,                    // u32 a number, the service
    kFound,                     // u32 the same, u8 the service's length, the service, the name
    kMessage,                   // u64 the client, u32 what it has, u32 what of those after it (Stream), u32 its number, the engine's message
    kPiece,                     // u64 the client, u32 its number, what is in it
    kHasPieces,                 // u64 the client, u32 how many it has: it wants the one with that number
    kHasMessages,               // u64 the client, u32 and u32 as in a message
    kKnock,                     // u64 the client: is this way open? Who hears it knocks back
    kKnockBack,
    // with the meeting server (server/protocol.go has what is in them)
    kOpen = 64, kOpened, kClose, kList, kGames, kAsk, kMeet, kThrough, kProve
};

// Where a datagram goes or comes from: an address, or a client's number at the meeting server, which hands it on
struct Way {
    NetworkAddress mAddress;
    uint64_t mThrough;                              // 0: directly
};

static std::string sServerName;                     // the meeting server; "": none
static std::atomic<bool> sHasServer;                // it has been found, and is there:
static NetworkAddress sServer;
static std::atomic<bool> sIsInternet;
static bool sIsNeverDirect;                         // for tests
static const U32 kCodeLength = 10;                  // a game's at the server
static const std::chrono::milliseconds kOpenEvery(8000), kAskEvery(8000), kKnockEvery(300), kKnockFor(5000), kDirectFor(3000);

// Asking for its address may take seconds, and nobody waits for it: what is sent before is as good as lost
static void FindServer()
{
    static std::atomic<bool> sIsFinding;
    if (sServerName.empty() || sHasServer || sIsFinding.exchange(true))
        return;
    std::function<void()> find = [] {
        NetworkAddress address;
        if (NetworkFindAddress(sServerName, 33335, address)) {
            sServer = address;
            sHasServer = true;
        }
        sIsFinding = false;
    };
#ifdef __EMSCRIPTEN__
    find();                                         // there is nothing to ask
#else
    std::thread(find).detach();
#endif
}

static void Put(Bytes &bytes, uint64_t value, U32 size)
{
    for (U32 i = 0; i < size; i++)
        bytes.push_back((unsigned char)(value >> 8 * i));
}

static uint64_t Get(const unsigned char *bytes, U32 size)
{
    uint64_t value = 0;
    for (U32 i = 0; i < size; i++)
        value |= (uint64_t)bytes[i] << 8 * i;
    return value;
}

static Bytes Begin(Kind kind)
{
    Bytes bytes = { 'T', 'D', kVersion, (unsigned char)kind };
    return bytes;
}

static void PutText(Bytes &bytes, const std::string &text)
{
    bytes.push_back((unsigned char)min(text.size(), (size_t)0xff));
    bytes.insert(bytes.end(), text.begin(), text.begin() + min(text.size(), (size_t)0xff));
}

// One text of `bytes`, from `at` on, which then is behind it
static bool GetText(const unsigned char *bytes, U32 size, U32 &at, std::string &text)
{
    if (at >= size || bytes[at] > size - at - 1)
        return false;
    text.assign((const char *)bytes + at + 1, bytes[at]);
    at += 1 + bytes[at];
    return true;
}

// "1.2.3.4:5" and nothing else: from the server comes no name to ask for
static bool GetNumbers(const std::string &text, NetworkAddress &address)
{
    unsigned int a, b, c, d, port;
    char more;
    if (sscanf(text.c_str(), "%3u.%3u.%3u.%3u:%5u%c", &a, &b, &c, &d, &port, &more) != 5 || a > 255 || b > 255 || c > 255 || d > 255
        || port == 0 || port > 0xffff)
        return false;
    address.mHost = a << 24 | b << 16 | c << 8 | d;
    address.mPort = (U16)port;
    return true;
}

static Bytes Begin(Kind kind, uint64_t client)
{
    Bytes bytes = Begin(kind);
    Put(bytes, client, 8);
    return bytes;
}

// A socket and the thread that listens to it. Who has one calls Stop before anything of its own goes.
class Listener {
public:
    Listener() : mIsStopping(false) {}
    virtual ~Listener() { Stop(); }

    bool Start(U16 port)
    {
        mSocket.reset(DatagramSocket::Open(port));
        if (mSocket == NULL)
            return false;
        mThread = std::thread([this] { Listen(); });
        return true;
    }

    void Stop()
    {
        mIsStopping = true;
        if (mThread.joinable())
            mThread.join();
    }

protected:
    virtual void Hear(Kind kind, const unsigned char *data, U32 size, const Way &from) = 0;
    virtual void HearServer(Kind, const unsigned char *, U32) {}
    virtual void AskAgain() {}                      // the server, as it had no proof
    virtual void Pass() {}                          // time

    bool Send(const Way &to, const Bytes &bytes)
    {
        if (to.mThrough == 0)
            return Send(to.mAddress, bytes);
        Bytes whole = Begin(kThrough, to.mThrough);
        whole.insert(whole.end(), bytes.begin(), bytes.end());
        return SendServer(whole);
    }

    // What the server wants proved begins with the proof; the server tells it when it's another one
    void SendServer(Kind kind, const Bytes &rest)
    {
        Bytes bytes = Begin(kind);
        Put(bytes, mProof, 8);
        bytes.insert(bytes.end(), rest.begin(), rest.end());
        SendServer(bytes);
    }

    bool SendServer(const Bytes &bytes) { return sHasServer && Send(sServer, bytes); }

    bool Send(const NetworkAddress &to, const Bytes &bytes)
    {
        U32 chance = sLoss != 0 ? (U32)NetworkGetRandom() % 100 : 100;
        if (chance < sLoss)
            return true;
        if (chance < 2 * sLoss)
            mSocket->Send(to, bytes.data(), bytes.size());
        return mSocket->Send(to, bytes.data(), bytes.size());
    }

private:
    void Listen()
    {
        unsigned char data[kLargest];
        while (!mIsStopping) {
            NetworkAddress from;
            size_t size = mSocket->Receive(data, sizeof(data), from, 5);
            if (IsOne(data, size))
                Sort(data, (U32)size, from);
            Pass();
        }
    }

    static bool IsOne(const unsigned char *data, size_t size)
    {
        return size >= 4 && data[0] == 'T' && data[1] == 'D' && data[2] == kVersion;
    }

    void Sort(const unsigned char *data, U32 size, const NetworkAddress &from)
    {
        Kind kind = (Kind)data[3];
        Way way = { from, 0 };
        if (kind < kOpen) {
            if (!sIsNeverDirect)
                Hear(kind, data + 4, size - 4, way);
        } else if (!sHasServer || !(from == sServer))
            return;
        else if (kind == kProve && size >= 12) {
            uint64_t proof = Get(data + 4, 8);
            if (mProof.exchange(proof) != proof)
                AskAgain();
        }
        else if (kind != kThrough)
            HearServer(kind, data + 4, size - 4);
        else if (size >= 16 && IsOne(data + 12, size - 12) && data[15] < kOpen) {
            way.mThrough = Get(data + 4, 8);
            Hear((Kind)data[15], data + 16, size - 16, way);
        }
    }

    std::unique_ptr<DatagramSocket> mSocket;
    std::thread mThread;
    std::atomic<bool> mIsStopping;
    std::atomic<uint64_t> mProof{0};
};

// The game's messages that have come. Taking one sets the event again while there are more, as the engine takes only one
// each time it's set.
struct Waiting {
    struct Each {
        U32 mSlot;
        Bytes mBytes;
    };

    void Put(U32 slot, const unsigned char *data, U32 size, TSEvent *event)
    {
        Each each = { slot, Bytes(data, data + size) };
        mAll.push_back(each);
        event->Set();
    }

    S32 Take(U32 size, unsigned char *data, U32 &received, U32 &slot, TSEvent *event)
    {
        received = 0;
        while (!mAll.empty()) {
            Each each = mAll.front();
            mAll.pop_front();
            if (each.mBytes.size() > size)          // the engine never sends one like that
                continue;
            memset(data, 0, size);
            memcpy(data, each.mBytes.data(), each.mBytes.size());
            received = (U32)each.mBytes.size();
            slot = each.mSlot;
            if (!mAll.empty())
                event->Set();
            return keseOK;
        }
        return kErrorNoMoreFiles;
    }

    bool IsFull() const { return mAll.size() >= kMostWaiting; }

    std::deque<Each> mAll;
};

// The messages between a client and the server, one way and the other: each has a number and comes once and in order.
// Both tell with each message how many they have, all before a missing one, and which of the 32 after that one; or by itself,
// if there is nothing to send. What isn't told of after a round trip's time, or was overtaken, is sent again.
class Stream {
public:
    Stream() : mFirst(0), mExpected(0), mRoundTrip(100), mOwes(false) {}

    // Gives the datagram's rest, from the client's number on
    void Send(const unsigned char *data, U32 size, const std::function<void(Kind, const Bytes &)> &send)
    {
        if (mSent.size() >= kMostWaiting)           // nobody is there any more: the engine finds out
            return;
        Each each = { Bytes(data, data + size), Clock::now(), 0, false };
        mSent.push_back(each);
        if (mSent.size() <= kMostAhead)
            SendOne(mSent.size() - 1, send);
    }

    bool HasAllArrived() const { return mSent.empty(); }

    // A message of this kind that is still on its way
    bool HasSent(unsigned char type) const
    {
        for (const Each &each : mSent)
            if (each.mBytes[1] == type)
                return true;
        return false;
    }

    // What a datagram has after the client's number. False if it's none
    bool Hear(Kind kind, const unsigned char *data, U32 size, const std::function<void(const Bytes &)> &take,
              const std::function<void(Kind, const Bytes &)> &send)
    {
        if (size < 8)
            return false;
        HearHas((U32)Get(data, 4), (U32)Get(data + 4, 4), send);
        if (kind != kMessage)
            return true;
        if (size < 12 + 4)                          // the engine's header
            return false;
        U32 ahead = (U32)Get(data + 8, 4) - mExpected;
        mOwes = true;
        if (ahead < kMostAhead)
            mAhead.insert(std::make_pair(mExpected + ahead, Bytes(data + 12, data + size)));
        for (std::map<U32, Bytes>::iterator at; (at = mAhead.find(mExpected)) != mAhead.end(); mExpected++) {
            take(at->second);
            mAhead.erase(at);
        }
        return true;
    }

    void Pass(const std::function<void(Kind, const Bytes &)> &send)
    {
        Clock::time_point now = Clock::now();
        for (size_t i = 0; i < mSent.size() && i < kMostAhead; i++) {
            Each &each = mSent[i];
            U32 wait = min(mRoundTrip * 3 / 2 + 20, 500u) << min(each.mTimes / 2, 2u);
            if (!each.mHasArrived && (each.mTimes == 0 || now - each.mTime > std::chrono::milliseconds(wait)))
                SendOne(i, send);
        }
        if (mOwes)
            send(kHasMessages, Has());
    }

private:
    struct Each {
        Bytes mBytes;
        Clock::time_point mTime;
        U32 mTimes;                 // it was sent
        bool mHasArrived;
    };

    Bytes Has()
    {
        Bytes bytes;
        U32 after = 0;
        for (const std::pair<const U32, Bytes> &each : mAhead)
            after |= 1u << (each.first - mExpected);
        ::Put(bytes, mExpected, 4);
        ::Put(bytes, after, 4);
        mOwes = false;
        return bytes;
    }

    void SendOne(size_t index, const std::function<void(Kind, const Bytes &)> &send)
    {
        Each &each = mSent[index];
        Bytes bytes = Has();
        ::Put(bytes, mFirst + index, 4);
        bytes.insert(bytes.end(), each.mBytes.begin(), each.mBytes.end());
        each.mTime = Clock::now();
        each.mTimes++;
        send(kMessage, bytes);
    }

    void Arrived(Each &each)
    {
        if (!each.mHasArrived && each.mTimes == 1) {    // of one sent twice nobody knows which arrived
            U32 took = (U32)std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - each.mTime).count();
            mRoundTrip = (mRoundTrip * 7 + min(took, 2000u)) / 8;
        }
        each.mHasArrived = true;
    }

    void HearHas(U32 expected, U32 after, const std::function<void(Kind, const Bytes &)> &send)
    {
        U32 had = expected - mFirst;
        if (had > mSent.size())                     // an old one
            return;
        for (U32 i = 0; i < had; i++) {
            Arrived(mSent.front());
            mSent.pop_front();
        }
        mFirst = expected;
        for (U32 i = 0; i < kMostAhead && i < mSent.size(); i++) {
            if ((after >> i & 1) != 0)
                Arrived(mSent[i]);
            else if (after >> i != 0 && mSent[i].mTimes != 0 && Clock::now() - mSent[i].mTime > std::chrono::milliseconds(mRoundTrip))
                SendOne(i, send);
        }
    }

    std::deque<Each> mSent;         // that haven't arrived, or after one that hasn't
    U32 mFirst;                     // the first one's number
    U32 mExpected;
    std::map<U32, Bytes> mAhead;
    U32 mRoundTrip;                 // milliseconds
    bool mOwes;                     // to tell what it has
};

// --- a client

class Client : public Listener {
public:
    // With a code it's the game that has it at the meeting server, and the address isn't used
    Client(const NetworkAddress &server, const std::string &code, TSEvent *input)
        : mInput(input), mID(NetworkGetRandom() | 1), mPieces(NULL), mPieceCount(0), mCode(code), mHasDirect(false)
    {
        mWay.mAddress = server;
        mWay.mThrough = code.empty() ? 0 : mID;
    }
    ~Client()
    {
        Clock::time_point until = Clock::now() + kLinger;
        while (Clock::now() < until && !HasAllArrived())
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        Stop();
    }

    bool SendMessage(const unsigned char *data, U32 size)
    {
        std::lock_guard<std::mutex> lock(mAccess);
        // the engine asks again after 10 s, but whoever becomes the host by then shall hear it once
        if (data[1] != kNEMClientConnectionRequest || !mStream.HasSent(data[1]))
            mStream.Send(data, size, [this](Kind kind, const Bytes &bytes) { SendRest(kind, bytes); });
        return true;
    }

    S32 Receive(U32 size, unsigned char *data, U32 &received)
    {
        U32 slot;
        std::lock_guard<std::mutex> lock(mAccess);
        return mWaiting.Take(size, data, received, slot, mInput);
    }

    void OpenFiles(TSEvent *event)
    {
        std::lock_guard<std::mutex> lock(mAccess);
        mPieces = event;
    }

    U32 TakeFiles(U32 size, unsigned char *data)
    {
        std::lock_guard<std::mutex> lock(mAccess);
        U32 count = (U32)min((size_t)size, mFiles.size());
        for (U32 i = 0; i < count; i++, mFiles.pop_front())
            data[i] = mFiles.front();
        if (!mFiles.empty() && mPieces != NULL)
            mPieces->Set();
        return count;
    }

private:
    virtual void Hear(Kind kind, const unsigned char *data, U32 size, const Way &from)
    {
        // The number is as good as an address, which can change on the way
        if (size < 8 || Get(data, 8) != mID)
            return;
        std::lock_guard<std::mutex> lock(mAccess);
        if (!mCode.empty() && from.mThrough == 0) {
            mWay = from;                            // it's open
            mHeardDirect = Clock::now();
        }
        if (kind == kMessage || kind == kHasMessages) {
            if (!mWaiting.IsFull())
                mStream.Hear(kind, data + 8, size - 8,
                             [this](const Bytes &bytes) { mWaiting.Put(0, bytes.data(), (U32)bytes.size(), mInput); },
                             [this](Kind kind, const Bytes &bytes) { SendRest(kind, bytes); });
        } else if (kind == kPiece && size > 12 && mPieces != NULL) {
            if (Get(data + 8, 4) == mPieceCount && mFiles.size() < kMostPieces * kLargest) {
                mPieceCount++;
                mFiles.insert(mFiles.end(), data + 12, data + size);
                mPieces->Set();
            }
            TellPieces();
        }
    }

    // Until the server has heard that files can come; after that only now and then, in case it was lost
    virtual void HearServer(Kind kind, const unsigned char *data, U32 size)
    {
        std::string text;
        U32 at = 9;
        if (kind != kMeet || size < at || Get(data, 8) != mID)
            return;
        std::lock_guard<std::mutex> lock(mAccess);
        bool hadDirect = mHasDirect;
        mHasDirect = data[8] != 0 && GetText(data, size, at, text) && GetNumbers(text, mDirect) && !sIsNeverDirect;
        if (mHasDirect && !hadDirect)
            mKnockUntil = Clock::now() + kKnockFor;
    }

    virtual void AskAgain() { mAsked = Clock::time_point(); }       // in the thread that looks at it, as the others

    // Everything goes through the server until the host is heard directly, and again when it no longer is
    void KeepWay()
    {
        Clock::time_point now = Clock::now();
        if (mCode.empty())
            return;
        // without a proof, or an answer, it asks again soon
        if (now - mAsked > (mHasDirect ? kAskEvery : kKnockEvery * 3)) {
            mAsked = now;
            Bytes bytes;
            Put(bytes, mID, 8);
            PutText(bytes, mCode);
            SendServer(kAsk, bytes);
        }
        bool isDirect = mWay.mThrough == 0;
        if (isDirect && now - mHeardDirect > kDirectFor) {
            mWay.mThrough = mID;
            mKnockUntil = now + kKnockFor;
        }
        if (mHasDirect && now - mKnocked > (isDirect ? kDirectFor / 4 : kKnockEvery) && (isDirect || now < mKnockUntil)) {
            mKnocked = now;
            Listener::Send(mDirect, Begin(kKnock, mID));
        }
    }

    virtual void Pass()
    {
        std::lock_guard<std::mutex> lock(mAccess);
        KeepWay();
        mStream.Pass([this](Kind kind, const Bytes &bytes) { SendRest(kind, bytes); });
        if (mPieces != NULL && Clock::now() - mTold > (mPieceCount == 0 ? kAgain : 10 * kAgain))
            TellPieces();
    }

    bool HasAllArrived()
    {
        std::lock_guard<std::mutex> lock(mAccess);
        return mStream.HasAllArrived();
    }

    void SendRest(Kind kind, const Bytes &rest)
    {
        Bytes bytes = Begin(kind, mID);
        bytes.insert(bytes.end(), rest.begin(), rest.end());
        Send(mWay, bytes);
    }

    void TellPieces()
    {
        Bytes bytes = Begin(kHasPieces, mID);
        Put(bytes, mPieceCount, 4);
        Send(mWay, bytes);
        mTold = Clock::now();
    }

    std::mutex mAccess;
    Way mWay;                           // to the host
    TSEvent *mInput;
    uint64_t mID;
    Stream mStream;
    Waiting mWaiting;
    TSEvent *mPieces;                   // NULL: no files
    U32 mPieceCount;
    std::deque<unsigned char> mFiles;
    Clock::time_point mTold;
    std::string mCode;                  // "": the host's address is known
    bool mHasDirect;                    // the host's address, by the server
    NetworkAddress mDirect;
    Clock::time_point mAsked, mKnocked, mKnockUntil, mHeardDirect;
};

// --- a server

class Server : public Listener {
public:
    Server(const UString &service, const UWideString &name, bool isFound, TSEvent *input)
        : mService(service), mName(name), mIsFound(isFound), mInput(input), mAllowsNew(true),
          mIsMet(sIsInternet && !sServerName.empty()), mRoom(NetworkGetRandom() | 1)
    {
    }

    ~Server()
    {
        Clock::time_point until = Clock::now() + kLinger;
        while (Clock::now() < until && !HasAllArrived())
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        Stop();
        if (mIsMet)
            SendServer(Begin(kClose, mRoom));
    }

    void AllowNew(bool allow) { mAllowsNew = allow; }

    // By which others find this game at the meeting server; "" if it isn't there
    std::string GetCode()
    {
        std::lock_guard<std::mutex> lock(mAccess);
        return mCode;
    }

    bool SendMessage(U32 slot, const unsigned char *data, U32 size)
    {
        std::lock_guard<std::mutex> lock(mAccess);
        if (slot >= mClients.size() || mClients[slot].mIsGone)
            return false;
        Each &client = mClients[slot];
        client.mStream.Send(data, size, [&](Kind kind, const Bytes &bytes) { SendRest(client, kind, bytes); });
        return true;
    }

    S32 Receive(U32 size, unsigned char *data, U32 &received, U32 &slot)
    {
        std::lock_guard<std::mutex> lock(mAccess);
        return mWaiting.Take(size, data, received, slot, mInput);
    }

    bool GetAddress(U32 slot, std::string &address)
    {
        std::lock_guard<std::mutex> lock(mAccess);
        if (slot >= mClients.size())
            return false;
        address = NetworkGetText(mClients[slot].mWay.mAddress);
        return true;
    }

    void Forget(U32 slot)
    {
        std::lock_guard<std::mutex> lock(mAccess);
        if (slot < mClients.size()) {
            mClients[slot].mIsGone = true;
            mClients[slot].mPieces.clear();
        }
    }

    void ForgetFiles()
    {
        std::lock_guard<std::mutex> lock(mAccess);
        for (Each &client : mClients)
            client.mPieces.clear();
    }

    // Waits while too much is on its way
    S32 SendFile(U32 slot, const unsigned char *data, U32 size)
    {
        for (;;) {
            {
                std::lock_guard<std::mutex> lock(mAccess);
                if (slot >= mClients.size() || mClients[slot].mIsGone || !mClients[slot].mTakesFiles)
                    return kErrorOutOfRange;
                Each &client = mClients[slot];
                if (client.mPieces.size() < kMostPieces) {
                    client.mPieces.push_back(Bytes(data, data + size));
                    if (client.mPieces.size() <= kWindow)
                        SendPiece(client, (U32)client.mPieces.size() - 1);
                    return keseOK;
                }
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
    }

private:
    struct Each {
        uint64_t mID;
        Way mWay;                       // by which it was heard last
        bool mIsGone;
        bool mTakesFiles;
        U32 mFirstPiece;                // the number of the first that it may not have yet
        std::deque<Bytes> mPieces;      // from that one on
        Clock::time_point mSent, mAgain;
        Stream mStream;
    };

    bool HasAllArrived()
    {
        std::lock_guard<std::mutex> lock(mAccess);
        for (const Each &client : mClients)
            if (!client.mIsGone && !client.mStream.HasAllArrived())
                return false;
        return true;
    }

    void SendRest(Each &client, Kind kind, const Bytes &rest)
    {
        Bytes bytes = Begin(kind, client.mID);
        bytes.insert(bytes.end(), rest.begin(), rest.end());
        Send(client.mWay, bytes);
    }

    void SendPiece(Each &client, U32 index)
    {
        Bytes bytes = Begin(kPiece, client.mID);
        Put(bytes, client.mFirstPiece + index, 4);
        bytes.insert(bytes.end(), client.mPieces[index].begin(), client.mPieces[index].end());
        Send(client.mWay, bytes);
        client.mSent = Clock::now();
    }

    virtual void HearServer(Kind kind, const unsigned char *data, U32 size)
    {
        std::string text;
        U32 at = kind == kMeet ? 9 : 8;
        if (size < at || (kind == kOpened && Get(data, 8) != mRoom) || !GetText(data, size, at, text))
            return;
        std::lock_guard<std::mutex> lock(mAccess);
        if (kind == kOpened) {
            if (mCode != text)
                fprintf(stderr, "network: the game's code is %s\n", text.c_str());
            mCode = text;
        } else if (kind == kMeet && data[8] != 0) {
            Knocked knocked = { Get(data, 8), { 0, 0 }, Clock::now() + kKnockFor };
            if (sIsNeverDirect || !GetNumbers(text, knocked.mAddress) || mKnocking.size() >= 2 * kNESlotServer)
                return;
            for (Knocked &each : mKnocking) {
                if (each.mID == knocked.mID) {
                    each.mAddress = knocked.mAddress;
                    return;
                }
            }
            mKnocking.push_back(knocked);
        }
    }

    virtual void AskAgain() { mOpened = Clock::time_point(); }

    // Says that the game is there, and opens the way for who asked for it
    void KeepMeeting()
    {
        Clock::time_point now = Clock::now();
        if (now - mOpened > (mCode.empty() ? kSearchEvery : kOpenEvery)) {
            mOpened = now;
            Bytes bytes;
            Put(bytes, mRoom, 8);
            bytes.push_back(mIsFound && mAllowsNew);         // else only who knows the code finds it
            PutText(bytes, std::string((const char *)mName).substr(0, 64));
            PutText(bytes, std::string((const char *)mService).substr(0, 48));
            SendServer(kOpen, bytes);
        }
        if (now - mKnocked < kKnockEvery)
            return;
        mKnocked = now;
        for (size_t i = mKnocking.size(); i-- > 0;) {
            if (now < mKnocking[i].mUntil)
                Listener::Send(mKnocking[i].mAddress, Begin(kKnock, mKnocking[i].mID));
            else
                mKnocking.erase(mKnocking.begin() + i);
        }
    }

    virtual void Hear(Kind kind, const unsigned char *data, U32 size, const Way &from)
    {
        if (kind == kSearch) {
            if (from.mThrough == 0)
                Answer(data, size, from.mAddress);
            return;
        }
        if (size < 8)
            return;
        uint64_t id = Get(data, 8);
        if (kind == kKnock || kind == kKnockBack) {         // the client decides which way it takes
            if (kind == kKnock)
                Send(from, Begin(kKnockBack, id));
            return;
        }
        data += 8;
        size -= 8;
        std::lock_guard<std::mutex> lock(mAccess);
        U32 slot = 0;
        while (slot < mClients.size() && mClients[slot].mID != id)
            slot++;
        if (slot < mClients.size() && mClients[slot].mIsGone)       // who comes back has a new number
            return;
        if (slot == mClients.size()) {
            // somebody new begins with asking to join, or to come back
            if (kind != kMessage || size < kBeforeMessage + 4 || !mAllowsNew || slot >= kNESlotServer || Get(data + 8, 4) != 0
                || (data[kBeforeMessage + 1] != kNEMClientConnectionRequest && data[kBeforeMessage + 1] != kNEMClientReconnectionRequest))
                return;
            Each made = { id, from, false, false, 0, std::deque<Bytes>(), Clock::time_point(), Clock::time_point(), Stream() };
            mClients.push_back(made);
        }
        Each &client = mClients[slot];
        client.mWay = from;
        if (kind == kMessage || kind == kHasMessages) {
            if (!mWaiting.IsFull())
                client.mStream.Hear(kind, data, size,
                                    [&](const Bytes &bytes) { mWaiting.Put(slot, bytes.data(), (U32)bytes.size(), mInput); },
                                    [&](Kind kind, const Bytes &bytes) { SendRest(client, kind, bytes); });
        } else if (kind == kHasPieces && size >= 4) {
            client.mTakesFiles = true;
            U32 had = (U32)Get(data, 4) - client.mFirstPiece;
            if (had > client.mPieces.size())        // an old one
                return;
            if (had == 0 && !client.mPieces.empty() && Clock::now() - client.mAgain > kAgain / 4) {
                client.mAgain = Clock::now();       // others have come, but not this one: they are thrown away
                for (U32 i = 0; i < kWindow && i < client.mPieces.size(); i++)
                    SendPiece(client, i);
                return;
            }
            client.mPieces.erase(client.mPieces.begin(), client.mPieces.begin() + had);
            client.mFirstPiece += had;
            for (U32 i = kWindow - had; i < kWindow && i < client.mPieces.size(); i++)
                SendPiece(client, i);
        }
    }

    virtual void Pass()
    {
        std::lock_guard<std::mutex> lock(mAccess);
        Clock::time_point now = Clock::now();
        if (mIsMet)
            KeepMeeting();
        for (Each &client : mClients) {
            if (!client.mIsGone)
                client.mStream.Pass([&](Kind kind, const Bytes &bytes) { SendRest(client, kind, bytes); });
            if (client.mIsGone || client.mPieces.empty() || now - client.mSent < kAgain)
                continue;
            for (U32 i = 0; i < kWindow && i < client.mPieces.size(); i++)
                SendPiece(client, i);
        }
    }

    void Answer(const unsigned char *data, U32 size, const NetworkAddress &from)
    {
        U32 length = mService.GetLength();
        if (!mIsFound || !mAllowsNew || size != 4 + length || memcmp(data + 4, (const char *)mService, length) != 0)
            return;
        Bytes bytes = Begin(kFound);
        bytes.insert(bytes.end(), data, data + 4);
        bytes.push_back((unsigned char)length);
        bytes.insert(bytes.end(), data + 4, data + 4 + length);
        const char *name = mName;
        bytes.insert(bytes.end(), name, name + min(strlen(name), (size_t)200));
        Send(from, bytes);
    }

    std::mutex mAccess;
    UString mService;
    UWideString mName;
    bool mIsFound;
    TSEvent *mInput;
    std::atomic<bool> mAllowsNew;
    Waiting mWaiting;
    std::vector<Each> mClients;         // by their slots, those that are gone, too

    struct Knocked {
        uint64_t mID;
        NetworkAddress mAddress;
        Clock::time_point mUntil;
    };

    bool mIsMet;                        // by the meeting server
    uint64_t mRoom;                     // at the meeting server, which nobody else is told
    std::string mCode;
    std::vector<Knocked> mKnocking;
    Clock::time_point mOpened, mKnocked;
};

// --- games on the local network, or the meeting server's

class Searcher : public Listener {
public:
    struct Game {
        std::string mAddress, mName;
        Clock::time_point mSeen;
    };

    explicit Searcher(const UString &service) : mIsInternet(sIsInternet), mService(service), mNumber((U32)NetworkGetRandom()) {}
    ~Searcher() { Stop(); }

    std::vector<Game> Get()
    {
        std::lock_guard<std::mutex> lock(mAccess);
        return mGames;
    }

    const UString &GetService() const { return mService; }
    bool IsInternet() const { return mIsInternet; }

private:
    // The meeting server's games, whose address is their code
    virtual void HearServer(Kind kind, const unsigned char *data, U32 size)
    {
        if (kind != kGames || size < 8 || ::Get(data, 4) != mNumber)
            return;
        U32 from = (U32)::Get(data + 4, 2), count = (U32)::Get(data + 6, 2), at = 8;
        std::string code, name, service;
        while (GetText(data, size, at, code) && GetText(data, size, at, name) && GetText(data, size, at, service)) {
            from++;
            for (char &c : name)
                if ((unsigned char)c < ' ')
                    c = ' ';
            Game game = { code, name, Clock::now() };
            if (service == (const char *)mService)
                Add(game);
        }
        mFrom = from < count && from > mFrom ? from : 0;
    }

    virtual void AskAgain() { mAsked = Clock::time_point(); }

    void Add(const Game &game)
    {
        std::lock_guard<std::mutex> lock(mAccess);
        for (Game &each : mGames) {
            if (each.mAddress == game.mAddress) {
                each = game;
                return;
            }
        }
        mGames.push_back(game);
    }

    virtual void Hear(Kind kind, const unsigned char *data, U32 size, const Way &way)
    {
        const NetworkAddress &from = way.mAddress;
        U32 length = mService.GetLength();
        if (kind != kFound || way.mThrough != 0 || size < 5 + length || ::Get(data, 4) != mNumber || data[4] != length
            || memcmp(data + 5, (const char *)mService, length) != 0)
            return;
        Game game = { NetworkGetText(from), std::string((const char *)data + 5 + length, size - 5 - length), Clock::now() };
        std::lock_guard<std::mutex> lock(mAccess);
        for (Game &each : mGames) {
            if (each.mAddress == game.mAddress) {
                each = game;
                return;
            }
        }
        // one on this computer answers for each of its addresses
        for (Game &each : mGames)
            if (each.mName == game.mName && each.mAddress == "127.0.0.1")
                return;
        mGames.push_back(game);
    }

    virtual void Pass()
    {
        Clock::time_point now = Clock::now();
        if (mIsInternet)
            FindServer();                           // again, if there was no network
        {
            std::lock_guard<std::mutex> lock(mAccess);
            for (size_t i = mGames.size(); i-- > 0;)
                if (now - mGames[i].mSeen > kForgetAfter)
                    mGames.erase(mGames.begin() + i);
        }
        if (now - mAsked < kSearchEvery)
            return;
        mAsked = now;
        if (mIsInternet) {
            Bytes wanted;
            Put(wanted, mNumber, 4);
            Put(wanted, mFrom, 2);
            SendServer(kList, wanted);
            return;
        }
        Bytes bytes = Begin(kSearch);
        Put(bytes, mNumber, 4);
        const char *service = mService;
        bytes.insert(bytes.end(), service, service + mService.GetLength());
        NetworkAddress here = { 0x7f000001, sPort }, all = { kEveryHost, sPort };
        Listener::Send(here, bytes);
        Listener::Send(all, bytes);
    }

    std::mutex mAccess;
    bool mIsInternet;
    UString mService;
    U32 mNumber;
    std::vector<Game> mGames;
    Clock::time_point mAsked;
    U32 mFrom = 0;                      // which of the meeting server's games are asked for next
};

// --- the plug-in

// what a connection of the engine's has: a client's, or its files'
struct Link {
    std::shared_ptr<Client> mClient;
    bool mIsForFiles;
};

static std::shared_ptr<Client> sFiles;              // whose files XferReceive asks for: it isn't told
static std::mutex sFilesAccess;
static std::unique_ptr<Searcher> sSearcher;
static std::mutex sSearcherAccess;
static Server *sHosted;                             // over the internet
static std::mutex sHostedAccess;

static Link &LinkOf(const NEConnection *connection) { return *(Link *)connection->GetData(); }
static Server &ServerOf(const NEServer *server) { return *(Server *)server->GetData(); }

static UString &Name()
{
    static UString sName("TCP/IP Protocol");                // the original's: the game asks for it
    return sName;
}

static const UString &GetPluginName() { return Name(); }
static U32 GetPluginType() { return kPluginNetwork; }
static bool IsPluginValid() { return true; }

static S32 Activate() { return keseOK; }
static S32 Deactivate() { return keseOK; }
static S32 Accept(const NEServer *, NEConnection *) { return kErrorNotSupported; }          // of streams, which the engine never asks for
static S32 AcceptForXfer(const NEServer *, NEConnection *) { return kErrorNoMoreFiles; }    // a client's files have no connection here
static void AllowNewConnections(const NEServer *server, bool allow) { ServerOf(server).AllowNew(allow); }

static S32 CloseConnection(NEConnection *connection)
{
    Link *link = (Link *)connection->GetData();
    if (link == NULL)
        return keseOK;
    if (link->mIsForFiles) {
        std::lock_guard<std::mutex> lock(sFilesAccess);
        link->mClient->OpenFiles(NULL);
        if (sFiles == link->mClient)
            sFiles.reset();
    }
    connection->SetData(NULL);
    delete link;
    return keseOK;
}

static S32 CloseServer(NEServer *server)
{
    {
        std::lock_guard<std::mutex> lock(sHostedAccess);
        sHosted = NULL;
    }
    delete (Server *)server->GetData();
    server->SetData(NULL);
    return keseOK;
}

static S32 Connect(const UString &address, const UString &, const UWideString &, U32 protocol, TSEvent *input,
                   NEConnection *connection, U32)
{
    NetworkAddress server;
    if (protocol != kProtocolDatagrams)
        return kErrorNotSupported;
    std::string code = (const char *)address;
    // in the letters and digits that the server uses, or many a computer's name would be one
    bool isCode = !sServerName.empty() && code.size() == kCodeLength
        && code.find_first_not_of("abcdefghijkmnpqrstuvwxyz23456789") == std::string::npos;
    if (isCode) {
        server.mHost = server.mPort = 0;            // it goes by the code
        FindServer();
    } else if (!NetworkFindAddress(code, sPort, server))
        return kErrorNotFound;
    std::shared_ptr<Client> client = std::make_shared<Client>(server, isCode ? code : "", input);
    if (!client->Start(0))
        return kErrorFailed;
    Link *link = new Link;
    link->mClient = client;
    link->mIsForFiles = false;
    connection->SetData(link);
    return keseOK;
}

static S32 ConnectForXfer(const NEConnection *connection, U32, TSEvent *input, NEConnection *xferConnection)
{
    Link *link = new Link;
    link->mClient = LinkOf(connection).mClient;
    link->mIsForFiles = true;
    link->mClient->OpenFiles(input);
    xferConnection->SetData(link);
    std::lock_guard<std::mutex> lock(sFilesAccess);
    sFiles = link->mClient;
    return keseOK;
}

static U32 EnumerateNetworkAdapters(std::vector<UWideString> &adapters)     // all of them are used
{
    adapters.clear();
    return 0;
}

static S32 GetClientAddress(const NEServer *server, U32 slot, UWideString &address)
{
    std::string text;
    bool isThere = ServerOf(server).GetAddress(slot, text);
    address = text.c_str();
    return isThere ? keseOK : kErrorNotFound;
}

static S32 GetConfiguration(NEProtocolConfiguration *&configuration)
{
    configuration = NULL;
    return kErrorNotSupported;
}

static S32 SetConfiguration(NEProtocolConfiguration *) { return kErrorNotSupported; }

static U32 GetDetectedGameCount()
{
    std::lock_guard<std::mutex> lock(sSearcherAccess);
    return sSearcher != NULL ? (U32)sSearcher->Get().size() : 0;
}

static S32 GetDetectedGame(U32 index, UString &address, UString &service, UWideString &name)
{
    std::lock_guard<std::mutex> lock(sSearcherAccess);
    std::vector<Searcher::Game> games;
    if (sSearcher != NULL)
        games = sSearcher->Get();
    if (index >= games.size())
        return kErrorOutOfRange;
    address = games[index].mAddress.c_str();
    service = sSearcher->GetService();
    // the game joins by the name
    bool isOnly = true;
    for (U32 i = 0; i < games.size(); i++)
        isOnly = isOnly && (i == index || games[i].mName != games[index].mName);
    name = (isOnly ? games[index].mName : games[index].mName + " (" + games[index].mAddress + ")").c_str();
    return keseOK;
}

static S32 SearchForGame(const UString &, const UString &service, bool start)
{
    std::lock_guard<std::mutex> lock(sSearcherAccess);
    if (!start)
        sSearcher.reset();
    else if ((sSearcher == NULL || sSearcher->IsInternet() != sIsInternet) && service.GetLength() > 0 && service.GetLength() < 0x100) {
        sSearcher.reset(new Searcher(service));
        if (!sSearcher->Start(0))
            sSearcher.reset();
    }
    return keseOK;
}

static UWideString &GetLocalAddress(U32)
{
    static UWideString sAddress;
    sAddress = NetworkGetOwnAddress().c_str();
    return sAddress;
}

static U32 GetProtocolType() { return 1; }                  // the original's
static S32 GetStatus(const UWideString &, U32) { return keseOK; }
static bool IsAlive(NEConnection *) { return true; }

// Two games of one name on a network can't be told apart in the list
static bool IsNameTaken(const UString &service, const UWideString &name)
{
    Searcher searcher(service);
    if (!searcher.Start(0))
        return false;
    std::this_thread::sleep_for(kNameSearch);
    for (const Searcher::Game &game : searcher.Get())
        if (game.mName == (const char *)name)
            return true;
    return false;
}

static S32 Publish(const UString &service, const UWideString &name, U32 protocol, TSEvent *input, TSEvent *, TSEvent *,
                   NEServer *server, bool isHidden, bool answersSearches, U32)
{
    if (protocol != kProtocolDatagrams)
        return kErrorNotSupported;
    sIsPortTaken = false;
    if (sIsInternet && !isHidden)
        FindServer();
    if (!isHidden && !sIsInternet && IsNameTaken(service, name))
        return kErrorNative;
    Server *made = new Server(service, name, !isHidden && answersSearches, input);
    // A game of one player has no port, so that it also starts while another copy has it (docs/BUGS.md, lle:10053460)
    // over the internet any port will do, as the server tells it
    sIsPortTaken = !isHidden && !made->Start(sPort) && !(sIsInternet && made->Start(0));
    if (sIsPortTaken) {
        delete made;
        return kErrorNative;
    }
    server->SetData(made);
    std::lock_guard<std::mutex> lock(sHostedAccess);
    sHosted = sIsInternet && !isHidden ? made : NULL;
    return keseOK;
}

static S32 Receive(NEConnection *connection, U32 size, unsigned char *data, U32 &received)
{
    return LinkOf(connection).mClient->Receive(size, data, received);
}

static S32 ReceiveFrom(NEServer *server, U32 size, unsigned char *data, U32 &received, U32 &slot)
{
    return ServerOf(server).Receive(size, data, received, slot);
}

static void ResetClientConnection(const NEServer *server, U32 slot) { ServerOf(server).Forget(slot); }
static void ResetXfer(NEServer *server) { ServerOf(server).ForgetFiles(); }

static S32 Send(NEConnection *connection, const unsigned char *data, U32 size)
{
    return LinkOf(connection).mClient->SendMessage(data, size) ? keseOK : kErrorNative;
}

static S32 SendSingle(const UString &, unsigned short, const unsigned char *, U32) { return kErrorNotSupported; }

static S32 SendTo(NEServer *server, U32 slot, const unsigned char *data, U32 size)
{
    return ServerOf(server).SendMessage(slot, data, size) ? keseOK : kErrorNative;
}

static S32 XferReceive(U32 size, unsigned char *data, U32 &received)
{
    std::shared_ptr<Client> client;
    {
        std::lock_guard<std::mutex> lock(sFilesAccess);
        client = sFiles;
    }
    received = client != NULL ? client->TakeFiles(size, data) : 0;
    return received != 0 ? keseOK : kErrorNoMoreFiles;
}

static S32 XferSendTo(NEServer *server, U32 slot, const unsigned char *data, U32 size)
{
    return ServerOf(server).SendFile(slot, data, size);
}

static FARPROC Find(const char *name)
{
    static const struct {
        const char *mName;
        FARPROC mFunction;
    } kFunctions[] = {
        { "PIMGetName", (FARPROC)GetPluginName }, { "PIMGetType", (FARPROC)GetPluginType },
        { "PIMIsValid", (FARPROC)IsPluginValid },
#define FUNCTION(name) { "NPIM" #name, (FARPROC)name }
        FUNCTION(Accept), FUNCTION(AcceptForXfer), FUNCTION(Activate), FUNCTION(AllowNewConnections),
        FUNCTION(CloseConnection), FUNCTION(CloseServer), FUNCTION(Connect), FUNCTION(ConnectForXfer),
        FUNCTION(Deactivate), FUNCTION(EnumerateNetworkAdapters), FUNCTION(GetClientAddress), FUNCTION(GetConfiguration),
        FUNCTION(GetDetectedGame), FUNCTION(GetDetectedGameCount), FUNCTION(GetLocalAddress), FUNCTION(GetProtocolType),
        FUNCTION(GetStatus), FUNCTION(IsAlive), FUNCTION(Publish), FUNCTION(Receive), FUNCTION(ReceiveFrom),
        FUNCTION(ResetClientConnection), FUNCTION(ResetXfer), FUNCTION(SearchForGame), FUNCTION(Send), FUNCTION(SendSingle),
        FUNCTION(SendTo), FUNCTION(SetConfiguration), FUNCTION(XferReceive), FUNCTION(XferSendTo)
#undef FUNCTION
    };
    for (const auto &function : kFunctions)
        if (strcmp(function.mName, name) == 0)
            return function.mFunction;
    return NULL;
}

bool NetworkIsPortTaken(unsigned &port)
{
    port = sPort;
    return sIsPortTaken;
}

void NetworkSetInternet(bool isInternet)
{
#ifndef __EMSCRIPTEN__
    sIsInternet = isInternet;
#endif
}

bool NetworkIsInternet() { return sIsInternet; }

std::string NetworkWaitForCode(unsigned int milliseconds)
{
    Clock::time_point until = Clock::now() + std::chrono::milliseconds(milliseconds);
    for (;;) {
        {
            std::lock_guard<std::mutex> lock(sHostedAccess);
            std::string code = sHosted != NULL ? sHosted->GetCode() : "";
            if (!code.empty() || sHosted == NULL || Clock::now() >= until)
                return code;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
}

void NetworkRegister(const std::string &server)
{
    if (const char *port = getenv("TD_PORT"))
        sPort = (U16)atoi(port);
    if (const char *loss = getenv("TD_LOSS"))
        sLoss = min((U32)atoi(loss), 50u);
    const char *other = getenv("TD_SERVER");
    sServerName = other != NULL ? other : server;
#ifdef __EMSCRIPTEN__
    sIsInternet = true;
    FindServer();                                   // a socket goes nowhere else
#endif
    if (const char *isDirect = getenv("TD_DIRECT"))
        sIsNeverDirect = strcmp(isDirect, "0") == 0;
    NESynchronousServer::SetMaxTickSize(NEPacket::kLargest);
    PlatformAddPlugin("TCP Protocol.dll", Find);
}
