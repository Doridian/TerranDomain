// NETimestampedMessage: a message and a time, for the lag simulator and for
// recordings (lle's exports). It takes the caller's reference to the message.
// Exported: the time, the message's size, the message.
#ifndef LLE_NETIMESTAMPEDMESSAGE_H
#define LLE_NETIMESTAMPEDMESSAGE_H

#include "../common/Platform.h"
#include "NEMessage.h"

class LLE_API NETimestampedMessage {
public:
    NETimestampedMessage(NEMessage *message, U32 &timestamp) : mMessage(message), mTimestamp(timestamp) {}
    NETimestampedMessage(unsigned char *payload);
    ~NETimestampedMessage() { mMessage->Dereference(); }

    // exported as GetMessageA, windows.h's macro
    NEMessage *GetMessage() { return mMessage; }
    U32 GetTimestamp() { return mTimestamp; }

    // gives a new[]ed payload to the caller
    void ExportMessage(unsigned char **payload, U32 &size);
    void ImportMessage(unsigned char *payload);

private:
    NEMessage *mMessage;
    U32 mTimestamp;
};

ASSERT_SIZE(NETimestampedMessage, 0x8);

#endif
