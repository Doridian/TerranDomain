// Windows' windows without a screen: they have a place, a size and a procedure, and nobody sees them.
#include <map>
#include <string>

#include <imm.h>

#include "Input.h"
#include "Platform.h"

struct Window {
    WNDPROC mProcedure;
    HWND mParent;
    RECT mPlace;
};

static std::map<std::string, WNDCLASSEX> &Classes()
{
    static std::map<std::string, WNDCLASSEX> &sClasses = *new std::map<std::string, WNDCLASSEX>;
    return sClasses;
}

static Window *gMain;                      // the last one made: the game's

static Window *Desktop()
{
    static Window sDesktop = { DefWindowProc, NULL, { 0, 0, 1024, 768 } };
    return &sDesktop;
}

WORD RegisterClassEx(const WNDCLASSEX *kind)
{
    Classes()[kind->lpszClassName] = *kind;
    return (WORD)Classes().size();
}

BOOL UnregisterClass(LPCSTR kind, HINSTANCE) { return Classes().erase(kind) != 0; }

BOOL GetClassInfoEx(HINSTANCE, LPCSTR kind, WNDCLASSEX *info)
{
    std::map<std::string, WNDCLASSEX>::iterator at = Classes().find(kind);
    if (at == Classes().end())
        return FALSE;
    *info = at->second;
    return TRUE;
}

HWND CreateWindowEx(DWORD, LPCSTR kind, LPCSTR, DWORD, int x, int y, int width, int height, HWND parent, HMENU, HINSTANCE,
                    void *)
{
    WNDCLASSEX info;
    if (!GetClassInfoEx(NULL, kind, &info)) {
        PlatformSetLastError(1407);         // no such class
        return NULL;
    }
    Window *window = new Window;
    window->mProcedure = info.lpfnWndProc;
    window->mParent = parent;
    RECT place = { x, y, x + width, y + height };
    window->mPlace = place;
    gMain = window;
    info.lpfnWndProc((HWND)window, WM_CREATE, 0, 0);
    return (HWND)window;
}

BOOL DestroyWindow(HWND window)
{
    if (window == NULL || window == (HWND)Desktop())
        return FALSE;
    ((Window *)window)->mProcedure(window, WM_DESTROY, 0, 0);
    if (gMain == (Window *)window)
        gMain = NULL;
    delete (Window *)window;
    return TRUE;
}

void PlatformSendToWindow(UINT message, WPARAM first, LPARAM second)
{
    if (gMain != NULL)
        gMain->mProcedure((HWND)gMain, message, first, second);
}

LRESULT DefWindowProc(HWND, UINT, WPARAM, LPARAM) { return 0; }
HWND GetDesktopWindow() { return (HWND)Desktop(); }
BOOL AdjustWindowRect(RECT *, DWORD, BOOL) { return TRUE; }        // there are no borders

BOOL GetWindowRect(HWND window, RECT *place)
{
    if (window == NULL)
        return FALSE;
    *place = ((Window *)window)->mPlace;
    return TRUE;
}

BOOL ClientToScreen(HWND window, POINT *point)
{
    if (window == NULL)
        return FALSE;
    point->x += ((Window *)window)->mPlace.left;
    point->y += ((Window *)window)->mPlace.top;
    return TRUE;
}

BOOL SetWindowPos(HWND window, HWND, int x, int y, int width, int height, UINT flags)
{
    if (window == NULL)
        return FALSE;
    RECT &place = ((Window *)window)->mPlace;
    if (flags & SWP_NOMOVE) {
        x = place.left;
        y = place.top;
    }
    RECT wanted = { x, y, x + width, y + height };
    place = wanted;
    return TRUE;
}

BOOL CloseWindow(HWND window) { return window != NULL; }
BOOL RedrawWindow(HWND window, const RECT *, void *, UINT) { return window != NULL; }
HWND SetFocus(HWND window) { return window; }

BOOL GetWindowPlacement(HWND window, WINDOWPLACEMENT *placement)
{
    if (window == NULL)
        return FALSE;
    placement->showCmd = 1;               // neither small nor maximized
    placement->rcNormalPosition = ((Window *)window)->mPlace;
    return TRUE;
}

// Nobody sends a window messages but the program itself, and none of what it sends by this has to be waited for
BOOL PostMessage(HWND window, UINT message, WPARAM first, LPARAM second)
{
    if (window == NULL)
        return FALSE;
    ((Window *)window)->mProcedure(window, message, first, second);
    return TRUE;
}

HHOOK SetWindowsHookEx(int, HOOKPROC, HINSTANCE, DWORD) { return NULL; }
BOOL UnhookWindowsHookEx(HHOOK) { return FALSE; }
LRESULT CallNextHookEx(HHOOK, int, WPARAM, LPARAM) { return 0; }

// --- the pointer and the keys

short GetKeyState(int) { return 0; }
int ShowCursor(BOOL isShown) { return isShown ? 0 : -1; }
HCURSOR SetCursor(HCURSOR) { return NULL; }
HCURSOR LoadCursor(HINSTANCE, LPCSTR) { return NULL; }
HICON LoadIcon(HINSTANCE, LPCSTR) { return NULL; }

// --- the clipboard: nothing on it, and nothing gets there

HGLOBAL GlobalAlloc(UINT, DWORD size)
{
    DWORD *memory = (DWORD *)calloc(1, size + 16);
    *memory = size;
    return (HGLOBAL)(memory + 4);
}

void *GlobalLock(HGLOBAL memory) { return memory; }
BOOL GlobalUnlock(HGLOBAL) { return TRUE; }
DWORD GlobalSize(HGLOBAL memory) { return ((DWORD *)memory)[-4]; }
BOOL OpenClipboard(HWND) { return FALSE; }
BOOL CloseClipboard() { return FALSE; }
BOOL EmptyClipboard() { return FALSE; }
BOOL IsClipboardFormatAvailable(UINT) { return FALSE; }
HANDLE GetClipboardData(UINT) { return NULL; }
HANDLE SetClipboardData(UINT, HANDLE) { return NULL; }

// --- the input of characters by an editor of the system's: there is none

HIMC ImmGetContext(HWND) { return NULL; }
BOOL ImmReleaseContext(HWND, HIMC) { return FALSE; }
BOOL ImmSetOpenStatus(HIMC, BOOL) { return FALSE; }
BOOL ImmNotifyIME(HIMC, DWORD, DWORD, DWORD) { return FALSE; }
LONG ImmGetCompositionString(HIMC, DWORD, void *, DWORD) { return 0; }
DWORD ImmGetCandidateList(HIMC, DWORD, CANDIDATELIST *, DWORD) { return 0; }
