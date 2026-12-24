// The network plug-in, "TCP Protocol.cpp" in the original: NEProtocol's
// functions (src/lle/NEProtocol.h) done with Winsock. docs/NETWORK.md, "On the
// wire", says what it sends. Where a name isn't in one of the checks' texts it
// is ours.
#include <winsock2.h>

#include "IpHelper.h"

#include "../common/StaticAssert.h"
#include "../lle/ErrorSystem.h"
#include "../lle/NEProtocol.h"
#include "../lle/NEProtocolConfiguration.h"
#include "../lle/TMTimer.h"
#include "../lle/TSScheduler.h"
#include "../lle/UMath.h"
#include "../lle/URandom.h"
#include "../lle/UString.h"
#include "../lle/UWideString.h"

#include <float.h>
#include <string.h>

#include <vector>

#define EXPORT extern "C" __declspec(dllexport)
#define SOURCE "C:\\SSSI Development\\Low-Level Engine\\Network Engine\\TCP Protocol\\TCP Protocol.cpp"

#define GAME_PORT 0x8236                // 33334: the game's, TCP and UDP
#define XFER_PORT 0x8237                // 33335: the files', TCP
#define ADAPTERS_SIZE 0x1900            // enough for ten
#define KEY_SIZE 261
#define SEARCH_TIME 1000                // milliseconds

// The first byte of a decrypted datagram is a message's reserved one, which
// is 0 but for these two.
enum {
    kDatagramSearch = 0x15,
    kDatagramFound = 0x16
};

// "Is there a game of this service?", to everyone on the network, and the
// answer. The first byte of each, as of every datagram, chooses the key.
struct SearchDatagram {
    unsigned char mKey;
    unsigned char mType;
    char mService[65];
};

struct FoundDatagram {
    unsigned char mKey;
    unsigned char mType;
    char mService[65];
    char mName[69];
};

ASSERT_SIZE(SearchDatagram, 0x43);
ASSERT_SIZE(FoundDatagram, 0x88);

// NEConnection's data
struct Connection {
    SOCKET mSocket;
    sockaddr_in mAddress;               // where datagrams go
    U32 mProtocol;
};

ASSERT_SIZE(Connection, 0x18);

// NEServer's data
struct Server {
    Server() {}
    ~Server()
    {
        for (U32 i = 0; i < mClients.size(); i++)
            delete mClients[i];
        for (U32 j = 0; j < mXferConnections.size(); j++)
            delete mXferConnections[j];
    }

    SOCKET mStreamSocket;
    SOCKET mDatagramSocket;
    std::vector<sockaddr_in *> mClients;        // by their slots
    std::vector<Connection *> mXferConnections;
    U32 mProtocol;                      // a set of bits
    UString mService;
    UWideString mName;
    U32 mPort;                          // in the network's order
    bool mAllowsNewConnections;
    bool mIsHidden;
    bool mAnswersSearches;
};

ASSERT_SIZE(Server, 0x58);

struct DetectedGame {
    DetectedGame() : mAddress((U32)64), mService((U32)64), mName((U32)64)
    {
        memset(&mStreamAddress, 0, sizeof(mStreamAddress));
        memset(&mDatagramAddress, 0, sizeof(mDatagramAddress));
    }

    sockaddr_in mStreamAddress;         // never filled in
    sockaddr_in mDatagramAddress;
    UString mAddress;
    UString mService;
    UWideString mName;
};

ASSERT_SIZE(DetectedGame, 0x54);

// RC4's
struct CipherState {
    unsigned char mBytes[256];
    unsigned char mX;
    unsigned char mY;
};

ASSERT_SIZE(CipherState, 0x102);

EXPORT S32 NPIMActivate();
EXPORT S32 NPIMDeactivate();
EXPORT S32 NPIMGetDetectedGame(U32 index, UString &address, UString &service, UWideString &name);
EXPORT U32 NPIMGetDetectedGameCount();
EXPORT S32 NPIMGetStatus(const UWideString &address, U32 timeout);

static U32 sProtocolType = 1;
static U32 sType = kPluginNetwork;

static TSEvent *gSearcherThreadExitEvent;
static TSCriticalSection *sDetectedGamesLock;
static std::vector<DetectedGame> sGamesBeingFound;
static SOCKET sXferListenSocket;
static std::vector<DetectedGame> sDetectedGames;
static TSCriticalSection *sCipherLock;
static TSCriticalSection *sSocketLock;
static URandom *sRandom;
static TSThread *gSearcherThread;
static UString sName("TCP/IP Protocol");
static TSCriticalSection *sXferLock;
static SOCKET sXferSocket;              // a client's
static NEProtocolConfiguration sConfiguration(0, 1);
static TSEvent *gSearcherThreadFinishedEvent;
static CipherState *sCipher;
static unsigned char *sKey;
static U32 sAdapter;
static U32 sAddressIndex;               // the adapter's, among the host's
static bool sIsActive;
static bool sIsSearching;

static void Crypt(unsigned char *data, S32 size, U32 key);
static S32 FindGames(const UString &service, hostent *host);

BOOL WINAPI DllMain(HINSTANCE, DWORD, void *)
{
    return TRUE;
}

static inline unsigned char MakeKey()
{
    return (unsigned char)(sRandom->Generate() * 254.0f + 1.0f);
}

EXPORT void NPIMAllowNewConnections(const NEServer *server, bool allow)
{
    ((Server *)server->GetData())->mAllowsNewConnections = allow;
}

EXPORT S32 NPIMAccept(const NEServer *server, NEConnection *connection)
{
    S32 result;
    Server *data = (Server *)server->GetData();
    if ((data->mProtocol & kProtocolStream) == kProtocolStream) {
        SOCKET accepted = accept(data->mStreamSocket, NULL, NULL);
        if (accepted != INVALID_SOCKET) {
            Connection *made = new Connection;
            made->mSocket = accepted;
            made->mProtocol = kProtocolStream;
            connection->SetData(made);
            result = keseOK;
        } else {
            U32 error = WSAGetLastError();
            ESRecordNativeError(error);
            result = error == WSAEWOULDBLOCK ? kErrorNoMoreFiles : kErrorNative;
        }
    } else
        result = kErrorFailed;
    return result;
}

EXPORT S32 NPIMAcceptForXfer(const NEServer *server, NEConnection *connection)
{
    S32 result;
    sockaddr_in address;
    int size = sizeof(address);
    sXferLock->Enter();
    SOCKET accepted = accept(sXferListenSocket, (sockaddr *)&address, &size);
    if (accepted != INVALID_SOCKET) {
        Server *data = (Server *)server->GetData();
        U32 i;
        for (i = 0; i < data->mClients.size(); i++) {
            sockaddr_in *client = data->mClients[i];
            if (address.sin_family == client->sin_family && client->sin_port != 0 &&
                address.sin_addr.s_addr == client->sin_addr.s_addr)
                break;
        }
        if (i == data->mClients.size()) {
            closesocket(accepted);
            result = kErrorNotSupported;
        } else {
            Connection *made = new Connection;
            made->mSocket = accepted;
            made->mProtocol = kProtocolStream;
            connection->SetData(made);
            data->mXferConnections[i] = made;
            result = keseOK;
        }
    } else {
        U32 error = WSAGetLastError();
        ESRecordNativeError(error);
        result = error == WSAEWOULDBLOCK ? kErrorNoMoreFiles : kErrorNative;
    }
    sXferLock->Leave();
    return result;
}

EXPORT S32 NPIMActivate()
{
    S32 theResult;
    WSADATA data;
    if (WSAStartup(MAKEWORD(2, 0), &data) == 0) {
        if (LOBYTE(data.wVersion) == 2 && HIBYTE(data.wVersion) == 0) {
            SOCKET test = socket(AF_INET, SOCK_STREAM, 0);
            if (test != INVALID_SOCKET) {
                closesocket(test);
                sIsActive = true;
                theResult = TSScheduler::CreateCriticalSection(sDetectedGamesLock);
                ES_VERIFY_AT(SOURCE, 398, theResult == keseOK);
                theResult = TSScheduler::CreateCriticalSection(sSocketLock);
                ES_VERIFY_AT(SOURCE, 400, theResult == keseOK);
                theResult = TSScheduler::CreateCriticalSection(sCipherLock);
                ES_VERIFY_AT(SOURCE, 402, theResult == keseOK);
                theResult = TSScheduler::CreateCriticalSection(sXferLock);
                ES_VERIFY_AT(SOURCE, 404, theResult == keseOK);
                sCipher = new CipherState;
                sRandom = new URandom(TMGetTime());
                theResult = NPIMGetStatus(UWideString("WinSock 2.0"), 0);
            } else
                theResult = kErrorFailed;
        } else
            theResult = kErrorFailed;
    } else {
        ESRecordNativeError(WSAGetLastError());
        theResult = kErrorNative;
    }
    return theResult;
}

EXPORT S32 NPIMCloseConnection(NEConnection *connection)
{
    S32 result;
    Connection *data = (Connection *)connection->GetData();
    if (data != NULL && closesocket(data->mSocket) == 0) {
        delete data;
        connection->SetData(NULL);
        result = keseOK;
    } else {
        ESRecordNativeError(WSAGetLastError());
        ESGetNativeError();
        result = kErrorNative;
    }
    if (closesocket(sXferListenSocket) != 0) {
        ESRecordNativeError(WSAGetLastError());
        ESGetNativeError();
        result = kErrorNative;
    }
    return result;
}

EXPORT S32 NPIMCloseServer(NEServer *server)
{
    S32 result = keseOK;
    Server *data = (Server *)server->GetData();
    if ((data->mProtocol & kProtocolStream) == kProtocolStream && closesocket(data->mStreamSocket) != 0) {
        ESRecordNativeError(WSAGetLastError());
        ESGetNativeError();
        result = kErrorNative;
    }
    if ((data->mProtocol & kProtocolDatagrams) == kProtocolDatagrams && closesocket(data->mDatagramSocket) != 0) {
        ESRecordNativeError(WSAGetLastError());
        ESGetNativeError();
        result = kErrorNative;
    }
    if (closesocket(sXferListenSocket) != 0) {
        ESRecordNativeError(WSAGetLastError());
        ESGetNativeError();
        result = kErrorNative;
    }
    if (result == keseOK) {
        delete data;
        server->SetData(NULL);
    }
    return result;
}

// Which of the host's addresses is the adapter's, 1 the first; 0 when it isn't
// found. The list isn't freed when the search has moved on in it.
static U32 FindAddressIndex(U32 adapter)
{
    U32 result;
    U32 i = 0;
    U32 number;
    U32 size;
    U32 wanted;
    IP_ADAPTER_INFO *info;
    sockaddr_in address;
    char name[1024];
    hostent *host;
    char *text;
    if (adapter == 0)
        return 0;

    info = (IP_ADAPTER_INFO *)new char[ADAPTERS_SIZE];
    size = ADAPTERS_SIZE;
    if (GetAdaptersInfo(info, &size) == 0) {
        for (number = 1; info != NULL && number < adapter; number++)
            info = info->Next;
        if (info != NULL) {
            text = info->IpAddressList.IpAddress;
            if (text != NULL) {
                wanted = inet_addr(text);
                if (wanted != 0) {
                    if (gethostname(name, sizeof(name)) != SOCKET_ERROR) {
                        host = gethostbyname(name);
                        if (host != NULL) {
                            for (; host->h_addr_list[i] != NULL; i++) {
                                address.sin_addr.s_addr = 0;
                                memcpy(&address.sin_addr, host->h_addr_list[i], sizeof(address.sin_addr));
                                if (address.sin_addr.s_addr == wanted)
                                    break;
                            }
                            result = host->h_addr_list[i] != NULL ? i : 0;
                        } else
                            result = 0;
                    } else
                        result = 0;
                } else
                    result = 0;
            } else
                result = 0;
        } else
            result = 0;
    } else
        result = 0;
    delete[] (char *)info;
    return result;
}

// A socket for talking to a game, and the game's address: a detected game's,
// or else what the name stands for.
static S32 FindGame(const UString &address, const UString &service, const UWideString &name, U32 protocol,
                    SOCKET &made, sockaddr_in &where)
{
    S32 result;
    sDetectedGamesLock->Enter();
    result = kErrorNative;
    SOCKET handle = socket(AF_INET, protocol == kProtocolStream ? SOCK_STREAM : SOCK_DGRAM, 0);
    if (handle != INVALID_SOCKET) {
        if (sDetectedGames.size() > 0) {
            S32 found = -1;
            for (U32 i = 0; i < sDetectedGames.size(); i++) {
                if (address == sDetectedGames[i].mAddress && service == sDetectedGames[i].mService &&
                    name == sDetectedGames[i].mName) {
                    found = i;
                    break;
                }
            }
            if (found != -1) {
                if (protocol == kProtocolStream)
                    memcpy(&where, &sDetectedGames[found].mStreamAddress, sizeof(where));
                else
                    memcpy(&where, &sDetectedGames[found].mDatagramAddress, sizeof(where));
                where.sin_port = htons(GAME_PORT);
                made = handle;
                result = keseOK;
            } else {
                result = kErrorNotFound;
                closesocket(handle);
            }
        } else {
            hostent *host = gethostbyname(address);
            if (host == NULL) {
                U32 number = inet_addr(address);
                if (number != INADDR_NONE)
                    host = gethostbyaddr((char *)&number, sizeof(number), AF_INET);
            }
            if (host != NULL) {
                made = handle;
                memset(&where, 0, sizeof(where));
                where.sin_family = AF_INET;
                where.sin_port = htons(GAME_PORT);
                memcpy(&where.sin_addr, host->h_addr_list[0], sizeof(where.sin_addr));
                result = keseOK;
            } else
                result = kErrorFailed;
        }
    } else {
        ESRecordNativeError(WSAGetLastError());
        ESGetNativeError();
    }
    sDetectedGamesLock->Leave();
    return result;
}

EXPORT S32 NPIMConnect(const UString &address, const UString &service, const UWideString &name, U32 protocol,
                       TSEvent *inputAvailable, NEConnection *connection, U32 adapter)
{
    S32 result;
    if (protocol != 0) {
        SOCKET made;
        sockaddr_in where;
        sAdapter = adapter;
        sAddressIndex = FindAddressIndex(adapter);
        result = FindGame(address, service, name, protocol, made, where);
        if (result == keseOK) {
            if (protocol == kProtocolStream && connect(made, (sockaddr *)&where, sizeof(where)) != 0) {
                ESRecordNativeError(WSAGetLastError());
                ESGetNativeError();
                result = kErrorNative;
                closesocket(made);
            } else {
                sockaddr_in own;
                memset(&own, 0, sizeof(own));
                own.sin_port = 0;
                own.sin_family = AF_INET;
                sSocketLock->Enter();
                if (bind(made, (sockaddr *)&own, sizeof(own)) == 0) {
                    WSAEventSelect(made, *inputAvailable, FD_READ);
                    Connection *data = new Connection;
                    data->mProtocol = protocol;
                    data->mSocket = made;
                    memcpy(&data->mAddress, &where, sizeof(where));
                    connection->SetData(data);
                    result = keseOK;
                }
                sSocketLock->Leave();
            }
        }
    } else
        result = kErrorFailed;
    return result;
}

EXPORT S32 NPIMConnectForXfer(const NEConnection *connection, U32 protocol, TSEvent *inputAvailable,
                              NEConnection *xferConnection)
{
    S32 result;
    Connection *data = (Connection *)connection->GetData();
    if (protocol == kProtocolStream && data != NULL) {
        sockaddr_in where;
        sXferSocket = socket(AF_INET, SOCK_STREAM, 0);
        if (sXferSocket != INVALID_SOCKET) {
            where.sin_family = AF_INET;
            where.sin_port = htons(XFER_PORT);
            where.sin_addr = data->mAddress.sin_addr;
            if (connect(sXferSocket, (sockaddr *)&where, sizeof(where)) != SOCKET_ERROR) {
                Connection *made = new Connection;
                made->mProtocol = kProtocolStream;
                made->mSocket = sXferSocket;
                memcpy(&made->mAddress, &where, sizeof(where));
                xferConnection->SetData(made);
                WSAEventSelect(sXferSocket, *inputAvailable, FD_READ);
                return keseOK;
            }
        }
        ESRecordNativeError(WSAGetLastError());
        ESGetNativeError();
        result = kErrorNative;
    } else
        result = kErrorNotSupported;
    return result;
}

EXPORT S32 NPIMDeactivate()
{
    if (WSACleanup() == 0) {
        TSScheduler::DestroyCriticalSection(sDetectedGamesLock);
        TSScheduler::DestroyCriticalSection(sSocketLock);
        TSScheduler::DestroyCriticalSection(sCipherLock);
        TSScheduler::DestroyCriticalSection(sXferLock);
        delete sCipher;
        sCipher = NULL;
        delete sKey;
        sKey = NULL;
        delete sRandom;
        sIsActive = false;
        return keseOK;
    }
    ESRecordNativeError(WSAGetLastError());
    return kErrorNative;
}

EXPORT S32 NPIMGetClientAddress(const NEServer *server, U32 slot, UWideString &address)
{
    S32 result = keseOK;
    Server *data = (Server *)server->GetData();
    if (slot < data->mClients.size())
        address = inet_ntoa(data->mClients[slot]->sin_addr);
    else {
        result = kErrorNotFound;
        address = "";
    }
    return result;
}

EXPORT S32 NPIMGetConfiguration(NEProtocolConfiguration *&configuration)
{
    configuration = new NEProtocolConfiguration(sConfiguration);
    return configuration != NULL ? keseOK : kErrorNoMemory;
}

EXPORT S32 NPIMGetDetectedGame(U32 index, UString &address, UString &service, UWideString &name)
{
    S32 result;
    sDetectedGamesLock->Enter();
    if (index < sDetectedGames.size()) {
        address = sDetectedGames[index].mAddress;
        service = sDetectedGames[index].mService;
        name = sDetectedGames[index].mName;
        result = keseOK;
    } else
        result = kErrorOutOfRange;
    sDetectedGamesLock->Leave();
    return result;
}

EXPORT U32 NPIMGetDetectedGameCount()
{
    sDetectedGamesLock->Enter();
    U32 count = sDetectedGames.size();
    sDetectedGamesLock->Leave();
    return count;
}

EXPORT U32 NPIMEnumerateNetworkAdapters(std::vector<UWideString> &adapters)
{
    U32 count = 0;
    U32 size;
    IP_ADAPTER_INFO *info = (IP_ADAPTER_INFO *)new char[ADAPTERS_SIZE];
    size = ADAPTERS_SIZE;
    U32 error = GetAdaptersInfo(info, &size);
    adapters.clear();
    if (error == 0) {
        while (info != NULL && count < 10) {
            count++;
            adapters.push_back(UWideString(info->Description));
            info = info->Next;
        }
    }
    delete[] (char *)info;
    return count;
}

EXPORT UWideString &NPIMGetLocalAddress(U32 adapter)
{
    static UWideString sAddress;
    int size = sizeof(sockaddr_in);
    sAdapter = adapter;
    sAddressIndex = FindAddressIndex(adapter);
    sockaddr_in own;
    own.sin_addr.s_addr = 0;
    char name[1024];
    if (gethostname(name, sizeof(name)) != SOCKET_ERROR) {
        hostent *host = gethostbyname(name);
        if (host != NULL)
            memcpy(&own.sin_addr, host->h_addr_list[sAddressIndex], sizeof(own.sin_addr));
    }
    if (own.sin_addr.s_addr == 0) {
        // no host is asked: connecting a datagram socket only finds the way out
        SOCKET handle = socket(AF_INET, SOCK_DGRAM, 0);
        if (handle != INVALID_SOCKET) {
            sockaddr_in where;
            where.sin_family = AF_INET;
            where.sin_port = htons(7);
            where.sin_addr.s_addr = inet_addr("128.127.126.125");
            if (connect(handle, (sockaddr *)&where, sizeof(where)) != SOCKET_ERROR)
                getsockname(handle, (sockaddr *)&own, &size);
            closesocket(handle);
        }
    }
    sAddress = inet_ntoa(own.sin_addr);
    return sAddress;
}

EXPORT U32 NPIMGetProtocolType()
{
    return sProtocolType;
}

// Not what its name says: it makes the key, the same one every time. The copy
// is always equal to the address, so it can't fail.
EXPORT S32 NPIMGetStatus(const UWideString &address, U32 timeout)
{
    S32 result = keseOK;
    UWideString copy;
    copy = address;
    if (copy == address) {
        U32 seed = timeout != 0 ? timeout >> 16 : htons(GAME_PORT);
        seed = (U32)-1;
        if (sKey == NULL)
            sKey = (unsigned char *)new char[KEY_SIZE];
        URandom *random = new URandom(seed);
        for (U32 i = 0; i < KEY_SIZE; i++)
            sKey[i] = (unsigned char)(random->Generate() * 255.0f);
        delete random;
    } else
        result = kErrorNoMoreFiles;
    return result;
}

EXPORT bool NPIMIsAlive(NEConnection *connection)
{
    Connection *data = (Connection *)connection->GetData();
    if (data->mProtocol == kProtocolStream) {
        char byte;
        S32 received = recv(data->mSocket, &byte, 1, MSG_PEEK);
        if (received != 1) {
            if (received == 0)
                return false;
            return WSAGetLastError() == WSAEWOULDBLOCK ? true : false;
        }
    }
    return true;
}

// A socket that doesn't block, bound to the port, which 0 leaves to the system.
// Whatever Winsock had open before is closed.
static S32 MakeServerSocket(U32 protocol, SOCKET &made, U32 &port)
{
    S32 result;
    U32 isNonblocking = 1;
    int size = sizeof(sockaddr_in);
    NPIMDeactivate();
    NPIMActivate();
    SOCKET handle = socket(AF_INET, protocol == kProtocolStream ? SOCK_STREAM : SOCK_DGRAM, 0);
    if (handle != INVALID_SOCKET) {
        if (ioctlsocket(handle, FIONBIO, &isNonblocking) == 0) {
            sockaddr_in address;
            memset(&address, 0, sizeof(address));
            address.sin_family = AF_INET;
            address.sin_port = (unsigned short)port;
            if (bind(handle, (sockaddr *)&address, sizeof(address)) == 0) {
                if (getsockname(handle, (sockaddr *)&address, &size) == 0) {
                    port = address.sin_port;
                    if (protocol != kProtocolStream || listen(handle, SOMAXCONN) == 0) {
                        made = handle;
                        result = keseOK;
                    } else {
                        ESRecordNativeError(WSAGetLastError());
                        result = kErrorNative;
                        closesocket(handle);
                    }
                } else {
                    ESRecordNativeError(WSAGetLastError());
                    result = kErrorNative;
                    closesocket(handle);
                }
            } else {
                ESRecordNativeError(WSAGetLastError());
                ESGetNativeError();
                result = kErrorNative;
                closesocket(handle);
            }
        } else {
            ESRecordNativeError(WSAGetLastError());
            result = kErrorNative;
            closesocket(handle);
        }
    } else {
        ESRecordNativeError(WSAGetLastError());
        result = kErrorNative;
    }
    if (result == keseOK)
        made = handle;
    else
        made = INVALID_SOCKET;
    return result;
}

EXPORT S32 NPIMPublish(const UString &service, const UWideString &name, U32 protocol, TSEvent *inputAvailable,
                       TSEvent *xferInputAvailable, TSEvent *xferAccept, NEServer *server, bool isHidden,
                       bool answersSearches, U32 adapter)
{
    S32 result;
    UString foundAddress;
    UString foundService;
    UWideString foundName;
    SOCKET made;
    U32 port = htons(GAME_PORT);
    U32 isNonblocking = 1;
    bool isTaken = false;
    if (!isHidden && FindGames(service, NULL) == keseOK) {
        U32 count = NPIMGetDetectedGameCount();
        for (U32 i = 0; i < count; i++) {
            NPIMGetDetectedGame(i, foundAddress, foundService, foundName);
            if (foundName == name) {
                isTaken = true;
                break;
            }
        }
    }
    if (!isTaken) {
        sAdapter = adapter;
        sAddressIndex = FindAddressIndex(adapter);
        Server *data = new Server;
        data->mStreamSocket = INVALID_SOCKET;
        data->mDatagramSocket = INVALID_SOCKET;
        data->mProtocol = protocol;
        data->mIsHidden = isHidden;
        data->mAnswersSearches = answersSearches;
        result = keseOK;
        if ((protocol & kProtocolStream) == kProtocolStream) {
            result = MakeServerSocket(kProtocolStream, made, port);
            if (result == keseOK) {
                data->mPort = port;
                data->mStreamSocket = made;
                data->mAllowsNewConnections = false;
                WSAEventSelect(made, *inputAvailable, FD_READ);
            }
        }
        if (result == keseOK && (protocol & kProtocolDatagrams) == kProtocolDatagrams) {
            result = MakeServerSocket(kProtocolDatagrams, made, port);
            if (result == keseOK) {
                data->mPort = port;
                data->mDatagramSocket = made;
                data->mAllowsNewConnections = true;
                WSAEventSelect(made, *inputAvailable, FD_READ);
            }
        }
        if (result == keseOK) {
            data->mService = service;
            data->mName = name;
            server->SetData(data);

            bool isListening = false;
            sXferListenSocket = socket(AF_INET, SOCK_STREAM, 0);
            if (sXferListenSocket != INVALID_SOCKET && ioctlsocket(sXferListenSocket, FIONBIO, &isNonblocking) == 0) {
                sockaddr_in address;
                memset(&address, 0, sizeof(address));
                address.sin_family = AF_INET;
                address.sin_port = htons(XFER_PORT);
                if (bind(sXferListenSocket, (sockaddr *)&address, sizeof(address)) == 0 &&
                    listen(sXferListenSocket, SOMAXCONN) == 0) {
                    WSAEventSelect(sXferListenSocket, *xferInputAvailable, FD_READ);
                    // replaces the one before: a socket has one event
                    WSAEventSelect(sXferListenSocket, *xferAccept, FD_ACCEPT);
                    isListening = true;
                    result = keseOK;
                }
            }
            if (!isListening) {
                ESRecordNativeError(WSAGetLastError());
                result = kErrorNative;
                closesocket(sXferListenSocket);
            }
        } else {
            if (data->mStreamSocket != INVALID_SOCKET)
                closesocket(data->mStreamSocket);
            if (data->mDatagramSocket != INVALID_SOCKET)
                closesocket(data->mDatagramSocket);
            delete data;
        }
    } else {
        ESGetNativeError();
        ESRecordNativeError(ESGetNativeError());
        result = kErrorNative;
    }
    return result;
}

EXPORT S32 NPIMReceive(NEConnection *connection, U32 size, unsigned char *data, U32 &received)
{
    S32 result = keseOK;
    bool isMore = true;
    S32 count;
    Connection *from = (Connection *)connection->GetData();
    if (from != NULL) {
        if (from->mProtocol == kProtocolStream) {
            count = recv(from->mSocket, (char *)data, size, 0);
            if (count != 0 && count != SOCKET_ERROR) {
                received = count;
                result = keseOK;
            } else if (count == 0)
                result = kErrorFailed;
            else {
                U32 error = WSAGetLastError();
                if (error == WSAEWOULDBLOCK) {
                    received = 0;
                    result = kErrorNoMoreFiles;
                } else {
                    ESRecordNativeError(error);
                    result = kErrorNative;
                }
            }
        } else {
            // until there's one from the server, or none
            while (isMore) {
                sockaddr_in address;
                int addressSize = sizeof(address);
                count = recvfrom(from->mSocket, (char *)data, size, 0, (sockaddr *)&address, &addressSize);
                if (count != 0 && count != SOCKET_ERROR) {
                    Crypt(data + 1, count - 1, data[0]);
                    if ((count == sizeof(FoundDatagram) && data[1] == kDatagramFound) ||
                        (count == sizeof(SearchDatagram) && data[1] == kDatagramSearch)) {
                        received = 0;
                        result = kErrorNoMoreFiles;
                    } else if (address.sin_family == from->mAddress.sin_family &&
                               address.sin_port == from->mAddress.sin_port &&
                               address.sin_addr.s_addr == from->mAddress.sin_addr.s_addr) {
                        received = count;
                        result = keseOK;
                        isMore = false;
                    }
                } else if (count == 0) {
                    result = kErrorFailed;
                    isMore = false;
                } else {
                    U32 error = WSAGetLastError();
                    if (error == WSAEWOULDBLOCK) {
                        received = 0;
                        result = kErrorNoMoreFiles;
                    } else {
                        ESRecordNativeError(error);
                        result = kErrorNative;
                    }
                    isMore = false;
                }
            }
        }
    } else
        result = kErrorFailed;
    return result;
}

static void Swap(unsigned char &first, unsigned char &second)
{
    unsigned char value = first;
    first = second;
    second = value;
}

static void SetKey(U32 offset, U32 size)
{
    if (sKey != NULL) {
        unsigned char *bytes = sCipher->mBytes;
        unsigned char *key = sKey + offset;
        short i;
        for (i = 0; i < 256; i++)
            bytes[i] = (unsigned char)i;
        sCipher->mX = 0;
        sCipher->mY = 0;
        unsigned char at = 0;
        unsigned char sum = 0;
        for (i = 0; i < 256; i++) {
            sum = (unsigned char)((key[at] + bytes[i] + sum) % 256);
            Swap(bytes[i], bytes[sum]);
            at = (unsigned char)((at + 1) % size);
        }
    }
}

// RC4, with 7 bytes of the key from key - 1 on. Encrypts and decrypts.
static void Crypt(unsigned char *data, S32 size, U32 key)
{
    sCipherLock->Enter();
    if (sKey != NULL && key != 0) {
        SetKey(key - 1, 7);
        unsigned char x = sCipher->mX;
        unsigned char y = sCipher->mY;
        unsigned char *bytes = sCipher->mBytes;
        for (short i = 0; i < size; i++) {
            x = (unsigned char)((x + 1) % 256);
            y = (unsigned char)((bytes[x] + y) % 256);
            Swap(bytes[x], bytes[y]);
            data[i] ^= bytes[(unsigned char)((bytes[x] + bytes[y]) % 256)];
        }
        sCipher->mX = x;
        sCipher->mY = y;
        sCipherLock->Leave();
    }
}

EXPORT S32 NPIMReceiveFrom(NEServer *server, U32 size, unsigned char *data, U32 &received, U32 &slot)
{
    S32 result = keseOK;
    Server *to = (Server *)server->GetData();
    if ((to->mProtocol & kProtocolDatagrams) == kProtocolDatagrams) {
        sockaddr_in address;
        int addressSize = sizeof(address);
        S32 count = recvfrom(to->mDatagramSocket, (char *)data, size, 0, (sockaddr *)&address, &addressSize);
        if (count != 0 && count != SOCKET_ERROR) {
            unsigned char *message = data + 1;
            unsigned char key = data[0];
            Crypt(message, count - 1, key);
            if (count == sizeof(SearchDatagram) && message[0] == kDatagramSearch) {
                received = 0;
                result = kErrorNoMoreFiles;
                if (strcmp((char *)data + 2, to->mService) == 0 && to->mAllowsNewConnections == true &&
                    to->mIsHidden == false && to->mAnswersSearches == true) {
                    SOCKET handle = socket(AF_INET, SOCK_DGRAM, 0);
                    if (handle != INVALID_SOCKET) {
                        FoundDatagram answer;
                        answer.mType = kDatagramFound;
                        strcpy(answer.mService, to->mService);
                        strcpy(answer.mName, to->mName);
                        key = MakeKey();
                        memcpy(&answer, &key, 1);
                        Crypt(&answer.mType, sizeof(answer) - 1, key);
                        address.sin_port = htons(GAME_PORT);
                        if (sendto(handle, (char *)&answer, sizeof(answer), 0, (sockaddr *)&address,
                                   sizeof(address)) == SOCKET_ERROR) {
                            ESRecordNativeError(WSAGetLastError());
                            ESGetNativeError();
                        }
                        closesocket(handle);
                    } else {
                        ESRecordNativeError(WSAGetLastError());
                        ESGetNativeError();
                    }
                }
            } else {
                sockaddr_in *client;
                U32 i;
                for (i = 0; i < to->mClients.size(); i++) {
                    client = to->mClients[i];
                    if (address.sin_family == client->sin_family &&
                        address.sin_addr.s_addr == client->sin_addr.s_addr &&
                        address.sin_port == client->sin_port)
                        break;
                }
                if (i == to->mClients.size()) {
                    if (count >= 4 && (message[0] == 0x22 || message[0] == 0x37)) {
                        if (to->mAllowsNewConnections && address.sin_port != 0) {
                            client = new sockaddr_in;
                            memcpy(client, &address, sizeof(address));
                            to->mClients.push_back(client);
                            slot = to->mClients.size() - 1;
                            received = count;
                            to->mXferConnections.push_back(NULL);
                            result = keseOK;
                        }
                    } else {
                        received = 0;
                        result = kErrorNoMoreFiles;
                    }
                } else {
                    slot = i;
                    received = count;
                    result = keseOK;
                }
            }
        } else if (count == 0)
            result = kErrorFailed;
        else {
            U32 error = WSAGetLastError();
            if (error == WSAEWOULDBLOCK) {
                received = 0;
                result = kErrorNoMoreFiles;
            } else {
                ESRecordNativeError(error);
                result = kErrorNative;
            }
        }
    } else
        result = kErrorFailed;
    return result;
}

EXPORT void NPIMResetClientConnection(const NEServer *server, U32 slot)
{
    Server *data = (Server *)server->GetData();
    if (slot < data->mClients.size())
        data->mClients[slot]->sin_port = 0;
}

EXPORT void NPIMResetXfer(NEServer *server)
{
    Server *data = (Server *)server->GetData();
    for (U32 i = 0; i < data->mXferConnections.size(); i++)
        delete data->mXferConnections[i];
    data->mXferConnections.clear();
}

static U32 Searcher(void *argument)
{
    UString service;
    bool isDone = false;
    UString *inService = (UString *)argument;
    ES_VERIFY_AT(SOURCE, 2834, inService != NULL);
    service = *inService;
    delete inService;
    HANDLE exit = *gSearcherThreadExitEvent;
    UMSetFloatingPointPrecision(_PC_53);
    while (!isDone) {
        if (UMGetFloatingPointPrecision() != _PC_53)
            UMSetFloatingPointPrecision(_PC_53);
        if (UMGetFloatingPointRoundingMode() != _RC_NEAR)
            UMSetFloatingPointRoundingMode(_RC_NEAR);
        switch (WaitForSingleObject(exit, 50)) {
        case WAIT_OBJECT_0:
            gSearcherThreadExitEvent->Clear();
            isDone = true;
            break;
        case WAIT_TIMEOUT:
            FindGames(service, NULL);
            break;
        case WAIT_FAILED:
            GetLastError();
            break;
        }
    }
    gSearcherThreadFinishedEvent->Set();
    return 0;
}

EXPORT S32 NPIMSearchForGame(const UString &, const UString &service, bool start)
{
    if (service.GetLength() > 0) {
        if (start == true) {
            if (!sIsSearching) {
                sDetectedGames.clear();
                ES_VERIFY_AT(SOURCE, 2178, TSScheduler::CreateEvent(gSearcherThreadFinishedEvent) == keseOK);
                ES_VERIFY_AT(SOURCE, 2179, TSScheduler::CreateEvent(gSearcherThreadExitEvent) == keseOK);
                UString *theService = new UString(service);
                ES_VERIFY_AT(SOURCE, 2183, TSScheduler::CreateThread(gSearcherThread, Searcher, (void*)theService) == keseOK);
                sIsSearching = true;
            }
        } else {
            if (sIsSearching == true) {
            gSearcherThreadExitEvent->Set();
            gSearcherThreadFinishedEvent->Wait(INFINITE);
            TSScheduler::DestroyThread(gSearcherThread);
            TSScheduler::DestroyEvent(gSearcherThreadFinishedEvent);
            TSScheduler::DestroyEvent(gSearcherThreadExitEvent);
            sIsSearching = false;
            }
            sDetectedGames.clear();
        }
    }
    return keseOK;
}

EXPORT S32 NPIMSend(NEConnection *connection, const unsigned char *data, U32 size)
{
    S32 result;
    unsigned char key;
    Connection *to = (Connection *)connection->GetData();
    if (to->mProtocol == kProtocolStream) {
        U32 sent = 0;
        result = keseOK;
        while (size > 0) {
            S32 count = send(to->mSocket, (char *)data + sent, size, 0);
            if (count != SOCKET_ERROR) {
                size -= count;
                sent += count;
            } else {
                ESRecordNativeError(WSAGetLastError());
                ESGetNativeError();
                result = kErrorNative;
                break;
            }
        }
    } else {
        key = MakeKey();
        memcpy((void *)data, &key, 1);
        Crypt((unsigned char *)data + 1, size - 1, key);
        S32 count = sendto(to->mSocket, (char *)data, size, 0, (sockaddr *)&to->mAddress, sizeof(to->mAddress));
        if (count == (S32)size)
            result = keseOK;
        else if (count != SOCKET_ERROR)
            result = kErrorFailed;
        else {
            ESRecordNativeError(WSAGetLastError());
            ESGetNativeError();
            result = kErrorNative;
        }
    }
    return result;
}

EXPORT S32 NPIMSendSingle(const UString &address, unsigned short port, const unsigned char *data, U32 size)
{
    U32 number;
    S32 result = keseOK;
    SOCKET handle = socket(AF_INET, SOCK_DGRAM, 0);
    if (handle != INVALID_SOCKET) {
        hostent *host = gethostbyname(address);
        if (host == NULL) {
            number = inet_addr(address);
            if (number != INADDR_NONE)
                host = gethostbyaddr((char *)&number, sizeof(number), AF_INET);
        }
        if (host != NULL) {
            sockaddr_in where;
            sockaddr_in own;
            memset(&where, 0, sizeof(where));
            where.sin_family = AF_INET;
            where.sin_port = htons(port);
            memcpy(&where.sin_addr, host->h_addr_list[sAddressIndex], sizeof(where.sin_addr));
            memset(&own, 0, sizeof(own));
            own.sin_family = AF_INET;
            own.sin_port = 0;
            if (bind(handle, (sockaddr *)&own, sizeof(own)) == 0) {
                S32 count = sendto(handle, (char *)data, size, 0, (sockaddr *)&where, sizeof(where));
                if (count == (S32)size)
                    result = keseOK;
                else if (count != SOCKET_ERROR)
                    result = kErrorFailed;
                else {
                    ESRecordNativeError(WSAGetLastError());
                    ESGetNativeError();
                    result = kErrorNative;
                }
            } else {
                ESRecordNativeError(WSAGetLastError());
                ESGetNativeError();
                result = kErrorNative;
            }
        } else
            result = kErrorFailed;
        closesocket(handle);
    }
    return result;
}

EXPORT S32 NPIMSendTo(NEServer *server, U32 slot, const unsigned char *data, U32 size)
{
    S32 result;
    Server *from = (Server *)server->GetData();
    if ((from->mProtocol & kProtocolDatagrams) == kProtocolDatagrams) {
        if (slot < from->mClients.size()) {
            unsigned char key = MakeKey();
            memcpy((void *)data, &key, 1);
            Crypt((unsigned char *)data + 1, size - 1, key);
            S32 count = sendto(from->mDatagramSocket, (char *)data, size, 0, (sockaddr *)from->mClients[slot],
                               sizeof(sockaddr_in));
            if (count == (S32)size)
                result = keseOK;
            else if (count == SOCKET_ERROR) {
                ESRecordNativeError(WSAGetLastError());
                ESGetNativeError();
                result = kErrorNative;
            } else
                result = kErrorFailed;
        } else
            result = kErrorOutOfRange;
    } else
        result = kErrorFailed;
    return result;
}

EXPORT S32 NPIMSetConfiguration(NEProtocolConfiguration *configuration)
{
    if (configuration->GetProtocolType() == sConfiguration.GetProtocolType())
        return configuration->GetParameterCount() == sConfiguration.GetParameterCount() ? keseOK : kErrorFailed;
    return kErrorFailed;
}

EXPORT S32 NPIMXferReceive(U32 size, unsigned char *data, U32 &received)
{
    S32 result;
    S32 count = recv(sXferSocket, (char *)data, size, 0);
    if (count != 0 && count != SOCKET_ERROR) {
        received = count;
        result = keseOK;
    } else if (count == 0)
        result = kErrorFailed;
    else {
        U32 error = WSAGetLastError();
        if (error == WSAEWOULDBLOCK) {
            received = 0;
            result = kErrorNoMoreFiles;
        } else {
            ESRecordNativeError(error);
            result = kErrorNative;
        }
    }
    return result;
}

EXPORT S32 NPIMXferSendTo(NEServer *server, U32 slot, const unsigned char *data, U32 size)
{
    S32 result;
    sXferLock->Enter();
    Server *from = (Server *)server->GetData();
    if (slot < from->mXferConnections.size() && from->mXferConnections[slot] != NULL) {
        U32 sent = 0;
        result = keseOK;
        while (size > 0) {
            S32 count = send(from->mXferConnections[slot]->mSocket, (char *)data + sent, size, 0);
            if (count != SOCKET_ERROR) {
                size -= count;
                sent += count;
            } else if (WSAGetLastError() == WSAEWOULDBLOCK)
                Sleep(1);
            else {
                result = kErrorNative;
                break;
            }
        }
    } else
        result = kErrorOutOfRange;
    sXferLock->Leave();
    return result;
}

EXPORT const UString &PIMGetName()
{
    return sName;
}

EXPORT U32 PIMGetType()
{
    return sType;
}

EXPORT bool PIMIsValid()
{
    return sIsActive;
}

// Asks for games, everyone on the network or the host only, and collects the
// answers for a second. Without a game it's as good as with one.
static S32 FindGames(const UString &service, hostent *host)
{
    S32 result = keseOK;
    DetectedGame game;
    U32 isNonblocking = 1;
    SOCKET sender;
    SOCKET receiver;
    sockaddr_in to;
    sockaddr_in own;
    sockaddr_in from;
    U32 end;
    int fromSize;
    int canBroadcast;
    unsigned char key;
    SearchDatagram search;
    unsigned char data[512];
    S32 count;
    if (service.GetLength() > 0) {
        sSocketLock->Enter();
        sender = socket(AF_INET, SOCK_DGRAM, 0);
        if (sender != INVALID_SOCKET) {
            memset(&to, 0, sizeof(to));
            to.sin_family = AF_INET;
            to.sin_port = htons(GAME_PORT);
            if (host == NULL)
                to.sin_addr.s_addr = htonl(INADDR_BROADCAST);
            else
                memcpy(&to.sin_addr, host->h_addr_list[sAddressIndex], sizeof(to.sin_addr));
            canBroadcast = 1;
            if (setsockopt(sender, SOL_SOCKET, SO_BROADCAST, (char *)&canBroadcast, sizeof(canBroadcast)) == 0) {
                memset(&own, 0, sizeof(own));
                own.sin_family = AF_INET;
                own.sin_port = htons(GAME_PORT);
                receiver = socket(AF_INET, SOCK_DGRAM, 0);
                if (bind(receiver, (sockaddr *)&own, sizeof(own)) == 0) {
                    if (ioctlsocket(receiver, FIONBIO, &isNonblocking) == 0) {
                        search.mType = kDatagramSearch;
                        strcpy(search.mService, service);
                        sGamesBeingFound.clear();
                        key = MakeKey();
                        memcpy(&search, &key, 1);
                        Crypt(&search.mType, sizeof(search) - 1, key);
                        if (sendto(sender, (char *)&search, sizeof(search), 0, (sockaddr *)&to, sizeof(to)) !=
                            SOCKET_ERROR) {
                            end = TMGetTime() + SEARCH_TIME;
                            fromSize = sizeof(from);
                            while (end > TMGetTime()) {
                                count = recvfrom(receiver, (char *)data, sizeof(data), 0, (sockaddr *)&from, &fromSize);
                                if (count > 0) {
                                    key = data[0];
                                    Crypt(data + 1, count - 1, key);
                                    if (count == sizeof(FoundDatagram) && ((FoundDatagram *)data)->mType == kDatagramFound) {
                                        game.mAddress = inet_ntoa(from.sin_addr);
                                        bool isKnown = false;
                                        for (U32 i = 0; i < sGamesBeingFound.size(); i++) {
                                            if (sGamesBeingFound[i].mAddress == game.mAddress) {
                                                isKnown = true;
                                                break;
                                            }
                                        }
                                        if (!isKnown) {
                                            game.mName = ((FoundDatagram *)data)->mName;
                                            game.mService = ((FoundDatagram *)data)->mService;
                                            game.mDatagramAddress = from;
                                            sGamesBeingFound.push_back(game);
                                        }
                                    }
                                }
                                Sleep(1);
                            }
                            sDetectedGamesLock->Enter();
                            sDetectedGames.resize(sGamesBeingFound.size());
                            std::copy(sGamesBeingFound.begin(), sGamesBeingFound.end(), sDetectedGames.begin());
                            sDetectedGamesLock->Leave();
                            closesocket(receiver);
                            result = keseOK;
                        } else {
                            ESRecordNativeError(WSAGetLastError());
                            ESGetNativeError();
                            result = kErrorNative;
                        }
                    } else {
                        ESRecordNativeError(WSAGetLastError());
                        ESGetNativeError();
                        result = kErrorNative;
                    }
                } else {
                    ESRecordNativeError(WSAGetLastError());
                    ESGetNativeError();
                    result = kErrorNative;
                }
            } else {
                ESRecordNativeError(WSAGetLastError());
                ESGetNativeError();
                result = kErrorNative;
            }
            closesocket(sender);
        } else {
            ESRecordNativeError(WSAGetLastError());
            ESGetNativeError();
            result = kErrorNative;
        }
        sSocketLock->Leave();
    }
    return result;
}
