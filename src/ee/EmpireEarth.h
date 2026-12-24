// The globals of the executable's main source file, "Empire Earth.cpp", which
// makes them when the game starts.
#ifndef EE_EMPIREEARTH_H
#define EE_EMPIREEARTH_H

#include "../common/Types.h"

class EEUserInterface;
class NESynchronousCommunications;
class RTSPhysics;
class SEConductor;
class SESoundManager;
class EEUIManager;
class UResourceFile;
class UWideString;

extern RTSPhysics *gPhysicsThread;     // an EEPhysics
extern SEConductor *DAT_00919844;
extern SESoundManager *gSoundManager;
extern S32 DAT_008abc80;                // 2000 as a game starts
extern UResourceFile *gResource;               // the game's strings
extern EEUIManager *gUIManager;
extern UWideString DAT_00919ae8;               // what went wrong while loading or saving
extern U32 DAT_009193f0;                // the difficulty chosen for a campaign or scenario
extern NESynchronousCommunications *DAT_0091984c;   // an EEServer or an EEClient, NULL without a game
extern EEUserInterface *gUserInterfaceThread;

void FUN_005346e4(U32 player, bool alliesToo);  // the computer's players attack him

#endif
