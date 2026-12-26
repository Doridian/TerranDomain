// EESELoadThread: the thread that loads and saves scenarios for the editor.
// "Empire Earth\Scenario Editor\EESELoadThread.cpp"; Main and the names of the thread's events are the
// original's.
#ifndef EE_EESELOADTHREAD_H
#define EE_EESELOADTHREAD_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"

class EEAQuickSaveLoad;
class EESEAChangeLoadText;
class EEUIFScenarioEditor;
class TSEvent;
class TSThread;
class UIEvent;

// what is posted to the thread (these are our names)
enum {
    kLoadQuit = 0x401,                          // the editor closes: for the menu
    kLoadUnitClass = 0x402,
    kLoadPlayer = 0x403,
    kLoadTestScenario = 0x404,                  // the editor closes: to test the scenario
    kLoadStartGame = 0x405,                     // the editor closes: to play
    kLoadEpochs = 0x406,
    kLoadUnloadEpochs = 0x407,
    kLoadTerrain = 0x408,
    kLoadUnloadTerrain = 0x409,
    kLoadSync = 0x40a,                          // sets mMessageQueueDone
    kLoadProcessEvent = 0x40b,
    kLoadQuickSaveLoad = 0x40c
};

class EESELoadThread {
public:
    EESELoadThread(EEUIFScenarioEditor *inEditor, S32 inThreadPriority);

    static U32 Main(void *inThisPointer);

    void FUN_00563085();                        // these post the messages: kLoadTestScenario
    void FUN_0056309a();                        // kLoadQuit
    void FUN_005630af(UIEvent *event);          // kLoadProcessEvent: when all before it is loaded
    void FUN_005630cc(EEAQuickSaveLoad *action);        // kLoadQuickSaveLoad, likewise
    void FUN_005630e9(U32 terrain);             // kLoadTerrain
    void FUN_0056316a(U32 terrain);             // kLoadUnloadTerrain
    void FUN_005104ad(U32 player, U32 epochs);  // kLoadUnloadEpochs
    void FUN_00563102(U32 player, U32 epochs);  // kLoadEpochs
    void FUN_0056311d(U32 player, bool keepsState);     // kLoadPlayer
    void FUN_0056313a(U32 unitClass, U32 player);       // kLoadUnitClass
    void FUN_00563155();                        // kLoadStartGame

private:
    ~EESELoadThread() { FUN_0056295d(); }

    void FUN_0056295d();                        // what the destructor does
    void FUN_0056298e(U32 player, U32 epochs);  // loads the media of a player's technologies of so many epochs
    void FUN_00562afb(U32 terrain, bool isUnloading);   // of a terrain and the objects that belong to it
    void FUN_00562d07(U32 unitClass, U32 player);       // of a class, whose ghost follows the mouse then
    void FUN_00562f24(U32 message, void *first, void *second);
    void FUN_0056302f(U32 player, bool keepsState);     // makes the player's technologies anew, and clears it away
    void FUN_00563183(U32 player, U32 epochs);          // lets go of what FUN_0056298e loaded

public:
    EEUIFScenarioEditor *mEditor;               // 0  (our name)
    TSThread *mThread;                          // 4
    TSEvent *mThreadCreated;                    // 8
    TSEvent *mThreadDone;                       // c
    TSEvent *mMessageQueueDone;                 // 10
    EESEAChangeLoadText *mText;                 // 14 (our name)
    bool mIsQuitting;                           // 18 (our name)
};

ASSERT_SIZE(EESELoadThread, 0x1c);

#endif
