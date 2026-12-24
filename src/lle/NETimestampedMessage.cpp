#include "NETimestampedMessage.h"

#include "ErrorSystem.h"

#include <string.h>

#define VERIFY(line, condition) \
    if (!(condition)) \
        ESVerify(ES_SOURCE("Network Engine\\NETimestampedMessage.cpp"), line, #condition)

// skips the size of the message, unlike ImportMessage: what ExportMessage
// writes can't be read with this (docs/BUGS.md)
NETimestampedMessage::NETimestampedMessage(unsigned char *inPayloadPointer)
{
    VERIFY(23, inPayloadPointer != NULL);
    memcpy(&mTimestamp, inPayloadPointer, sizeof(mTimestamp));
    inPayloadPointer += sizeof(mTimestamp);
    mMessage = NEMessage::ConvertMemoryToMessage(inPayloadPointer);
    if (mMessage != NULL)
        mMessage->ExportSize();
}

void NETimestampedMessage::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 messageSize = mMessage->ExportSize();
    U32 theTimestampedMessageSize = sizeof(mTimestamp) + sizeof(messageSize) + messageSize;
    *payload = new unsigned char[theTimestampedMessageSize];
    if (*payload == NULL)
        return;
    U32 theLocation = 0;
    memcpy(*payload + theLocation, &mTimestamp, sizeof(mTimestamp));
    theLocation += sizeof(mTimestamp);
    memcpy(*payload + theLocation, &messageSize, sizeof(messageSize));
    theLocation += sizeof(messageSize);
    unsigned char *message;
    U32 exportedSize;
    mMessage->ExportMessage(&message, exportedSize);
    memcpy(*payload + theLocation, message, exportedSize);
    theLocation += exportedSize;
    delete message;
    VERIFY(60, theLocation == theTimestampedMessageSize);
    size = theTimestampedMessageSize;
}

void NETimestampedMessage::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(70, inPayloadPointer != NULL);
    U32 messageSize;
    memcpy(&mTimestamp, inPayloadPointer, sizeof(mTimestamp));
    memcpy(&messageSize, inPayloadPointer + sizeof(mTimestamp), sizeof(messageSize));
    mMessage = NEMessage::ConvertMemoryToMessage(inPayloadPointer + sizeof(mTimestamp) + sizeof(messageSize));
    mMessage->ExportSize();
}
