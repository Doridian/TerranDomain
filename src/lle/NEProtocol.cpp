#include "NEProtocol.h"

#include "ErrorSystem.h"
#include "UShutdown.h"
#include "UString.h"

#include <algorithm>

std::vector<NEProtocol *> NEProtocol::sProtocols;

NEProtocol::NEProtocol(PIMModule *module)
{
    mModule = module;
    mBytesSent = 0;
    mBytesReceived = 0;
    sProtocols.push_back(this);
    mAccept = (AcceptFunction)module->GetEntry("NPIMAccept");
    mAcceptForXfer = (AcceptForXferFunction)module->GetEntry("NPIMAcceptForXfer");
    mActivate = (ActivateFunction)module->GetEntry("NPIMActivate");
    mAllowNewConnections = (AllowNewConnectionsFunction)module->GetEntry("NPIMAllowNewConnections");
    mCloseConnection = (CloseConnectionFunction)module->GetEntry("NPIMCloseConnection");
    mCloseServer = (CloseServerFunction)module->GetEntry("NPIMCloseServer");
    mConnect = (ConnectFunction)module->GetEntry("NPIMConnect");
    mConnectForXfer = (ConnectForXferFunction)module->GetEntry("NPIMConnectForXfer");
    mDeactivate = (DeactivateFunction)module->GetEntry("NPIMDeactivate");
    mEnumerateNetworkAdapters = (EnumerateNetworkAdaptersFunction)module->GetEntry("NPIMEnumerateNetworkAdapters");
    mGetClientAddress = (GetClientAddressFunction)module->GetEntry("NPIMGetClientAddress");
    mGetConfiguration = (GetConfigurationFunction)module->GetEntry("NPIMGetConfiguration");
    mGetDetectedGame = (GetDetectedGameFunction)module->GetEntry("NPIMGetDetectedGame");
    mGetDetectedGameCount = (GetDetectedGameCountFunction)module->GetEntry("NPIMGetDetectedGameCount");
    mGetLocalAddress = (GetLocalAddressFunction)module->GetEntry("NPIMGetLocalAddress");
    mGetProtocolType = (GetProtocolTypeFunction)module->GetEntry("NPIMGetProtocolType");
    mGetStatus = (GetStatusFunction)module->GetEntry("NPIMGetStatus");
    mIsAlive = (IsAliveFunction)module->GetEntry("NPIMIsAlive");
    mPublish = (PublishFunction)module->GetEntry("NPIMPublish");
    mReceive = (ReceiveFunction)module->GetEntry("NPIMReceive");
    mReceiveFrom = (ReceiveFromFunction)module->GetEntry("NPIMReceiveFrom");
    mResetClientConnection = (ResetClientConnectionFunction)module->GetEntry("NPIMResetClientConnection");
    mResetXfer = (ResetXferFunction)module->GetEntry("NPIMResetXfer");
    mSearchForGame = (SearchForGameFunction)module->GetEntry("NPIMSearchForGame");
    mSend = (SendFunction)module->GetEntry("NPIMSend");
    mSendSingle = (SendSingleFunction)module->GetEntry("NPIMSendSingle");
    mSendTo = (SendToFunction)module->GetEntry("NPIMSendTo");
    mSetConfiguration = (SetConfigurationFunction)module->GetEntry("NPIMSetConfiguration");
    mXferReceive = (XferReceiveFunction)module->GetEntry("NPIMXferReceive");
    mXferSendTo = (XferSendToFunction)module->GetEntry("NPIMXferSendTo");
    if (Activate() != keseOK)
        mModule->GetName();
}

NEProtocol::~NEProtocol()
{
    if (mModule->IsValid())
        Deactivate();
    std::vector<NEProtocol *>::iterator i = std::find(sProtocols.begin(), sProtocols.end(), this);
    if (i != sProtocols.end())
        sProtocols.erase(i);
    mModule->Unload();
}

S32 NEProtocol::Accept(const NEServer *server, NEConnection *&connection)
{
    connection = new NEConnection(this);
    S32 result = mAccept(server, connection);
    if (result != keseOK) {
        delete connection;
        connection = NULL;
    }
    return result;
}

S32 NEProtocol::AcceptForXfer(const NEServer *server, NEConnection *&connection)
{
    connection = new NEConnection(this);
    S32 result = mAcceptForXfer(server, connection);
    if (result != keseOK) {
        delete connection;
        connection = NULL;
    }
    return result;
}

void NEProtocol::AllowNewConnections(const NEServer *server, bool allow)
{
    mAllowNewConnections(server, allow);
}

S32 NEProtocol::Close(NEConnection *connection)
{
    S32 result = mCloseConnection(connection);
    if (result == keseOK)
        delete connection;
    return result;
}

S32 NEProtocol::Close(NEServer *server)
{
    S32 result = mCloseServer(server);
    if (result == keseOK)
        delete server;
    return result;
}

S32 NEProtocol::Connect(const UString &address, const UString &service, const UWideString &name, U32 protocol,
                        TSEvent *inputAvailable, NEConnection *&connection, U32 last)
{
    connection = new NEConnection(this);
    S32 result = mConnect(address, service, name, protocol, inputAvailable, connection, last);
    if (result != keseOK) {
        delete connection;
        connection = NULL;
    }
    return result;
}

S32 NEProtocol::ConnectForXfer(const NEConnection *&connection, U32 protocol, TSEvent *inputAvailable,
                               NEConnection *&xferConnection)
{
    xferConnection = new NEConnection(this);
    S32 result = mConnectForXfer(connection, protocol, inputAvailable, xferConnection);
    if (result != keseOK) {
        delete xferConnection;
        xferConnection = NULL;
    }
    return result;
}

S32 NEProtocol::GetProtocol(U32 index, NEProtocol *&protocol)
{
    if (index < sProtocols.size()) {
        protocol = sProtocols[index];
        return keseOK;
    }
    return kErrorOutOfRange;
}

S32 NEProtocol::Publish(const UString &service, const UWideString &name, U32 protocol, TSEvent *inputAvailable,
                        TSEvent *xferInputAvailable, TSEvent *xferAccept, NEServer *&server, bool first, bool second,
                        U32 last)
{
    server = new NEServer(this);
    S32 result = mPublish(service, name, protocol, inputAvailable, xferInputAvailable, xferAccept, server, first,
                          second, last);
    if (result != keseOK) {
        delete server;
        server = NULL;
    }
    return result;
}

// an error leaves received as it was, and it's counted all the same
S32 NEProtocol::Receive(NEConnection *connection, U32 size, unsigned char *data, U32 &received)
{
    S32 result = mReceive(connection, size, data, received);
    mBytesReceived += received;
    return result;
}

S32 NEProtocol::ReceiveFrom(NEServer *server, U32 size, unsigned char *data, U32 &received, U32 &slot)
{
    S32 result = mReceiveFrom(server, size, data, received, slot);
    mBytesReceived += received;
    return result;
}

S32 NEProtocol::Send(NEConnection *connection, const unsigned char *data, U32 size)
{
    S32 result = mSend(connection, data, size);
    mBytesSent += size;
    return result;
}

S32 NEProtocol::SendSingle(const UString &address, unsigned short port, const unsigned char *data, U32 size)
{
    S32 result = mSendSingle(address, port, data, size);
    mBytesSent += size;
    return result;
}

S32 NEProtocol::SendTo(NEServer *server, U32 slot, const unsigned char *data, U32 size)
{
    S32 result = mSendTo(server, slot, data, size);
    mBytesSent += size;
    return result;
}

S32 NEProtocol::XferReceive(U32 size, unsigned char *data, U32 &received)
{
    S32 result = mXferReceive(size, data, received);
    mBytesReceived += received;
    return result;
}

S32 NEProtocol::XferSendTo(NEServer *server, U32 slot, const unsigned char *data, U32 size)
{
    S32 result = mXferSendTo(server, slot, data, size);
    mBytesSent += size;
    return result;
}
