#ifndef LLE_NEPACKET_H
#define LLE_NEPACKET_H

#ifdef PORT
#include "../common/Types.h"

class NEMessage;

// Our own: a message from the network, of which nothing is trusted. The original's import functions never get a packet's
// length (docs/BUGS.md, lle:1004cfee). They read a copy here that has zeros behind it, so what is of a size that a byte tells
// can't go past it, and ask for the rest whether it's there.
class NEPacket {
public:
    enum { kLargest = 1100 };               // the bytes of a packet, which one datagram takes everywhere, a browser's, too

    // NULL if it goes past its end, is of a type that there isn't, or has inputs in its inputs
    static NEMessage *ConvertToMessage(const unsigned char *packet, U32 size);

    // For the import functions. What isn't a packet, a recording's messages, has all the room there is
    static bool HasRoom(const unsigned char *at, U32 size);     // if not, the packet is refused
    static void Refuse();
    static bool IsRefused();
    static bool IsReading();
    // not a tick for the simulation, which stays on its machine, nor a file's piece, which has a way of its own
    static bool IsSent(unsigned char type);
};
#endif

#endif
