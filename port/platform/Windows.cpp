// Windows' windows without a screen: they have a place, a size and a procedure, and nobody sees them.
#include <map>
#include <string>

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
    info.lpfnWndProc((HWND)window, WM_CREATE, 0, 0);
    return (HWND)window;
}

BOOL DestroyWindow(HWND window)
{
    if (window == NULL || window == (HWND)Desktop())
        return FALSE;
    ((Window *)window)->mProcedure(window, WM_DESTROY, 0, 0);
    delete (Window *)window;
    return TRUE;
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
