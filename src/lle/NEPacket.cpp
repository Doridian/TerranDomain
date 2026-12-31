#include "NEPacket.h"

#ifdef PORT
#include "NEMessage.h"

#include <string.h>

// what an import function can read without asking: a file's piece is the longest
enum { kBehind = 4096 };

struct PacketRead {
    unsigned char mBytes[NEPacket::kLargest + kBehind];
    U32 mSize;                              // 0: none is read
    bool mIsRefused;
};

static thread_local PacketRead sRead;

NEMessage *NEPacket::ConvertToMessage(const unsigned char *packet, U32 size)
{
    if (size < 4 || size > kLargest || !IsSent(packet[1]))      // a message's header
        return NULL;
    memcpy(sRead.mBytes, packet, size);
    memset(sRead.mBytes + size, 0, sizeof(sRead.mBytes) - size);
    sRead.mSize = size;
    sRead.mIsRefused = false;
    NEMessage *message = NEMessage::ConvertMemoryToMessage(sRead.mBytes);
    if (message != NULL && (sRead.mIsRefused || message->ExportSize() > size)) {
        message->Dereference();
        message = NULL;
    }
    sRead.mSize = 0;
    return message;
}

bool NEPacket::HasRoom(const unsigned char *at, U32 size)
{
    if (sRead.mSize == 0)
        return true;
    U32 before = (U32)(at - sRead.mBytes);
    if (before <= sRead.mSize && size <= sRead.mSize - before)
        return true;
    Refuse();
    return false;
}

void NEPacket::Refuse()
{
    sRead.mIsRefused = sRead.mSize != 0;
}

bool NEPacket::IsSent(unsigned char type)
{
    return type != kNEMPhysicsTick && type != kNEMXferMessage;
}

bool NEPacket::IsReading()
{
    return sRead.mSize != 0;
}

bool NEPacket::IsRefused()
{
    return sRead.mSize != 0 && sRead.mIsRefused;
}
#endif
