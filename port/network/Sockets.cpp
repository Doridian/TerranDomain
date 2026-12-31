#include "Sockets.h"

#include <random>
#include <stdlib.h>
#include <string.h>

#ifdef __EMSCRIPTEN__
// a page has no datagrams
DatagramSocket *DatagramSocket::Open(uint16_t) { return NULL; }
DatagramSocket::~DatagramSocket() {}
bool DatagramSocket::Send(const NetworkAddress &, const void *, size_t) { return false; }
size_t DatagramSocket::Receive(void *, size_t, NetworkAddress &, unsigned int) { return 0; }
bool NetworkFindAddress(const std::string &, uint16_t, NetworkAddress &) { return false; }
std::string NetworkGetText(const NetworkAddress &) { return ""; }
std::string NetworkGetOwnAddress() { return "127.0.0.1"; }
#else

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
typedef int Length;
#ifndef SIO_UDP_CONNRESET                    // MinGW's headers don't have it
#define SIO_UDP_CONNRESET _WSAIOW(IOC_VENDOR, 12)
#endif
static void Close(SOCKET handle) { closesocket(handle); }

static bool Begin()
{
    static const bool sHasBegun = [] {
        WSADATA about;
        return WSAStartup(MAKEWORD(2, 2), &about) == 0;
    }();
    return sHasBegun;
}
#else
#include <arpa/inet.h>
#include <netdb.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>
typedef int SOCKET;
typedef socklen_t Length;
static const SOCKET INVALID_SOCKET = -1;
static void Close(SOCKET handle) { close(handle); }
static bool Begin() { return true; }
#endif

static sockaddr_in Outside(const NetworkAddress &address)
{
    sockaddr_in result;
    memset(&result, 0, sizeof(result));
    result.sin_family = AF_INET;
    result.sin_port = htons(address.mPort);
    result.sin_addr.s_addr = htonl(address.mHost);
    return result;
}

static SOCKET Make()
{
#ifdef SOCK_CLOEXEC
    return Begin() ? socket(AF_INET, SOCK_DGRAM | SOCK_CLOEXEC, 0) : INVALID_SOCKET;
#else
    return Begin() ? socket(AF_INET, SOCK_DGRAM, 0) : INVALID_SOCKET;
#endif
}

DatagramSocket *DatagramSocket::Open(uint16_t port)
{
    SOCKET handle = Make();
    if (handle == INVALID_SOCKET)
        return NULL;
    int isOn = 1;
    setsockopt(handle, SOL_SOCKET, SO_BROADCAST, (const char *)&isOn, sizeof(isOn));
#ifdef _WIN32
    // else a player who is gone makes the next Receive fail
    DWORD off = FALSE, size;
    WSAIoctl(handle, SIO_UDP_CONNRESET, &off, sizeof(off), NULL, 0, &size, NULL, NULL);
#endif
    NetworkAddress all = { INADDR_ANY, port };
    sockaddr_in address = Outside(all);
    if (bind(handle, (const sockaddr *)&address, sizeof(address)) != 0) {
        Close(handle);
        return NULL;
    }
    return new DatagramSocket((intptr_t)handle);
}

DatagramSocket::~DatagramSocket() { Close((SOCKET)mHandle); }

bool DatagramSocket::Send(const NetworkAddress &to, const void *data, size_t size)
{
    sockaddr_in address = Outside(to);
    return sendto((SOCKET)mHandle, (const char *)data, (int)size, 0, (const sockaddr *)&address, sizeof(address)) == (int)size;
}

size_t DatagramSocket::Receive(void *data, size_t size, NetworkAddress &from, unsigned int milliseconds)
{
#ifdef _WIN32
    WSAPOLLFD wanted = { (SOCKET)mHandle, POLLRDNORM, 0 };
    int ready = WSAPoll(&wanted, 1, (int)milliseconds);
#else
    pollfd wanted = { (SOCKET)mHandle, POLLIN, 0 };
    int ready = poll(&wanted, 1, (int)milliseconds);
#endif
    if (ready <= 0)
        return 0;
    sockaddr_in address;
    Length length = sizeof(address);
    int count = (int)recvfrom((SOCKET)mHandle, (char *)data, (int)size, 0, (sockaddr *)&address, &length);
    if (count <= 0 || address.sin_family != AF_INET)
        return 0;
    from.mHost = ntohl(address.sin_addr.s_addr);
    from.mPort = ntohs(address.sin_port);
    return (size_t)count;
}

bool NetworkFindAddress(const std::string &text, uint16_t otherwisePort, NetworkAddress &address)
{
    std::string name = text;
    address.mPort = otherwisePort;
    size_t colon = name.find(':');
    if (colon != std::string::npos) {
        unsigned long port = strtoul(name.c_str() + colon + 1, NULL, 10);
        if (port == 0 || port > 0xffff)
            return false;
        address.mPort = (uint16_t)port;
        name.resize(colon);
    }
    addrinfo wanted, *found = NULL;
    memset(&wanted, 0, sizeof(wanted));
    wanted.ai_family = AF_INET;
    wanted.ai_socktype = SOCK_DGRAM;
    if (name.empty() || !Begin() || getaddrinfo(name.c_str(), NULL, &wanted, &found) != 0 || found == NULL)
        return false;
    address.mHost = ntohl(((const sockaddr_in *)found->ai_addr)->sin_addr.s_addr);
    freeaddrinfo(found);
    return true;
}

std::string NetworkGetText(const NetworkAddress &address)
{
    std::string text;
    for (int shift = 24; shift >= 0; shift -= 8)
        text += std::to_string(address.mHost >> shift & 0xff) + (shift != 0 ? "." : "");
    return text;
}

std::string NetworkGetOwnAddress()
{
    // Connecting a datagram socket sends nothing: it only finds the way out. The address is one for examples
    NetworkAddress away = { 0xc0000201, 9 }, own = { 0x7f000001, 0 };
    SOCKET handle = Make();
    if (handle != INVALID_SOCKET) {
        sockaddr_in address = Outside(away);
        Length length = sizeof(address);
        if (connect(handle, (const sockaddr *)&address, sizeof(address)) == 0
            && getsockname(handle, (sockaddr *)&address, &length) == 0)
            own.mHost = ntohl(address.sin_addr.s_addr);
        Close(handle);
    }
    return NetworkGetText(own);
}
#endif

uint64_t NetworkGetRandom()
{
    std::random_device random;
    return (uint64_t)random() << 32 | random();
}
