// What is left of "Empire Earth\\Empire Earth.cpp" about sounds; the file's name is ours.
#include "../lle/FSFileSpec.h"
#include "../lle/SESoundManager.h"
#include "EESoundObject.h"
#include "EmpireEarth.h"

// Plays a sound file: with ".wav" or ".mp3" after its name, whichever there is, if it has neither.
// The sample and what plays it are -1 if it can't.
void FUN_00534d85(const UString &name, U32 flags, U32 *sample, U32 *instance, bool isOneShot)
{
    FSFileSpec file;                            // not used
    UString path;                               // nor is this
    UString withEnding;
    U32 theSample = -1;
    U32 theInstance = -1;

    if (name.GetLength() > 4
        && (name.GetSubstring(name.GetLength() - 4, 4).EqualsIgnoreCase(".wav", 4)
            || name.GetSubstring(name.GetLength() - 4, 4).EqualsIgnoreCase(".mp3", 4))) {
        theSample = gSoundManager->Load(name, flags, 1);
        if (theSample != -1) {
            theInstance = gSoundManager->Play(theSample, 1.0f, 0.0f, 1.0f, false, NULL);
            if (theInstance == -1) {
                gSoundManager->Unload(theSample);
                theSample = -1;
            } else if (isOneShot == true) {
                gSoundManager->RegisterOneShotSound(theSample, theInstance);
            }
        }
    } else {
        withEnding = name;
        withEnding += ".wav";
        FUN_00534d85(withEnding, flags, &theSample, &theInstance, isOneShot);
        if (theSample == -1) {
            withEnding = name;
            withEnding += ".mp3";
            FUN_00534d85(withEnding, flags, &theSample, &theInstance, isOneShot);
        }
    }
    *sample = theSample;
    *instance = theInstance;
}
