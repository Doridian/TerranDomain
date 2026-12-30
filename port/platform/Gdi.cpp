// Windows' fonts, their measures and the text that they write on a picture
#include "Fonts.h"
#include "PixelFormats.h"

#include "Gdi.h"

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

static Font *GetDefaultFont()
{
    static Font *font = FontOpen("Arial", 16, false, false, false);
    return font;
}

HDC PlatformCreateDC(unsigned char *pixels, unsigned int width, unsigned int height, unsigned int bytesPerRow, unsigned int format)
{
    DC *dc = new DC;
    dc->mPixels = pixels;
    dc->mWidth = width;
    dc->mHeight = height;
    dc->mBytesPerRow = bytesPerRow;
    dc->mFormat = format;
    dc->mFont = GetDefaultFont();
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

// a height below 0 is the em square's, as all of the game's are
HFONT CreateFont(int height, int, int, int, int weight, DWORD isItalic, DWORD isUnderlined, DWORD, DWORD, DWORD, DWORD,
                 DWORD, DWORD, LPCSTR name)
{
    return (HFONT)FontOpen(name, height < 0 ? -height : height, weight >= FW_BOLD, isItalic != 0, isUnderlined != 0);
}

BOOL DeleteObject(HGDIOBJ object)
{
    if (object == NULL || object == GetDefaultFont())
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

BOOL GetTextMetrics(HDC dc, TEXTMETRIC *metrics)
{
    const Font *font = ((DC *)dc)->mFont;
    memset(metrics, 0, sizeof(*metrics));
    metrics->tmAscent = font->mAscent;
    metrics->tmDescent = font->mDescent;
    metrics->tmHeight = font->mAscent + font->mDescent;
    metrics->tmAveCharWidth = font->mAverageWidth;
    metrics->tmMaxCharWidth = font->mWidest;
    metrics->tmWeight = font->mWeight;
    metrics->tmFirstChar = 0x20;
    metrics->tmLastChar = 0xff;
    return TRUE;
}

BOOL GetTextExtentPoint32(HDC dc, LPCSTR text, int length, SIZE *size)
{
    Font *font = ((DC *)dc)->mFont;
    const char *at = text;
    const char *end = at + length;
    size->cx = 0;
    size->cy = font->mAscent + font->mDescent;
    while (at < end)
        size->cx += font->Get(FontNextCharacter(at, end)).mAdvance;
    return TRUE;
}

BOOL GetTextExtentPoint32A(HDC dc, LPCSTR text, int length, SIZE *size) { return GetTextExtentPoint32(dc, text, length, size); }

// A pixel nearer to the colour, by 0 to 255. Its alpha stays.
static void Blend(DC *dc, int x, int y, COLORREF color, unsigned int amount)
{
    unsigned int bytes = PixelBytes(dc->mFormat);
    unsigned char *at = dc->mPixels + (size_t)y * dc->mBytesPerRow + x * bytes;
    unsigned int pixel = 0;
    for (unsigned int i = 0; i < bytes; i++)
        pixel |= (unsigned int)at[i] << 8 * i;
    for (unsigned int i = 0; i < 3; i++) {
        const Channel &channel = kChannels[dc->mFormat][i];
        unsigned int old = ExpandChannel(pixel, channel);
        unsigned int wanted = color >> 8 * i & 255;
        pixel = WithChannel(pixel, channel, (old * (255 - amount) + wanted * amount + 127) / 255);
    }
    for (unsigned int i = 0; i < bytes; i++)
        at[i] = (unsigned char)(pixel >> 8 * i);
}

BOOL ExtTextOutA(HDC context, int x, int y, UINT options, const RECT *clip, LPCSTR text, UINT length, const int *)
{
    DC *dc = (DC *)context;
    Font *font = dc->mFont;
    if (dc->mPixels == NULL || dc->mFormat >= 8)
        return TRUE;
    RECT limit = { 0, 0, (LONG)dc->mWidth, (LONG)dc->mHeight };
    if (clip != NULL && (options & ETO_CLIPPED)) {
        limit.left = max(limit.left, clip->left);
        limit.top = max(limit.top, clip->top);
        limit.right = min(limit.right, clip->right);
        limit.bottom = min(limit.bottom, clip->bottom);
    }
    SIZE size;
    GetTextExtentPoint32(context, text, length, &size);
    if (dc->mMode == OPAQUE) {
        for (int row = max(y, (int)limit.top); row < min(y + (int)size.cy, (int)limit.bottom); row++) {
            for (int column = max(x, (int)limit.left); column < min(x + (int)size.cx, (int)limit.right); column++)
                Blend(dc, column, row, dc->mBackground, 255);
        }
    }
    int line = y + font->mAscent;
    int left = x;
    const char *at = text;
    const char *end = at + length;
    while (at < end) {
        const Letter &letter = font->Get(FontNextCharacter(at, end));
        for (int row = 0; row < letter.mHeight; row++) {
            int toY = line - letter.mTop + row;
            if (toY < limit.top || toY >= limit.bottom)
                continue;
            for (int column = 0; column < letter.mWidth; column++) {
                int toX = x + letter.mLeft + column;
                unsigned int amount = letter.mCoverage[row * letter.mWidth + column];
                if (amount != 0 && toX >= limit.left && toX < limit.right)
                    Blend(dc, toX, toY, dc->mColor, amount);
            }
        }
        x += letter.mAdvance;
    }
    if (font->mIsUnderlined && line + 1 >= limit.top && line + 1 < limit.bottom) {
        for (int column = max(left, (int)limit.left); column < min(x, (int)limit.right); column++)
            Blend(dc, column, line + 1, dc->mColor, 255);
    }
    return TRUE;
}

int GetDeviceCaps(HDC, int what) { return what == LOGPIXELSY ? 96 : 0; }

// --- pictures of the program's own: it has none

HBITMAP LoadBitmap(HINSTANCE, LPCSTR) { return NULL; }
HDC CreateCompatibleDC(HDC) { return PlatformCreateDC(NULL, 0, 0, 0, 0); }
BOOL BitBlt(HDC, int, int, int, int, HDC, int, int, DWORD) { return FALSE; }
HGDIOBJ GetStockObject(int) { return NULL; }
int GetObject(HGDIOBJ, int, void *) { return 0; }
