#include "NERecordPlayback.h"

#include "ErrorSystem.h"
#include "FSFileSpec.h"
#include "NETimestampedMessage.h"
#include "TMTimer.h"
#include "TSScheduler.h"
#include "TSThread.h"
#include "UMath.h"

#include <float.h>

#define VERIFY(line, condition) \
    if (!(condition)) \
        ESVerify(ES_SOURCE("Network Engine\\NERecordPlayback.cpp"), line, #condition)

static const S32 kSlowPlaybackFactor = 45;

NERecordPlayback::NERecordPlayback(Callback inCallbackFunction, void *argument)
{
    VERIFY(35, inCallbackFunction != NULL);
    mCallbackFunction = inCallbackFunction;
    mCallbackArgument = argument;
    mPlaybackThread = NULL;
    mPlaybackThreadQuitEvent = NULL;
    mPlaybackThreadExiting = NULL;
    mPlaybackThreadSlowModeToggleEvent = NULL;
    mPlaybackThreadNormalModeToggleEvent = NULL;
    mRecordFile = NULL;
    mPlaybackFile = NULL;
    mRecordingStart = 0;
    mMode = kRecordPlaybackPassing;
    mRecordMode = kRecordingInFile;
    mPlaybackMode = kRecordingInFile;
}

NERecordPlayback::~NERecordPlayback()
{
    SwitchModes(kRecordPlaybackPassing);
    if (mRecordFile != NULL)
        mRecordFile->Close();
}

bool NERecordPlayback::PlaybackComplete()
{
    VERIFY(82, this->mMode == knerpmPlaying);
    return mPlaybackThreadExiting->Wait(0) == keseOK;
}

U32 NERecordPlayback::PlaybackThreadFunction(void *inArgument)
{
    unsigned char *thePayload = NULL;
    bool isSlow = false;
    U32 recordingStart = 0;
    U32 theMessageSize = 0;
    U32 messageTime = 0;
    bool isPlaying = true;
    U32 read;
    VERIFY(117, inArgument != NULL);
    NERecordPlayback *playback = (NERecordPlayback *)inArgument;
    FSFileSpec *theFile = playback->mPlaybackFile;
    UMSetFloatingPointPrecision(_PC_53);
    U32 playbackStart = TMGetTime();
    switch (playback->mPlaybackMode) {
    case kRecordingInFile: {
        S32 theResult = theFile->Read(recordingStart);
        VERIFY(138, theResult == keseOK);
        break;
    }
    case kRecordingElsewhere:
        VERIFY(142, "Functionality not implemented yet" == NULL);
        break;
    default:
        VERIFY(146, "Invalid playback mode" == NULL);
        break;
    }

    do {
        if (UMGetFloatingPointPrecision() != _PC_53)
            UMSetFloatingPointPrecision(_PC_53);
        if (UMGetFloatingPointRoundingMode() != _RC_NEAR)
            UMSetFloatingPointRoundingMode(_RC_NEAR);
        switch (playback->mPlaybackMode) {
        case kRecordingInFile: {
            if (theFile->Read(messageTime) != keseOK)
                goto done;              // the end
            VERIFY(176, theFile->Read (theMessageSize) == keseOK);
            thePayload = new unsigned char[theMessageSize];
            VERIFY(178, thePayload != NULL);
            S32 theResult = theFile->Read(thePayload, theMessageSize, read);
            VERIFY(181, theResult == keseOK);
            break;
        }
        case kRecordingElsewhere:
            VERIFY(185, "Functionality not implemented yet" == NULL);
            break;
        default:
            VERIFY(189, "Invalid playback mode" == NULL);
            break;
        }
        NEMessage *message = NEMessage::ConvertMemoryToMessage(thePayload);
        delete thePayload;
        thePayload = NULL;

        U32 sinceStart = messageTime - recordingStart;
        S32 timeToWait = playbackStart + sinceStart - TMGetTime();
        if (timeToWait < 0)
            timeToWait = 0;
        if (isSlow)
            timeToWait *= kSlowPlaybackFactor;
        while (timeToWait > 0) {
            if (playback->mPlaybackThreadQuitEvent->Wait(10) == keseOK) {
                isPlaying = false;
                break;
            }
            timeToWait -= 20;           // though it waited for 10
            if (playback->mPlaybackThreadSlowModeToggleEvent->Wait(10) == keseOK && !isSlow) {
                isSlow = true;
                timeToWait *= kSlowPlaybackFactor;
            }
            timeToWait -= 10;
            if (playback->mPlaybackThreadNormalModeToggleEvent->Wait(10) == keseOK && isSlow) {
                isSlow = false;
                timeToWait = timeToWait / kSlowPlaybackFactor + 1;
            }
        }
        if (timeToWait <= 0 && message != NULL)
            playback->mCallbackFunction(message, playback->mCallbackArgument);
    } while (isPlaying);
done:
    playback->mPlaybackThreadExiting->Set();
    return 0;
}

void NERecordPlayback::Process(NEMessage *message)
{
    VERIFY(279, this->mCallbackFunction != NULL);
    switch (mMode) {
    case kRecordPlaybackPassing:
        mCallbackFunction(message, mCallbackArgument);
        break;
    case kRecordPlaybackRecording: {
        U32 now = TMGetTime();
        NETimestampedMessage *timestamped = new NETimestampedMessage(message, now);
        unsigned char *payload;
        U32 size;
        U32 written;
        timestamped->ExportMessage(&payload, size);
        if (payload != NULL) {
            switch (mRecordMode) {
            case kRecordingInFile:
                mRecordFile->Write(payload, size, written);
                break;
            case kRecordingElsewhere:
                VERIFY(304, "Functionality not implemented yet" == NULL);
                break;
            default:
                VERIFY(308, "Invalid record mode" == NULL);
                break;
            }
            delete payload;
        }
        message->Reference();
        mCallbackFunction(message, mCallbackArgument);
        delete timestamped;
        break;
    }
    }
}

S32 NERecordPlayback::PassMode()
{
    SwitchModes(kRecordPlaybackPassing);
    return keseOK;
}

S32 NERecordPlayback::RecordMode(FSFileSpec *inRecordFile)
{
    SwitchModes(kRecordPlaybackRecording);
    if (inRecordFile->Create() == kErrorAlreadyDone) {
        VERIFY(364, inRecordFile->Delete() == keseOK);
        VERIFY(365, inRecordFile->Create() == keseOK);
    }
    VERIFY(367, inRecordFile->Open(kfsaWrite) == keseOK);
    mRecordFile = inRecordFile;
    mRecordMode = kRecordingInFile;
    mRecordingStart = TMGetTime();
    return mRecordFile->Write(mRecordingStart);
}

S32 NERecordPlayback::RecordMode(UString &, U32 &)
{
    bool theFeatureImplemented = false;
    VERIFY(392, theFeatureImplemented);
    SwitchModes(kRecordPlaybackRecording);
    mRecordMode = kRecordingElsewhere;
    mRecordingStart = TMGetTime();
    return keseOK;
}

S32 NERecordPlayback::PlaybackMode(FSFileSpec *inPlaybackFile)
{
    SwitchModes(knerpmPlaying);
    VERIFY(424, inPlaybackFile->Open(kfsaRead) == keseOK);
    mPlaybackFile = inPlaybackFile;
    mPlaybackMode = kRecordingInFile;
    VERIFY(431, TSScheduler::CreateEvent (this->mPlaybackThreadQuitEvent) == keseOK);
    VERIFY(432, TSScheduler::CreateEvent (this->mPlaybackThreadExiting) == keseOK);
    VERIFY(433, TSScheduler::CreateEvent (this->mPlaybackThreadSlowModeToggleEvent) == keseOK);
    VERIFY(434, TSScheduler::CreateEvent (this->mPlaybackThreadNormalModeToggleEvent) == keseOK);
    S32 result = TSScheduler::CreateThread(mPlaybackThread, PlaybackThreadFunction, this);
    mPlaybackThread->SetName(UString("CommRecPlay"));
    return result;
}

S32 NERecordPlayback::PlaybackMode(UString &, U32 &)
{
    bool theFeatureImplemented = false;
    VERIFY(459, theFeatureImplemented);
    SwitchModes(knerpmPlaying);
    mPlaybackMode = kRecordingElsewhere;
    return keseOK;
}

void NERecordPlayback::SwitchModes(unsigned char mode)
{
    switch (mMode) {
    case kRecordPlaybackRecording:
        if (mRecordFile != NULL) {
            mRecordFile->Close();
            mRecordFile = NULL;
        }
        break;
    case knerpmPlaying:
        if (mPlaybackThread != NULL) {
            if (!PlaybackComplete()) {
                mPlaybackThreadQuitEvent->Set();
                mPlaybackThreadExiting->Wait(INFINITE);
            }
            TSScheduler::DestroyThread(mPlaybackThread);
            TSScheduler::DestroyEvent(mPlaybackThreadQuitEvent);
            TSScheduler::DestroyEvent(mPlaybackThreadExiting);
            TSScheduler::DestroyEvent(mPlaybackThreadSlowModeToggleEvent);
            TSScheduler::DestroyEvent(mPlaybackThreadNormalModeToggleEvent);
            mPlaybackThread = NULL;
            mPlaybackThreadQuitEvent = NULL;
            mPlaybackThreadExiting = NULL;
            mPlaybackThreadSlowModeToggleEvent = NULL;
            mPlaybackThreadNormalModeToggleEvent = NULL;
        }
        if (mPlaybackFile != NULL) {
            mPlaybackFile->Close();
            mPlaybackFile = NULL;
        }
        break;
    }
    mMode = mode;
}
