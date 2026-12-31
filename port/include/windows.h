// The part of Win32 that src/ uses, declared by us for the native build (docs/PORT.md): types as wide
// as the original's code relies on, constants by their documented values, functions without a body,
// as what each becomes is the port's to say. tools/portcheck.py counts the calls by the headings
// that begin with "//:". Only what src/ names is here.
#ifndef TD_WINDOWS_H
#define TD_WINDOWS_H

#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

// --- types: 32 bits where Windows' long has 32

typedef int BOOL;
typedef unsigned char BYTE;
typedef unsigned short WORD;
typedef unsigned int DWORD;
typedef unsigned int ULONG;
typedef int LONG;
typedef unsigned int UINT;
typedef char CHAR;
typedef wchar_t WCHAR;
typedef long long LONGLONG;
typedef int HRESULT;
typedef DWORD COLORREF;
typedef uintptr_t WPARAM;
typedef intptr_t LPARAM;
typedef intptr_t LRESULT;
typedef void *LPVOID;
typedef char *LPSTR;
typedef const char *LPCSTR;
typedef void *HANDLE;
typedef void *HGLOBAL;
typedef void *HGDIOBJ;
typedef int (*FARPROC)();

#define TD_HANDLE(name) struct name##__; typedef name##__ *name
TD_HANDLE(HBITMAP);
TD_HANDLE(HBRUSH);
TD_HANDLE(HDC);
TD_HANDLE(HFONT);
TD_HANDLE(HHOOK);
TD_HANDLE(HICON);
TD_HANDLE(HINSTANCE);
TD_HANDLE(HKEY);
TD_HANDLE(HMENU);
TD_HANDLE(HWND);
typedef HINSTANCE HMODULE;
typedef HICON HCURSOR;

#define WINAPI
#define CALLBACK
#define CONST const
#define TRUE 1
#define FALSE 0
#define MAX_PATH 260

#define max(a, b) ((a) > (b) ? (a) : (b))
#define min(a, b) ((a) < (b) ? (a) : (b))
#define __max max
#define __min min

#define LOWORD(value) ((WORD)((uintptr_t)(value) & 0xffff))
#define HIWORD(value) ((WORD)(((uintptr_t)(value) >> 16) & 0xffff))
#define LOBYTE(value) ((BYTE)((uintptr_t)(value) & 0xff))
#define HIBYTE(value) ((BYTE)(((uintptr_t)(value) >> 8) & 0xff))
#define MAKEWORD(low, high) ((WORD)((BYTE)(low) | (WORD)(BYTE)(high) << 8))
#define MAKELONG(low, high) ((LONG)((WORD)(low) | (DWORD)(WORD)(high) << 16))

struct tagRECT { LONG left, top, right, bottom; };
typedef tagRECT RECT;
struct POINT { LONG x, y; };
struct SIZE { LONG cx, cy; };
struct GUID { DWORD Data1; WORD Data2, Data3; BYTE Data4[8]; };
typedef GUID IID;
typedef GUID CLSID;
typedef const GUID &REFGUID;
typedef const GUID &REFIID;
typedef const GUID &REFCLSID;
struct FILETIME { DWORD dwLowDateTime, dwHighDateTime; };
struct SYSTEMTIME { WORD wYear, wMonth, wDayOfWeek, wDay, wHour, wMinute, wSecond, wMilliseconds; };
union LARGE_INTEGER { struct { DWORD LowPart; LONG HighPart; }; LONGLONG QuadPart; };
struct OVERLAPPED;

#define ERROR_SUCCESS 0
#define ERROR_NO_MORE_FILES 18
#define ERROR_FILE_EXISTS 80
#define ERROR_ALREADY_EXISTS 183
#define S_OK 0
#define S_FALSE 1
#define SUCCEEDED(result) ((HRESULT)(result) >= 0)
#define FAILED(result) ((HRESULT)(result) < 0)

// C++ names, not the system's: a program for Windows has both

//: errors
DWORD GetLastError();
void OutputDebugString(LPCSTR text);

//: threads and locks
struct CRITICAL_SECTION { void *mParts[8]; };       // the port's own; no part of it is named in src/
#define INFINITE 0xffffffffu
#define WAIT_OBJECT_0 0
#define WAIT_TIMEOUT 258
#define WAIT_FAILED 0xffffffffu
#define STILL_ACTIVE 259
#define CREATE_SUSPENDED 0x00000004
#define DUPLICATE_SAME_ACCESS 0x00000002
#define THREAD_ALL_ACCESS 0x001f03ff
#define THREAD_PRIORITY_TIME_CRITICAL 15
#define THREAD_PRIORITY_ERROR_RETURN 0x7fffffff
void InitializeCriticalSection(CRITICAL_SECTION *);
void DeleteCriticalSection(CRITICAL_SECTION *);
void EnterCriticalSection(CRITICAL_SECTION *);
void LeaveCriticalSection(CRITICAL_SECTION *);
LONG InterlockedIncrement(LONG *);
LONG InterlockedDecrement(LONG *);
HANDLE CreateEvent(void *, BOOL manual, BOOL set, LPCSTR name);
BOOL SetEvent(HANDLE);
BOOL ResetEvent(HANDLE);
DWORD WaitForSingleObject(HANDLE, DWORD milliseconds);
DWORD WaitForMultipleObjects(DWORD count, const HANDLE *, BOOL all, DWORD milliseconds);
HANDLE CreateMutex(void *, BOOL own, LPCSTR name);
HANDLE CreateThread(void *, DWORD stack, DWORD (*run)(void *), void *what, DWORD flags, DWORD *id);
void ExitThread(DWORD code);
BOOL TerminateThread(HANDLE, DWORD code);
BOOL GetExitCodeThread(HANDLE, DWORD *code);
DWORD SuspendThread(HANDLE);
DWORD ResumeThread(HANDLE);
int GetThreadPriority(HANDLE);
BOOL SetThreadPriority(HANDLE, int);
HANDLE GetCurrentThread();
DWORD GetCurrentThreadId();
HANDLE GetCurrentProcess();
BOOL DuplicateHandle(HANDLE from, HANDLE what, HANDLE to, HANDLE *made, DWORD access, BOOL inherit, DWORD how);
BOOL CloseHandle(HANDLE);

//: time
void Sleep(DWORD milliseconds);
void GetLocalTime(SYSTEMTIME *);
BOOL QueryPerformanceFrequency(LARGE_INTEGER *);
BOOL QueryPerformanceCounter(LARGE_INTEGER *);
LONG CompareFileTime(const FILETIME *, const FILETIME *);

//: files
#define GENERIC_READ 0x80000000u
#define GENERIC_WRITE 0x40000000u
#define FILE_SHARE_READ 0x00000001
#define CREATE_NEW 1
#define OPEN_EXISTING 3
#define FILE_BEGIN 0
#define FILE_CURRENT 1
#define FILE_END 2
#define MOVEFILE_REPLACE_EXISTING 1
#define FILE_ATTRIBUTE_READONLY 0x00000001
#define FILE_ATTRIBUTE_DIRECTORY 0x00000010
#define FILE_ATTRIBUTE_NORMAL 0x00000080
#define FILE_FLAG_SEQUENTIAL_SCAN 0x08000000
#define INVALID_HANDLE_VALUE ((HANDLE)(intptr_t)-1)
#define PAGE_READONLY 0x02
#define SEC_COMMIT 0x08000000
#define FILE_MAP_READ 0x0004
struct WIN32_FIND_DATA {
    DWORD dwFileAttributes;
    FILETIME ftCreationTime, ftLastAccessTime, ftLastWriteTime;
    DWORD nFileSizeHigh, nFileSizeLow, dwReserved0, dwReserved1;
    CHAR cFileName[MAX_PATH], cAlternateFileName[14];
};
struct WIN32_FILE_ATTRIBUTE_DATA {
    DWORD dwFileAttributes;
    FILETIME ftCreationTime, ftLastAccessTime, ftLastWriteTime;
    DWORD nFileSizeHigh, nFileSizeLow;
};
enum GET_FILEEX_INFO_LEVELS { GetFileExInfoStandard };
HANDLE CreateFile(LPCSTR path, DWORD access, DWORD share, void *, DWORD how, DWORD flags, HANDLE);
BOOL ReadFile(HANDLE, void *data, DWORD size, DWORD *done, OVERLAPPED *);
BOOL WriteFile(HANDLE, const void *data, DWORD size, DWORD *done, OVERLAPPED *);
DWORD SetFilePointer(HANDLE, LONG by, LONG *high, DWORD from);
BOOL SetEndOfFile(HANDLE);
DWORD GetFileSize(HANDLE, DWORD *high);
BOOL GetFileTime(HANDLE, FILETIME *made, FILETIME *read, FILETIME *written);
DWORD GetFileAttributes(LPCSTR path);
BOOL GetFileAttributesEx(LPCSTR path, GET_FILEEX_INFO_LEVELS, void *);
BOOL SetFileAttributes(LPCSTR path, DWORD);
BOOL CopyFile(LPCSTR from, LPCSTR to, BOOL keep);
BOOL MoveFileEx(LPCSTR from, LPCSTR to, DWORD flags);
BOOL DeleteFile(LPCSTR path);
BOOL CreateDirectory(LPCSTR path, void *);
BOOL RemoveDirectory(LPCSTR path);
DWORD GetCurrentDirectory(DWORD size, LPSTR path);
DWORD GetTempPath(DWORD size, LPSTR path);
UINT GetTempFileName(LPCSTR directory, LPCSTR prefix, UINT number, LPSTR path);
HANDLE FindFirstFile(LPCSTR pattern, WIN32_FIND_DATA *);
BOOL FindNextFile(HANDLE, WIN32_FIND_DATA *);
BOOL FindClose(HANDLE);
HANDLE CreateFileMapping(HANDLE, void *, DWORD protection, DWORD high, DWORD low, LPCSTR name);
void *MapViewOfFile(HANDLE, DWORD access, DWORD high, DWORD low, DWORD size);
BOOL UnmapViewOfFile(const void *);

//: modules and resources
#define LOAD_WITH_ALTERED_SEARCH_PATH 0x00000008
#define MAKEINTRESOURCE(id) ((LPSTR)(uintptr_t)(WORD)(id))
#define RT_STRING MAKEINTRESOURCE(6)
#define IDC_ARROW MAKEINTRESOURCE(32512)
typedef BOOL (*ENUMRESNAMEPROC)(HMODULE, LPCSTR type, LPSTR name, LPARAM);
typedef BOOL (*ENUMRESLANGPROC)(HMODULE, LPCSTR type, LPCSTR name, WORD language, LPARAM);
HMODULE LoadLibrary(LPCSTR path);
HMODULE LoadLibraryEx(LPCSTR path, HANDLE, DWORD flags);
BOOL FreeLibrary(HMODULE);
FARPROC GetProcAddress(HMODULE, LPCSTR name);
HMODULE GetModuleHandleA(LPCSTR name);
int LoadString(HINSTANCE, UINT id, LPSTR text, int size);
BOOL EnumResourceNames(HMODULE, LPCSTR type, ENUMRESNAMEPROC, LPARAM);
BOOL EnumResourceLanguages(HMODULE, LPCSTR type, LPCSTR name, ENUMRESLANGPROC, LPARAM);
WORD GetUserDefaultLangID();
DWORD GetVersion();

//: registry
// as wide as a pointer by their sign, as src/'s numbers of them become
#define HKEY_CLASSES_ROOT ((HKEY)(intptr_t)(int)0x80000000)
#define HKEY_CURRENT_USER ((HKEY)(intptr_t)(int)0x80000001)
#define HKEY_LOCAL_MACHINE ((HKEY)(intptr_t)(int)0x80000002)
#define HKEY_USERS ((HKEY)(intptr_t)(int)0x80000003)
#define HKEY_CURRENT_CONFIG ((HKEY)(intptr_t)(int)0x80000005)
#define HKEY_DYN_DATA ((HKEY)(intptr_t)(int)0x80000006)
#define KEY_ALL_ACCESS 0x000f003f
#define REG_NONE 0
#define REG_SZ 1
#define REG_DWORD 4
LONG RegOpenKeyEx(HKEY, LPCSTR name, DWORD, DWORD access, HKEY *);
LONG RegCreateKeyEx(HKEY, LPCSTR name, DWORD, LPSTR, DWORD options, DWORD access, void *, HKEY *made, DWORD *how);
LONG RegCloseKey(HKEY);
LONG RegQueryValueEx(HKEY, LPCSTR name, DWORD *, DWORD *type, BYTE *data, DWORD *size);
LONG RegSetValueEx(HKEY, LPCSTR name, DWORD, DWORD type, const BYTE *data, DWORD size);
LONG RegDeleteKey(HKEY, LPCSTR name);
LONG RegDeleteValue(HKEY, LPCSTR name);

//: clipboard
#define CF_TEXT 1
#define GHND 0x0042
HGLOBAL GlobalAlloc(UINT flags, DWORD size);
void *GlobalLock(HGLOBAL);
BOOL GlobalUnlock(HGLOBAL);
DWORD GlobalSize(HGLOBAL);
BOOL OpenClipboard(HWND);
BOOL CloseClipboard();
BOOL EmptyClipboard();
BOOL IsClipboardFormatAvailable(UINT);
HANDLE GetClipboardData(UINT);
HANDLE SetClipboardData(UINT, HANDLE);

//: windows and messages
#define WM_CREATE 0x0001
#define WM_DESTROY 0x0002
#define WM_MOVE 0x0003
#define WM_SIZE 0x0005
#define WM_ACTIVATE 0x0006
#define WM_PAINT 0x000f
#define WM_CLOSE 0x0010
#define WM_QUIT 0x0012
#define WM_ERASEBKGND 0x0014
#define WM_ACTIVATEAPP 0x001c
#define WM_SETCURSOR 0x0020
#define WM_KEYDOWN 0x0100
#define WM_KEYUP 0x0101
#define WM_CHAR 0x0102
#define WM_IME_STARTCOMPOSITION 0x010d
#define WM_IME_ENDCOMPOSITION 0x010e
#define WM_IME_COMPOSITION 0x010f
#define WM_SYSCOMMAND 0x0112
#define WM_IME_SETCONTEXT 0x0281
#define WM_IME_NOTIFY 0x0282
#define WM_IME_CONTROL 0x0283
#define WM_IME_COMPOSITIONFULL 0x0284
#define WM_IME_SELECT 0x0285
#define WM_IME_CHAR 0x0286
#define WM_USER 0x0400
#define WA_INACTIVE 0
#define SIZE_RESTORED 0
#define SIZE_MINIMIZED 1
#define SC_SCREENSAVE 0xf140
#define SC_MONITORPOWER 0xf170
#define PM_REMOVE 0x0001
#define VK_CONTROL 0x11
#define VK_MENU 0x12
#define VK_NUMLOCK 0x90
#define CS_VREDRAW 0x0001
#define CS_HREDRAW 0x0002
#define WS_POPUP 0x80000000u
#define WS_CHILD 0x40000000u
#define WS_VISIBLE 0x10000000u
#define WS_OVERLAPPEDWINDOW 0x00cf0000u
#define WS_EX_TOPMOST 0x00000008
#define WS_EX_TOOLWINDOW 0x00000080
#define SW_SHOWMINIMIZED 2
#define SWP_NOMOVE 0x0002
#define RDW_INVALIDATE 0x0001
#define RDW_ALLCHILDREN 0x0080
#define RDW_UPDATENOW 0x0100
#define RDW_FRAME 0x0400
#define WH_CALLWNDPROC 4
struct tagMSG { HWND hwnd; UINT message; WPARAM wParam; LPARAM lParam; DWORD time; POINT pt; };
typedef tagMSG MSG;
struct CWPSTRUCT { LPARAM lParam; WPARAM wParam; UINT message; HWND hwnd; };
struct WINDOWPLACEMENT { UINT length, flags, showCmd; POINT ptMinPosition, ptMaxPosition; RECT rcNormalPosition; };
typedef LRESULT (*WNDPROC)(HWND, UINT, WPARAM, LPARAM);
typedef LRESULT (*HOOKPROC)(int, WPARAM, LPARAM);
struct WNDCLASSEX {
    UINT cbSize, style;
    WNDPROC lpfnWndProc;
    int cbClsExtra, cbWndExtra;
    HINSTANCE hInstance;
    HICON hIcon;
    HCURSOR hCursor;
    HBRUSH hbrBackground;
    LPCSTR lpszMenuName, lpszClassName;
    HICON hIconSm;
};
WORD RegisterClassEx(const WNDCLASSEX *);
BOOL UnregisterClass(LPCSTR kind, HINSTANCE);
BOOL GetClassInfoEx(HINSTANCE, LPCSTR kind, WNDCLASSEX *);
HWND CreateWindowEx(DWORD more, LPCSTR kind, LPCSTR title, DWORD style, int x, int y, int width, int height, HWND parent,
                    HMENU, HINSTANCE, void *);
BOOL DestroyWindow(HWND);
BOOL CloseWindow(HWND);
BOOL AdjustWindowRect(RECT *, DWORD style, BOOL menu);
BOOL SetWindowPos(HWND, HWND after, int x, int y, int width, int height, UINT flags);
BOOL GetWindowRect(HWND, RECT *);
BOOL GetWindowPlacement(HWND, WINDOWPLACEMENT *);
BOOL RedrawWindow(HWND, const RECT *, void *region, UINT flags);
BOOL ClientToScreen(HWND, POINT *);
HWND GetDesktopWindow();
HWND SetFocus(HWND);
LRESULT DefWindowProc(HWND, UINT, WPARAM, LPARAM);
BOOL GetMessage(MSG *, HWND, UINT first, UINT last);
BOOL PeekMessage(MSG *, HWND, UINT first, UINT last, UINT how);
BOOL TranslateMessage(const MSG *);
LRESULT DispatchMessage(const MSG *);
BOOL PostMessage(HWND, UINT, WPARAM, LPARAM);
BOOL PostThreadMessage(DWORD thread, UINT, WPARAM, LPARAM);
void PostQuitMessage(int code);
HHOOK SetWindowsHookEx(int kind, HOOKPROC, HINSTANCE, DWORD thread);
BOOL UnhookWindowsHookEx(HHOOK);
LRESULT CallNextHookEx(HHOOK, int code, WPARAM, LPARAM);
short GetKeyState(int key);
int ShowCursor(BOOL);
HCURSOR SetCursor(HCURSOR);
HCURSOR LoadCursor(HINSTANCE, LPCSTR);
HICON LoadIcon(HINSTANCE, LPCSTR);

//: GDI
#define ANTIALIASED_QUALITY 4
#define DEFAULT_QUALITY 0
#define DRAFT_QUALITY 1
#define DEFAULT_CHARSET 1
#define DEFAULT_PITCH 0
#define OUT_DEFAULT_PRECIS 0
#define CLIP_DEFAULT_PRECIS 0
#define FW_NORMAL 400
#define FW_BOLD 700
#define LOGPIXELSY 90
#define TRANSPARENT 1
#define OPAQUE 2
#define OBJ_FONT 6
#define BLACK_BRUSH 4
#define NULL_BRUSH 5
#define SRCCOPY 0x00cc0020
#define ETO_CLIPPED 0x0004
#define BI_RGB 0
#define RGB(red, green, blue) ((COLORREF)((BYTE)(red) | (WORD)(BYTE)(green) << 8 | (DWORD)(BYTE)(blue) << 16))
struct PALETTEENTRY { BYTE peRed, peGreen, peBlue, peFlags; };
struct BITMAP { LONG bmType, bmWidth, bmHeight, bmWidthBytes; WORD bmPlanes, bmBitsPixel; void *bmBits; };
#pragma pack(push, 2)
struct BITMAPFILEHEADER { WORD bfType; DWORD bfSize; WORD bfReserved1, bfReserved2; DWORD bfOffBits; };
#pragma pack(pop)
struct BITMAPINFOHEADER {
    DWORD biSize;
    LONG biWidth, biHeight;
    WORD biPlanes, biBitCount;
    DWORD biCompression, biSizeImage;
    LONG biXPelsPerMeter, biYPelsPerMeter;
    DWORD biClrUsed, biClrImportant;
};
struct TEXTMETRIC {
    LONG tmHeight, tmAscent, tmDescent, tmInternalLeading, tmExternalLeading, tmAveCharWidth, tmMaxCharWidth, tmWeight,
        tmOverhang, tmDigitizedAspectX, tmDigitizedAspectY;
    BYTE tmFirstChar, tmLastChar, tmDefaultChar, tmBreakChar, tmItalic, tmUnderlined, tmStruckOut, tmPitchAndFamily,
        tmCharSet;
};
HDC GetDC(HWND);
int ReleaseDC(HWND, HDC);
HDC CreateCompatibleDC(HDC);
BOOL DeleteDC(HDC);
int GetDeviceCaps(HDC, int what);
HGDIOBJ SelectObject(HDC, HGDIOBJ);
HGDIOBJ GetStockObject(int);
HGDIOBJ GetCurrentObject(HDC, UINT kind);
int GetObject(HGDIOBJ, int size, void *);
BOOL DeleteObject(HGDIOBJ);
HBITMAP LoadBitmap(HINSTANCE, LPCSTR);
BOOL BitBlt(HDC, int x, int y, int width, int height, HDC, int fromX, int fromY, DWORD);
HFONT CreateFont(int height, int width, int slant, int turn, int weight, DWORD italic, DWORD underline, DWORD strike,
                 DWORD charset, DWORD precision, DWORD clip, DWORD quality, DWORD pitch, LPCSTR face);
COLORREF SetTextColor(HDC, COLORREF);
COLORREF SetBkColor(HDC, COLORREF);
int SetBkMode(HDC, int);
BOOL GetTextMetrics(HDC, TEXTMETRIC *);
BOOL GetTextExtentPoint32(HDC, LPCSTR text, int length, SIZE *);
BOOL GetTextExtentPoint32A(HDC, LPCSTR text, int length, SIZE *);
BOOL ExtTextOutA(HDC, int x, int y, UINT how, const RECT *, LPCSTR text, UINT length, const int *widths);

//: COM
#define CLSCTX_INPROC 3
HRESULT CoInitialize(void *);
void CoUninitialize();

struct IUnknown {
    virtual HRESULT QueryInterface(REFIID wanted, void **made) = 0;
    virtual ULONG AddRef() = 0;
    virtual ULONG Release() = 0;
};
struct IStream;
extern "C" HRESULT CoCreateInstance(REFCLSID what, IUnknown *outer, DWORD where, REFIID wanted, void **made);
inline BOOL IsEqualGUID(REFGUID a, REFGUID b) { return memcmp(&a, &b, sizeof(GUID)) == 0; }
inline bool operator==(REFGUID a, REFGUID b) { return IsEqualGUID(a, b) != 0; }
inline bool operator!=(REFGUID a, REFGUID b) { return !(a == b); }
#define DEFINE_GUID(name, a, b, c, d0, d1, d2, d3, d4, d5, d6, d7) \
    static const GUID name = { a, b, c, { d0, d1, d2, d3, d4, d5, d6, d7 } }
#define DECLARE_INTERFACE_(name, base) struct name : public base
#define STDMETHOD(name) virtual HRESULT name
#define PURE = 0
#define THIS_
#define THIS void

#endif
