#include "SECD.h"

#include "ErrorSystem.h"

#include <algorithm>
#include <string.h>

std::vector<SECD *> SECD::sCDs;
HWND SECD::sWindow;

SECD::SECD(U32 drive, unsigned int device, const SECDVolumeControl &volume)
{
    mDrive = drive;
    mDevice = device;
    memcpy(&mVolume, &volume, sizeof(mVolume));
    mEnd = 0;
    mVolume.mDetails.paDetails = &mVolume.mValue;
    mIsBusy = false;
    sCDs.push_back(this);
    Stop();
}

SECD::~SECD()
{
    Stop();
    std::vector<SECD *>::iterator i = std::find(sCDs.begin(), sCDs.end(), this);
    if (i != sCDs.end())
        sCDs.erase(i);
}

S32 SECD::GetCD(U32 index, SECD *&cd)
{
    if (index < sCDs.size()) {
        cd = sCDs[index];
        return keseOK;
    }
    return kErrorOutOfRange;
}

U32 SECD::GetTrackCount()
{
    U32 count = 0;

    if (!mIsBusy) {
        MCI_SEEK_PARMS seek;
        MCI_SET_PARMS set;
        MCI_STATUS_PARMS status;
        MCIERROR error;

        Stop();
        error = mciSendCommand(mDevice, MCI_SEEK, MCI_SEEK_TO_START, (DWORD)&seek);
        if (error == 0) {
            set.dwTimeFormat = MCI_FORMAT_TMSF;
            error = mciSendCommand(mDevice, MCI_SET, MCI_SET_TIME_FORMAT | MCI_WAIT, (DWORD)&set);
            if (error == 0) {
                status.dwItem = MCI_STATUS_NUMBER_OF_TRACKS;
                error = mciSendCommand(mDevice, MCI_STATUS, MCI_STATUS_ITEM | MCI_WAIT, (DWORD)&status);
                if (error == 0)
                    count = status.dwReturn;
                else
                    ESRecordNativeError(error);
            } else
                ESRecordNativeError(error);
        } else
            ESRecordNativeError(error);
    }
    return count;
}

float SECD::GetVolume()
{
    float volume = 0.0f;

    switch (mVolume.mType) {
    case kSECDNoVolume:
        volume = 0.0f;
        break;
    case kSECDMixerVolume:
        if (mixerGetControlDetails(mVolume.mMixer, &mVolume.mDetails, MIXER_GETCONTROLDETAILSF_VALUE) == 0)
            volume = (float)(mVolume.mValue.dwValue - mVolume.mMinimum) / (float)(mVolume.mMaximum - mVolume.mMinimum);
        else
            volume = 0.0f;
        break;
    case kSECDAuxVolume: {
        DWORD value;
        if (auxGetVolume(mVolume.mAuxDevice, &value) == 0)
            volume = (float)(value & 0xffff) * (1.0f / 65535.0f);
        else
            volume = 0.0f;
        break;
    }
    }
    return volume;
}

void SECD::Notify(unsigned int result, long device)
{
    for (U32 i = 0; i < sCDs.size(); i++) {
        if (sCDs[i]->mDevice == device) {
            SECD *cd = sCDs[i];
            if (result == MCI_NOTIFY_SUCCESSFUL) {
                // it has played to the end: open it anew
                MCI_GENERIC_PARMS close;
                if (mciSendCommand(cd->mDevice, MCI_CLOSE, MCI_WAIT, (DWORD)&close) == 0) {
                    MCI_OPEN_PARMS open;
                    open.lpstrDeviceType = (LPCSTR)MAKELONG(MCI_DEVTYPE_CD_AUDIO, cd->mDrive);
                    if (mciSendCommand(cd->mDrive, MCI_OPEN, MCI_OPEN_TYPE | MCI_OPEN_TYPE_ID | MCI_WAIT,
                                       (DWORD)&open) == 0)
                        cd->mDevice = open.wDeviceID;
                }
            }
            cd->mIsBusy = false;
            return;
        }
    }
}

S32 SECD::Pause()
{
    MCI_GENERIC_PARMS pause;

    MCIERROR error = mciSendCommand(mDevice, MCI_PAUSE, MCI_WAIT, (DWORD)&pause);
    if (error == 0) {
        mIsBusy = false;
        return keseOK;
    }
    ESRecordNativeError(error);
    return kErrorNative;
}

S32 SECD::Play()
{
    if (!mIsBusy) {
        MCI_PLAY_PARMS play;

        play.dwCallback = MAKELONG(sWindow, 0);
        play.dwTo = mEnd;
        MCIERROR error = mciSendCommand(mDevice, MCI_PLAY, MCI_NOTIFY | MCI_TO, (DWORD)&play);
        if (error == 0) {
            mIsBusy = true;
            return keseOK;
        }
        ESRecordNativeError(error);
        return kErrorNative;
    }
    return kErrorRunning;
}

S32 SECD::SeekToTime(const SECDTime &time)
{
    if (!mIsBusy) {
        MCI_SEEK_PARMS seek;
        MCI_SET_PARMS set;
        MCI_STATUS_PARMS status;
        MCIERROR error;

        Stop();
        mciSendCommand(mDevice, MCI_SEEK, MCI_SEEK_TO_START, (DWORD)&seek);
        set.dwTimeFormat = MCI_FORMAT_MSF;
        error = mciSendCommand(mDevice, MCI_SET, MCI_SET_TIME_FORMAT | MCI_WAIT, (DWORD)&set);
        if (error == 0) {
            status.dwItem = MCI_STATUS_LENGTH;
            error = mciSendCommand(mDevice, MCI_STATUS, MCI_STATUS_ITEM | MCI_WAIT, (DWORD)&status);
            if (error == 0) {
                mEnd = status.dwReturn;
                if (time.mMinute < MCI_MSF_MINUTE(mEnd)
                    || (time.mMinute == MCI_MSF_MINUTE(mEnd) && time.mSecond < MCI_MSF_SECOND(mEnd))) {
                    seek.dwTo = MCI_MAKE_MSF(time.mMinute, time.mSecond, 0);
                    error = mciSendCommand(mDevice, MCI_SEEK, MCI_TO | MCI_WAIT, (DWORD)&seek);
                    if (error == 0)
                        return keseOK;
                } else
                    return kErrorFailed;
            }
        }
        ESRecordNativeError(error);
        return kErrorNative;
    }
    return kErrorRunning;
}

S32 SECD::SeekToTrack(U32 track)
{
    if (!mIsBusy) {
        MCI_SEEK_PARMS seek;
        MCI_SET_PARMS set;
        MCI_STATUS_PARMS status;
        MCIERROR error;

        Stop();
        error = mciSendCommand(mDevice, MCI_SEEK, MCI_SEEK_TO_START, (DWORD)&seek);
        if (error == 0) {
            set.dwTimeFormat = MCI_FORMAT_TMSF;
            error = mciSendCommand(mDevice, MCI_SET, MCI_SET_TIME_FORMAT | MCI_WAIT, (DWORD)&set);
            if (error == 0) {
                status.dwItem = MCI_STATUS_NUMBER_OF_TRACKS;
                error = mciSendCommand(mDevice, MCI_STATUS, MCI_STATUS_ITEM | MCI_WAIT, (DWORD)&status);
                if (error == 0) {
                    if (track >= 1 && track <= status.dwReturn) {
                        status.dwTrack = track;
                        status.dwItem = MCI_STATUS_LENGTH;
                        error = mciSendCommand(mDevice, MCI_STATUS, MCI_STATUS_ITEM | MCI_TRACK | MCI_WAIT,
                                               (DWORD)&status);
                        if (error == 0) {
                            mEnd = MCI_MAKE_TMSF(track, MCI_MSF_MINUTE(status.dwReturn),
                                                 MCI_MSF_SECOND(status.dwReturn), MCI_MSF_FRAME(status.dwReturn));
                            seek.dwTo = MCI_MAKE_TMSF(track, 0, 0, 0);
                            error = mciSendCommand(mDevice, MCI_SEEK, MCI_TO | MCI_WAIT, (DWORD)&seek);
                            if (error == 0)
                                return keseOK;
                        }
                    } else
                        return kErrorFailed;
                }
            }
        }
        ESRecordNativeError(error);
        return kErrorNative;
    }
    return kErrorRunning;
}

S32 SECD::SetVolume(float volume)
{
    S32 result = keseOK;
    MMRESULT error;

    switch (mVolume.mType) {
    case kSECDNoVolume:
        result = keseOK;
        break;
    case kSECDMixerVolume:
        if (volume >= 0.0f && volume <= 1.0f) {
            mVolume.mValue.dwValue = (U32)((float)(mVolume.mMaximum - mVolume.mMinimum) * volume) + mVolume.mMinimum;
            error = mixerSetControlDetails(mVolume.mMixer, &mVolume.mDetails, MIXER_SETCONTROLDETAILSF_VALUE);
            if (error != 0) {
                ESRecordNativeError(error);
                result = kErrorNative;
            } else
                result = keseOK;
        } else
            result = kErrorOutOfRange;
        break;
    case kSECDAuxVolume:
        if (volume >= 0.0f && volume <= 1.0f) {
            U16 channel = (U16)(volume * 65535.0f);
            error = auxSetVolume(mVolume.mAuxDevice, MAKELONG(channel, channel));
            if (error != 0) {
                ESRecordNativeError(error);
                result = kErrorNative;
            } else
                result = keseOK;
        } else
            result = kErrorOutOfRange;
        break;
    }
    return result;
}

S32 SECD::Stop()
{
    MCI_GENERIC_PARMS stop;
    MCI_GENERIC_PARMS close;
    MCI_OPEN_PARMS open;

    MCIERROR error = mciSendCommand(mDevice, MCI_STOP, MCI_WAIT, (DWORD)&stop);
    if (error == 0) {
        error = mciSendCommand(mDevice, MCI_CLOSE, MCI_WAIT, (DWORD)&close);
        if (error == 0) {
            open.lpstrDeviceType = (LPCSTR)MAKELONG(MCI_DEVTYPE_CD_AUDIO, mDrive);
            error = mciSendCommand(mDrive, MCI_OPEN, MCI_OPEN_TYPE | MCI_OPEN_TYPE_ID | MCI_WAIT, (DWORD)&open);
            if (error == 0)
                mDevice = open.wDeviceID;
        }
        mIsBusy = false;
        return keseOK;
    }
    ESRecordNativeError(error);
    return kErrorNative;
}
