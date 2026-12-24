// NEProtocol: a network plug-in (lle's exports), of which the game has one,
// "TCP Protocol.dll". A plug-in exports the functions whose types are here,
// named NPIM and the type's name.
#ifndef LLE_NEPROTOCOL_H
#define LLE_NEPROTOCOL_H

#include "../common/StaticAssert.h"
#include "LLEApi.h"
#include "PIMModule.h"
#include "UWideString.h"

#include <vector>

class FSFileSpec;
class NEConnection;
class NEProtocolConfiguration;
class NEServer;

class TSEvent;
class UString;
class UWideString;

// What Connect and Publish are asked for (Winsock's SOCK_STREAM and SOCK_DGRAM)
enum {
    kProtocolStream = 1,
    kProtocolDatagrams = 2
};

class LLE_API NEProtocol {
public:
    static U32 GetCount() { return sProtocols.size(); }
    static S32 GetProtocol(U32 index, NEProtocol *&protocol);

    const UString &GetName() const { return mModule->GetName(); }
    U32 GetProtocolType() { return mGetProtocolType(); }
    S32 GetConfiguration(NEProtocolConfiguration *&configuration) { return mGetConfiguration(configuration); }
    S32 SetConfiguration(NEProtocolConfiguration *configuration) { return mSetConfiguration(configuration); }
    U32 EnumerateNetworkAdapters(std::vector<UWideString> &adapters) { return mEnumerateNetworkAdapters(adapters); }
    UWideString &GetLocalAddress(U32 adapter) { return mGetLocalAddress(adapter); }
    S32 GetStatus(const UWideString &address, U32 timeout) { return mGetStatus(address, timeout); }

    // everything that went through it, of all connections
    U32 GetBytesReceived() { return mBytesReceived; }
    U32 GetBytesSent() { return mBytesSent; }

    // a host's: the events tell it of input, of input to a transfer, and of a
    // connection for transfers that wants to be accepted
    S32 Publish(const UString &service, const UWideString &name, U32 protocol, TSEvent *inputAvailable,
                TSEvent *xferInputAvailable, TSEvent *xferAccept, NEServer *&server, bool, bool, U32);
    S32 GetClientAddress(const NEServer *server, U32 slot, UWideString &address)
    {
        return mGetClientAddress(server, slot, address);
    }
    void ResetClientConnection(const NEServer *server, U32 slot) { mResetClientConnection(server, slot); }

    // a client's
    S32 Connect(const UString &address, const UString &service, const UWideString &name, U32 protocol,
                TSEvent *inputAvailable, NEConnection *&connection, U32);
    S32 ConnectForXfer(const NEConnection *&connection, U32 protocol, TSEvent *inputAvailable,
                       NEConnection *&xferConnection);
    S32 XferReceive(U32 size, unsigned char *data, U32 &received);
    S32 SearchForGame(const UString &game, const UString &service, bool start)
    {
        return mSearchForGame(game, service, start);
    }
    U32 GetDetectedGameCount() { return mGetDetectedGameCount(); }
    S32 GetDetectedGame(U32 index, UString &address, UString &service, UWideString &name)
    {
        return mGetDetectedGame(index, address, service, name);
    }

    // a datagram without a connection
    S32 SendSingle(const UString &address, unsigned short port, const unsigned char *data, U32 size);

private:
    friend class NEConnection;
    friend class NEServer;
    friend class NESynchronousClient;
    friend class NESynchronousServer;
    friend class NEMessageManager;
    friend LLE_API S32 NEInitialize(FSFileSpec &directory);
    friend void NEShutdown(bool);

    typedef S32 (*AcceptFunction)(const NEServer *server, NEConnection *connection);
    typedef S32 (*AcceptForXferFunction)(const NEServer *server, NEConnection *connection);
    typedef S32 (*ActivateFunction)();
    typedef void (*AllowNewConnectionsFunction)(const NEServer *server, bool allow);
    typedef S32 (*CloseConnectionFunction)(NEConnection *connection);
    typedef S32 (*CloseServerFunction)(NEServer *server);
    typedef S32 (*ConnectFunction)(const UString &address, const UString &service, const UWideString &name,
                                   U32 protocol, TSEvent *inputAvailable, NEConnection *connection, U32);
    typedef S32 (*ConnectForXferFunction)(const NEConnection *connection, U32 protocol, TSEvent *inputAvailable,
                                          NEConnection *xferConnection);
    typedef S32 (*DeactivateFunction)();
    typedef U32 (*EnumerateNetworkAdaptersFunction)(std::vector<UWideString> &adapters);
    typedef S32 (*GetClientAddressFunction)(const NEServer *server, U32 slot, UWideString &address);
    typedef S32 (*GetConfigurationFunction)(NEProtocolConfiguration *&configuration);
    typedef S32 (*GetDetectedGameFunction)(U32 index, UString &address, UString &service, UWideString &name);
    typedef U32 (*GetDetectedGameCountFunction)();
    typedef UWideString &(*GetLocalAddressFunction)(U32 adapter);
    typedef U32 (*GetProtocolTypeFunction)();
    typedef S32 (*GetStatusFunction)(const UWideString &address, U32 timeout);
    typedef bool (*IsAliveFunction)(NEConnection *connection);
    typedef S32 (*PublishFunction)(const UString &service, const UWideString &name, U32 protocol,
                                   TSEvent *inputAvailable, TSEvent *xferInputAvailable, TSEvent *xferAccept,
                                   NEServer *server, bool, bool, U32);
    typedef S32 (*ReceiveFunction)(NEConnection *connection, U32 size, unsigned char *data, U32 &received);
    typedef S32 (*ReceiveFromFunction)(NEServer *server, U32 size, unsigned char *data, U32 &received, U32 &slot);
    typedef void (*ResetClientConnectionFunction)(const NEServer *server, U32 slot);
    typedef void (*ResetXferFunction)(NEServer *server);
    typedef S32 (*SearchForGameFunction)(const UString &game, const UString &service, bool start);
    typedef S32 (*SendFunction)(NEConnection *connection, const unsigned char *data, U32 size);
    typedef S32 (*SendSingleFunction)(const UString &address, unsigned short port, const unsigned char *data,
                                      U32 size);
    typedef S32 (*SendToFunction)(NEServer *server, U32 slot, const unsigned char *data, U32 size);
    typedef S32 (*SetConfigurationFunction)(NEProtocolConfiguration *configuration);
    typedef S32 (*XferSendToFunction)(NEServer *server, U32 slot, const unsigned char *data, U32 size);
    typedef S32 (*XferReceiveFunction)(U32 size, unsigned char *data, U32 &received);

    // takes the module, and is in sProtocols until it's deleted
    NEProtocol(PIMModule *module);
    ~NEProtocol();

    S32 Activate() { return mActivate(); }
    S32 Deactivate() { return mDeactivate(); }

    // NEServer's and NEConnection's
    S32 Accept(const NEServer *server, NEConnection *&connection);
    S32 AcceptForXfer(const NEServer *server, NEConnection *&connection);
    void AllowNewConnections(const NEServer *server, bool allow);
    S32 Close(NEConnection *connection);    // these two delete it
    S32 Close(NEServer *server);
    bool IsAlive(NEConnection *connection) { return mIsAlive(connection); }
    S32 Receive(NEConnection *connection, U32 size, unsigned char *data, U32 &received);
    S32 ReceiveFrom(NEServer *server, U32 size, unsigned char *data, U32 &received, U32 &slot);
    void ResetXfer(NEServer *server) { mResetXfer(server); }
    S32 Send(NEConnection *connection, const unsigned char *data, U32 size);
    S32 SendTo(NEServer *server, U32 slot, const unsigned char *data, U32 size);
    S32 XferSendTo(NEServer *server, U32 slot, const unsigned char *data, U32 size);

    AcceptFunction mAccept;
    AcceptForXferFunction mAcceptForXfer;
    ActivateFunction mActivate;
    AllowNewConnectionsFunction mAllowNewConnections;
    CloseConnectionFunction mCloseConnection;
    CloseServerFunction mCloseServer;
    ConnectFunction mConnect;
    ConnectForXferFunction mConnectForXfer;
    DeactivateFunction mDeactivate;
    EnumerateNetworkAdaptersFunction mEnumerateNetworkAdapters;
    GetClientAddressFunction mGetClientAddress;
    GetConfigurationFunction mGetConfiguration;
    GetDetectedGameFunction mGetDetectedGame;
    GetDetectedGameCountFunction mGetDetectedGameCount;
    GetLocalAddressFunction mGetLocalAddress;
    GetProtocolTypeFunction mGetProtocolType;
    GetStatusFunction mGetStatus;
    IsAliveFunction mIsAlive;
    PublishFunction mPublish;
    ReceiveFunction mReceive;
    ReceiveFromFunction mReceiveFrom;
    ResetClientConnectionFunction mResetClientConnection;
    ResetXferFunction mResetXfer;
    SearchForGameFunction mSearchForGame;
    SendFunction mSend;
    SendSingleFunction mSendSingle;
    SendToFunction mSendTo;
    SetConfigurationFunction mSetConfiguration;
    XferSendToFunction mXferSendTo;
    XferReceiveFunction mXferReceive;
    PIMModule *mModule;
    U32 mBytesSent;
    U32 mBytesReceived;

    static std::vector<NEProtocol *> sProtocols;
};

ASSERT_SIZE(NEProtocol, 0x84);

// Ends of a connection: a client has one, a host a server, whose clients go by
// their slots. The data is the plug-in's.
class LLE_API NEConnection {
public:
    void *GetData() const { return mData; }
    void SetData(void *data) { mData = data; }
    NEProtocol *GetProtocol() { return mProtocol; }

    S32 Close() { return mProtocol->Close(this); }
    bool IsAlive() { return mProtocol->IsAlive(this); }
    S32 Receive(U32 size, unsigned char *data, U32 &received) { return mProtocol->Receive(this, size, data, received); }
    S32 Send(const unsigned char *data, U32 size) { return mProtocol->Send(this, data, size); }

private:
    friend class NEProtocol;

    NEConnection(NEProtocol *protocol) : mData(NULL), mProtocol(protocol) {}
    ~NEConnection() {}

    void *mData;
    NEProtocol *mProtocol;
};

class LLE_API NEServer {
public:
    void *GetData() const { return mData; }
    void SetData(void *data) { mData = data; }
    NEProtocol *GetProtocol() { return mProtocol; }

    S32 Accept(NEConnection *&connection) { return mProtocol->Accept(this, connection); }
    S32 AcceptForXfer(NEConnection *&connection) { return mProtocol->AcceptForXfer(this, connection); }
    void AllowNewConnections(bool allow) { mProtocol->AllowNewConnections(this, allow); }
    S32 Close() { return mProtocol->Close(this); }
    S32 ReceiveFrom(U32 size, unsigned char *data, U32 &received, U32 &slot)
    {
        return mProtocol->ReceiveFrom(this, size, data, received, slot);
    }
    S32 SendTo(U32 slot, const unsigned char *data, U32 size) { return mProtocol->SendTo(this, slot, data, size); }
    S32 XferSendTo(U32 slot, const unsigned char *data, U32 size)
    {
        return mProtocol->XferSendTo(this, slot, data, size);
    }

private:
    friend class NEProtocol;

    NEServer(NEProtocol *protocol) : mData(NULL), mProtocol(protocol) {}
    ~NEServer() {}

    void *mData;
    NEProtocol *mProtocol;
};

ASSERT_SIZE(NEConnection, 0x8);
ASSERT_SIZE(NEServer, 0x8);

// loads the network plug-ins of a directory; kErrorNotFound when there is none
LLE_API S32 NEInitialize(FSFileSpec &directory);

#endif
