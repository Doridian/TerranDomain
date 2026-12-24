// The globals of the executable's main source file, "Empire Earth.cpp", which
// makes them when the game starts.
#ifndef EE_EMPIREEARTH_H
#define EE_EMPIREEARTH_H

#include "../common/Types.h"

class RTSPhysics;
class SEConductor;
class SESoundManager;

extern RTSPhysics *gPhysicsThread;     // an EEPhysics
extern SEConductor *DAT_00919844;
extern SESoundManager *gSoundManager;
extern U32 DAT_009193f0;                // the difficulty chosen for a campaign or scenario

#endif
