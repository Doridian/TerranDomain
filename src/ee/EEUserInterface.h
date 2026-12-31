// EEUserInterface: the thread of the user interface, which is the game's main one.
// "Empire Earth\User Interface Thread\EEUserInterface.cpp"; the names of the locks,
// the event and the thread are the original's (docs/GAMECODE.md).
#ifndef EE_EEUSERINTERFACE_H
#define EE_EEUSERINTERFACE_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UserInterface.h"

#include <deque>
#include <windows.h>

class Class_0052198c;
class Class_005c2cc2;
class EEAction;
class EEAQuickSaveLoad;
class EEAQuickSaveLoad;
class EESMDialogMessage;
class FSFile;
class FSFileSpec;
class GEColor;
class TSCriticalSection;
class TSEvent;
class TSThread;
class UIEntity;
class UIEvent;
class UIForm;
class UReferenceCounter;
class UWideString;

// What the thread is told, by TSThread::Post. The names are ours.
enum {
    kInterfaceQuit = 0x401,                     // as WM_QUIT's 0x12
    kInterfaceSetInput = 0x402,                 // whether it reads the keys and the mouse
    kInterfaceClearMainForm = 0x403,
    kInterfaceEpoch = 0x404,
    kInterfaceStartLoading = 0x407,
    kInterfaceLoadGame = 0x408,
    kInterfaceLoadProgress = 0x40a,
    kInterfaceLoadText = 0x40b,
    kInterfaceQuickSaveLoad = 0x40c,
    kInterfaceSwapForm = 0x40d,
    kInterfaceProcessEvent = 0x40e,
    kInterfaceTestScenario = 0x40f,
    kInterfaceLeaveForMenu = 0x410,
    kInterfaceEditor = 0x411,
    kInterfaceLeaveGame = 0x412,
    kInterfaceStartLoadingEditor = 0x413,
    kInterfacePushForm = 0x414,
    kInterfaceStartGame = 0x415,
    kInterfaceRefillMainForm = 0x416,
    kInterfaceDeleteForm = 0x417,
    kInterfaceChat = 0x418,
    kInterfacePopForm = 0x419,
    kInterfaceScreenshot = 0x41b,
    kInterfaceMovie = 0x41c,
    kInterfaceMovieEnded = 0x41d,
    kInterfaceSetRasterizer = 0x41e,
    kInterfaceOwnCivilization = 0x41f,
    kInterfaceCivilization = 0x420,
    kInterfaceEditorTab = 0x421,
    kInterfaceDialog = 0x422,
    kInterfaceSelection = 0x424,
    kInterfaceUnknown426 = 0x426,
    kInterfacePaused = 0x427,
    kInterfaceRestartGame = 0x428,
    kInterfaceBackToGame = 0x429,
    kInterfaceLeaveLoading = 0x430,
    kInterfaceSync = 0x431,                     // sets mMessageQueueDone
    kInterfaceUnknown432 = 0x432,               // nobody is speaking any more
    kInterfaceSavedGroup = 0x435,
    kInterfacePlayerOption = 0x436,
    kInterfaceGameOptions = 0x437,
    kInterfaceUnknown438 = 0x438,
    kInterfaceXferProgress = 0x439,
    kInterfaceLobbyText = 0x440,
    kInterfaceSearchLobby = 0x441,
    kInterfaceLagging = 0x442,
    kInterfacePlayerProgress = 0x443
};

const U32 kUndoCount = 100;

// one of the thread's (our names)
struct EEInterfaceMessage {
    U32 mMessage;
    void *mFirst;
    void *mSecond;
};

// what to do after a form is deleted (our names)
struct EEFormCallback {
    void (*mFunction)(void *argument);
    void *mArgument;
};

class EEUserInterface {
public:
    EEUserInterface();
    virtual ~EEUserInterface();

    S32 FUN_006603c4(const UString &);                                // its loop, until the game quits
    void FUN_0066192f(EEAction *action);                        // does it in the next turn of the loop
    S32 FUN_0066226d();                                         // undoes the last one, 7 for none
    S32 FUN_00661984();                                         // and does it again
    void FUN_006608d7();                                        // does those that wait

    // each posts a message to the thread
    void FUN_00661aef();                                        // kInterfaceSearchLobby
    void FUN_00661b04(S32 width, bool isWithInterface, bool isOfPostGame);      // kInterfaceScreenshot
    void FUN_00661b3f();                                        // kInterfaceClearMainForm
    void FUN_00661b54();                                        // the epoch changed
    void FUN_00661b69(const EESMDialogMessage &message);        // kInterfaceDialog
    void FUN_00661b9e(U32 tab, U32 group);                      // kInterfaceEditorTab
    void FUN_00661bb9();                                        // kInterfaceTestScenario
    void FUN_00661bce(bool);                                    // kInterfaceBackToGame
    void FUN_00661be9();                                        // kInterfaceLeaveGame
    void FUN_00661bfe(bool isCanceled);                         // kInterfaceLeaveLoading
    void FUN_00661c19();                                        // kInterfaceLeaveForMenu
    S32 FUN_00661c2e(bool isNew);                               // kInterfaceEditor
    void FUN_00661c49();                                        // kInterfaceQuit
    void FUN_00661c5e(bool isPaused);
    void FUN_00661c79();                                        // kInterfaceUnknown426
    void FUN_00661c8e();                                        // start loading
    void FUN_00661cb8(const FSFileSpec &file);                  // kInterfaceLoadGame
    S32 FUN_00661cf8(UIEvent *event, UIEntity *entity);         // kInterfaceProcessEvent
    void FUN_00661d17(const FSFileSpec &movie, UReferenceCounter *control);     // kInterfaceMovie
    void FUN_00661d61(UReferenceCounter *control);              // its movie ended
    void FUN_00661d82();                                        // kInterfaceUnknown432: nobody is speaking any more
    S32 FUN_00661d97(Class_0052198c *civilization, bool);      // kInterfaceCivilization
    S32 FUN_00661db4(UIForm *form);                             // closes forms to this one, or one for NULL
    void FUN_00661dcd(UIForm *form);                            // kInterfacePushForm
    void FUN_00661de6(EEAQuickSaveLoad *action);                // kInterfaceQuickSaveLoad
    void FUN_00661e03(UIForm *form, EEFormCallback *callback);  // kInterfaceDeleteForm
    void FUN_00661e1e();                                        // kInterfaceRestartGame
    void FUN_00661e33();                                        // kInterfaceStartGame
    S32 FUN_00661e48();                                         // kInterfaceOwnCivilization
    S32 FUN_00661e5d(UIForm *form);                             // kInterfaceSwapForm
    void FUN_00661e76(U32 rasterizer, U32 screen);              // kInterfaceSetRasterizer
    // a line of a player's, in a colour, shown for so long
    S32 FUN_00661e91(const GEColor &color, const UWideString &name, const UWideString &text, U32 time, S32 kind);
    void FUN_00661f01(const UWideString &first, const UWideString &second);     // kInterfaceLobbyText
    S32 FUN_00661f79(const UWideString &text, S32);            // a line of the game's messages
    void FUN_00661fd4();                                        // show anew what can be built
    void FUN_00661fe9(U32 player, U32 option);                  // a player's settings changed
    void FUN_00662004();                                        // the game's did
    void FUN_00662019(unsigned short value, bool isLagging);
    void FUN_0066203d(U32 player, U32 percent);                 // of loading
    void FUN_00662058(U32 slot, U32 percent);                   // kInterfaceXferProgress
    void FUN_00662073();                                        // kInterfaceUnknown438
    void FUN_00662088(U32 number);                              // a saved group changed
    void FUN_006620a1(PASSED share);                             // so much of it is loaded
    void FUN_0066214c(S32 string);                              // kInterfaceLoadText
    void FUN_00662165();                                        // show the selected units anew

    void FUN_006622b2();                                        // the graphics thread goes on

    // the Windows messages of the input method go here
    void FUN_006609f6(HWND window);                             // its candidates
    void FUN_00660a89(HWND window);                             // what is being written
    void FUN_00660b90(HWND window);                             // what was written
    void FUN_00661946();                                        // the window of the candidates opens
    void FUN_0065f6ad();                                        // and closes
    void FUN_00661976(HWND window);                             // writing begins
    void FUN_0065f6c2();                                        // and ends

private:
    void FUN_00660c45(U32 message, void *first, void *second);  // one of the thread's messages
    void FUN_00661889();                                        // the keys and the mouse
    S32 FUN_0065ff57();                                         // has the interface drawn
    void FUN_00660819();                                        // the graphics thread stops

    void FUN_0065f21a(U32 rasterizer, U32 screen);              // another renderer
    void FUN_0065f314(U32 width, U32 height, bool isForced, bool);     // another resolution
#ifdef PORT
    void FollowWindow();
#endif
    void FUN_0065f3f0();                                        // the name of the epoch
    void FUN_0065f44e(const UWideString &first, const UWideString &second);
    void FUN_0065f4c6();                                        // the game has loaded: it starts
    void FUN_0065f6cd();                                        // the editor's scenario starts, for a test
    void FUN_0065fa2f(UIForm *form, bool changesResolution);    // the game is over: to this form
    void FUN_0065fb7c();                                        // leaves the game for the menus
    void FUN_0065fc9c();
    void FUN_0065fd21(bool isTested);                           // to the scenario editor
    void FUN_0065ff88(FSFile *file);                            // loads a saved game
    void FUN_006601d9();                                        // starts loading for the editor
    void FUN_00660248();
    void FUN_0066062b(Class_0052198c *civilization, bool, bool isOwn);
    void FUN_006619c9();                                        // the game starts anew
    void FUN_0066218b(U32 value, bool isLagging);
    void FUN_006629cb(S32 string);

    // the queues, each with its lock
    U32 FUN_0065ff35(std::deque<EEAction *> &queue, TSCriticalSection *lock);           // how many there are
    void FUN_0065f9ec(std::deque<EEAction *> &queue, TSCriticalSection *lock);          // empties it
    EEAction *FUN_00660844(std::deque<EEAction *> &queue, TSCriticalSection *lock);     // the last
    EEAction *FUN_0066086a(std::deque<EEAction *> &queue, TSCriticalSection *lock);     // takes the first
    EEAction *FUN_006608a8(std::deque<EEAction *> &queue, TSCriticalSection *lock);     // or the last
    void FUN_0066190a(std::deque<EEAction *> &queue, TSCriticalSection *lock, EEAction *action);

    std::deque<EEAction *> mActions;            // 4
    std::deque<EEAction *> mUndo;               // 18 those that can be undone
    std::deque<EEAction *> mRedo;               // 2c and those that were

public:
    TSThread *mThread;                          // 40

private:
    TSCriticalSection *mActionLock;             // 44
    TSCriticalSection *mUndoLock;               // 48
    TSCriticalSection *mRedoLock;               // 4c
    TSEvent *mMessageQueueDone;                 // 50

public:
    U32 mSeed;                                  // 54 when it was made
    U32 mPlayer;                                // 58 for EEMLoadPercent (our name)
    bool mUnknown5c;                            // 5c
    bool mReadsInput;                           // 5d
    bool mIsSelectionPosted;                    // 5e kInterfaceSelection is on its way
    bool mIsQuitting;                           // 5f
};

ASSERT_SIZE(EEUserInterface, 0x60);

LRESULT CALLBACK FUN_006622dd(HWND window, UINT message, WPARAM first, LPARAM second);     // the game's window's

// shows the scenario's introduction in a game alone, if it has one
void FUN_00662f64();
void FUN_00662f26(const UWideString &text, UWideString &result);    // a text, or the one that a number in it stands for

#endif
