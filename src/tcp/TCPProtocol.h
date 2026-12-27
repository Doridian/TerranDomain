// What the network plug-in has vectors of. The names are ours.
#ifndef TCP_TCPPROTOCOL_H
#define TCP_TCPPROTOCOL_H

#include <winsock2.h>

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UString.h"
#include "../lle/UWideString.h"

#include <string.h>

// NEConnection's data
struct Connection {
    SOCKET mSocket;
    sockaddr_in mAddress;               // where datagrams go
    U32 mProtocol;
};

ASSERT_SIZE(Connection, 0x18);

// a game that answered the search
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

#endif
