#ifndef EE_EEDATAPRELOADING_H
#define EE_EEDATAPRELOADING_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"

#include <vector>

class EEPlayer;
class EETechTreeNode;
class EEUnitClass;
class TSEvent;
class TSThread;

// its messages (our names)
enum {
    kPreLoadQuit = 0x401,
    kPreLoadGame = 0x402,               // whether it is in the game already, and whether the old game goes first
    kPreLoadUnitClass = 0x404,          // the player and the class
    kPreLoadHold = 0x407,               // keeps what comes from now on
    kPreLoadGoOn = 0x408,               // and does it
    kPreLoadFreeUnitClass = 0x409,
    kPreLoadTechnology = 0x40a,         // the player and the technology
    kPreLoadFreeTechnology = 0x40b,
    kPreLoadFinish = 0x40c              // all before it is done
};

// A message that is kept
struct Message_004cee30 {
    U32 mMessage;
    void *mFirst;
    void *mSecond;
};

// The thread that loads models and textures before they are seen, so that nobody
// waits for them. "Empire Earth\Data Pre-Loading Thread\EEDataPreLoading.cpp"; the
// first four fields' names are the original's, from its conditions.
class EEDataPreLoading {
public:
    EEDataPreLoading(S32 inThreadPriority);             // waits until the thread has begun
    virtual ~EEDataPreLoading();

    void FUN_0053a139();                                // has it quit, and waits for its end
    void FUN_004cee7a(bool isLoaded, bool freesOld);    // loads a game
    S32 FUN_004cef0f();                                 // waits until all messages before are done
    void FUN_004ceea3(U32 player, S32 technology);      // the same for what a technology makes
    void FUN_004ceed9(U32 player, S32 technology);
    void FUN_004ceebe(U32 player, U32 unitClass);       // it's to load the media of a class
    void FUN_004ceef4(U32 player, U32 unitClass);       // it's to let go of them

    static U32 Main(void *inThisPointer);

private:
    void FUN_004cea02(U32 message, void *first, void *second);      // does what a message says
    void FUN_004ceb03(EEPlayer *player, EEUnitClass *unitClass, bool isLoading);
    void FUN_004ceb47(EEPlayer *player, EETechTreeNode *node, bool isLoading);
    void FUN_004ceb70(bool isLoaded, bool freesOld);
    void FUN_004cedf2();                                // kPreLoadHold
    void FUN_004cedf7();                                // kPreLoadGoOn
    void FUN_004cee30(U32 message, void *first, void *second);      // keeps it

    TSThread *mThread;                                  // 4
    TSEvent *mThreadCreated;                            // 8
    TSEvent *mThreadDone;                               // c
    TSEvent *mMessageQueueDone;                         // 10 the messages before are worked off
    std::vector<Message_004cee30 *> mHeldMessages;      // 14 (our name) it owns them
    bool mIsQuitting;                                   // 24 (our name)
    bool mIsHolding;                                    // 25 (our name) messages are kept, not done
};

ASSERT_SIZE(EEDataPreLoading, 0x28);

#endif
