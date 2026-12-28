// <tchar.h> as /D_MBCS has it: char, and the multibyte functions.
#ifndef TD_TCHAR_H
#define TD_TCHAR_H

#include "mbstring.h"
#include <string.h>

typedef char TCHAR;
typedef char _TCHAR;
#define _T(text) text
#define _TEXT(text) text

#define _tcscat strcat
#define _tcscpy strcpy
#define _tcslen strlen
#define _istspace _ismbcspace
#define _istdigit _ismbcdigit

#define TD_BYTES(text) ((const unsigned char *)(text))
inline char *_tcschr(const char *text, unsigned int c) { return (char *)_mbschr(TD_BYTES(text), c); }
inline char *_tcsrchr(const char *text, unsigned int c) { return (char *)_mbsrchr(TD_BYTES(text), c); }
inline int _tcscmp(const char *a, const char *b) { return _mbscmp(TD_BYTES(a), TD_BYTES(b)); }
inline int _tcsicmp(const char *a, const char *b) { return _mbsicmp(TD_BYTES(a), TD_BYTES(b)); }
inline int _tcsncmp(const char *a, const char *b, size_t bytes) { return _mbsnbcmp(TD_BYTES(a), TD_BYTES(b), bytes); }
inline int _tcsnicmp(const char *a, const char *b, size_t bytes) { return _mbsnbicmp(TD_BYTES(a), TD_BYTES(b), bytes); }
inline int _tcsnccmp(const char *a, const char *b, size_t count) { return _mbsncmp(TD_BYTES(a), TD_BYTES(b), count); }
inline size_t _tcsclen(const char *text) { return _mbslen(TD_BYTES(text)); }
inline size_t _tcsnbcnt(const char *text, size_t count) { return _mbsnbcnt(TD_BYTES(text), count); }
inline size_t _tcsnccnt(const char *text, size_t bytes) { return _mbsnccnt(TD_BYTES(text), bytes); }
inline unsigned int _tcsnextc(const char *text) { return _mbsnextc(TD_BYTES(text)); }
inline char *_tcsdec(const char *text, const char *at) { return (char *)_mbsdec(TD_BYTES(text), TD_BYTES(at)); }
inline char *_tcsinc(const char *text) { return (char *)_mbsinc(TD_BYTES(text)); }
inline char *_tcsninc(const char *text, size_t count) { return (char *)_mbsninc(TD_BYTES(text), count); }
inline char *_tcslwr(char *text) { return (char *)_mbslwr((unsigned char *)text); }
inline char *_tcsupr(char *text) { return (char *)_mbsupr((unsigned char *)text); }
inline char *_tcsnccpy(char *to, const char *from, size_t count)
{
    return (char *)_mbsncpy((unsigned char *)to, TD_BYTES(from), count);
}

#endif
