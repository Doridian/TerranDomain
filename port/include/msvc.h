// What VC6 has and clang and gcc don't, for src/ built natively (docs/PORT.md). Included before
// every file (-include), never by VC6. Ours, written from what src/ uses.
#ifndef TD_MSVC_H
#define TD_MSVC_H

// the standard headers first: what's defined below, and windows.h's min and max, aren't meant for them
#include <ctype.h>
#include <float.h>
#include <limits.h>
#include <math.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>
#include <algorithm>
#include <deque>
#include <fstream>
#include <list>
#include <map>
#include <new>
#include <random>
#include <set>
#include <string>
#include <typeinfo>
#include <vector>
#include "algorithms.h"

// calling conventions and imports mean nothing here: no machine code of the original's calls ours
#define __cdecl
#define __stdcall
#define __fastcall
#define __declspec(what)
#define __forceinline inline
#define __int64 long long

// the C runtime by VC6's names
#define _stricmp strcasecmp
#define _strnicmp strncasecmp
#define _strdup strdup
#define _finite isfinite
#define _isnan isnan
int _snprintf(char *text, size_t size, const char *format, ...);    // -1 and no end where it doesn't fit
int _vsnprintf(char *text, size_t size, const char *format, va_list arguments);
char *_itoa(int value, char *text, int base);
char *itoa(int value, char *text, int base);
char *_strlwr(char *text);
char *_strupr(char *text);
int _getw(FILE *file);
int _putw(int value, FILE *file);
unsigned int _controlfp(unsigned int value, unsigned int mask);
// by the engine's paths (port/platform/Files.cpp)
FILE *td_fopen(const char *path, const char *mode);
#define fopen(path, mode) td_fopen(path, mode)

// a place in a file is a number
typedef long long td_fpos_t;
inline int td_fgetpos(FILE *file, td_fpos_t *place) { return (*place = ftello(file)) < 0; }
inline int td_fsetpos(FILE *file, const td_fpos_t *place) { return fseeko(file, *place, SEEK_SET); }
#define fpos_t td_fpos_t
#define fgetpos td_fgetpos
#define fsetpos td_fsetpos

// Dinkumware's, called when its own checks fail; the engine sets it to 0
namespace std { extern void (*gPointerToAssertFunction)(const char *, unsigned long, const char *); }

// of a float these compute in double, as VC6's do: C++ has overloads that round
#define acos(value) acos((double)(value))
#define cos(value) cos((double)(value))
#define log(value) log((double)(value))
#define pow(value, exponent) pow((double)(value), (double)(exponent))
#define sin(value) sin((double)(value))
#define sqrt(value) sqrt((double)(value))

// _controlfp's (float.h)
#define _MCW_RC 0x00000300
#define _RC_NEAR 0x00000000
#define _RC_DOWN 0x00000100
#define _RC_UP 0x00000200
#define _RC_CHOP 0x00000300
#define _MCW_PC 0x00030000
#define _PC_24 0x00020000
#define _PC_53 0x00010000
#define _PC_64 0x00000000

// flags.txt's -ffp-eval-method=double once more: clang (23) forgets that one when it reads a precompiled header,
// and computes in floats. Last, as it's for all that follows
#pragma clang fp eval_method(double)

#endif
