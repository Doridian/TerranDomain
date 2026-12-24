// What the plug-in needs of iphlpapi.dll, whose header came after VC6: the
// public API's names and layouts, declared by us.
#ifndef TCP_IPHELPER_H
#define TCP_IPHELPER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"

struct IP_ADDR_STRING {
    IP_ADDR_STRING *Next;
    char IpAddress[16];
    char IpMask[16];
    U32 Context;
};

struct IP_ADAPTER_INFO {
    IP_ADAPTER_INFO *Next;
    U32 ComboIndex;
    char AdapterName[260];
    char Description[132];
    U32 AddressLength;
    unsigned char Address[8];
    U32 Index;
    U32 Type;
    U32 DhcpEnabled;
    IP_ADDR_STRING *CurrentIpAddress;
    IP_ADDR_STRING IpAddressList;
    IP_ADDR_STRING GatewayList;
    IP_ADDR_STRING DhcpServer;
    S32 HaveWins;
    IP_ADDR_STRING PrimaryWinsServer;
    IP_ADDR_STRING SecondaryWinsServer;
    S32 LeaseObtained;
    S32 LeaseExpires;
};

ASSERT_SIZE(IP_ADAPTER_INFO, 0x280);

extern "C" U32 __stdcall GetAdaptersInfo(IP_ADAPTER_INFO *adapters, U32 *size);

#endif
