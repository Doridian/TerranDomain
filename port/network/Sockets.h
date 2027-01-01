// Datagrams over the system's sockets; on a page over a WebSocket to the meeting server, the only one it reaches. Nothing here is of the engine or of port/include, as Sockets.cpp needs the
// system's own headers.
#ifndef TD_SOCKETS_H
#define TD_SOCKETS_H

#include <stddef.h>
#include <stdint.h>
#include <string>

struct NetworkAddress {
    uint32_t mHost;             // IPv4
    uint16_t mPort;

    bool operator==(const NetworkAddress &other) const { return mHost == other.mHost && mPort == other.mPort; }
};

const uint32_t kEveryHost = 0xffffffff;             // on the local network

class DatagramSocket {
public:
    // NULL if it can't, as when somebody else has the port. 0: any port
    static DatagramSocket *Open(uint16_t port);
    ~DatagramSocket();

    bool Send(const NetworkAddress &to, const void *data, size_t size);
    // how much came, 0 if nothing did in that time, which can be sooner than it's over
    size_t Receive(void *data, size_t size, NetworkAddress &from, unsigned int milliseconds);

private:
    explicit DatagramSocket(intptr_t handle) : mHandle(handle) {}
    DatagramSocket(const DatagramSocket &);

    intptr_t mHandle;
};

// "name", "1.2.3.4", either with ":port" behind it, or on a page "wss://name/path", one in all; false if nobody has that name. May take seconds
bool NetworkFindAddress(const std::string &text, uint16_t otherwisePort, NetworkAddress &address);
std::string NetworkGetText(const NetworkAddress &address);          // without the port
std::string NetworkGetOwnAddress();         // by which others on the way out of here see this computer
uint64_t NetworkGetRandom();                // that nobody can guess

#endif
