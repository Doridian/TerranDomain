// The multibyte text functions of VC6's runtime that src/ calls (/D_MBCS): lengths and places
// in characters, which are one or two bytes in the user's code page. Declared, not defined.
#ifndef TD_MBSTRING_H
#define TD_MBSTRING_H

#include <stddef.h>

extern "C" {
int _ismbcdigit(unsigned int character);
int _ismbcspace(unsigned int character);
int _ismbblead(unsigned int byte);
int _mbscmp(const unsigned char *a, const unsigned char *b);
int _mbsicmp(const unsigned char *a, const unsigned char *b);
int _mbsnbcmp(const unsigned char *a, const unsigned char *b, size_t bytes);
int _mbsnbicmp(const unsigned char *a, const unsigned char *b, size_t bytes);
int _mbsncmp(const unsigned char *a, const unsigned char *b, size_t characters);
size_t _mbslen(const unsigned char *text);
size_t _mbsnbcnt(const unsigned char *text, size_t characters);
size_t _mbsnccnt(const unsigned char *text, size_t bytes);
unsigned int _mbsnextc(const unsigned char *text);
unsigned char *_mbscat(unsigned char *to, const unsigned char *from);
unsigned char *_mbscpy(unsigned char *to, const unsigned char *from);
unsigned char *_mbschr(const unsigned char *text, unsigned int character);
unsigned char *_mbsrchr(const unsigned char *text, unsigned int character);
unsigned char *_mbsstr(const unsigned char *text, const unsigned char *wanted);
unsigned char *_mbsdec(const unsigned char *text, const unsigned char *at);
unsigned char *_mbsinc(const unsigned char *text);
unsigned char *_mbsninc(const unsigned char *text, size_t characters);
unsigned char *_mbslwr(unsigned char *text);
unsigned char *_mbsupr(unsigned char *text);
unsigned char *_mbsnbcat(unsigned char *to, const unsigned char *from, size_t bytes);
unsigned char *_mbsncpy(unsigned char *to, const unsigned char *from, size_t characters);
unsigned char *_mbsnbcpy(unsigned char *to, const unsigned char *from, size_t bytes);
}

#endif
