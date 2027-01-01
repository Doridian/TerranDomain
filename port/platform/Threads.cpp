// Windows' threads, events, locks and threads' messages over the standard library.
// first: they aren't meant for windows.h's min and max
#include <chrono>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <system_error>
#include <thread>

#include "Input.h"
#include "Platform.h"

#include <process.h>

// One lock and one signal for all handles: a wait for several is then nothing special. They and what the
// threads have are never destroyed, as threads may still run when the program ends.
// functions: the constructors of the engine's globals come here before ours have run
static std::mutex &TheLock() { static std::mutex &made = *new std::mutex; return made; }
static std::condition_variable &Changed() { static std::condition_variable &made = *new std::condition_variable; return made; }

static thread_local DWORD tLastError;

DWORD GetLastError() { return tLastError; }
void PlatformSetLastError(DWORD error) { tLastError = error; }

// only a debugger sees it in Windows; here who sets TD_DEBUG does
void OutputDebugString(LPCSTR text)
{
    static const bool sIsWanted = getenv("TD_DEBUG") != NULL;
    if (sIsWanted)
        fputs(text, stderr);
}

static BOOL Fail()
{
    tLastError = 6;             // the handle is none, or not one for this
    return FALSE;
}

BOOL CloseHandle(HANDLE handle)
{
    if (handle == NULL || handle == INVALID_HANDLE_VALUE)
        return Fail();
    delete (PlatformHandle *)handle;
    return TRUE;
}

// --- threads

struct Thread {
    Thread() : mID(0), mReferences(1), mCode(STILL_ACTIVE), mPriority(0), mIsSuspended(false) {}

    DWORD mID;
    int mReferences;            // the thread itself and its handles
    DWORD mCode;
    int mPriority;
    bool mIsSuspended;          // before its start only
    std::deque<MSG> mMessages;
};

static std::vector<Thread *> &Threads() { static std::vector<Thread *> &made = *new std::vector<Thread *>; return made; }    // those that run
static DWORD gLastID;
static thread_local Thread *tThread;

static void Release(Thread *thread)
{
    if (--thread->mReferences == 0)
        delete thread;
}

class ThreadHandle : public PlatformHandle {
public:
    ThreadHandle(Thread *thread) : mThread(thread) { mThread->mReferences++; }
    virtual ~ThreadHandle()
    {
        std::lock_guard<std::mutex> lock(TheLock());
        Release(mThread);
    }
    virtual bool Take() { return mThread->mCode != STILL_ACTIVE; }

    Thread *mThread;
};

static ThreadHandle *ThreadOf(HANDLE handle) { return dynamic_cast<ThreadHandle *>((PlatformHandle *)handle); }

static void Register(Thread *thread)
{
    thread->mID = ++gLastID;
    Threads().push_back(thread);
}

// this thread's; one that the layer didn't start, as the first, gets one now
static Thread *Current()
{
    if (tThread == NULL) {
        std::lock_guard<std::mutex> lock(TheLock());
        tThread = new Thread;
        Register(tThread);
    }
    return tThread;
}

DWORD GetCurrentThreadId() { return Current()->mID; }

// DuplicateHandle makes a real one of these
HANDLE GetCurrentThread() { return (HANDLE)(intptr_t)-2; }
HANDLE GetCurrentProcess() { return (HANDLE)(intptr_t)-1; }

BOOL DuplicateHandle(HANDLE, HANDLE what, HANDLE, HANDLE *made, DWORD, BOOL, DWORD)
{
    if (what != GetCurrentThread())
        return Fail();          // nobody asks for another
    Thread *thread = Current();
    std::lock_guard<std::mutex> lock(TheLock());
    *made = (PlatformHandle *)new ThreadHandle(thread);
    return TRUE;
}

static void RunThread(Thread *thread, DWORD (*run)(void *), void *what)
{
    {
        std::unique_lock<std::mutex> lock(TheLock());
        while (thread->mIsSuspended)
            Changed().wait(lock);
    }
    tThread = thread;
    DWORD code = run(what);
    std::lock_guard<std::mutex> lock(TheLock());
    if (thread->mCode == STILL_ACTIVE)
        thread->mCode = code;
    Threads().erase(std::find(Threads().begin(), Threads().end(), thread));
    Release(thread);
    Changed().notify_all();
}

HANDLE CreateThread(void *, DWORD, DWORD (*run)(void *), void *what, DWORD flags, DWORD *id)
{
    Thread *thread = new Thread;
    thread->mIsSuspended = (flags & CREATE_SUSPENDED) != 0;
    ThreadHandle *handle;
    {
        std::lock_guard<std::mutex> lock(TheLock());
        Register(thread);
        handle = new ThreadHandle(thread);
        if (id != NULL)
            *id = thread->mID;
    }
    try {
        std::thread(RunThread, thread, run, what).detach();
    } catch (const std::system_error &) {
        {
            std::lock_guard<std::mutex> lock(TheLock());
            Threads().erase(std::find(Threads().begin(), Threads().end(), thread));
            Release(thread);
        }
        delete handle;
        tLastError = 8;         // not enough memory
        return NULL;
    }
    return (PlatformHandle *)handle;
}

uintptr_t _beginthreadex(void *, unsigned int stack, unsigned int (*run)(void *), void *what, unsigned int flags,
                         unsigned int *id)
{
    return (uintptr_t)CreateThread(NULL, stack, run, what, flags, id);
}

// Only called as the last thing a thread does: it returns, and so ends.
void ExitThread(DWORD code)
{
    Thread *thread = Current();
    std::lock_guard<std::mutex> lock(TheLock());
    thread->mCode = code;
}

void _endthreadex(unsigned int code) { ExitThread(code); }

// A thread can't be stopped from outside, only one that hasn't begun. src/ has functions for it that nobody calls.
BOOL TerminateThread(HANDLE, DWORD) { return Fail(); }
DWORD SuspendThread(HANDLE)
{
    Fail();
    return (DWORD)-1;
}

DWORD ResumeThread(HANDLE handle)
{
    ThreadHandle *thread = ThreadOf(handle);
    if (thread == NULL) {
        Fail();
        return (DWORD)-1;
    }
    std::lock_guard<std::mutex> lock(TheLock());
    DWORD before = thread->mThread->mIsSuspended;
    thread->mThread->mIsSuspended = false;
    Changed().notify_all();
    return before;
}

BOOL GetExitCodeThread(HANDLE handle, DWORD *code)
{
    ThreadHandle *thread = ThreadOf(handle);
    if (thread == NULL)
        return Fail();
    std::lock_guard<std::mutex> lock(TheLock());
    *code = thread->mThread->mCode;
    return TRUE;
}

// remembered, and nothing else: the system divides the time well enough
int GetThreadPriority(HANDLE handle)
{
    ThreadHandle *thread = ThreadOf(handle);
    if (thread != NULL)
        return thread->mThread->mPriority;
    Fail();
    return THREAD_PRIORITY_ERROR_RETURN;
}

BOOL SetThreadPriority(HANDLE handle, int priority)
{
    ThreadHandle *thread = ThreadOf(handle);
    if (thread == NULL)
        return Fail();
    thread->mThread->mPriority = priority;
    return TRUE;
}

// --- a thread's messages. Those of windows aren't here yet

BOOL PostThreadMessage(DWORD id, UINT message, WPARAM first, LPARAM second)
{
    std::lock_guard<std::mutex> lock(TheLock());
    for (size_t i = 0; i < Threads().size(); i++) {
        if (Threads()[i]->mID == id) {
            MSG sent;
            memset(&sent, 0, sizeof(sent));
            sent.message = message;
            sent.wParam = first;
            sent.lParam = second;
            Threads()[i]->mMessages.push_back(sent);
            return TRUE;
        }
    }
    tLastError = 1444;          // no such thread
    return FALSE;
}

BOOL PeekMessage(MSG *message, HWND, UINT, UINT, UINT how)
{
    Thread *thread = Current();
    if (gPlatformPump != NULL)
        gPlatformPump();
    std::lock_guard<std::mutex> lock(TheLock());
    if (thread->mMessages.empty())
        return FALSE;
    *message = thread->mMessages.front();
    if (how & PM_REMOVE)
        thread->mMessages.pop_front();
    return TRUE;
}

// --- events, mutexes and waiting

class EventHandle : public PlatformHandle {
public:
    EventHandle(bool isManual, bool isSet) : mIsManual(isManual), mIsSet(isSet) {}
    virtual bool Take()
    {
        bool result = mIsSet;
        if (!mIsManual)
            mIsSet = false;
        return result;
    }

    bool mIsManual;
    bool mIsSet;
};

HANDLE CreateEvent(void *, BOOL manual, BOOL set, LPCSTR)
{
    return (PlatformHandle *)new EventHandle(manual != FALSE, set != FALSE);
}

static BOOL ChangeEvent(HANDLE handle, bool isSet)
{
    EventHandle *event = dynamic_cast<EventHandle *>((PlatformHandle *)handle);
    if (event == NULL)
        return Fail();
    {
        std::lock_guard<std::mutex> lock(TheLock());
        event->mIsSet = isSet;
    }
    if (isSet)
        Changed().notify_all();
    return TRUE;
}

BOOL SetEvent(HANDLE handle) { return ChangeEvent(handle, true); }
BOOL ResetEvent(HANDLE handle) { return ChangeEvent(handle, false); }

// The game's one mutex only says to a second copy that there is a first; nobody waits for it.
// The game looks at the error to see whether it's running already
HANDLE CreateMutex(void *, BOOL, LPCSTR)
{
    PlatformSetLastError(ERROR_SUCCESS);
    return new PlatformHandle;
}

DWORD PlatformWait(DWORD count, const HANDLE *handles, DWORD milliseconds)
{
    std::chrono::steady_clock::time_point end = std::chrono::steady_clock::now();
    if (milliseconds != INFINITE)
        end += std::chrono::milliseconds(milliseconds);
    std::unique_lock<std::mutex> lock(TheLock());
    for (;;) {
        for (DWORD i = 0; i < count; i++) {
            if (((PlatformHandle *)handles[i])->Take())
                return WAIT_OBJECT_0 + i;
        }
        if (milliseconds == INFINITE)
            Changed().wait(lock);
        else if (std::chrono::steady_clock::now() >= end)
            return WAIT_TIMEOUT;
        else
            Changed().wait_until(lock, end);
    }
}

DWORD WaitForMultipleObjects(DWORD count, const HANDLE *handles, BOOL all, DWORD milliseconds)
{
    if (all && count > 1) {     // nobody does
        Fail();
        return WAIT_FAILED;
    }
    return PlatformWait(count, handles, milliseconds);
}

DWORD WaitForSingleObject(HANDLE handle, DWORD milliseconds) { return PlatformWait(1, &handle, milliseconds); }

// --- locks within the process

typedef char CriticalSectionHoldsMutex[sizeof(CRITICAL_SECTION) >= sizeof(std::recursive_mutex) ? 1 : -1];

static std::recursive_mutex &MutexOf(CRITICAL_SECTION *section) { return *(std::recursive_mutex *)section->mParts; }

void InitializeCriticalSection(CRITICAL_SECTION *section) { new (section->mParts) std::recursive_mutex; }
void DeleteCriticalSection(CRITICAL_SECTION *section) { MutexOf(section).~recursive_mutex(); }
void EnterCriticalSection(CRITICAL_SECTION *section) { MutexOf(section).lock(); }
void LeaveCriticalSection(CRITICAL_SECTION *section) { MutexOf(section).unlock(); }

LONG InterlockedIncrement(LONG *value) { return __atomic_add_fetch(value, 1, __ATOMIC_SEQ_CST); }
LONG InterlockedDecrement(LONG *value) { return __atomic_sub_fetch(value, 1, __ATOMIC_SEQ_CST); }

void PostQuitMessage(int code) { PostThreadMessage(GetCurrentThreadId(), WM_QUIT, code, 0); }

// The window's messages don't come this way: PlatformSendToWindow calls its procedure.
BOOL TranslateMessage(const MSG *) { return FALSE; }
LRESULT DispatchMessage(const MSG *) { return 0; }

// --- COM, which each of the engine's threads starts and ends: nothing uses it here

HRESULT CoInitialize(void *) { return S_OK; }
void CoUninitialize() {}
