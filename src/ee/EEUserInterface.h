// EEUserInterface: what other threads tell the user interface, as messages to
// the main thread. It isn't decompiled yet: this is only what others need of it.
#ifndef EE_EEUSERINTERFACE_H
#define EE_EEUSERINTERFACE_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"

class EEAction;
class EESMDialogMessage;
class GEColor;
class TSThread;
class UReferenceCounter;
class UWideString;

class EEUserInterface {
public:
    virtual ~EEUserInterface();

    // a line of a player's, in a colour, shown for so long
    void FUN_00661e91(const GEColor &color, const UWideString &name, const UWideString &text, U32 time, S32);
    void FUN_0066192f(EEAction *action);
    void FUN_00661b3f();
    void FUN_00661b54();                                        // the epoch changed
    void FUN_00661c5e(bool isPaused);
    void FUN_00661c8e();                                        // start loading
    void FUN_00661b69(const EESMDialogMessage &message);        // shows and says it
    void FUN_00661d82();                                        // nobody is speaking any more
    void FUN_00661db4(void *);                                  // the game is saved
    void FUN_00661d61(UReferenceCounter *control);              // its movie ended
    void FUN_00661f79(const UWideString &text, S32);            // a line of the game's messages
    void FUN_00661fd4();                                        // show anew what can be built
    void FUN_00661fe9(U32 player, U32 option);                  // a player's settings changed
    void FUN_00662004();                                        // the game's did
    void FUN_00662019(unsigned short value, bool isLagging);
    void FUN_0066203d(U32 player, U32 percent);                 // of loading
    void FUN_006620a1(float share);                             // so much of it is loaded
    void FUN_00662088(U32 number);                              // a saved group changed
    void FUN_00662165();                                        // show the selected units anew

    unsigned char mUnknown4[0x3c];
    TSThread *mThread;
    unsigned char mUnknown44[0x10];
    U32 mSeed;
    unsigned char mUnknown58[8];
};

ASSERT_SIZE(EEUserInterface, 0x60);

#endif
