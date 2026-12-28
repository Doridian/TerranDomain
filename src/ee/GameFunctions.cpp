// The other functions of the file that EEVideoModes.cpp is part of; no name of it is left
#include "../lle/ESChecksum.h"
#include "../lle/ErrorSystem.h"
#include "../lle/GEViewport.h"
#include "../lle/SESMInstanceNode.h"
#include "../lle/SESoundManager.h"
#include "../lle/TSLocks.h"
#include "Class_0052aa81.h"
#include "EEGraphicObject.h"
#include "EEPlayer.h"
#include "EERenderObject.h"
#include "EESoundObject.h"
#include "EEUIFMainGame.h"
#include "EEUIManager.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

U32 FUN_0053bb1d(EEPlayer *player, EESoundObject *sound)
{
    U32 instance = (U32)-1;

    if (player == EEWorld::DAT_00918300.GetOwnPlayer() && sound != NULL)
        instance = gSoundManager->Play(sound->GetSound(), sound->GetField_7c(), 0.0f, 1.0f, false, NULL);
    return instance;
}

// Shows a text that programmers want to see: when a game is loaded with a checksum in it, also whether
// the world sums up to the same
void FUN_0053bb63(const UString &text, bool locksWorld, const ESChecksum *checksum)
{
    UWideString message;
    UString sum;
    UString log;
    UString notUsed;
    std::vector<UString> differences;

    message = text;
    if (checksum != NULL) {
        if (locksWorld)
            EEWorld::DAT_00918300.mLock->ReadLock();

        ESChecksum *now = new ESChecksum(checksum->GetIsVerboseMode());

        EEWorld::DAT_00918300.EEWorld::FUN_0053b7e9(*now);
        if (locksWorld)
            EEWorld::DAT_00918300.mLock->ReadUnlock();
        sprintf(sum, " Game state checksum: %u ", now->GetTotalChecksum());
        message += sum;
        if (checksum->Compare(*now, differences)) {
            message += " (checksum OK)";
        } else if (now->GetIsVerboseMode()) {
            message += " (wrong checksum, see error log)";
            log += message;
            log += " (wrong checksum, see following errors)\r\n";
            ESDebugOut((const char *)log);
            for (std::vector<UString>::iterator i = differences.begin(); i != differences.end(); ++i)
                ESDebugOut((const char *)*i);
            ESDebugOut("End checksum errors");
        } else {
            message += " (wrong checksum, game saved in release so extended info not available)";
            log += message;
            ESDebugOut((const char *)log);
        }
        delete now;
    }
    if (gUIManager != NULL)
        gUIManager->GetUnknown12c()->FUN_0064f3c7(message, 0x1c);
}

SESMInstanceNode *FUN_0053bfa4(const GE3DPoint &location, EEGraphicObject *graphic, U32 animation, SESMInstanceNode *sound,
                               U32 frame, bool isNew)
{
    SESMInstanceNode *result = sound;
    EESoundObject *object;
    float volume;
    float pan;
    float pitch;

    if (sound != NULL)
        sound->Reference();
    if (isNew) {
        if (frame == graphic->mField_90[animation])
            object = graphic->mSounds[animation];
        else if (frame == graphic->mField_94[animation])
            object = graphic->mOtherSounds[animation];
        else
            goto done;
        if (object != NULL) {
            if (object->GetSound() == gSoundManager->GetSampleID(sound)) {
                FUN_0062ecd1(object->GetField_7c(), location, &volume, &pan, &pitch, 4.0f);
                if (gSoundManager->GetIsLooping(sound)) {
                    gSoundManager->SetSoundParameters(sound, volume, pan, pitch);
                } else {
                    if (sound != NULL)
                        sound->Dereference();
                    result = gSoundManager->PlayAndReturnReferencedNode(object->GetSound(), volume, pan, pitch, object->IsLooping(), NULL);
                }
            } else {
                gSoundManager->Stop(sound, !gSoundManager->GetIsLooping(sound));
                FUN_0062ecd1(object->GetField_7c(), location, &volume, &pan, &pitch, 4.0f);
                result = gSoundManager->PlayAndReturnReferencedNode(object->GetSound(), volume, pan, pitch, object->IsLooping(), NULL);
            }
        }
    } else if (sound != NULL) {
        U32 sample = gSoundManager->GetSampleID(sound);

        object = graphic->mSounds[animation];
        if (object == NULL || sample != object->GetSound()) {
            object = graphic->mOtherSounds[animation];
            if (object == NULL || sample != object->GetSound())
                object = NULL;
        }
        if (object != NULL) {
            FUN_0062ecd1(object->GetField_7c(), location, &volume, &pan, &pitch, 4.0f);
            gSoundManager->SetSoundParameters(sound, volume, pan, pitch);
        }
    }
done:
    return result;
}

void FUN_0053c193(const GE3DPoint &location, GE3DPoint &result, float &depth)
{
    GE3DPoint inCamera(0.0f, 0.0f, 0.0f);
    GE3DPoint onScreen(0.0f, 0.0f, 0.0f);
    float distance;

    DAT_008d2768.GetCameraInverse().Apply(location, inCamera);
    if (!DAT_00918ea8.mValues.mUnknown5b5)
        DAT_008d2768.NormalizePerspectiveCameraPoint(inCamera, onScreen, distance);
    else
        DAT_008d2768.NormalizeOrthographicCameraPoint(inCamera, onScreen, distance);

    float scale = distance == 0.0f ? 1.0f : 1.0f / distance;

    result.SetX(onScreen.GetX() * scale);
    result.SetY(onScreen.GetY() * scale);
    result.SetZ(onScreen.GetZ() * scale);
    depth = distance;
}
