#ifndef EE_EEDATAPRELOADING_H
#define EE_EEDATAPRELOADING_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"

#include <vector>

class TSEvent;
class TSThread;

// The thread that loads models and textures before they are seen, so that nobody
// waits for them. "Empire Earth\Data Pre-Loading Thread\EEDataPreLoading.cpp"; the
// first four fields' names are the original's, from its conditions.
class EEDataPreLoading {
public:
    EEDataPreLoading(S32 inThreadPriority);             // waits until the thread has begun
    virtual ~EEDataPreLoading();

    void FUN_0053a139();                                // has it quit, and waits for its end
    void FUN_004cee7a(bool, bool);                      // loads a game
    S32 FUN_004cef0f();                                 // lets go of all, and waits until it has
    void FUN_004ceea3(U32 player, S32 technology);      // the same for what a technology makes
    void FUN_004ceed9(U32 player, S32 technology);
    void FUN_004ceebe(U32 player, U32 unitClass);       // it's to load the media of a class
    void FUN_004ceef4(U32 player, U32 unitClass);       // it's to let go of them

    static U32 Main(void *inThisPointer);

    TSThread *mThread;                                  // 4
    TSEvent *mThreadCreated;                            // 8
    TSEvent *mThreadDone;                               // c
    TSEvent *mMessageQueueDone;                         // 10 the messages before are worked off
    std::vector<U32 *> mUnknown14;                      // 14 it owns them
    bool mIsQuitting;                                   // 24 (our name)
    bool mUnknown25;                                    // 25 messages are only looked through, not done
};

ASSERT_SIZE(EEDataPreLoading, 0x28);

#endif
