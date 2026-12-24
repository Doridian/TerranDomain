// EEPlayer: a player of the game. It isn't decompiled yet: this is only what
// others need of it.
#ifndef EE_EEPLAYER_H
#define EE_EEPLAYER_H

#include "../common/Types.h"
#include "RTSPlayer.h"

class EEActiveGroup;
class EEButtonObject;
class UReferenceCounter;

class EEPlayer : public RTSPlayer {
public:
    void FUN_0055c0a2(S32 object);
    void FUN_00555a56(S32 object, EEButtonObject *button, S32);

    void FUN_0055bb7c(UReferenceCounter *unknown9d8);   // makes it mField_9dc
    void FUN_0055c618();                                // selects nothing

    unsigned char mUnknown468[0x554];
    EEActiveGroup *mSelection;                      // what all machines agree on
    EEActiveGroup *mPredictedSelection;             // with his orders that haven't come back yet
    unsigned char mUnknown9c4[0x14];
    UReferenceCounter *mField_9d8;                  // these two as the selections
    UReferenceCounter *mField_9dc;

    static EEPlayer *DAT_00918374[];                // by its number
};

#endif
