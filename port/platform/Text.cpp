// VC6's multibyte text functions. The port's text is UTF-8 inside (docs/PORT.md, "Decided"), whatever the
// system's locale is. A byte that isn't UTF-8 counts as a character of its own.
#include "Platform.h"

#include <mbstring.h>

typedef const unsigned char *Text;

static size_t LengthOf(Text at)
{
    size_t length = *at < 0xc2 ? 1 : *at < 0xe0 ? 2 : *at < 0xf0 ? 3 : *at < 0xf5 ? 4 : 1;
    for (size_t i = 1; i < length; i++) {
        if ((at[i] & 0xc0) != 0x80)
            return 1;
    }
    return length;
}

unsigned int _mbsnextc(Text at)
{
    switch (LengthOf(at)) {
    case 2: return (at[0] & 0x1fu) << 6 | (at[1] & 0x3f);
    case 3: return (at[0] & 0x0fu) << 12 | (at[1] & 0x3fu) << 6 | (at[2] & 0x3f);
    case 4: return (at[0] & 0x07u) << 18 | (at[1] & 0x3fu) << 12 | (at[2] & 0x3fu) << 6 | (at[3] & 0x3f);
    default: return *at;
    }
}

// The letters of the languages that the game is sold in: each as many bytes in both cases.
static unsigned int ToLower(unsigned int c)
{
    if ((c >= 'A' && c <= 'Z') || (c >= 0xc0 && c <= 0xde && c != 0xd7) || (c >= 0x391 && c <= 0x3a9) || (c >= 0x410 && c <= 0x42f))
        return c + 0x20;
    if (c >= 0x400 && c <= 0x40f)
        return c + 0x50;
    if ((c >= 0x100 && c <= 0x12f) || (c >= 0x132 && c <= 0x137) || (c >= 0x14a && c <= 0x177))
        return c | 1;
    if ((c >= 0x139 && c <= 0x148) || (c >= 0x179 && c <= 0x17e))
        return c + (c & 1);
    return c;
}

static unsigned int ToUpper(unsigned int c)
{
    if ((c >= 'a' && c <= 'z') || (c >= 0xe0 && c <= 0xfe && c != 0xf7) || (c >= 0x3b1 && c <= 0x3c9 && c != 0x3c2)
        || (c >= 0x430 && c <= 0x44f))
        return c - 0x20;
    if (c >= 0x450 && c <= 0x45f)
        return c - 0x50;
    if ((c >= 0x100 && c <= 0x12f) || (c >= 0x132 && c <= 0x137) || (c >= 0x14a && c <= 0x177))
        return c & ~1u;
    if ((c >= 0x139 && c <= 0x148) || (c >= 0x179 && c <= 0x17e))
        return c - !(c & 1);
    return c;
}

static unsigned char *Convert(unsigned char *text, unsigned int (*convert)(unsigned int))
{
    for (unsigned char *at = text; *at != 0;) {
        size_t length = LengthOf(at);
        if (length == 1 && *at < 0x80) {
            *at = (unsigned char)convert(*at);
        } else if (length == 2) {
            unsigned int c = convert(_mbsnextc(at));
            at[0] = (unsigned char)(0xc0 | c >> 6);
            at[1] = (unsigned char)(0x80 | (c & 0x3f));
        }
        at += length;
    }
    return text;
}

unsigned char *_mbslwr(unsigned char *text) { return Convert(text, ToLower); }
unsigned char *_mbsupr(unsigned char *text) { return Convert(text, ToUpper); }

int _ismbcdigit(unsigned int c) { return c >= '0' && c <= '9'; }
int _ismbcspace(unsigned int c) { return c == ' ' || (c >= '\t' && c <= '\r'); }
int _ismbblead(unsigned int byte) { return byte >= 0xc2 && byte < 0xf5; }

static int Compare(Text a, Text b, size_t characters, size_t bytes, bool ignoreCase)
{
    Text start = a;
    for (; characters > 0 && (size_t)(a - start) < bytes; characters--) {
        unsigned int x = _mbsnextc(a);
        unsigned int y = _mbsnextc(b);
        if (ignoreCase) {
            x = ToLower(x);
            y = ToLower(y);
        }
        if (x != y)
            return x < y ? -1 : 1;
        if (x == 0)
            return 0;
        a += LengthOf(a);
        b += LengthOf(b);
    }
    return 0;
}

int _mbscmp(Text a, Text b) { return Compare(a, b, (size_t)-1, (size_t)-1, false); }
int _mbsicmp(Text a, Text b) { return Compare(a, b, (size_t)-1, (size_t)-1, true); }
int _mbsncmp(Text a, Text b, size_t characters) { return Compare(a, b, characters, (size_t)-1, false); }
int _mbsnbcmp(Text a, Text b, size_t bytes)
{
    int result = strncmp((const char *)a, (const char *)b, bytes);
    return result < 0 ? -1 : result > 0;
}
int _mbsnbicmp(Text a, Text b, size_t bytes) { return Compare(a, b, (size_t)-1, bytes, true); }

unsigned char *_mbsinc(Text at) { return (unsigned char *)at + LengthOf(at); }

unsigned char *_mbsninc(Text at, size_t characters)
{
    for (; characters > 0 && *at != 0; characters--)
        at += LengthOf(at);
    return (unsigned char *)at;
}

unsigned char *_mbsdec(Text text, Text at)
{
    if (at <= text)
        return NULL;
    Text before = at - 1;
    while (before > text && at - before < 4 && (*before & 0xc0) == 0x80)
        before--;
    return (unsigned char *)(before + LengthOf(before) == at ? before : at - 1);
}

size_t _mbslen(Text at) { return _mbsnccnt(at, (size_t)-1); }

// how many bytes that many characters are
size_t _mbsnbcnt(Text at, size_t characters) { return (size_t)(_mbsninc(at, characters) - at); }

// how many characters that many bytes are, one that's cut included
size_t _mbsnccnt(Text at, size_t bytes)
{
    size_t count = 0;
    for (size_t place = 0; place < bytes && at[place] != 0; count++)
        place += LengthOf(at + place);
    return count;
}

unsigned char *_mbschr(Text at, unsigned int c)
{
    for (;; at += LengthOf(at)) {
        if (_mbsnextc(at) == c)
            return (unsigned char *)at;
        if (*at == 0)
            return NULL;
    }
}

unsigned char *_mbsrchr(Text at, unsigned int c)
{
    Text last = NULL;
    for (;; at += LengthOf(at)) {
        if (_mbsnextc(at) == c)
            last = at;
        if (*at == 0)
            return (unsigned char *)last;
    }
}

unsigned char *_mbsstr(Text text, Text wanted) { return (unsigned char *)strstr((const char *)text, (const char *)wanted); }
unsigned char *_mbscat(unsigned char *to, Text from) { return (unsigned char *)strcat((char *)to, (const char *)from); }
unsigned char *_mbscpy(unsigned char *to, Text from) { return (unsigned char *)strcpy((char *)to, (const char *)from); }

// Up to that many bytes, no part of a character, and what's left of them is 0.
unsigned char *_mbsnbcpy(unsigned char *to, Text from, size_t bytes)
{
    size_t used = 0;
    while (from[used] != 0 && used + LengthOf(from + used) <= bytes)
        used += LengthOf(from + used);
    memcpy(to, from, used);
    memset(to + used, 0, bytes - used);
    return to;
}

// Up to that many characters, and a 0 for each that's missing.
unsigned char *_mbsncpy(unsigned char *to, Text from, size_t characters)
{
    unsigned char *at = to;
    for (; characters > 0 && *from != 0; characters--) {
        size_t length = LengthOf(from);
        memcpy(at, from, length);
        at += length;
        from += length;
    }
    memset(at, 0, characters);
    return to;
}

unsigned char *_mbsnbcat(unsigned char *to, Text from, size_t bytes)
{
    unsigned char *end = to + strlen((char *)to);
    _mbsnbcpy(end, from, min(bytes, strlen((const char *)from)));
    end[min(bytes, strlen((const char *)from))] = 0;
    return to;
}
