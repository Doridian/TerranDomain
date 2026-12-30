// What VC6's C runtime has and the compiler's doesn't (port/include/msvc.h), but for the multibyte text (Text.cpp).
// first: they aren't meant for windows.h's min and max
#include <stdarg.h>

#include "Platform.h"

namespace std { void (*gPointerToAssertFunction)(const char *, unsigned long, const char *); }

int _vsnprintf(char *text, size_t size, const char *format, va_list arguments)
{
    va_list again;
    va_copy(again, arguments);
    int length = vsnprintf(NULL, 0, format, again);
    va_end(again);
    if (length < 0)
        return -1;
    std::string whole((size_t)length + 1, 0);
    vsnprintf(&whole[0], whole.size(), format, arguments);
    // no end where it doesn't fit
    memcpy(text, whole.data(), min((size_t)length + 1, size));
    return (size_t)length <= size ? length : -1;
}

int _snprintf(char *text, size_t size, const char *format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    int result = _vsnprintf(text, size, format, arguments);
    va_end(arguments);
    return result;
}

char *itoa(int value, char *text, int base)
{
    char digits[40];
    int count = 0;
    // a sign for base 10 only, else the bits
    bool isNegative = base == 10 && value < 0;
    unsigned int rest = isNegative ? 0u - (unsigned int)value : (unsigned int)value;
    do {
        digits[count++] = "0123456789abcdefghijklmnopqrstuvwxyz"[rest % base];
        rest /= base;
    } while (rest != 0);
    char *to = text;
    if (isNegative)
        *to++ = '-';
    while (count > 0)
        *to++ = digits[--count];
    *to = 0;
    return text;
}

char *_itoa(int value, char *text, int base) { return itoa(value, text, base); }

char *_strlwr(char *text)
{
    for (char *at = text; *at != 0; at++)
        *at = *at >= 'A' && *at <= 'Z' ? *at - 'A' + 'a' : *at;
    return text;
}

char *_strupr(char *text)
{
    for (char *at = text; *at != 0; at++)
        *at = *at >= 'a' && *at <= 'z' ? *at - 'a' + 'A' : *at;
    return text;
}

// four bytes, the lowest first
int _getw(FILE *file)
{
    unsigned char bytes[4];
    if (fread(bytes, 1, 4, file) != 4)
        return EOF;
    return (int)(bytes[0] | bytes[1] << 8 | bytes[2] << 16 | (unsigned int)bytes[3] << 24);
}

int _putw(int value, FILE *file)
{
    unsigned char bytes[4] = { (unsigned char)value, (unsigned char)(value >> 8), (unsigned char)(value >> 16),
                               (unsigned char)(value >> 24) };
    return fwrite(bytes, 1, 4, file) == 4 ? value : EOF;
}

// The original's threads say with how many bits they compute. The port's floats are computed as doubles
// everywhere (docs/PORT.md, "Decided"), so there's nothing to set: only what was asked for is remembered.
unsigned int _controlfp(unsigned int value, unsigned int mask)
{
    static thread_local unsigned int tControl = _PC_53 | _RC_NEAR;
    tControl = (tControl & ~mask) | (value & mask);
    return tControl;
}
