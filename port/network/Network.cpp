// The engine's network plug-in (src/lle/NEProtocol.h) over datagrams (docs/NETWORK.md, "The port's transport"). The
// engine would do with messages that are lost or come twice, but takes its time: it waits for two rounds and more before it
// asks again, and everybody with it. Here they come once and in order, sent again as soon as one is missed. What else this
// adds is who a datagram is from, games that are found on the local network, and files in order and whole.
#include "Network.h"

#include "Sockets.h"

#include <atomic>
#include <chrono>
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
enum { kVersion = 2 };
enum Kind {
    kSearch,                    // u32 a number, the service
    kFound,                     // u32 the same, u8 the service's length, the service, the name
    kMessage,                   // u64 the client, u32 what it has, u32 what of those after it (Stream), u32 its number, the engine's message
    kPiece,                     // u64 the client, u32 its number, what is in it
    kHasPieces,                 // u64 the client, u32 how many it has: it wants the one with that number
    kHasMessages                // u64 the client, u32 and u32 as in a message
};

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
    virtual void Hear(Kind kind, const unsigned char *data, U32 size, const NetworkAddress &from) = 0;
    virtual void Pass() {}                          // time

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
            if (size >= 4 && data[0] == 'T' && data[1] == 'D' && data[2] == kVersion)
                Hear((Kind)data[3], data + 4, (U32)size - 4, from);
            Pass();
        }
    }

    std::unique_ptr<DatagramSocket> mSocket;
    std::thread mThread;
    std::atomic<bool> mIsStopping;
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
    Client(const NetworkAddress &server, TSEvent *input) : mServer(server), mInput(input), mID(NetworkGetRandom()), mPieces(NULL), mPieceCount(0) {}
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
    virtual void Hear(Kind kind, const unsigned char *data, U32 size, const NetworkAddress &)
    {
        // The number is as good as an address, which can change on the way
        if (size < 8 || Get(data, 8) != mID)
            return;
        std::lock_guard<std::mutex> lock(mAccess);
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
    virtual void Pass()
    {
        std::lock_guard<std::mutex> lock(mAccess);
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
        Send(mServer, bytes);
    }

    void TellPieces()
    {
        Bytes bytes = Begin(kHasPieces, mID);
        Put(bytes, mPieceCount, 4);
        Send(mServer, bytes);
        mTold = Clock::now();
    }

    std::mutex mAccess;
    NetworkAddress mServer;
    TSEvent *mInput;
    uint64_t mID;
    Stream mStream;
    Waiting mWaiting;
    TSEvent *mPieces;                   // NULL: no files
    U32 mPieceCount;
    std::deque<unsigned char> mFiles;
    Clock::time_point mTold;
};

// --- a server

class Server : public Listener {
public:
    Server(const UString &service, const UWideString &name, bool isFound, TSEvent *input)
        : mService(service), mName(name), mIsFound(isFound), mInput(input), mAllowsNew(true)
    {
    }

    ~Server()
    {
        Clock::time_point until = Clock::now() + kLinger;
        while (Clock::now() < until && !HasAllArrived())
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        Stop();
    }

    void AllowNew(bool allow) { mAllowsNew = allow; }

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
        address = NetworkGetText(mClients[slot].mAddress);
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
        NetworkAddress mAddress;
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
        Send(client.mAddress, bytes);
    }

    void SendPiece(Each &client, U32 index)
    {
        Bytes bytes = Begin(kPiece, client.mID);
        Put(bytes, client.mFirstPiece + index, 4);
        bytes.insert(bytes.end(), client.mPieces[index].begin(), client.mPieces[index].end());
        Send(client.mAddress, bytes);
        client.mSent = Clock::now();
    }

    virtual void Hear(Kind kind, const unsigned char *data, U32 size, const NetworkAddress &from)
    {
        if (kind == kSearch) {
            Answer(data, size, from);
            return;
        }
        if (size < 8)
            return;
        uint64_t id = Get(data, 8);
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
        client.mAddress = from;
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
};

// --- games on the local network

class Searcher : public Listener {
public:
    struct Game {
        std::string mAddress, mName;
        Clock::time_point mSeen;
    };

    explicit Searcher(const UString &service) : mService(service), mNumber((U32)NetworkGetRandom()) {}
    ~Searcher() { Stop(); }

    std::vector<Game> Get()
    {
        std::lock_guard<std::mutex> lock(mAccess);
        return mGames;
    }

    const UString &GetService() const { return mService; }

private:
    virtual void Hear(Kind kind, const unsigned char *data, U32 size, const NetworkAddress &from)
    {
        U32 length = mService.GetLength();
        if (kind != kFound || size < 5 + length || ::Get(data, 4) != mNumber || data[4] != length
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
        {
            std::lock_guard<std::mutex> lock(mAccess);
            for (size_t i = mGames.size(); i-- > 0;)
                if (now - mGames[i].mSeen > kForgetAfter)
                    mGames.erase(mGames.begin() + i);
        }
        if (now - mAsked < kSearchEvery)
            return;
        mAsked = now;
        Bytes bytes = Begin(kSearch);
        Put(bytes, mNumber, 4);
        const char *service = mService;
        bytes.insert(bytes.end(), service, service + mService.GetLength());
        NetworkAddress here = { 0x7f000001, sPort }, all = { kEveryHost, sPort };
        Send(here, bytes);
        Send(all, bytes);
    }

    std::mutex mAccess;
    UString mService;
    U32 mNumber;
    std::vector<Game> mGames;
    Clock::time_point mAsked;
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
    if (!NetworkFindAddress((const char *)address, sPort, server))
        return kErrorNotFound;
    std::shared_ptr<Client> client = std::make_shared<Client>(server, input);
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
    name = games[index].mName.c_str();
    return keseOK;
}

static S32 SearchForGame(const UString &, const UString &service, bool start)
{
    std::lock_guard<std::mutex> lock(sSearcherAccess);
    if (!start)
        sSearcher.reset();
    else if (sSearcher == NULL && service.GetLength() > 0 && service.GetLength() < 0x100) {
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
    if (!isHidden && IsNameTaken(service, name))
        return kErrorNative;
    Server *made = new Server(service, name, !isHidden && answersSearches, input);
    // A game of one player has no port, so that it also starts while another copy has it (docs/BUGS.md, lle:10053460)
    sIsPortTaken = !isHidden && !made->Start(sPort);
    if (sIsPortTaken) {
        delete made;
        return kErrorNative;
    }
    server->SetData(made);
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

void NetworkRegister()
{
    if (const char *port = getenv("TD_PORT"))
        sPort = (U16)atoi(port);
    if (const char *loss = getenv("TD_LOSS"))
        sLoss = min((U32)atoi(loss), 50u);
    NESynchronousServer::SetMaxTickSize(NEPacket::kLargest);
    PlatformAddPlugin("TCP Protocol.dll", Find);
}
