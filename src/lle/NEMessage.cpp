#include "NEMessages.h"

#include "ErrorSystem.h"
#include "NEPacket.h"

#define VERIFY(line, condition) \
    if (!(condition)) \
        ESVerify(ES_SOURCE("Network Engine\\NEMessage.cpp"), line, #condition)

NEMessage::Constructor NEMessage::sConstructors[256];

NEMessage *NEMessage::ConvertMemoryToMessage(unsigned char *inMemory)
{
    unsigned char type = inMemory[1];
    VERIFY(33, inMemory != NULL);
    if (sConstructors[type] == NULL)
        return NULL;
    return sConstructors[type](inMemory);
}

U32 NEMessage::ExportHeader(unsigned char *payload)
{
    U32 theLocation = 0;
    memcpy(payload + theLocation, &mReserved, sizeof(mReserved));
    theLocation += sizeof(mReserved);
    memcpy(payload + theLocation, &mType, sizeof(mType));
    theLocation += sizeof(mType);
    memcpy(payload + theLocation, &mForSpecificSlot, sizeof(mForSpecificSlot));
    theLocation += sizeof(mForSpecificSlot);
    memcpy(payload + theLocation, &mOriginatingSlot, sizeof(mOriginatingSlot));
    theLocation += sizeof(mOriginatingSlot);
    return theLocation;
}

U32 NEMessage::ImportHeader(unsigned char *payload)
{
    U32 theLocation = 0;
    memcpy(&mReserved, payload + theLocation, sizeof(mReserved));
    theLocation += sizeof(mReserved);
    memcpy(&mType, payload + theLocation, sizeof(mType));
    theLocation += sizeof(mType);
    memcpy(&mForSpecificSlot, payload + theLocation, sizeof(mForSpecificSlot));
    theLocation += sizeof(mForSpecificSlot);
    memcpy(&mOriginatingSlot, payload + theLocation, sizeof(mOriginatingSlot));
    theLocation += sizeof(mOriginatingSlot);
    return theLocation;
}

void NEMessage::RegisterKnownMessages()
{
    for (U32 i = kNEMAddPlayer; i <= kNEMXferStatus; i++)
        sConstructors[i] = BuildNEMessage;
}

NEMessage *NEMessage::BuildNEMessage(unsigned char *payload)
{
    NEMessage *message = NULL;
    switch (payload[1]) {
    case kNEMAddPlayer:
        message = new NEMAddPlayer(payload);
        break;
    case kNEMAddPlayerResponse:
        message = new NEMAddPlayerResponse(payload);
        break;
    case kNEMClientConnectionRequest:
        message = new NEMClientConnectionRequest(payload);
        break;
    case kNEMClientConnectionRequestResponse:
        message = new NEMClientConnectionRequestResponse(payload);
        break;
    case kNEMClientDisconnectionNotification:
        message = new NEMClientDisconnectionNotification(payload);
        break;
    case kNEMClientDisconnectionNotificationResponse:
        message = new NEMClientDisconnectionNotificationResponse(payload);
        break;
    case kNEMClientReconnectionRequest:
        message = new NEMClientReconnectionRequest(payload);
        break;
    case kNEMClientReconnectionRequestResponse:
        message = new NEMClientReconnectionRequestResponse(payload);
        break;
    case kNEMClientRequestPause:
        message = new NEMClientRequestPause(payload);
        break;
    case kNEMCommunicationsTick:
        message = new NEMCommunicationsTick(payload);
        break;
    case kNEMCommunicationsTickResponse:
        message = new NEMCommunicationsTickResponse(payload);
        break;
    case kNEMPauseGame:
        message = new NEMPauseGame(payload);
        break;
    case kNEMPauseGameResponse:
        message = new NEMPauseGameResponse(payload);
        break;
    case kNEMPhysicsTick:
        message = new NEMPhysicsTick(payload);
        break;
    case kNEMPlayerConnectionCheck:
        message = new NEMPlayerConnectionCheck(payload);
        break;
    case kNEMPlayerConnectionCheckResponse:
        message = new NEMPlayerConnectionCheckResponse(payload);
        break;
    case kNEMRemovePlayer:
        message = new NEMRemovePlayer(payload);
        break;
    case kNEMServerIsAlive:
        message = new NEMServerIsAlive(payload);
        break;
    case kNEMStartGame:
        message = new NEMStartGame(payload);
        break;
    case kNEMStartGameResponse:
        message = new NEMStartGameResponse(payload);
        break;
    case kNEMStopGame:
        message = new NEMStopGame(payload);
        break;
    case kNEMStopGameResponse:
        message = new NEMStopGameResponse(payload);
        break;
    case kNEMUnPauseGame:
        message = new NEMUnPauseGame(payload);
        break;
    case kNEMUnPauseGameResponse:
        message = new NEMUnPauseGameResponse(payload);
        break;
    case kNEMWorldDatabaseChecksum:
        message = new NEMWorldDatabaseChecksum(payload);
        break;
    case kNEMWorldDatabaseChecksumResponse:
        message = new NEMWorldDatabaseChecksumResponse(payload);
        break;
    case kNEMXferMessage:
        message = new NEMXferMessage(payload);
        break;
    case kNEMXferStatus:
        message = new NEMXferStatus(payload);
        break;
    default:
#ifdef PORT
        if (NEPacket::IsReading()) {
            NEPacket::Refuse();
            break;
        }
#endif
        VERIFY(229, "Undefined message type" == NULL);
        break;
    }
    return message;
}

U32 NEMAddPlayer::ExportSize()
{
    return kHeaderSize + sizeof(mPlayerIndex) + mPlayerName.GetExportSize();
}

void NEMAddPlayer::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        memcpy(*payload + theLocation, &mPlayerIndex, sizeof(mPlayerIndex));
        theLocation += sizeof(mPlayerIndex);
        mPlayerName.Export(*payload + theLocation);
        theLocation += mPlayerName.GetExportSize();
        VERIFY(269, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

void NEMAddPlayer::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(279, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    memcpy(&mPlayerIndex, inPayloadPointer + theLocation, sizeof(mPlayerIndex));
    theLocation += sizeof(mPlayerIndex);
    mPlayerName.Import(inPayloadPointer + theLocation);
}

bool NEMAddPlayer::IsResponse(NEMessage *)
{
    return false;
}

U32 NEMAddPlayerResponse::ExportSize()
{
    return kHeaderSize;
}

void NEMAddPlayerResponse::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        VERIFY(325, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

void NEMAddPlayerResponse::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(335, inPayloadPointer != NULL);
    ImportHeader(inPayloadPointer);
}

bool NEMAddPlayerResponse::IsResponse(NEMessage *)
{
    return false;
}

U32 NEMClientConnectionRequest::ExportSize()
{
    return kHeaderSize + sizeof(mIsBehindFirewall) + mVersion.GetExportSize()
        + mPlayerName.GetExportSize() + sizeof(mBinaryChecksum);
}

void NEMClientConnectionRequest::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        memcpy(*payload + theLocation, &mIsBehindFirewall, sizeof(mIsBehindFirewall));
        theLocation += sizeof(mIsBehindFirewall);
        mVersion.Export(*payload + theLocation);
        theLocation += mVersion.GetExportSize();
        mPlayerName.Export(*payload + theLocation);
        theLocation += mPlayerName.GetExportSize();
        memcpy(*payload + theLocation, &mBinaryChecksum, sizeof(mBinaryChecksum));
        theLocation += sizeof(mBinaryChecksum);
        VERIFY(392, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

void NEMClientConnectionRequest::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(402, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    memcpy(&mIsBehindFirewall, inPayloadPointer + theLocation, sizeof(mIsBehindFirewall));
    theLocation += sizeof(mIsBehindFirewall);
    theLocation += mVersion.Import(inPayloadPointer + theLocation);
    theLocation += mPlayerName.Import(inPayloadPointer + theLocation);
    memcpy(&mBinaryChecksum, inPayloadPointer + theLocation, sizeof(mBinaryChecksum));
}

bool NEMClientConnectionRequest::IsResponse(NEMessage *)
{
    return false;
}

U32 NEMClientConnectionRequestResponse::ExportSize()
{
    return kHeaderSize + sizeof(mError) + sizeof(mUISlotNumber) + sizeof(mSendToSlot)
        + sizeof(mCurrentCT) + mVersion.GetExportSize();
}

void NEMClientConnectionRequestResponse::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        memcpy(*payload + theLocation, &mError, sizeof(mError));
        theLocation += sizeof(mError);
        memcpy(*payload + theLocation, &mUISlotNumber, sizeof(mUISlotNumber));
        theLocation += sizeof(mUISlotNumber);
        memcpy(*payload + theLocation, &mSendToSlot, sizeof(mSendToSlot));
        theLocation += sizeof(mSendToSlot);
        memcpy(*payload + theLocation, &mCurrentCT, sizeof(mCurrentCT));
        theLocation += sizeof(mCurrentCT);
        mVersion.Export(*payload + theLocation);
        theLocation += mVersion.GetExportSize();
        VERIFY(474, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

void NEMClientConnectionRequestResponse::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(484, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    memcpy(&mError, inPayloadPointer + theLocation, sizeof(mError));
    theLocation += sizeof(mError);
    memcpy(&mUISlotNumber, inPayloadPointer + theLocation, sizeof(mUISlotNumber));
    theLocation += sizeof(mUISlotNumber);
    memcpy(&mSendToSlot, inPayloadPointer + theLocation, sizeof(mSendToSlot));
    theLocation += sizeof(mSendToSlot);
    memcpy(&mCurrentCT, inPayloadPointer + theLocation, sizeof(mCurrentCT));
    theLocation += sizeof(mCurrentCT);
    mVersion.Import(inPayloadPointer + theLocation);
}

bool NEMClientConnectionRequestResponse::IsResponse(NEMessage *)
{
    return false;
}

U32 NEMClientDisconnectionNotification::ExportSize()
{
    return kHeaderSize + sizeof(mIsExiting);
}

void NEMClientDisconnectionNotification::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        memcpy(*payload + theLocation, &mIsExiting, sizeof(mIsExiting));
        theLocation += sizeof(mIsExiting);
        VERIFY(544, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

void NEMClientDisconnectionNotification::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(554, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    memcpy(&mIsExiting, inPayloadPointer + theLocation, sizeof(mIsExiting));
}

bool NEMClientDisconnectionNotification::IsResponse(NEMessage *)
{
    return false;
}

U32 NEMClientDisconnectionNotificationResponse::ExportSize()
{
    return kHeaderSize + sizeof(mError);
}

void NEMClientDisconnectionNotificationResponse::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        memcpy(*payload + theLocation, &mError, sizeof(mError));
        theLocation += sizeof(mError);
        VERIFY(602, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

void NEMClientDisconnectionNotificationResponse::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(612, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    memcpy(&mError, inPayloadPointer + theLocation, sizeof(mError));
}

bool NEMClientDisconnectionNotificationResponse::IsResponse(NEMessage *)
{
    return false;
}

U32 NEMClientReconnectionRequest::ExportSize()
{
    return kHeaderSize + sizeof(mCurrentCT) + sizeof(mPlayerNumber);
}

void NEMClientReconnectionRequest::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        memcpy(*payload + theLocation, &mCurrentCT, sizeof(mCurrentCT));
        theLocation += sizeof(mCurrentCT);
        memcpy(*payload + theLocation, &mPlayerNumber, sizeof(mPlayerNumber));
        theLocation += sizeof(mPlayerNumber);
        VERIFY(664, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

void NEMClientReconnectionRequest::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(674, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    memcpy(&mCurrentCT, inPayloadPointer + theLocation, sizeof(mCurrentCT));
    theLocation += sizeof(mCurrentCT);
    memcpy(&mPlayerNumber, inPayloadPointer + theLocation, sizeof(mPlayerNumber));
}

bool NEMClientReconnectionRequest::IsResponse(NEMessage *)
{
    return false;
}

U32 NEMClientReconnectionRequestResponse::ExportSize()
{
    return kHeaderSize + sizeof(mError) + sizeof(mNewSendToSlot) + sizeof(mCurrentCT);
}

void NEMClientReconnectionRequestResponse::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        memcpy(*payload + theLocation, &mError, sizeof(mError));
        theLocation += sizeof(mError);
        memcpy(*payload + theLocation, &mNewSendToSlot, sizeof(mNewSendToSlot));
        theLocation += sizeof(mNewSendToSlot);
        memcpy(*payload + theLocation, &mCurrentCT, sizeof(mCurrentCT));
        theLocation += sizeof(mCurrentCT);
        VERIFY(734, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

void NEMClientReconnectionRequestResponse::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(744, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    memcpy(&mError, inPayloadPointer + theLocation, sizeof(mError));
    theLocation += sizeof(mError);
    memcpy(&mNewSendToSlot, inPayloadPointer + theLocation, sizeof(mNewSendToSlot));
    theLocation += sizeof(mNewSendToSlot);
    memcpy(&mCurrentCT, inPayloadPointer + theLocation, sizeof(mCurrentCT));
}

bool NEMClientReconnectionRequestResponse::IsResponse(NEMessage *)
{
    return false;
}

U32 NEMClientRequestPause::ExportSize()
{
    return kHeaderSize;
}

void NEMClientRequestPause::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        VERIFY(794, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

void NEMClientRequestPause::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(804, inPayloadPointer != NULL);
    ImportHeader(inPayloadPointer);
}

bool NEMClientRequestPause::IsResponse(NEMessage *)
{
    return false;
}

NEMPlayerInput::~NEMPlayerInput()
{
    while (mPlayerInputs.size() > 0) {
        mPlayerInputs.back()->Dereference();
        mPlayerInputs.pop_back();
    }
}

S32 NEMPlayerInput::AddPlayerInput(NEMessage *message)
{
    if (mPlayerInputs.size() < 255) {
        mPlayerInputs.push_back(message);
        return keseOK;
    }
    return kErrorPathTooLong;
}

S32 NEMPlayerInput::GetPlayerInput(U32 index, NEMessage *&message)
{
    if (index < mPlayerInputs.size()) {
        message = mPlayerInputs[index];
        return keseOK;
    }
    return kErrorOutOfRange;
}

U32 NEMPlayerInput::ExportSize()
{
    unsigned char count = (unsigned char)mPlayerInputs.size();
    U32 size = sizeof(count);
    for (U32 i = 0; i < count; i++)
        size += mPlayerInputs[i]->ExportSize();
    return size;
}

void NEMPlayerInput::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = NEMPlayerInput::ExportSize();
    U32 theLocation = 0;
    unsigned char count = (unsigned char)mPlayerInputs.size();
    VERIFY(0x389, this->mPlayerInputs.size() <= 255);
    if (*payload != NULL) {
        memcpy(*payload + theLocation, &count, sizeof(count));
        theLocation += sizeof(count);
        for (U32 i = 0; i < count; i++) {
            unsigned char *input;
            U32 inputSize;
            mPlayerInputs[i]->ExportMessage(&input, inputSize);
            memcpy(*payload + theLocation, input, inputSize);
            theLocation += inputSize;
#ifdef PORT
            delete[] input;
#else
            delete input;
#endif
        }
        VERIFY(0x39c, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

void NEMPlayerInput::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(0x3a8, inPayloadPointer != NULL);
    U32 theLocation = 0;
    unsigned char count;
    memcpy(&count, inPayloadPointer + theLocation, sizeof(count));
    theLocation += sizeof(count);
    for (; count > 0; count--) {
#ifdef PORT
        const unsigned char *input = inPayloadPointer + theLocation;
        if (!NEPacket::HasRoom(input, kHeaderSize))
            return;
        if (NEPacket::IsReading()
            && (!NEPacket::IsSent(input[1]) || input[1] == kNEMCommunicationsTick || input[1] == kNEMCommunicationsTickResponse)) {
            NEPacket::Refuse();
            return;
        }
#endif
        NEMessage *message = NEMessage::ConvertMemoryToMessage(inPayloadPointer + theLocation);
#ifdef PORT
        if (message == NULL) {              // without its size nobody knows where the next one begins
            NEPacket::Refuse();
            return;
        }
#endif
        if (message != NULL) {
            theLocation += message->ExportSize();
            mPlayerInputs.push_back(message);
        }
    }
}

bool NEMPlayerInput::IsResponse(NEMessage *)
{
    return false;
}

NEMCommunicationsTick::~NEMCommunicationsTick()
{
}

U32 NEMCommunicationsTick::ExportSize()
{
    return kHeaderSize + sizeof(mCurrentCommunicationsTick) + sizeof(mPhysicsTicksToPerform) + sizeof(mPhysicsTicksPerSecond)
        + sizeof(mGenerateChecksum) + sizeof(mDumpTheWorld) + NEMPlayerInput::ExportSize();
}

void NEMCommunicationsTick::ExportMessage(unsigned char **payload, U32 &size)
{
    unsigned char *inputs;
    U32 inputsSize;
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        memcpy(*payload + theLocation, &mCurrentCommunicationsTick, sizeof(mCurrentCommunicationsTick));
        theLocation += sizeof(mCurrentCommunicationsTick);
        memcpy(*payload + theLocation, &mPhysicsTicksToPerform, sizeof(mPhysicsTicksToPerform));
        theLocation += sizeof(mPhysicsTicksToPerform);
        memcpy(*payload + theLocation, &mPhysicsTicksPerSecond, sizeof(mPhysicsTicksPerSecond));
        theLocation += sizeof(mPhysicsTicksPerSecond);
        memcpy(*payload + theLocation, &mGenerateChecksum, sizeof(mGenerateChecksum));
        theLocation += sizeof(mGenerateChecksum);
        memcpy(*payload + theLocation, &mDumpTheWorld, sizeof(mDumpTheWorld));
        theLocation += sizeof(mDumpTheWorld);
        inputs = *payload + theLocation;
        NEMPlayerInput::ExportMessage(&inputs, inputsSize);
        theLocation += inputsSize;
        VERIFY(1027, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

void NEMCommunicationsTick::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(1037, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    memcpy(&mCurrentCommunicationsTick, inPayloadPointer + theLocation, sizeof(mCurrentCommunicationsTick));
    theLocation += sizeof(mCurrentCommunicationsTick);
    memcpy(&mPhysicsTicksToPerform, inPayloadPointer + theLocation, sizeof(mPhysicsTicksToPerform));
    theLocation += sizeof(mPhysicsTicksToPerform);
    memcpy(&mPhysicsTicksPerSecond, inPayloadPointer + theLocation, sizeof(mPhysicsTicksPerSecond));
    theLocation += sizeof(mPhysicsTicksPerSecond);
    memcpy(&mGenerateChecksum, inPayloadPointer + theLocation, sizeof(mGenerateChecksum));
    theLocation += sizeof(mGenerateChecksum);
    memcpy(&mDumpTheWorld, inPayloadPointer + theLocation, sizeof(mDumpTheWorld));
    theLocation += sizeof(mDumpTheWorld);
    NEMPlayerInput::ImportMessage(inPayloadPointer + theLocation);
}

bool NEMCommunicationsTick::IsResponse(NEMessage *message)
{
    bool isResponse = false;
    if (message->GetType() == kNEMCommunicationsTickResponse && mCurrentCommunicationsTick == ((const NEMCommunicationsTickResponse *)message)->GetServersCommunicationTick())
        isResponse = true;
    return isResponse;
}

U32 NEMCommunicationsTickResponse::ExportSize()
{
    return kHeaderSize + sizeof(mLastCommunicationsTickProcessed) + sizeof(mServersCommunicationTick)
        + sizeof(mAveragePhysicsTickTime) + NEMPlayerInput::ExportSize();
}

void NEMCommunicationsTickResponse::ExportMessage(unsigned char **payload, U32 &size)
{
    unsigned char *inputs;
    U32 inputsSize;
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        memcpy(*payload + theLocation, &mLastCommunicationsTickProcessed, sizeof(mLastCommunicationsTickProcessed));
        theLocation += sizeof(mLastCommunicationsTickProcessed);
        memcpy(*payload + theLocation, &mServersCommunicationTick, sizeof(mServersCommunicationTick));
        theLocation += sizeof(mServersCommunicationTick);
        memcpy(*payload + theLocation, &mAveragePhysicsTickTime, sizeof(mAveragePhysicsTickTime));
        theLocation += sizeof(mAveragePhysicsTickTime);
        inputs = *payload + theLocation;
        NEMPlayerInput::ExportMessage(&inputs, inputsSize);
        theLocation += inputsSize;
        VERIFY(1123, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

void NEMCommunicationsTickResponse::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(1133, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    memcpy(&mLastCommunicationsTickProcessed, inPayloadPointer + theLocation, sizeof(mLastCommunicationsTickProcessed));
    theLocation += sizeof(mLastCommunicationsTickProcessed);
    memcpy(&mServersCommunicationTick, inPayloadPointer + theLocation, sizeof(mServersCommunicationTick));
    theLocation += sizeof(mServersCommunicationTick);
    memcpy(&mAveragePhysicsTickTime, inPayloadPointer + theLocation, sizeof(mAveragePhysicsTickTime));
    theLocation += sizeof(mAveragePhysicsTickTime);
    NEMPlayerInput::ImportMessage(inPayloadPointer + theLocation);
}

bool NEMCommunicationsTickResponse::IsResponse(NEMessage *)
{
    return false;
}

U32 NEMPauseGame::ExportSize()
{
    return kHeaderSize + sizeof(mUniqueID) + sizeof(mSendToAllAndWaitMessageID);
}

void NEMPauseGame::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        memcpy(*payload + theLocation, &mUniqueID, sizeof(mUniqueID));
        theLocation += sizeof(mUniqueID);
        memcpy(*payload + theLocation, &mSendToAllAndWaitMessageID, sizeof(mSendToAllAndWaitMessageID));
        theLocation += sizeof(mSendToAllAndWaitMessageID);
        VERIFY(1193, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

void NEMPauseGame::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(1203, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    memcpy(&mUniqueID, inPayloadPointer + theLocation, sizeof(mUniqueID));
    theLocation += sizeof(mUniqueID);
    memcpy(&mSendToAllAndWaitMessageID, inPayloadPointer + theLocation, sizeof(mSendToAllAndWaitMessageID));
}

bool NEMPauseGame::IsResponse(NEMessage *message)
{
    bool isResponse = false;
    if (message->GetType() == kNEMPauseGameResponse && mUniqueID == ((const NEMPauseGameResponse *)message)->GetUniqueID())
        isResponse = true;
    return isResponse;
}

U32 NEMPauseGameResponse::ExportSize()
{
    return kHeaderSize + sizeof(mUniqueID);
}

void NEMPauseGameResponse::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        memcpy(*payload + theLocation, &mUniqueID, sizeof(mUniqueID));
        theLocation += sizeof(mUniqueID);
        VERIFY(1262, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

void NEMPauseGameResponse::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(1272, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    memcpy(&mUniqueID, inPayloadPointer + theLocation, sizeof(mUniqueID));
}

bool NEMPauseGameResponse::IsResponse(NEMessage *)
{
    return false;
}

// Bug: counts a field that ExportMessage leaves out, whose check then fails
U32 NEMPhysicsTick::ExportSize()
{
    return kHeaderSize + sizeof(mNumberOfPlayerInputs) + sizeof(mPhysicsTicksToPerform) + sizeof(mPhysicsTicksPerSecond)
        + sizeof(mGenerateChecksum) + sizeof(mDumpTheWorld);
}

void NEMPhysicsTick::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        memcpy(*payload + theLocation, &mNumberOfPlayerInputs, sizeof(mNumberOfPlayerInputs));
        theLocation += sizeof(mNumberOfPlayerInputs);
        memcpy(*payload + theLocation, &mPhysicsTicksToPerform, sizeof(mPhysicsTicksToPerform));
        theLocation += sizeof(mPhysicsTicksToPerform);
        memcpy(*payload + theLocation, &mGenerateChecksum, sizeof(mGenerateChecksum));
        theLocation += sizeof(mGenerateChecksum);
        memcpy(*payload + theLocation, &mDumpTheWorld, sizeof(mDumpTheWorld));
        theLocation += sizeof(mDumpTheWorld);
        VERIFY(1333, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

void NEMPhysicsTick::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(1343, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    memcpy(&mNumberOfPlayerInputs, inPayloadPointer + theLocation, sizeof(mNumberOfPlayerInputs));
    theLocation += sizeof(mNumberOfPlayerInputs);
    memcpy(&mPhysicsTicksToPerform, inPayloadPointer + theLocation, sizeof(mPhysicsTicksToPerform));
    theLocation += sizeof(mPhysicsTicksToPerform);
    memcpy(&mGenerateChecksum, inPayloadPointer + theLocation, sizeof(mGenerateChecksum));
    theLocation += sizeof(mGenerateChecksum);
    memcpy(&mDumpTheWorld, inPayloadPointer + theLocation, sizeof(mDumpTheWorld));
}

bool NEMPhysicsTick::IsResponse(NEMessage *)
{
    return false;
}

U32 NEMPlayerConnectionCheck::ExportSize()
{
    return kHeaderSize + sizeof(mPingTimeStart);
}

void NEMPlayerConnectionCheck::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        memcpy(*payload + theLocation, &mPingTimeStart, sizeof(mPingTimeStart));
        theLocation += sizeof(mPingTimeStart);
        VERIFY(1400, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

void NEMPlayerConnectionCheck::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(1410, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    memcpy(&mPingTimeStart, inPayloadPointer + theLocation, sizeof(mPingTimeStart));
}

bool NEMPlayerConnectionCheck::IsResponse(NEMessage *)
{
    return false;
}

U32 NEMPlayerConnectionCheckResponse::ExportSize()
{
    return kHeaderSize + sizeof(mPingTimeStart);
}

void NEMPlayerConnectionCheckResponse::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        memcpy(*payload + theLocation, &mPingTimeStart, sizeof(mPingTimeStart));
        theLocation += sizeof(mPingTimeStart);
        VERIFY(1458, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

void NEMPlayerConnectionCheckResponse::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(1468, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    memcpy(&mPingTimeStart, inPayloadPointer + theLocation, sizeof(mPingTimeStart));
}

bool NEMPlayerConnectionCheckResponse::IsResponse(NEMessage *)
{
    return false;
}

U32 NEMRemovePlayer::ExportSize()
{
    return kHeaderSize + sizeof(mPlayerIndex) + sizeof(mPlayerIsOOS)
        + sizeof(mGameIsExiting) + sizeof(mWasBooted);
}

void NEMRemovePlayer::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        memcpy(*payload + theLocation, &mPlayerIndex, sizeof(mPlayerIndex));
        theLocation += sizeof(mPlayerIndex);
        memcpy(*payload + theLocation, &mPlayerIsOOS, sizeof(mPlayerIsOOS));
        theLocation += sizeof(mPlayerIsOOS);
        memcpy(*payload + theLocation, &mGameIsExiting, sizeof(mGameIsExiting));
        theLocation += sizeof(mGameIsExiting);
        memcpy(*payload + theLocation, &mWasBooted, sizeof(mWasBooted));
        theLocation += sizeof(mWasBooted);
        VERIFY(1528, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

void NEMRemovePlayer::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(1538, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    memcpy(&mPlayerIndex, inPayloadPointer + theLocation, sizeof(mPlayerIndex));
    theLocation += sizeof(mPlayerIndex);
    memcpy(&mPlayerIsOOS, inPayloadPointer + theLocation, sizeof(mPlayerIsOOS));
    theLocation += sizeof(mPlayerIsOOS);
    memcpy(&mGameIsExiting, inPayloadPointer + theLocation, sizeof(mGameIsExiting));
    theLocation += sizeof(mGameIsExiting);
    memcpy(&mWasBooted, inPayloadPointer + theLocation, sizeof(mWasBooted));
}

bool NEMRemovePlayer::IsResponse(NEMessage *)
{
    return false;
}

U32 NEMServerIsAlive::ExportSize()
{
    return kHeaderSize;
}

void NEMServerIsAlive::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        VERIFY(1592, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

void NEMServerIsAlive::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(1602, inPayloadPointer != NULL);
    ImportHeader(inPayloadPointer);
}

bool NEMServerIsAlive::IsResponse(NEMessage *)
{
    return false;
}

U32 NEMStartGame::ExportSize()
{
    return kHeaderSize + sizeof(mOffsetStartTime);
}

void NEMStartGame::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        memcpy(*payload + theLocation, &mOffsetStartTime, sizeof(mOffsetStartTime));
        theLocation += sizeof(mOffsetStartTime);
        VERIFY(1647, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

void NEMStartGame::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(1657, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    memcpy(&mOffsetStartTime, inPayloadPointer + theLocation, sizeof(mOffsetStartTime));
}

bool NEMStartGame::IsResponse(NEMessage *)
{
    return false;
}

U32 NEMStartGameResponse::ExportSize()
{
    return kHeaderSize + sizeof(mApplicationTimeAtStart);
}

void NEMStartGameResponse::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        memcpy(*payload + theLocation, &mApplicationTimeAtStart, sizeof(mApplicationTimeAtStart));
        theLocation += sizeof(mApplicationTimeAtStart);
        VERIFY(1705, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

void NEMStartGameResponse::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(1715, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    memcpy(&mApplicationTimeAtStart, inPayloadPointer + theLocation, sizeof(mApplicationTimeAtStart));
}

bool NEMStartGameResponse::IsResponse(NEMessage *)
{
    return false;
}

U32 NEMStopGame::ExportSize()
{
    return kHeaderSize;
}

void NEMStopGame::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        VERIFY(1760, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

void NEMStopGame::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(1770, inPayloadPointer != NULL);
    ImportHeader(inPayloadPointer);
}

bool NEMStopGame::IsResponse(NEMessage *)
{
    return false;
}

U32 NEMStopGameResponse::ExportSize()
{
    return kHeaderSize;
}

void NEMStopGameResponse::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        VERIFY(1811, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

void NEMStopGameResponse::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(1821, inPayloadPointer != NULL);
    ImportHeader(inPayloadPointer);
}

bool NEMStopGameResponse::IsResponse(NEMessage *)
{
    return false;
}

U32 NEMUnPauseGame::ExportSize()
{
    return kHeaderSize + sizeof(mUniqueID) + sizeof(mSendToAllAndWaitMessageID);
}

void NEMUnPauseGame::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        memcpy(*payload + theLocation, &mUniqueID, sizeof(mUniqueID));
        theLocation += sizeof(mUniqueID);
        memcpy(*payload + theLocation, &mSendToAllAndWaitMessageID, sizeof(mSendToAllAndWaitMessageID));
        theLocation += sizeof(mSendToAllAndWaitMessageID);
        VERIFY(1870, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

void NEMUnPauseGame::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(1880, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    memcpy(&mUniqueID, inPayloadPointer + theLocation, sizeof(mUniqueID));
    theLocation += sizeof(mUniqueID);
    memcpy(&mSendToAllAndWaitMessageID, inPayloadPointer + theLocation, sizeof(mSendToAllAndWaitMessageID));
}

bool NEMUnPauseGame::IsResponse(NEMessage *message)
{
    bool isResponse = false;
    if (message->GetType() == kNEMUnPauseGameResponse && mUniqueID == ((const NEMUnPauseGameResponse *)message)->GetUniqueID())
        isResponse = true;
    return isResponse;
}

U32 NEMUnPauseGameResponse::ExportSize()
{
    return kHeaderSize + sizeof(mUniqueID);
}

void NEMUnPauseGameResponse::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        memcpy(*payload + theLocation, &mUniqueID, sizeof(mUniqueID));
        theLocation += sizeof(mUniqueID);
        VERIFY(1939, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

void NEMUnPauseGameResponse::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(1949, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    memcpy(&mUniqueID, inPayloadPointer + theLocation, sizeof(mUniqueID));
}

bool NEMUnPauseGameResponse::IsResponse(NEMessage *)
{
    return false;
}

U32 NEMWorldDatabaseChecksum::ExportSize()
{
    return kHeaderSize + sizeof(mPhysicsTickTrigger) + sizeof(mDumpWorld);
}

void NEMWorldDatabaseChecksum::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        memcpy(*payload + theLocation, &mPhysicsTickTrigger, sizeof(mPhysicsTickTrigger));
        theLocation += sizeof(mPhysicsTickTrigger);
        memcpy(*payload + theLocation, &mDumpWorld, sizeof(mDumpWorld));
        theLocation += sizeof(mDumpWorld);
        VERIFY(2001, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

void NEMWorldDatabaseChecksum::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(2011, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    memcpy(&mPhysicsTickTrigger, inPayloadPointer + theLocation, sizeof(mPhysicsTickTrigger));
    theLocation += sizeof(mPhysicsTickTrigger);
    memcpy(&mDumpWorld, inPayloadPointer + theLocation, sizeof(mDumpWorld));
}

bool NEMWorldDatabaseChecksum::IsResponse(NEMessage *)
{
    return false;
}

U32 NEMWorldDatabaseChecksumResponse::ExportSize()
{
    return kHeaderSize + sizeof(mCommunicationsTick) + sizeof(mWorldDatabaseChecksum);
}

void NEMWorldDatabaseChecksumResponse::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        memcpy(*payload + theLocation, &mCommunicationsTick, sizeof(mCommunicationsTick));
        theLocation += sizeof(mCommunicationsTick);
        memcpy(*payload + theLocation, &mWorldDatabaseChecksum, sizeof(mWorldDatabaseChecksum));
        theLocation += sizeof(mWorldDatabaseChecksum);
        VERIFY(2066, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

void NEMWorldDatabaseChecksumResponse::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(2076, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    memcpy(&mCommunicationsTick, inPayloadPointer + theLocation, sizeof(mCommunicationsTick));
    theLocation += sizeof(mCommunicationsTick);
    memcpy(&mWorldDatabaseChecksum, inPayloadPointer + theLocation, sizeof(mWorldDatabaseChecksum));
}

bool NEMWorldDatabaseChecksumResponse::IsResponse(NEMessage *)
{
    return false;
}

U32 NEMXferMessage::ExportSize()
{
    return kHeaderSize + sizeof(unsigned char) + sizeof(U32) + sizeof(mData);
}

U32 NEMXferMessage::StaticExportSize()
{
    return kHeaderSize + sizeof(unsigned char) + sizeof(U32) + sizeof(((NEMXferMessage *)NULL)->mData);
}

void NEMXferMessage::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        memcpy(*payload + theLocation, &mID, sizeof(mID));
        theLocation += sizeof(mID);
        memcpy(*payload + theLocation, &mDataSize, sizeof(mDataSize));
        theLocation += sizeof(mDataSize);
        memcpy(*payload + theLocation, mData, sizeof(mData));
        theLocation += sizeof(mData);
        VERIFY(2145, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

void NEMXferMessage::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(2155, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    memcpy(&mID, inPayloadPointer + theLocation, sizeof(mID));
    theLocation += sizeof(mID);
    memcpy(&mDataSize, inPayloadPointer + theLocation, sizeof(mDataSize));
    theLocation += sizeof(mDataSize);
    memset(mData, 0, sizeof(mData));
    memcpy(mData, inPayloadPointer + theLocation, sizeof(mData));
#ifdef PORT
    mDataSize = mDataSize < sizeof(mData) ? mDataSize : sizeof(mData);
#endif
}

bool NEMXferMessage::IsResponse(NEMessage *)
{
    return false;
}

U32 NEMXferStatus::ExportSize()
{
    return kHeaderSize + sizeof(mClientSlot) + sizeof(mPercentDone) + sizeof(mXferID) + sizeof(mStatusID);
}

void NEMXferStatus::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        memcpy(*payload + theLocation, &mClientSlot, sizeof(mClientSlot));
        theLocation += sizeof(mClientSlot);
        memcpy(*payload + theLocation, &mPercentDone, sizeof(mPercentDone));
        theLocation += sizeof(mPercentDone);
        memcpy(*payload + theLocation, &mXferID, sizeof(mXferID));
        theLocation += sizeof(mXferID);
        memcpy(*payload + theLocation, &mStatusID, sizeof(mStatusID));
        theLocation += sizeof(mStatusID);
        VERIFY(2223, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

void NEMXferStatus::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(2233, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    memcpy(&mClientSlot, inPayloadPointer + theLocation, sizeof(mClientSlot));
    theLocation += sizeof(mClientSlot);
    memcpy(&mPercentDone, inPayloadPointer + theLocation, sizeof(mPercentDone));
    theLocation += sizeof(mPercentDone);
    memcpy(&mXferID, inPayloadPointer + theLocation, sizeof(mXferID));
    theLocation += sizeof(mXferID);
    memcpy(&mStatusID, inPayloadPointer + theLocation, sizeof(mStatusID));
}

bool NEMXferStatus::IsResponse(NEMessage *)
{
    return false;
}
