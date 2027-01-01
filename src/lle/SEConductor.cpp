#include "SEConductor.h"

#include "DirectMusic.h"
#include "ErrorSystem.h"
#include "SEMixer.h"
#include "SEScore.h"
#include "TSThread.h"
#include "UFloat.h"
#include "UMath.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#define FILE_NAME ES_SOURCE("Sound Engine\\SEConductor.cpp")

SEConductor::SEConductor() : mMusicFolder(MAX_PATH)
{
    CoInitialize(0);
    for (U32 i = 0; i < kSENotificationCount; i++)
        mCallbacks[i] = 0;
    ES_VERIFY_AT(FILE_NAME, 48, TSScheduler::CreateCriticalSection(this->mLock) == keseOK);
    ES_VERIFY_AT(FILE_NAME, 51, TSScheduler::CreateEvent(this->mEventHandlerExit, false) == keseOK);
    ES_VERIFY_AT(FILE_NAME, 52, TSScheduler::CreateEvent(this->mEventHandlerThreadDone) == keseOK);
    ES_VERIFY_AT(FILE_NAME, 53, TSScheduler::CreateEvent(this->mNotificationEvent, false) == keseOK);
    mMusicFolder = "";
    mMixer = 0;
    mVolume = 1.0f;
    mReverb = 1;
    mComposer = 0;
    mPerformance = 0;
    mLoader = 0;
    mDirectMusic = 0;
    mPort = 0;
    mIntensity = 0;
    mState = kSEConductorOff;
    mNextID = 0;
    mChannelGroupCount = 1000;
}

SEConductor::~SEConductor()
{
    if (mState == kSEConductorOn)
        UninitializeConductor();
    mScores.clear();
    TSScheduler::DestroyEvent(mEventHandlerExit);
    TSScheduler::DestroyEvent(mEventHandlerThreadDone);
    TSScheduler::DestroyEvent(mNotificationEvent);
    TSScheduler::DestroyCriticalSection(mLock);
    CoUninitialize();
}

U32 SEConductor::EventHandler(void *argument)
{
    DMUS_NOTIFICATION_PMSG *message;
    IDirectMusicSegmentState *state = 0;
    IDirectMusicSegment *segment = 0;

    UMSetFloatingPointPrecision(0x10000);

    SEConductor *conductor = (SEConductor *)argument;
    HANDLE events[2];
    events[0] = *conductor->mNotificationEvent;
    events[1] = *conductor->mEventHandlerExit;
    for (;;) {
        if (UMGetFloatingPointPrecision() != 0x10000)
            UMSetFloatingPointPrecision(0x10000);
        if (UMGetFloatingPointRoundingMode() != 0)
            UMSetFloatingPointRoundingMode(0);
        switch (WaitForMultipleObjects(2, events, FALSE, 3600000)) {
        case WAIT_OBJECT_0: {
#if defined(PORT) || defined(TD_FIXES)
            // not the original's: with no message there, Wine leaves the pointer as it was,
            // and the last message would be freed again (docs/BUGS.md)
            message = 0;
#endif
            if (SUCCEEDED(conductor->mPerformance->GetNotificationPMsg(&message)) && message != 0) {
                S32 id;
                U32 notification;
                conductor->mLock->Enter();
                if (IsEqualGUID(message->guidNotificationType, GUID_NOTIFICATION_PERFORMANCE)) {
                    id = -1;
                    switch (message->dwNotificationOption) {
                    case DMUS_NOTIFICATION_MUSICSTOPPED:
                        notification = kSEMusicStopped;
                        break;
                    case DMUS_NOTIFICATION_MUSICSTARTED:
                        notification = kSEMusicStarted;
                        break;
                    default:
                        goto done;
                    }
                } else if (IsEqualGUID(message->guidNotificationType, GUID_NOTIFICATION_SEGMENT)) {
                    id = -1;
                    state = 0;
                    segment = 0;
                    message->punkUser->QueryInterface(IID_IDirectMusicSegmentState, (void **)&state);
                    if (state != 0) {
                        state->GetSegment(&segment);
                        if (segment != 0) {
                            U32 count = conductor->mScores.size();
                            for (U32 i = 0; i < count && id == -1; i++) {
                                if (conductor->mScores[i].mScore != 0 &&
                                    conductor->mScores[i].mScore->GetSegment() == segment)
                                    id = conductor->mScores[i].mID;
                            }
                        }
                        state->Release();
                        state = 0;
                    }
                    switch (message->dwNotificationOption) {
                    case DMUS_NOTIFICATION_SEGABORT:
                        notification = kSEScoreAborted;
                        break;
                    case DMUS_NOTIFICATION_SEGALMOSTEND:
                        notification = kSEScoreAlmostEnds;
                        break;
                    case DMUS_NOTIFICATION_SEGEND:
                        notification = kSEScoreEnded;
                        break;
                    case DMUS_NOTIFICATION_SEGSTART:
                        notification = kSEScoreStarted;
                        break;
                    default:
                        goto done;
                    }
                } else
                    goto done;
                if (conductor->mCallbacks[notification] != 0)
                    conductor->mCallbacks[notification](*conductor, id);
            done:
                conductor->mPerformance->FreePMsg((DMUS_PMSG *)message);
                conductor->mLock->Leave();
            }
            break;
        }
        case WAIT_OBJECT_0 + 1:
            conductor->mEventHandlerThreadDone->Set();
            return 0;
        case WAIT_FAILED:
            GetLastError();
            break;
        }
    }
}

S32 SEConductor::GetCurrentlyPlayingScore()
{
    S32 id = -1;
    U32 count = mScores.size();

    mLock->Enter();
    if (mState == kSEConductorOn) {
        MUSIC_TIME time;
        if (SUCCEEDED(mPerformance->GetTime(0, &time))) {
            IDirectMusicSegmentState *state;
            if (SUCCEEDED(mPerformance->GetSegmentState(&state, time))) {
                IDirectMusicSegment *segment;
                if (SUCCEEDED(state->GetSegment(&segment))) {
                    for (U32 i = 0; i < count && id == -1; i++) {
                        if (mScores[i].mScore->GetSegment() == segment)
                            id = mScores[i].mID;
                    }
                }
                state->Release();
            }
        }
    }
    mLock->Leave();
    return id;
}

SEScore *SEConductor::GetScore(S32 id) const
{
    SEScore *score = 0;

    mLock->Enter();
    for (U32 i = 0; i < mScores.size() && score == 0; i++) {
        if (mScores[i].mID == id)
            score = mScores[i].mScore;
    }
    mLock->Leave();
    return score;
}

S32 SEConductor::GetScoreID(SEScore *score) const
{
    S32 id = -1;

    mLock->Enter();
    for (U32 i = 0; i < mScores.size() && id == -1; i++) {
        if (mScores[i].mScore == score && score != 0)
            id = mScores[i].mID;
    }
    mLock->Leave();
    return id;
}

S32 SEConductor::InitializeConductor()
{
    IDirectSound *directSound = mMixer->GetDirectSoundInterface();
    IDirectMusicPerformance *performance = 0;
    IDirectMusicComposer *composer = 0;
    IDirectMusicLoader *loader = 0;
    IDirectMusicPort *port = 0;
    IDirectMusic *directMusic = 0;
    BOOL autoDownload = FALSE;
    HRESULT error;
    S32 result;

    mLock->Enter();
    error = CoCreateInstance(CLSID_DirectMusicLoader, 0, CLSCTX_INPROC, IID_IDirectMusicLoader, (void **)&loader);
    if (SUCCEEDED(error)) {
        error = CoCreateInstance(CLSID_DirectMusicComposer, 0, CLSCTX_INPROC, IID_IDirectMusicComposer,
                                 (void **)&composer);
        if (SUCCEEDED(error)) {
            error = CoCreateInstance(CLSID_DirectMusicPerformance, 0, CLSCTX_INPROC, IID_IDirectMusicPerformance,
                                     (void **)&performance);
            if (SUCCEEDED(error)) {
                error = performance->Init(&directMusic, directSound, 0);
                if (SUCCEEDED(error)) {
                    result = InitializePorts(performance, directMusic, port);
                    if (result == keseOK) {
                        error = performance->SetNotificationHandle(*mNotificationEvent, 0);
                        if (SUCCEEDED(error)) {
                            error = performance->AddNotificationType(GUID_NOTIFICATION_PERFORMANCE);
                            if (SUCCEEDED(error)) {
                                error = performance->AddNotificationType(GUID_NOTIFICATION_SEGMENT);
                                if (SUCCEEDED(error)) {
                                    performance->SetGlobalParam(GUID_PerfAutoDownload, &autoDownload, sizeof(autoDownload));
                                    loader->EnableCache(GUID_DirectMusicAllTypes, TRUE);
                                    mComposer = composer;
                                    mPerformance = performance;
                                    mLoader = loader;
                                    mDirectMusic = directMusic;
                                    mPort = port;
                                    mState = kSEConductorOn;
                                    SetVolume(mVolume);
                                    SetReverb(mReverb);
                                    SetIntensity(mIntensity, true);
                                    if (mMusicFolder.GetLength() > 0)
                                        result = SetDirectMusicFolder(mMusicFolder);
                                    for (U32 i = 0; i < mScores.size() && result == keseOK; i++) {
                                        S32 id;
                                        result = LoadScore(mScores[i].mName, id, true);
                                    }
                                    if (result == keseOK)
                                        ES_VERIFY_AT(FILE_NAME, 488, TSScheduler::CreateThread(this->mEventHandler, SEConductor::EventHandler, this) == keseOK);
                                } else {
                                    port->Release();
                                    directMusic->Release();
                                    loader->Release();
                                    performance->Release();
                                    composer->Release();
                                    ESRecordNativeError(error);
                                    result = kErrorNative;
                                }
                            } else {
                                port->Release();
                                directMusic->Release();
                                loader->Release();
                                performance->Release();
                                composer->Release();
                                ESRecordNativeError(error);
                                result = kErrorNative;
                            }
                        } else {
                            port->Release();
                            directMusic->Release();
                            loader->Release();
                            performance->Release();
                            composer->Release();
                            ESRecordNativeError(error);
                            result = kErrorNative;
                        }
                    } else {
                        directMusic->Release();
                        loader->Release();
                        performance->Release();
                        composer->Release();
                    }
                } else {
                    performance->Release();
                    composer->Release();
                    loader->Release();
                    ESRecordNativeError(error);
                    result = kErrorNative;
                }
            } else {
                composer->Release();
                loader->Release();
                ESRecordNativeError(error);
                result = kErrorNative;
            }
        } else {
            loader->Release();
            ESRecordNativeError(error);
            result = kErrorNative;
        }
    } else {
        ESRecordNativeError(error);
        result = kErrorNative;
    }
    mLock->Leave();
    return result;
}

S32 SEConductor::InitializePorts(IDirectMusicPerformance *performance, IDirectMusic *directMusic, IDirectMusicPort *&result)
{
    S32 error = keseOK;
    IDirectMusicPort *port;
    HRESULT nativeError;
    GUID guid;

    mLock->Enter();
    nativeError = directMusic->GetDefaultPort(&guid);
    if (SUCCEEDED(nativeError)) {
        DMUS_PORTPARAMS parameters;
        memset(&parameters, 0, sizeof(parameters));
        parameters.dwSize = sizeof(parameters);
        parameters.dwChannelGroups = 1;
        parameters.dwValidParams = DMUS_PORTPARAMS_CHANNELGROUPS;
        nativeError = directMusic->CreatePort(guid, &parameters, &port, 0);
        if (SUCCEEDED(nativeError)) {
            DMUS_PORTCAPS caps;
            memset(&caps, 0, sizeof(caps));
            caps.dwSize = sizeof(caps);
            nativeError = port->GetCaps(&caps);
            if (SUCCEEDED(nativeError)) {
                if (caps.dwClass != DMUS_PC_OUTPUTCLASS || (caps.dwFlags & DMUS_PC_DLS) != DMUS_PC_DLS) {
                    port->Release();
                    port = 0;
                }
                if (port == 0) {
                    for (U32 i = 0; SUCCEEDED(nativeError); i++) {
                        memset(&caps, 0, sizeof(caps));
                        caps.dwSize = sizeof(caps);
                        nativeError = directMusic->EnumPort(i, &caps);
                        if (SUCCEEDED(nativeError) && caps.dwClass == DMUS_PC_OUTPUTCLASS &&
                            (caps.dwFlags & DMUS_PC_DLS) == DMUS_PC_DLS) {
                            memcpy(&guid, &caps.guidPort, sizeof(guid));
                            memset(&parameters, 0, sizeof(parameters));
                            parameters.dwSize = sizeof(parameters);
                            parameters.dwChannelGroups = 1;
                            parameters.dwValidParams = DMUS_PORTPARAMS_CHANNELGROUPS;
                            directMusic->CreatePort(guid, &parameters, &port, 0);
                            break;
                        }
                    }
                }
                if (mChannelGroupCount > caps.dwMaxChannelGroups)
                    mChannelGroupCount = caps.dwMaxChannelGroups;
                nativeError = port->SetNumChannelGroups(mChannelGroupCount);
                if (SUCCEEDED(nativeError)) {
                    nativeError = port->Activate(TRUE);
                    if (SUCCEEDED(nativeError)) {
                        nativeError = performance->AddPort(port);
                        if (SUCCEEDED(nativeError)) {
                            for (U32 i = 0; i < mChannelGroupCount && error == keseOK; i++) {
                                nativeError = performance->AssignPChannelBlock(i, port, i + 1);
                                if (FAILED(nativeError)) {
                                    ESRecordNativeError(nativeError);
                                    error = kErrorNative;
                                }
                            }
                            nativeError = directMusic->Activate(TRUE);
                            if (SUCCEEDED(nativeError)) {
                                if (error == keseOK)
                                    result = port;
                                else {
                                    port->Release();
                                    ESGetNativeError();
                                }
                            } else {
                                port->Release();
                                ESRecordNativeError(nativeError);
                                error = kErrorNative;
                            }
                        } else {
                            port->Release();
                            ESRecordNativeError(nativeError);
                            error = kErrorNative;
                        }
                    } else {
                        port->Release();
                        ESRecordNativeError(nativeError);
                        error = kErrorNative;
                    }
                } else {
                    port->Release();
                    ESRecordNativeError(nativeError);
                    error = kErrorNative;
                }
            } else {
                port->Release();
                ESRecordNativeError(nativeError);
                error = kErrorNative;
            }
        } else {
            ESRecordNativeError(nativeError);
            error = kErrorNative;
        }
    } else {
        ESRecordNativeError(nativeError);
        error = kErrorNative;
    }
    mLock->Leave();
    return error;
}

S32 SEConductor::LoadScore(const UWideString &name, S32 &id, bool isReload)
{
    Entry entry;
    IDirectMusicSegment *segment = 0;
    bool isFound = false;
    S32 result = keseOK;
    U32 i;

    mLock->Enter();
    for (i = 0; i < mScores.size() && !isFound; i++)
        isFound = mScores[i].mName == name;
    if (isFound && !isReload) {
        mScores[i - 1].mLoadCount++;
        id = mScores[i - 1].mID;
        result = keseOK;
    } else if (mState == kSEConductorOn) {
        WCHAR path[MAX_PATH];
        DMUS_OBJECTDESC description;
        HRESULT error;

        mbstowcs(path, name, MAX_PATH);
        memset(&description, 0, sizeof(description));
        description.guidClass = CLSID_DirectMusicSegment;
        description.dwSize = sizeof(description);
        wcscpy(description.wszFileName, path);
        description.dwValidData = DMUS_OBJ_CLASS | DMUS_OBJ_FILENAME;
        error = mLoader->GetObject(&description, IID_IDirectMusicSegment, (void **)&segment);
        if (FAILED(error) && error != DMUS_S_PARTIALLOAD) {
            ESRecordNativeError(error);
            result = kErrorNative;
        } else if (SUCCEEDED(segment->SetParam(GUID_Download, 0xffffffff, 0, 0, mPerformance))) {
            SEScore *score = new SEScore(segment, false);
            if (isReload) {
                mScores[i - 1].mScore = score;
                id = mScores[i - 1].mID;
            } else {
                entry.mName = name;
                entry.mID = mNextID;
                entry.mScore = score;
                entry.mLoadCount = 1;
                mScores.push_back(entry);
                mNextID++;
                if (mNextID == -1)
                    mNextID = 0;
                id = entry.mID;
            }
            result = keseOK;
        }
#ifdef PORT
        else
            result = kErrorNative;      // the original says that all is well
#endif
    } else if (!isReload) {
        entry.mName = name;
        entry.mID = mNextID;
        entry.mScore = 0;
        entry.mLoadCount = 1;
        mScores.push_back(entry);
        mNextID++;
        if (mNextID == -1)
            mNextID = 0;
        result = keseOK;
        id = entry.mID;
    }
    mLock->Leave();
    return result;
}

S32 SEConductor::Play(S32 id)
{
    S32 result;

    mLock->Enter();
    SEScore *score = GetScore(id);
    if (mState == kSEConductorOn && score != 0) {
        HRESULT error;
        if (!score->GetIsSecondaryScore())
            error = mPerformance->PlaySegment(score->GetSegment(), DMUS_SEGF_DEFAULT, 0, 0);
        else
            error = mPerformance->PlaySegment(score->GetSegment(), DMUS_SEGF_DEFAULT | DMUS_SEGF_SECONDARY, 0, 0);
        if (SUCCEEDED(error))
            result = keseOK;
        else {
            ESRecordNativeError(error);
            result = kErrorNative;
        }
    } else
        result = keseOK;
    mLock->Leave();
    return result;
}

S32 SEConductor::Queue(S32 id)
{
    S32 result;

    mLock->Enter();
    SEScore *score = GetScore(id);
    if (mState == kSEConductorOn && score != 0) {
        if (!score->GetIsSecondaryScore()) {
            HRESULT error = mPerformance->PlaySegment(score->GetSegment(), DMUS_SEGF_DEFAULT | DMUS_SEGF_QUEUE, 0, 0);
            if (SUCCEEDED(error))
                result = keseOK;
            else {
                ESRecordNativeError(error);
                result = kErrorNative;
            }
        } else
            result = kErrorFailed;
    } else
        result = keseOK;
    mLock->Leave();
    return result;
}

S32 SEConductor::SetChannelGroupCount(U32 count)
{
    S32 result;

    mLock->Enter();
    result = keseOK;
    if (mState == kSEConductorOff) {
        if (count < 1000)
            mChannelGroupCount = count;
        else
            mChannelGroupCount = 1000;
    } else
        result = kErrorRunning;
    mLock->Leave();
    return result;
}

S32 SEConductor::SetConductorState(U32 state)
{
    S32 result;

    mLock->Enter();
    if (state != mState) {
        if (state == kSEConductorOff)
            result = UninitializeConductor();
        else
            result = InitializeConductor();
    } else
        result = keseOK;
    mLock->Leave();
    return result;
}

S32 SEConductor::SetDirectMusicFolder(const UWideString &folder)
{
    S32 result;

    mLock->Enter();
    if (mState == kSEConductorOn) {
        WCHAR path[MAX_PATH];
        mbstowcs(path, folder, MAX_PATH);
        HRESULT error = mLoader->SetSearchDirectory(GUID_DirectMusicAllTypes, path, FALSE);
        if (SUCCEEDED(error))
            result = keseOK;
        else {
            ESRecordNativeError(error);
            result = kErrorNative;
        }
    } else
        result = keseOK;
    mLock->Leave();
    return result;
}

S32 SEConductor::SetIntensity(U32 intensity, bool isForced)
{
    S32 result;
    char grooveLevel;

    mLock->Enter();
    if (intensity != mIntensity || isForced) {
        if (mState == kSEConductorOn) {
            mIntensity = intensity;
            grooveLevel = (char)intensity;
            HRESULT error =
                mPerformance->SetGlobalParam(GUID_PerfMasterGrooveLevel, &grooveLevel, sizeof(grooveLevel));
            if (SUCCEEDED(error))
                result = keseOK;
            else {
                ESRecordNativeError(error);
                result = kErrorNative;
            }
        } else {
#ifdef PORT
            mIntensity = intensity;     // for when it's on again
#else
            mIntensity = 0;
#endif
            result = keseOK;
        }
    } else
        result = keseOK;
    mLock->Leave();
    return result;
}

S32 SEConductor::SetMusicFolder(const UWideString &folder)
{
    S32 result;
    UWideString path(MAX_PATH);

    mLock->Enter();
    mMusicFolder = "";
    path.CopyString(folder, folder.GetLength() - 1);
    if (mState == kSEConductorOn)
        result = SetDirectMusicFolder(path);
    else
        result = keseOK;
    if (result == keseOK)
        mMusicFolder = path;
    mLock->Leave();
    return result;
}

S32 SEConductor::SetReverb(U32 state)
{
    IKsControl *control = 0;
    ULONG returned;
    DWORD effects = 0;

    mLock->Enter();
    if (mState == kSEConductorOn && SUCCEEDED(mPort->QueryInterface(IID_IKsControl, (void **)&control))) {
        KSPROPERTY property;
        memset(&property, 0, sizeof(property));
        property.Set = GUID_DMUS_PROP_Effects;
        property.Id = 0;
        property.Flags = KSPROPERTY_TYPE_GET;
        control->KsProperty(&property, sizeof(property), &effects, sizeof(effects), &returned);
        if (state == 1)
            effects |= DMUS_EFFECT_REVERB;
        else
            effects &= ~DMUS_EFFECT_REVERB;
        memset(&property, 0, sizeof(property));
        property.Set = GUID_DMUS_PROP_Effects;
        property.Id = 0;
        property.Flags = KSPROPERTY_TYPE_SET;
        control->KsProperty(&property, sizeof(property), &effects, sizeof(effects), &returned);
        control->Release();
    }
    mLock->Leave();
    return keseOK;
}

S32 SEConductor::SetReverbStyle(float inGain, float highFrequencyRatio, float mix, float time)
{
    IKsControl *control = 0;
    ULONG returned;

    mLock->Enter();
    if (mState == kSEConductorOn) {
        DMUS_WAVES_REVERB_PARAMS parameters;
        parameters.fInGain = inGain;
        parameters.fHighFreqRTRatio = highFrequencyRatio;
        parameters.fReverbMix = mix;
        parameters.fReverbTime = time;
        if (SUCCEEDED(mPort->QueryInterface(IID_IKsControl, (void **)&control))) {
            KSPROPERTY property;
            memset(&property, 0, sizeof(property));
            property.Set = GUID_DMUS_PROP_WavesReverb;
            property.Id = 0;
            property.Flags = KSPROPERTY_TYPE_SET;
            control->KsProperty(&property, sizeof(property), &parameters, sizeof(parameters), &returned);
            control->Release();
        }
    }
    mLock->Leave();
    return keseOK;
}

S32 SEConductor::SetVolume(float volume)
{
    IKsControl *control = 0;
    ULONG returned;

    mLock->Enter();
    mVolume = volume;
    if (mState == kSEConductorOn) {
        LONG level;             // in hundredths of a decibel
        if (volume > 0.01f) {
#ifdef PORT
            volume = (KEPT)log(volume) * 868.58896f;    // 2000 log10: hundredths of a decibel
#else
            volume = (KEPT)log(volume) * 1000.0f;
#endif
            level = URound(volume);
        } else
            level = -20000;
        if (SUCCEEDED(mPort->QueryInterface(IID_IKsControl, (void **)&control))) {
            KSPROPERTY property;
            memset(&property, 0, sizeof(property));
            property.Set = GUID_DMUS_PROP_Volume;
            property.Id = 0;
            property.Flags = KSPROPERTY_TYPE_SET;
            control->KsProperty(&property, sizeof(property), &level, sizeof(level), &returned);
            control->Release();
        }
    }
    mLock->Leave();
    return keseOK;
}

S32 SEConductor::Stop()
{
    S32 result;

    mLock->Enter();
    if (mState == kSEConductorOn) {
        HRESULT error = mPerformance->Stop(0, 0, 0, 0);
        if (SUCCEEDED(error))
            result = keseOK;
        else {
            ESRecordNativeError(error);
            result = kErrorNative;
        }
    } else
        result = keseOK;
    mLock->Leave();
    return result;
}

S32 SEConductor::TransitionTo(S32 id, U32 command, U32 when)
{
    S32 result;

    mLock->Enter();
    SEScore *score = GetScore(id);
    if (mState == kSEConductorOn) {
        WORD musicCommand;
        U32 flags;
        HRESULT error;

        switch (command) {
        default:
            musicCommand = DMUS_COMMANDT_GROOVE;
            break;
        case kSETransitionEndAndIntro:
            musicCommand = DMUS_COMMANDT_ENDANDINTRO;
            break;
        case kSETransitionEnd:
            musicCommand = DMUS_COMMANDT_END;
            break;
        case kSETransitionIntro:
            musicCommand = DMUS_COMMANDT_INTRO;
            break;
        case kSETransitionBreak:
            musicCommand = DMUS_COMMANDT_BREAK;
            break;
        case kSETransitionFill:
            musicCommand = DMUS_COMMANDT_FILL;
            break;
        }
        switch (when) {
        default:
            flags = DMUS_COMPOSEF_MEASURE;
            break;
        case kSETransitionLong:
            flags = DMUS_COMPOSEF_LONG;
            break;
        case kSETransitionModulate:
            flags = DMUS_COMPOSEF_MODULATE;
            break;
        }
        if (score != 0)
            error = mComposer->AutoTransition(mPerformance, score->GetSegment(), musicCommand, flags, 0, 0, 0, 0);
        else
            error = mComposer->AutoTransition(mPerformance, 0, musicCommand, flags, 0, 0, 0, 0);
        if (SUCCEEDED(error))
            result = keseOK;
        else {
            ESRecordNativeError(error);
            result = kErrorNative;
        }
    } else
        result = keseOK;
    mLock->Leave();
    return result;
}

S32 SEConductor::UninitializeConductor()
{
    mEventHandlerExit->Set();
    mEventHandlerThreadDone->Wait(INFINITE);
    mLock->Enter();
    if (mState == kSEConductorOn) {
        mPerformance->SetNotificationHandle(0, 0);
        TSScheduler::DestroyThread(mEventHandler);
        mPerformance->Stop(0, 0, 0, 0);
        for (U32 i = 0; i < mScores.size(); i++) {
            delete mScores[i].mScore;
            mScores[i].mScore = 0;
        }
        mPerformance->CloseDown();
        if (mPort != 0)
            mPort->Release();
        if (mDirectMusic != 0)
            mDirectMusic->Release();
        if (mLoader != 0)
            mLoader->Release();
        if (mPerformance != 0)
            mPerformance->Release();
        if (mComposer != 0)
            mComposer->Release();
        mPort = 0;
        mDirectMusic = 0;
        mLoader = 0;
        mPerformance = 0;
        mComposer = 0;
        mState = kSEConductorOff;
    }
    mLock->Leave();
    return keseOK;
}

S32 SEConductor::UnloadScore(S32 id)
{
    S32 result = kErrorNotFound;

    mLock->Enter();
    for (U32 i = 0; i < mScores.size(); i++) {
        if (mScores[i].mID == id) {
            SEScore *score = mScores[i].mScore;
            if (id == -1)
                result = kErrorNotFound;
            else if (id == GetCurrentlyPlayingScore())
                result = kErrorRunning;
            else {
                if (mScores[i].mLoadCount == 1) {
                    std::vector<Entry>::iterator where = mScores.begin() + i;
                    mScores.erase(where);
                    delete score;
                } else
                    mScores[i].mLoadCount--;
                result = keseOK;
            }
            break;
        }
    }
    mLock->Leave();
    return result;
}
