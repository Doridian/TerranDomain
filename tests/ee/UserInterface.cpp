// The thread of the user interface: its loop, its messages, the window's, and
// the queue of actions. What they call is stood in for: the order and the
// arguments are what matters.
#include "Watch.h"

#include <typeinfo>

#define private public
#include "../../src/lle/ErrorSystem.h"
#include "../../src/lle/FSFileSpec.h"
#include "../../src/lle/GEWindow.h"
#include "../../src/lle/InputSystem.h"
#include "../../src/lle/ISKeyboard.h"
#include "../../src/lle/ISMouse.h"
#include "../../src/lle/SEConductor.h"
#include "../../src/lle/SEMixer.h"
#include "../../src/lle/SESoundManager.h"
#include "../../src/lle/TSLocks.h"
#include "../../src/lle/TSThread.h"
#include "../../src/lle/UIEvent.h"
#include "../../src/lle/UIForm.h"
#include "../../src/lle/UMath.h"
#include "../../src/ee/EEGameState.h"
#include "../../src/ee/Class_005c2cc2.h"
#include "../../src/ee/EEABootClientFromCanceledGame.h"
#include "../../src/ee/EEAQuickSaveLoad.h"
#include "../../src/ee/EEGameOptions.h"
#include "../../src/ee/EEGraphics.h"
#include "../../src/ee/EEMouse.h"
#include "../../src/ee/EEServer.h"
#include "../../src/ee/EESMDialogMessage.h"
#include "../../src/ee/EEUIManager.h"
#include "../../src/ee/EEUserInterface.h"
#include "../../src/ee/RTSMousePointer.h"
#undef private

#include <imm.h>
#pragma comment(lib, "imm32.lib")

const S32 kForms = 6;

// forms, and whatever else the messages point to
static Made<EEUIFMainGame> sForms[kForms];
static UIControl *sControls[0x200];
static Virtuals sVirtuals, sSession, sDevice;
static Made<EEUserInterface> sInterface;
static Made<EEUIManager> sManager;
static Made<EEGraphics> sGraphics;
static Made<EEMouse> sMouse;
static Made<RTSMousePointer> sPointer;
static Made<GEWindow> sWindow;
static Made<TSThread> sThread;
static Made<SESoundManager> sSounds;
static Made<SEMixer> sMixer;
static Made<SEConductor> sMusic;
static Made<EEServer> sServer;

static void PutObject(const void *object)
{
    S32 i;
    for (i = 0; i < kForms && (void *)(EEUIFMainGame *)sForms[i] != object; i++)
        ;
    sTest->Put(object == NULL ? -1 : i);
}

static EEUIFMainGame *RandomObject() { return sForms[sTest->Random(0, kForms - 1)]; }
static EEUIFMainGame *RandomObjectOrNull() { return sTest->OneIn(3) ? NULL : RandomObject(); }

// what a message is given: a small number or an object
static void PutArgument(const void *argument)
{
    if ((U32)argument < 0x10000)
        sTest->Put((U32)argument);
    else
        PutObject(argument);
}

static void WatchLibrary(const char *mangled, void *by)
{
    Replace((U32)GetProcAddress(GetModuleHandle("Low-Level Engine.dll"), mangled), by);
}

static void WatchSystem(const char *library, const char *name, void *by)
{
    Replace((U32)GetProcAddress(LoadLibrary(library), name), by);
}

// --- the library ----------------------------------------------------------------

static UIForm *__fastcall FormByID(UIManager *, int, U32 id)
{
    sTest->Put("form");
    sTest->Put(id);
    return RandomObject();
}

static UIForm *__fastcall CurrentForm(UIManager *, int)
{
    sTest->Put("current form");
    return RandomObject();
}

static S32 PutForm(const char *what, UIForm *form)
{
    sTest->Put(what);
    PutObject(form);
    return sTest->Random(0, 1);
}

static S32 __fastcall SwapForm(UIManager *, int, UIForm *form) { return PutForm("swap", form); }
static S32 __fastcall PushForm(UIManager *, int, UIForm *form) { return PutForm("push", form); }
static S32 __fastcall PopTo(UIManager *, int, UIForm *form) { return PutForm("pop to", form); }
static U32 __fastcall IsVisible(UIManager *, int, UIForm *form) { return PutForm("visible", form); }
static U32 __fastcall IsOnStack(UIManager *, int, UIForm *form) { return PutForm("on stack", form); }

static void __fastcall SetRange(UIControl *bar, int, S32 value)
{
    S32 i;
    for (i = 0; sControls[i] != bar; i++)
        ;
    sTest->Put("bar");
    sTest->Put(i);
    sTest->Put(value);
}

static void __fastcall Dereference(UReferenceCounter *object, int)
{
    sTest->Put("dereference");
    PutObject(object);
}

static void PutEvent(const char *what, UIEvent *event)
{
    sTest->Put(what);
    sTest->Put(typeid(*event).name());
    sTest->Put(event->mReferenceCount);
}

static void __fastcall SetOpen(UIForm *form, int, UIEvent *event)
{
    PutObject(form);
    PutEvent("open", event);
}

static void __fastcall SetClose(UIForm *form, int, UIEvent *event)
{
    PutObject(form);
    PutEvent("close", event);
}

static void __cdecl Verify(const char *file, U32 line, const char *condition)
{
    sTest->Put(file);
    sTest->Put(line);
    sTest->Put(condition);
}

static S32 __fastcall PostMessageTo(TSThread *, int, U32 message, void *first, void *second, bool isImportant)
{
    sTest->Put("post");
    sTest->Put(message);
    PutArgument(first);
    PutArgument(second);
    sTest->Put(isImportant);
    sPointer->mIsShown = false;
    return 0;
}

// which lock it is
static void __fastcall Enter(TSCriticalSection *lock, int) { PutForm("enter", (UIForm *)(void *)lock); }
static void __fastcall Leave(TSCriticalSection *lock, int) { PutForm("leave", (UIForm *)(void *)lock); }

static void WatchManager()
{
    WatchLibrary("?GetFormByID@UIManager@@QBEPAVUIForm@@K@Z", FormByID);
    WatchLibrary("?GetCurrentForm@UIManager@@QBEPAVUIForm@@XZ", CurrentForm);
    WatchLibrary("?SwapForm@UIManager@@QAEJPAVUIForm@@@Z", SwapForm);
    WatchLibrary("?Push@UIManager@@QAEJPAVUIForm@@@Z", PushForm);
    WatchLibrary("?PopTo@UIManager@@QAEJPAVUIForm@@@Z", PopTo);
    WatchLibrary("?Pop@UIManager@@QAEJXZ", Watch("pop", ":r"));
    WatchLibrary("?RedrawAll@UIManager@@QAEXXZ", Watch("redraw", ":v"));
    WatchLibrary("?IsFormVisible@UIManager@@QAE_NPAVUIForm@@@Z", IsVisible);
    WatchLibrary("?IsFormOnStack@UIManager@@QAE_NPAVUIForm@@@Z", IsOnStack);
    WatchLibrary("?SetCurrentRangeValue@UIStatusBar@@QAEXJ@Z", SetRange);
    WatchLibrary("?SetFormOpenEvent@UIForm@@QAEXPAVUIEvent@@@Z", SetOpen);
    WatchLibrary("?SetFormCloseEvent@UIForm@@QAEXPAVUIEvent@@@Z", SetClose);
    WatchLibrary("?Dereference@UReferenceCounter@@QAEXXZ", Dereference);
    WatchLibrary("?ESVerify@@YAXPBDK0@Z", Verify);
    WatchLibrary("?Post@TSThread@@QAEJKPAX0_N@Z", PostMessageTo);
    WatchLibrary("?Enter@TSCriticalSection@@QAEXXZ", Enter);
    WatchLibrary("?Leave@TSCriticalSection@@QAEXXZ", Leave);
    WatchLibrary("?ReadLock@TSReadWriteLock@@QAEXXZ", Watch("read lock", ":v"));
    WatchLibrary("?ReadUnlock@TSReadWriteLock@@QAEXXZ", Watch("read unlock", ":v"));
    WatchLibrary("?WriteLock@TSReadWriteLock@@QAEXXZ", Watch("write lock", ":v"));
    WatchLibrary("?WriteUnlock@TSReadWriteLock@@QAEXXZ", Watch("write unlock", ":v"));
}

// before a side's first case
// Real sleep would be nearly all of a test's time, and say nothing
static void WINAPI Sleeps(DWORD milliseconds)
{
    sTest->Put("sleep");
    sTest->Put((U32)milliseconds);
}

static void Start(Test &t)
{
    sTest = &t;
    WatchSystem("kernel32.dll", "Sleep", Sleeps);
    sInterface.Clear();
    for (S32 i = 0; i < kForms; i++) {
        sForms[i].Clear();
        new (&sForms[i]->mMusicFileName) UWideString("");
    }
}

static void MakeObjects(Test &t)
{
    S32 i;

    for (i = 0; i < kForms; i++) {
        sVirtuals.Give((UIForm *)(EEUIFMainGame *)sForms[i]);
        sForms[i]->mControls = sControls;
        sForms[i]->mUnknown5df = false;
    }
    for (i = 0; i < 0x200; i++)
        sControls[i] = (UIControl *)&sControls[i];
    memset((char *)(EEUserInterface *)sInterface + 0x40, 0, sizeof(EEUserInterface) - 0x40);
    sInterface->mThread = sThread;
    sInterface->mActionLock = (TSCriticalSection *)(void *)(EEUIFMainGame *)sForms[0];
    sInterface->mUndoLock = (TSCriticalSection *)(void *)(EEUIFMainGame *)sForms[1];
    sInterface->mRedoLock = (TSCriticalSection *)(void *)(EEUIFMainGame *)sForms[2];
    sInterface->mReadsInput = t.OneIn(2);
    sInterface->mIsSelectionPosted = t.OneIn(2);
    sManager.Clear();
    sManager->mUnknown12c = RandomObjectOrNull();
    sManager->mUnknown130 = (EEUIFScenarioEditor *)RandomObjectOrNull();
    sManager->mCriticalSection = (TSCriticalSection *)(void *)(EEUIFMainGame *)sForms[3];
    gUIManager = sManager;
    gGraphicsThread = sGraphics;
    gUserInterfaceThread = sInterface;
    gMouse = sMouse;
    gMousePointerThread = sPointer;
    sGraphics->mIsPaused = false;
    sGraphics->mIsMovieShown = t.OneIn(2);
    sPointer->mIsShown = false;
    sMouse->mPointer = 99;
    sSession.Give((U32 *)(EEServer *)sServer);
    DAT_0091984c = (NESynchronousCommunications *)(EEServer *)sServer;
}

// --- the thread's messages ------------------------------------------------------

static S32 __fastcall Pause(RTSGraphics *graphics, int)
{
    sTest->Put("pause");
    graphics->mIsPaused = true;
    return sTest->OneIn(4);
}

static void __fastcall Resume(RTSGraphics *graphics, int)
{
    sTest->Put("resume");
    graphics->mIsPaused = false;
}

static S32 __fastcall PlayMovie(RTSGraphics *graphics, int, const FSFileSpec &, UReferenceCounter *control)
{
    sTest->Put("movie");
    PutObject(control);
    graphics->mIsMovieShown = true;
    return sTest->OneIn(2);
}

static void __fastcall StopMovie(RTSGraphics *graphics, int)
{
    sTest->Put("no movie");
    graphics->mIsMovieShown = false;
}

static void __fastcall PostMovie(EEUserInterface *, int, const FSFileSpec &, UReferenceCounter *control)
{
    sTest->Put("another movie");
    PutObject(control);
}

static void __fastcall PostEvent(EEUserInterface *, int, UIEvent *event, UIEntity *entity)
{
    sTest->Put("post event");
    PutObject(event);
    PutObject(entity);
}

static void __fastcall AddAction(EEUserInterface *, int, EEAction *action)
{
    sTest->Put("action");
    PutObject(action);
    sTest->Put(action->mField_8);
    if ((U32)action < (U32)sForms || (U32)action >= (U32)(sForms + kForms)) {
        sTest->Put(((EEABootClientFromCanceledGame *)action)->mString);
        sTest->Put(((EEABootClientFromCanceledGame *)action)->mField_10);
    } else {
        sTest->Put(((EEAQuickSaveLoad *)action)->mUnknown28);
        sTest->Put(((EEAQuickSaveLoad *)action)->mUnknown1c == &DAT_00917588);
    }
}

static void __cdecl PutLine(const Class_005c2cc2 *line)
{
    sTest->Put("keep");
    sTest->Put(line->mText);
    sTest->Put(line->mKind);
}

static void __fastcall SavedGroup(UIControl *button, int) { SetRange(button, 0, 0); }

static void __cdecl XferProgress(const unsigned char &slot, const unsigned char &percent)
{
    sTest->Put("progress");
    sTest->Put((U32)slot);
    sTest->Put((U32)percent);
}

static void __cdecl FormDeleted(void *argument) { PutForm("deleted", (UIForm *)argument); }

static void __fastcall Screenshot(EEGraphics *, int, EEScreenshot *screenshot)
{
    sTest->Put("screenshot");
    sTest->Put(screenshot->mDone->mIsManuallyReset);
    SetEvent(screenshot->mDone->mHandle);
}

// the static initialisers' threads set events of their own meanwhile
static bool sIsRunning;

static S32 __fastcall SetTheEvent(TSEvent *event, int)
{
    if (event == NULL && sIsRunning)
        sTest->Put("set");
    return event == NULL || SetEvent(event->mHandle) ? 0 : 1;
}

static void WatchThread(Test &t)
{
    WatchManager();
    WatchLibrary("?Set@TSEvent@@QAEJXZ", SetTheEvent);
    WatchLibrary("?Disconnect@NESynchronousClient@@QAEJXZ", Watch("disconnect", ":r"));
    Watch(t, "EEUserInterface::FUN_00660819", ":v");
    Watch(t, "EEUserInterface::FUN_006622b2", ":v");
    Watch(t, "EEUserInterface::FUN_0065f314", "iibb:v");
    Watch(t, "EEUserInterface::FUN_0065f3f0", ":v");
    Watch(t, "EEUserInterface::FUN_0065ff88", "i:v");
    Watch(t, "EEUserInterface::FUN_006629cb", "i:v");
    Watch(t, "EEUserInterface::FUN_0065f6cd", ":v");
    Watch(t, "EEUserInterface::FUN_0065fc9c", ":v");
    Watch(t, "EEUserInterface::FUN_0065fd21", "b:v");
    Watch(t, "EEUserInterface::FUN_0065fb7c", ":v");
    Watch(t, "EEUserInterface::FUN_006601d9", ":v");
    Watch(t, "EEUserInterface::FUN_0065f4c6", ":v");
    Watch(t, "EEUserInterface::FUN_0065f21a", "ii:v");
    Watch(t, "EEUserInterface::FUN_006619c9", ":v");
    Watch(t, "EEUserInterface::FUN_00660248", ":v");
    Watch(t, "EEUserInterface::FUN_0065f44e", "pp:v");
    Watch(t, "EEUserInterface::FUN_0066218b", "ib:v");
    Replace(t, "EEUserInterface::FUN_0066192f", AddAction);
    Replace(t, "EEUserInterface::FUN_00661d17", PostMovie);
    Replace(t, "EEUserInterface::FUN_00661cf8", PostEvent);
    Replace(t, "RTSGraphics::FUN_005103fe", Pause);
    Replace(t, "RTSGraphics::FUN_005104e3", Resume);
    Replace(t, "RTSGraphics::FUN_0051042b", PlayMovie);
    Replace(t, "RTSGraphics::FUN_00510510", StopMovie);
    Replace(t, "EEGraphics::FUN_004ffd79", Screenshot);
    Watch(t, "EERenderObject::FUN_00504e21", "_:v");
    Watch(t, "EERenderObject::FUN_00504daf", "_:v");
    Watch(t, "EEDataPreLoading::FUN_004cee7a", "bb:v");
    Watch(0x5248d4, "nothing", ":v");
    Watch(t, "EEUIFMainGame::FUN_0064df36", "b:v");
    Watch(t, "EEUIFMainGame::FUN_0064e6ea", "lppii:v");
    Replace(t, "FUN_005c2b74", PutLine);
    Watch(t, "EEUIFMainGame::FUN_0064e711", "p:v");
    Watch(0x67e7d2, "leave lobby", "_:v");
    Watch(t, "EEClient::EEClient", ":h");
    Watch(t, "EEUIFMainGame::FUN_006504c2", ":v");
    Watch(t, "EEUIFMainGame::FUN_0064f67d", ":v");
    Watch(t, "EEUIFMainGame::FUN_0064f70d", ":v");
    Watch(t, "EEUIFMainGame::FUN_0064fcfb", ":v");
    Watch(0x58f1e4, "tab", "ii:v");
    Replace(t, "EEUIBSavedGroup::FUN_0063f9c6", SavedGroup);
    Watch(t, "FUN_005cd07d", "_ii:v");
    Watch(t, "FUN_005ce1ec", "_:v");
    Replace(t, "FUN_005ce384", XferProgress);
    Watch(t, "FUN_005cacb8", "_:v");
    sVirtuals.Fill(Watch("delete", "i:v"));
    sVirtuals.Set(1, Watch("event", "pp:v"));
    sSession.Fill(Watch("delete session", "i:v"));
    sMade[0] = (U32)Watch("delete client", "i:v");
    sMade[13] = (U32)Watch("start", ":v");
}

DIFFTEST(InterfaceMessages, "EEUserInterface::FUN_00660c45")
{
    static const U32 kLast = 0x444;
    void (EEUserInterface::*message)(U32, void *, void *);
    void (EEUserInterface::*civilization)(Class_0052198c *, bool, bool);

    t.Function(message);
    Start(t);
    WatchThread(t);
    t.Find("EEUserInterface::FUN_0066062b", civilization);
    Watch(t, "EEUserInterface::FUN_0066062b", "ibb:v");
    Watch(t, "EEUIFScenarioEditor::FUN_0058f1e4", "ii:v");
    while (t.Case(4000)) {
        U32 number = t.OneIn(40) ? WM_QUIT : t.Random(0x3ff, kLast);
        void *first = (void *)t.Random(-1, 5), *second = (void *)t.Random(-1, 5);

        MakeObjects(t);
        switch (number) {
        case kInterfaceQuickSaveLoad:
            ((EEAQuickSaveLoad *)(void *)(first = RandomObject()))->mUnknown28 = false;
            break;
        case kInterfaceSwapForm:
        case kInterfacePushForm:
            first = RandomObject();
            break;
        case kInterfacePopForm:
        case kInterfaceMovieEnded:
            first = RandomObjectOrNull();
            break;
        case kInterfaceProcessEvent:
            first = RandomObject();
            second = RandomObjectOrNull();
            break;
        case kInterfaceDeleteForm: {
            EEFormCallback *callback = new EEFormCallback;
            callback->mFunction = t.OneIn(3) ? NULL : FormDeleted;
            callback->mArgument = RandomObject();
            first = RandomObject();
            second = callback;
            break;
        }
        case kInterfaceScreenshot: {
            EEScreenshot *screenshot = new EEScreenshot;
            screenshot->mWidth = t.Random(-1, 1);
            screenshot->mSurface = (GESurface *)(void *)RandomObject();
            screenshot->mDone = NULL;
            screenshot->mIsOfPostGame = false;
            first = screenshot;
            break;
        }
        case kInterfaceChat: {
            Class_005c2cc2 *line = new Class_005c2cc2;
            line->mText = "text";
            line->mName = "name";
            line->mKind = t.Random(0, 3);
            line->mTime = t.Random(0, 100);
            first = line;
            break;
        }
        case kInterfaceDialog: {
            EESMDialogMessage *dialog = new EESMDialogMessage;
            dialog->mText = "a dialog";
            first = dialog;
            break;
        }
        case kInterfaceMovie:
            first = new FSFileSpec("movie");
            second = RandomObjectOrNull();
            break;
        case kInterfaceLobbyText:
            first = new UWideString("first");
            second = new UWideString("second");
            break;
        case kInterfaceLagging:
        case kInterfacePlayerProgress:
        case kInterfaceSavedGroup:
            first = (void *)t.Random(0, number == kInterfaceLagging ? 5 : 11);
            break;
        }
        if ((number == kInterfaceChat || number == kInterfaceDialog || number == kInterfaceSelection
             || number == kInterfacePaused) && t.OneIn(8))
            gUIManager = NULL;
        if (sManager->mUnknown12c == NULL
            && (number == kInterfaceClearMainForm || number == kInterfaceUnknown426))
            sManager->mUnknown12c = sForms[0];
        EEWorld::DAT_00918300.mUnknownb97 = false;
        sIsRunning = true;
        (sInterface->*message)(number, first, second);
        sIsRunning = false;
        t.Put(sInterface->mReadsInput);
        t.Put(sInterface->mIsSelectionPosted);
        t.Put(sInterface->mIsQuitting);
        t.Put(EEWorld::DAT_00918300.mUnknownb97);
        t.Put(sMouse->mPointer);
        t.Put(DAT_0091984c == (NESynchronousCommunications *)(EEServer *)sServer);
        if (sManager->mUnknown12c != NULL)
            t.Put(sManager->mUnknown12c->mUnknown5df);
    }
}

// --- the form for the civilization's points -------------------------------------

DIFFTEST(CivilizationForm, "EEUserInterface::FUN_0066062b")
{
    void (EEUserInterface::*open)(Class_0052198c *, bool, bool);

    t.Function(open);
    Start(t);
    WatchManager();
    Watch(t, "EEUserInterface::FUN_00660819", ":v");
    Watch(t, "EEUserInterface::FUN_006622b2", ":v");
    Watch(t, "EEGameOptions::FUN_00524ebb", ":b");
    Watch(t, "FUN_00667a8a", "_b:v");
    Watch(t, "FUN_00668d2d", "_:v");
    Watch(t, "FUN_00668d7b", "_ib:v");
    while (t.Case(5000)) {
        S32 i;

        MakeWorld(t);
        MakeObjects(t);
        for (i = 0; i < kForms; i++) {
            char name[2] = { (char)('a' + i), '\0' };
            sForms[i]->mMusicFileName = name;
        }
        EEPlayer *player = EEWorld::DAT_00918300.GetOwnPlayer();
        player->mUnknownb46 = t.OneIn(3);
        player->mUnknownb45 = false;
        EEWorld::DAT_00918300.mOptions.mAllowCustomCivs = t.OneIn(3);
        (sInterface->*open)((Class_0052198c *)t.Random(0, 5), t.OneIn(2), t.OneIn(2));
        for (i = 0; i < kForms; i++)
            t.Put(sForms[i]->mMusicFileName);
        t.Put(player->mUnknownb46);
        t.Put(player->mUnknownb45);
    }
}

// --- the queue of actions -------------------------------------------------------

static void __fastcall DoAction(EEAction *action, int) { PutForm("do", (UIForm *)(void *)action); }

DIFFTEST(ActionQueue, "EEUserInterface::FUN_006608d7")
{
    void (EEUserInterface::*work)();
    void (EEUserInterface::*add)(std::deque<EEAction *> &, TSCriticalSection *, EEAction *);
    EEAction *(EEUserInterface::*take)(std::deque<EEAction *> &, TSCriticalSection *);

    t.Function(work);
    t.Find("EEUserInterface::FUN_0066190a", add);
    Start(t);
    WatchManager();
    t.Find("EEUserInterface::FUN_0066086a", take);
    sVirtuals.Fill(Watch("another", ":v"));
    sVirtuals.Set(1, DoAction);
    while (t.Case(2000)) {
        S32 i;

        MakeObjects(t);
        for (i = 0; i < kForms; i++)
            ((EEAction *)(void *)(EEUIFMainGame *)sForms[i])->mField_8 = t.OneIn(2);
        for (i = t.OneIn(20) ? kUndoCount - sInterface->mUndo.size() : t.Random(0, 2); i > 0; i--)
            (sInterface->*add)(sInterface->mUndo, NULL, (EEAction *)(void *)RandomObject());
        for (i = t.Random(0, 3); i > 0; i--)
            (sInterface->*add)(sInterface->mRedo, NULL, (EEAction *)(void *)RandomObject());
        for (i = t.Random(0, 6); i > 0; i--)
            (sInterface->*add)(sInterface->mActions, NULL, (EEAction *)(void *)RandomObject());
        (sInterface->*work)();
        t.Put(sInterface->mUndo.size());
        t.Put(sInterface->mRedo.size());
        t.Put(sInterface->mActions.size());
        // the oldest three, so that it doesn't grow without end
        for (i = 0; i < 3 && sInterface->mUndo.size() > 0; i++)
            PutObject((sInterface->*take)(sInterface->mUndo, NULL));
    }
}

// --- the loop -------------------------------------------------------------------

static S32 __fastcall Receive(TSThread *, int, U32 &message, void *&first, void *&second)
{
    message = sTest->Random();
    first = (void *)sTest->Random(0, 100);
    second = (void *)sTest->Random(0, 100);
    return sTest->OneIn(3);
}

static void __fastcall TakeMessage(EEUserInterface *interface_, int, U32 message, void *first, void *second)
{
    sTest->Put("message");
    sTest->Put(message);
    sTest->Put((U32)first);
    sTest->Put((U32)second);
    interface_->mIsQuitting = sTest->OneIn(8);
    interface_->mReadsInput = sTest->OneIn(2);
    DAT_0091986c = sTest->OneIn(2);
    gSystem.mTime += sTest->Random(0, 200);
}

static U32 __cdecl Precision() { return sTest->OneIn(2) ? 0x10000 : 0x20000; }
static U32 __cdecl Rounding() { return sTest->Random(0, 1); }

static S32 __fastcall GetString(UResourceFile *, int, S32 id, UWideString &string)
{
    sTest->Put("string");
    sTest->Put(id);
    string = "C";
    return 0;
}

static GESurface *__fastcall PrimarySurface(GERasterizer *, int, U32 screen)
{
    sTest->Put("surface");
    sTest->Put(screen);
    return (GESurface *)(void *)RandomObject();
}

static S32 __fastcall DrawInterface(EEUserInterface *, int)
{
    sTest->Put("draw");
    return sTest->OneIn(8);
}

DIFFTEST(InterfaceLoop, "EEUserInterface::FUN_006603c4")
{
    S32 (EEUserInterface::*loop)(U32);
    static U32 device[4];

    t.Function(loop);
    Start(t);
    WatchManager();
    WatchLibrary("?SetThreadName@TSThread@@SAXKPBD@Z", Watch("thread's name", "_pp:v"));
    WatchLibrary("?Receive@TSThread@@QAEJAAKAAPAX1@Z", Receive);
    WatchLibrary("?UMGetFloatingPointPrecision@@YAKXZ", Precision);
    WatchLibrary("?UMGetFloatingPointRoundingMode@@YAKXZ", Rounding);
    WatchLibrary("?UMSetFloatingPointPrecision@@YAXK@Z", Watch("precision", "_i:v"));
    WatchLibrary("?UMSetFloatingPointRoundingMode@@YAXK@Z", Watch("rounding", "_i:v"));
    WatchLibrary("?GetString@UResourceFile@@QAEJJAAVUWideString@@@Z", GetString);
    WatchLibrary("?GetPrimarySurface@GERasterizer@@QBEPAVGESurface@@K@Z", PrimarySurface);
    Replace(t, "EEUserInterface::FUN_0065ff57", DrawInterface);
    Replace(t, "EEUserInterface::FUN_00660c45", TakeMessage);
    Watch(t, "EEUserInterface::FUN_00661889", ":v");
    Watch(t, "RTSGraphics::FUN_005104c8", "b:v");
    Watch(t, "RTSGraphics::FUN_005104e3", ":v");
    Watch(t, "EECameraControl::FUN_0051ee75", "f:v");
    sDevice.Fill(Watch("device", ":v"));
    sDevice.Give(device);
    gISMouse = (ISMouse *)device;
    gISKeyboard = (ISKeyboard *)device;
    while (t.Case(2000)) {
        MakeObjects(t);
        sInterface->mIsQuitting = t.OneIn(20);
        DAT_0091986c = t.OneIn(2);
        gSystem.mTime = t.GetCase() * 100000;
        t.Put((sInterface->*loop)(0));
    }
}

// --- the window -----------------------------------------------------------------

static BOOL WINAPI Placement(HWND, WINDOWPLACEMENT *placement)
{
    sTest->Put(placement, sizeof(*placement));
    placement->showCmd = sTest->Random(1, 3);
    return TRUE;
}

static void __fastcall KeepMouse(RTSMouse *mouse, int)
{
    sTest->Put("mouse");
    sTest->Put(&mouse->mPosition, sizeof(mouse->mPosition));
}

static S32 __fastcall Translated(UIManager *, int, const char *character, short repeatCount)
{
    sTest->Put("character");
    sTest->Put((U32)(unsigned char)*character);
    sTest->Put((S32)repeatCount);
    return 0;
}

static float __cdecl Volume() { return (float)sTest->Random(0, 9); }

DIFFTEST(Window, "FUN_006622dd")
{
    static const UINT kMessages[] = {
        WM_CREATE, WM_DESTROY, WM_MOVE, WM_SIZE, WM_ACTIVATE, WM_PAINT, WM_CLOSE, WM_ERASEBKGND, WM_ACTIVATEAPP,
        WM_SETCURSOR, WM_KEYDOWN, WM_KEYUP, WM_CHAR, WM_KEYDOWN, WM_KEYUP, WM_CHAR, WM_IME_STARTCOMPOSITION,
        WM_IME_ENDCOMPOSITION, WM_IME_COMPOSITION, WM_SYSCOMMAND, WM_IME_SETCONTEXT, WM_IME_NOTIFY, WM_IME_NOTIFY,
        WM_IME_CONTROL, WM_IME_COMPOSITIONFULL, WM_IME_SELECT, WM_IME_CHAR, 0x3b9, 0x433, 0x434
    };
    static const char kCharacters[] = { '\t', '\x1b', '\b', '\r', 'a', '\n', '\xe4', 0x11, 0x12 };
    LRESULT (CALLBACK *window)(HWND, UINT, WPARAM, LPARAM);
    static U32 device[4];

    t.Function(window);
    Start(t);
    WatchManager();
    WatchSystem("user32.dll", "DefWindowProcA", Watch("default", "iiii:r"));
    WatchSystem("user32.dll", "GetWindowPlacement", Placement);
    WatchSystem("user32.dll", "CloseWindow", Watch("minimise", "i:b"));
    WatchSystem("user32.dll", "GetDesktopWindow", Watch("desktop", ":n"));
    WatchSystem("user32.dll", "RedrawWindow", Watch("redraw window", "iiii:b"));
    WatchSystem("user32.dll", "PostQuitMessage", Watch("quit", "i:v"));
    WatchSystem("user32.dll", "SetCursor", Watch("cursor", "i:n"));
    WatchSystem("user32.dll", "PostMessageA", Watch("post message", "iiii:b"));
    WatchSystem("imm32.dll", "ImmGetContext", Watch("context", "i:u"));
    WatchSystem("imm32.dll", "ImmSetOpenStatus", Watch("open status", "ui:b"));
    WatchSystem("imm32.dll", "ImmReleaseContext", Watch("release", "iu:b"));
    WatchLibrary("?Notify@SECD@@SAXIJ@Z", Watch("notify", "_ii:v"));
    WatchLibrary("?SetMasterVolume@SESoundManager@@QAEJM@Z", Watch("master volume", "f:r"));
    WatchLibrary("?SetVolume@SEConductor@@QAEJM@Z", Watch("music's volume", "f:r"));
    WatchLibrary("?UpdateTranslatedKey@UIManager@@QAEJPBDF@Z", Translated);
    Watch(t, "EEUserInterface::FUN_00661976", "i:v");
    Watch(t, "EEUserInterface::FUN_0065f6c2", ":v");
    Watch(t, "EEUserInterface::FUN_00660b90", "i:v");
    Watch(t, "EEUserInterface::FUN_00660a89", "i:v");
    Watch(t, "EEUserInterface::FUN_00661946", ":v");
    Watch(t, "EEUserInterface::FUN_006609f6", "i:v");
    Watch(t, "EEUserInterface::FUN_0065f6ad", ":v");
    Replace(t, "RTSMouse::FUN_00510dad", KeepMouse);
    Watch(0x67e7cc, "lobby shows", "_:b");
    Watch(0x67e7c6, "in the lobby", "_:b");
    Watch(0x67c58f, "leave the lobby", "_:v");
    Watch(0x4ca0ff, "433", "i:v");
    Watch(0x4ca114, "434", ":v");
    sDevice.Fill(Watch("device", ":v"));
    sDevice.Set(4, Watch("device resumes", ":v"));
    sDevice.Set(6, Watch("device stops", ":v"));
    sDevice.Give(device);
    sSounds->mMixer = sMixer;
    sMixer->mGetVolume = Volume;
    while (t.Case(8000)) {
        UINT message = t.OneIn(50) ? t.Random(0, 0x500) : kMessages[t.Random(0, sizeof(kMessages) / sizeof(UINT) - 1)];
        WPARAM first = t.Random(0, 3);
        LPARAM second = t.OneIn(2) ? t.Random(0, 9) : t.Random();

        MakeObjects(t);
        sInterface->mIsQuitting = t.OneIn(3);
        gISMouse = t.OneIn(5) ? NULL : (ISMouse *)device;
        gISKeyboard = t.OneIn(5) ? NULL : (ISKeyboard *)device;
        if (t.OneIn(5))
            gMouse = NULL;
        if (t.OneIn(5))
            gMousePointerThread = NULL;
        DAT_009197a4 = t.OneIn(5) ? NULL : (GEWindow *)sWindow;
        sWindow->mWidth = t.Random(0, 2000);
        sWindow->mHeight = t.Random(0, 2000);
        gSoundManager = t.OneIn(5) ? NULL : (SESoundManager *)sSounds;
        DAT_00919844 = t.OneIn(5) ? NULL : (SEConductor *)sMusic;
        sMusic->mVolume = t.RandomFloat(0.0f, 1.0f);
        DAT_00919850 = t.OneIn(5) ? NULL : (EEWonNet *)(void *)RandomObject();
        switch (message) {
        case WM_KEYDOWN:
        case WM_KEYUP:
        case WM_CHAR:
            first = (WPARAM)kCharacters[t.Random(0, sizeof(kCharacters) - 1)];
            break;
        case WM_SYSCOMMAND:
            first = t.OneIn(3) ? SC_SCREENSAVE : t.OneIn(2) ? SC_MONITORPOWER : SC_MOVE;
            break;
        case WM_IME_NOTIFY:
            first = t.Random(0, 15);
            break;
        case WM_ACTIVATE:
            first |= t.Random(0, 1) << 16;
            break;
        case 0x433:
            DAT_009197a4 = sWindow;
            break;
        }
        if (message == WM_IME_COMPOSITION)
            second = 1 << t.Random(0, 15);
        if (message == WM_ACTIVATEAPP && gUserInterfaceThread != NULL && t.OneIn(5))
            gUserInterfaceThread = NULL;
        t.Put((S32)window((HWND)7, message, first, second));
    }
}
