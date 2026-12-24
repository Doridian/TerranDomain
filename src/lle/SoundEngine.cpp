#include "SoundEngine.h"

#include "ErrorSystem.h"
#include "SECD.h"
#include "SEMixer.h"
#include "UShutdown.h"

// Names of ours, but for SEInitialize.
void InitializeCDs(GEWindow *window);
S32 InitializeMixers(const FSFileSpec &directory, GEWindow *window);
void SEShutdown(bool isNormal);

float gFirstCDVolume;       // what it was, to be restored

S32 SEInitialize(const FSFileSpec &directory, GEWindow *window, bool useCDs)
{
    URegisterShutdown(SEShutdown);
    if (useCDs)
        InitializeCDs(window);
    return InitializeMixers(directory, window);
}

void InitializeCDs(GEWindow *window)
{
    SECDVolumeControl volume;
    AUXCAPS auxCaps;
    MIXERCAPS mixerCaps;
    MIXERLINE destination;
    MIXERLINE source;
    MIXERLINECONTROLS controls;
    MIXERCONTROL control;
    MCI_OPEN_PARMS open;
    SECD *cd;
    U32 i;

    SECD::SetNotificationRecipient(window);
    volume.mType = kSECDNoVolume;
    for (i = 0; i < auxGetNumDevs(); i++) {
        if (auxGetDevCaps(i, &auxCaps, sizeof(auxCaps)) == 0 && auxCaps.wTechnology == AUXCAPS_CDAUDIO) {
            volume.mType = kSECDAuxVolume;
            volume.mAuxDevice = i;
            break;
        }
    }
    if (volume.mType == kSECDNoVolume) {
        for (U32 mixer = 0; mixer < mixerGetNumDevs(); mixer++) {
            if (mixerGetDevCaps(mixer, &mixerCaps, sizeof(mixerCaps)) == 0) {
                for (i = 0; i < mixerCaps.cDestinations; i++) {
                    destination.cbStruct = sizeof(destination);
                    destination.dwDestination = i;
                    if (mixerGetLineInfo((HMIXEROBJ)mixer, &destination, MIXER_GETLINEINFOF_DESTINATION) == 0) {
                        for (U32 j = 0; j < destination.cConnections; j++) {
                            source.cbStruct = sizeof(source);
                            source.dwDestination = i;
                            source.dwSource = j;
                            if (mixerGetLineInfo((HMIXEROBJ)mixer, &source, MIXER_GETLINEINFOF_SOURCE) == 0
                                && source.fdwLine == (MIXERLINE_LINEF_ACTIVE | MIXERLINE_LINEF_SOURCE)
                                && (source.dwComponentType == MIXERLINE_COMPONENTTYPE_SRC_COMPACTDISC
                                    || source.dwComponentType == MIXERLINE_COMPONENTTYPE_SRC_DIGITAL)) {
                                controls.cbStruct = sizeof(controls);
                                controls.dwLineID = source.dwLineID;
                                controls.dwControlType = MIXERCONTROL_CONTROLTYPE_VOLUME;
                                controls.cControls = 1;
                                controls.cbmxctrl = sizeof(control);
                                controls.pamxctrl = &control;
                                if (mixerGetLineControls((HMIXEROBJ)mixer, &controls,
                                                         MIXER_GETLINECONTROLSF_ONEBYTYPE) == 0) {
                                    volume.mType = kSECDMixerVolume;
                                    volume.mDetails.cbStruct = sizeof(volume.mDetails);
                                    volume.mDetails.dwControlID = control.dwControlID;
                                    volume.mDetails.cChannels = 1;
                                    volume.mDetails.cMultipleItems = 0;
                                    volume.mDetails.cbDetails = sizeof(volume.mValue);
                                    volume.mMinimum = control.Bounds.dwMinimum;
                                    volume.mMaximum = control.Bounds.dwMaximum;
                                    volume.mMixer = (HMIXEROBJ)mixer;
                                    break;
                                }
                            }
                        }
                    }
                    if (volume.mType != kSECDNoVolume)
                        break;
                }
            }
            if (volume.mType != kSECDNoVolume)
                break;
        }
    }

    U32 drive = 0;
    while (true) {
        U16 index = (U16)drive;
        open.lpstrDeviceType = (LPCSTR)MAKELONG(MCI_DEVTYPE_CD_AUDIO, index);
        if (mciSendCommand(index, MCI_OPEN, MCI_OPEN_TYPE | MCI_OPEN_TYPE_ID | MCI_WAIT, (DWORD)&open) != 0)
            break;
        cd = new SECD(index, open.wDeviceID, volume);
        drive++;
    }
    if (SECD::GetCount() > 0) {
        SECD::GetCD(0, cd);
        gFirstCDVolume = cd->GetVolume();
    }
}

S32 InitializeMixers(const FSFileSpec &directory, GEWindow *window)
{
    PIMModule *module;
    S32 result = PIMModule::GetFirstModule(directory, kPluginSound, module);
    while (result == keseOK) {
        SEMixer *mixer = new SEMixer(module, window);
        if (!mixer->IsValid())
            delete mixer;
        result = PIMModule::GetNextModule(module);
    }
    if (result == kErrorNoMoreFiles)
        result = SEMixer::GetCount() > 0 ? keseOK : kErrorNotFound;
    return result;
}

void SEShutdown(bool isNormal)
{
    SEMixer *mixer = 0;
    SECD *cd = 0;

    if (SECD::GetCount() > 0) {
        SECD::GetCD(0, cd);
        cd->SetVolume(gFirstCDVolume);
    }
    while (SECD::GetCount() > 0) {
        SECD::GetCD(0, cd);
        delete cd;
    }
    while (SEMixer::GetCount() > 0) {
        SEMixer::GetMixer(0, mixer);
        delete mixer;
    }
}
