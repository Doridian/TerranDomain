// NEMessage: what the game's machines tell each other, the base of the engine's
// messages (NEMessages.h) and the game's (lle's exports). One is exported as a
// header of four bytes and then its fields, little-endian, without padding.
#ifndef LLE_NEMESSAGE_H
#define LLE_NEMESSAGE_H

#include "../common/StaticAssert.h"
#include "UReferenceCounter.h"

// The type, a message's second byte. The names are the classes'. 0x2c isn't
// used; the game's own go from 0x41 on (config/ee/messages.tsv).
enum NEMessageType {
    kNEMAddPlayer = 0x20,
    kNEMAddPlayerResponse,
    kNEMClientConnectionRequest,
    kNEMClientConnectionRequestResponse,
    kNEMClientDisconnectionNotification,
    kNEMClientDisconnectionNotificationResponse,
    kNEMCommunicationsTick,
    kNEMCommunicationsTickResponse,
    kNEMPhysicsTick,
    kNEMPlayerConnectionCheck,
    kNEMPlayerConnectionCheckResponse,
    kNEMRemovePlayer,
    kNEMStartGame = 0x2d,
    kNEMStartGameResponse,
    kNEMStopGame,
    kNEMStopGameResponse,
    kNEMWorldDatabaseChecksum,
    kNEMWorldDatabaseChecksumResponse,
    kNEMPauseGame,
    kNEMPauseGameResponse,
    kNEMUnPauseGame,
    kNEMUnPauseGameResponse,
    kNEMClientReconnectionRequest,
    kNEMClientReconnectionRequestResponse,
    kNEMClientRequestPause,
    kNEMServerIsAlive,
    kNEMXferMessage,
    kNEMXferStatus,
    kNEMUnknown = 0xff
};

// Whom a message is for, or from, when it's no player's slot.
enum {
    kNESlotServer = 0xfe,
    kNESlotAll = 0xff,
    // no slot. The original's name (in a condition that ESVerify gets)
    knessPlayerSlotNotAvailable = 0xff
};

class LLE_API NEMessage : public UReferenceCounter {
public:
    enum { kHeaderSize = 4 };       // of an exported one

    // makes a message out of its bytes; what's there is not checked
    typedef NEMessage *(*Constructor)(unsigned char *payload);

    NEMessage(unsigned char type = kNEMUnknown, unsigned char forSpecificSlot = kNESlotAll,
              unsigned char originatingSlot = kNESlotAll, unsigned char reserved = 0)
        : mType(type), mForSpecificSlot(forSpecificSlot), mOriginatingSlot(originatingSlot), mReserved(reserved)
    {
    }

    virtual bool GetIsAvailableToSend() const { return true; }
    virtual bool GetCanSendWhilePaused() const { return false; }
    virtual bool GetCountsTowardsPlayerInputThrottle() const { return true; }
    // only a message that the server sends with SendToAllAndWait has this ID
    virtual bool GetSendToAllAndWaitMessageID(U32 &id) const { return false; }
    virtual void SetSendToAllAndWaitMessageID(U32 id) {}
    // gives a new[]ed payload to the caller
    virtual void ExportMessage(unsigned char **payload, U32 &size) = 0;
    virtual U32 ExportSize() = 0;
    virtual void ImportMessage(unsigned char *payload) = 0;
    // is message the answer to this one?
    virtual bool IsResponse(NEMessage *message) = 0;
    virtual void Execute() = 0;
    virtual char *GetMessageLabel() const = 0;

    unsigned char GetType() const { return mType; }
    unsigned char GetForSpecificSlot() const { return mForSpecificSlot; }
    unsigned char GetOriginatingSlot() const { return mOriginatingSlot; }
    void SetForSpecificSlot(unsigned char slot) { mForSpecificSlot = slot; }
    void SetOriginatingSlot(unsigned char slot) { mOriginatingSlot = slot; }

    // NULL when the type is unknown
    static NEMessage *ConvertMemoryToMessage(unsigned char *memory);
    static void RegisterKnownMessages();

protected:
    virtual ~NEMessage() {}

public:
    // both return the header's size
    U32 ExportHeader(unsigned char *payload);
    U32 ImportHeader(unsigned char *payload);
    static NEMessage *BuildNEMessage(unsigned char *payload);

    static Constructor sConstructors[256];      // by type

protected:
    unsigned char mType;
    unsigned char mForSpecificSlot;
    unsigned char mOriginatingSlot;
    unsigned char mReserved;    // the payload's first byte; always 0, nobody reads it
};

ASSERT_SIZE(NEMessage, 0xc);

#endif
