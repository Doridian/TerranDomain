// Windows' fonts and their measures. There is no font behind them yet: a character is half as wide as the font is
// high, and nothing is drawn. The library that docs/PORT.md names takes the place of Measure and ExtTextOutA.
#include <vector>

#include "Gdi.h"

struct Font {
    int mSize;
};

struct DC {
    unsigned char *mPixels;
    unsigned int mWidth;
    unsigned int mHeight;
    unsigned int mBytesPerRow;
    unsigned int mFormat;
    Font *mFont;
    COLORREF mColor;
    COLORREF mBackground;
    int mMode;
};

static Font gDefaultFont = { 16 };

HDC PlatformCreateDC(unsigned char *pixels, unsigned int width, unsigned int height, unsigned int bytesPerRow, unsigned int format)
{
    DC *dc = new DC;
    dc->mPixels = pixels;
    dc->mWidth = width;
    dc->mHeight = height;
    dc->mBytesPerRow = bytesPerRow;
    dc->mFormat = format;
    dc->mFont = &gDefaultFont;
    dc->mColor = 0;
    dc->mBackground = 0xffffff;
    dc->mMode = OPAQUE;
    return (HDC)dc;
}

void PlatformDeleteDC(HDC dc) { delete (DC *)dc; }

// a window's or the screen's: only to measure text with
HDC GetDC(HWND) { return PlatformCreateDC(NULL, 0, 0, 0, 0); }

int ReleaseDC(HWND, HDC dc)
{
    PlatformDeleteDC(dc);
    return 1;
}

HFONT CreateFont(int height, int, int, int, int, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, LPCSTR)
{
    Font *font = new Font;
    font->mSize = height < 0 ? -height : height;
    return (HFONT)font;
}

BOOL DeleteObject(HGDIOBJ object)
{
    if (object == NULL || object == &gDefaultFont)
        return FALSE;
    delete (Font *)object;
    return TRUE;
}

HGDIOBJ SelectObject(HDC dc, HGDIOBJ object)
{
    if (dc == NULL || object == NULL)
        return NULL;
    Font *previous = ((DC *)dc)->mFont;
    ((DC *)dc)->mFont = (Font *)object;
    return previous;
}

HGDIOBJ GetCurrentObject(HDC dc, UINT) { return ((DC *)dc)->mFont; }

COLORREF SetTextColor(HDC dc, COLORREF color)
{
    COLORREF previous = ((DC *)dc)->mColor;
    ((DC *)dc)->mColor = color;
    return previous;
}

COLORREF SetBkColor(HDC dc, COLORREF color)
{
    COLORREF previous = ((DC *)dc)->mBackground;
    ((DC *)dc)->mBackground = color;
    return previous;
}

int SetBkMode(HDC dc, int mode)
{
    int previous = ((DC *)dc)->mMode;
    ((DC *)dc)->mMode = mode;
    return previous;
}

static int WidthOf(const Font *font) { return font->mSize / 2 > 0 ? font->mSize / 2 : 1; }
static int HeightOf(const Font *font) { return font->mSize + (font->mSize + 3) / 4; }

BOOL GetTextMetrics(HDC dc, TEXTMETRIC *metrics)
{
    const Font *font = ((DC *)dc)->mFont;
    memset(metrics, 0, sizeof(*metrics));
    metrics->tmHeight = HeightOf(font);
    metrics->tmAscent = font->mSize;
    metrics->tmDescent = metrics->tmHeight - metrics->tmAscent;
    metrics->tmAveCharWidth = metrics->tmMaxCharWidth = WidthOf(font);
    metrics->tmWeight = FW_NORMAL;
    metrics->tmFirstChar = 0x20;
    metrics->tmLastChar = 0xff;
    return TRUE;
}

BOOL GetTextExtentPoint32(HDC dc, LPCSTR text, int length, SIZE *size)
{
    int characters = 0;
    for (int i = 0; i < length; i++)
        characters += (text[i] & 0xc0) != 0x80;         // UTF-8's first bytes
    size->cx = characters * WidthOf(((DC *)dc)->mFont);
    size->cy = HeightOf(((DC *)dc)->mFont);
    return TRUE;
}

BOOL GetTextExtentPoint32A(HDC dc, LPCSTR text, int length, SIZE *size) { return GetTextExtentPoint32(dc, text, length, size); }

BOOL ExtTextOutA(HDC, int, int, UINT, const RECT *, LPCSTR, UINT, const int *) { return TRUE; }

int GetDeviceCaps(HDC, int what) { return what == LOGPIXELSY ? 96 : 0; }

// --- pictures of the program's own: it has none

HBITMAP LoadBitmap(HINSTANCE, LPCSTR) { return NULL; }
HDC CreateCompatibleDC(HDC) { return PlatformCreateDC(NULL, 0, 0, 0, 0); }
BOOL BitBlt(HDC, int, int, int, int, HDC, int, int, DWORD) { return FALSE; }
HGDIOBJ GetStockObject(int) { return NULL; }
int GetObject(HGDIOBJ, int, void *) { return 0; }
