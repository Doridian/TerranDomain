// A network plug-in (src/lle/NEProtocol.h) without a network: a host can have a game of its own, nothing ever arrives,
// and nobody can be connected to.
#include "Plugins.h"

#include "../platform/Modules.h"
#include "../../src/lle/ErrorSystem.h"
#include "../../src/lle/NEProtocol.h"
#include "../../src/lle/NEProtocolConfiguration.h"
#include "../../src/lle/UString.h"

static UString &Name()
{
    static UString sName("TCP/IP Protocol");                // the original's: the game asks for it
    return sName;
}

static const UString &GetPluginName() { return Name(); }
static U32 GetPluginType() { return kPluginNetwork; }
static bool IsPluginValid() { return true; }

static S32 Accept(const NEServer *, NEConnection *) { return kErrorFailed; }
static S32 AcceptForXfer(const NEServer *, NEConnection *) { return kErrorFailed; }
static S32 Activate() { return keseOK; }
static void AllowNewConnections(const NEServer *, bool) {}
static S32 CloseConnection(NEConnection *) { return keseOK; }
static S32 CloseServer(NEServer *) { return keseOK; }

static S32 Connect(const UString &, const UString &, const UWideString &, U32, TSEvent *, NEConnection *, U32)
{
    return kErrorNotFound;
}

static S32 ConnectForXfer(const NEConnection *, U32, TSEvent *, NEConnection *) { return kErrorNotFound; }
static S32 Deactivate() { return keseOK; }

static U32 EnumerateNetworkAdapters(std::vector<UWideString> &adapters)
{
    adapters.clear();
    return 0;
}

static S32 GetClientAddress(const NEServer *, U32, UWideString &address)
{
    address = "";
    return kErrorNotFound;
}

static S32 GetConfiguration(NEProtocolConfiguration *&configuration)
{
    configuration = NULL;
    return kErrorNotSupported;
}

static S32 GetDetectedGame(U32, UString &, UString &, UWideString &) { return kErrorOutOfRange; }
static U32 GetDetectedGameCount() { return 0; }

static UWideString &GetLocalAddress(U32)
{
    static UWideString sAddress("127.0.0.1");
    return sAddress;
}

static U32 GetProtocolType() { return 1; }                  // the original's
static S32 GetStatus(const UWideString &, U32) { return keseOK; }
static bool IsAlive(NEConnection *) { return false; }

static S32 Publish(const UString &, const UWideString &, U32, TSEvent *, TSEvent *, TSEvent *, NEServer *, bool, bool, U32)
{
    return keseOK;
}

static S32 Receive(NEConnection *, U32, unsigned char *, U32 &received)
{
    received = 0;
    return kErrorNoMoreFiles;
}

static S32 ReceiveFrom(NEServer *, U32, unsigned char *, U32 &received, U32 &)
{
    received = 0;
    return kErrorNoMoreFiles;
}

static void ResetClientConnection(const NEServer *, U32) {}
static void ResetXfer(NEServer *) {}
static S32 SearchForGame(const UString &, const UString &, bool) { return keseOK; }
static S32 Send(NEConnection *, const unsigned char *, U32) { return kErrorFailed; }
static S32 SendSingle(const UString &, unsigned short, const unsigned char *, U32) { return kErrorFailed; }
static S32 SendTo(NEServer *, U32, const unsigned char *, U32) { return kErrorFailed; }
static S32 SetConfiguration(NEProtocolConfiguration *) { return kErrorNotSupported; }

static S32 XferReceive(U32, unsigned char *, U32 &received)
{
    received = 0;
    return kErrorFailed;
}

static S32 XferSendTo(NEServer *, U32, const unsigned char *, U32) { return kErrorFailed; }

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

void SilentRegisterNetwork() { PlatformAddPlugin("TCP Protocol.dll", Find); }
