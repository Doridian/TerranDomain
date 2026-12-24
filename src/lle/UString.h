// UString: the engine's 8-bit string (lle's exports, ??_7UString).
#ifndef LLE_USTRING_H
#define LLE_USTRING_H

#include "LLEApi.h"

#include <string.h>

#ifdef PORT
#include <strings.h>
#define _stricmp strcasecmp
#define _strnicmp strncasecmp
#endif

class LLE_API UString {
public:
    UString();
    UString(const UString &other);
    UString(const char *text);
    UString(U32 allocatedLength);
    virtual ~UString();

    UString &operator=(const UString &other);
    UString &operator=(const char *text);

    operator const char *() const { return mText; }
    U32 GetLength() const { return mLength; }
    U32 GetAllocatedLength() const { return mAllocatedLength; }

    bool Equals(const UString &other) const { return strcmp(mText, other.mText) == 0; }
    bool Equals(const UString &other, U32 length) const { return strncmp(mText, other.mText, length) == 0; }
    bool Equals(const char *text) const { return strcmp(mText, text) == 0; }
    bool Equals(const char *text, U32 length) const { return strncmp(mText, text, length) == 0; }
    bool EqualsIgnoreCase(const UString &other) const { return _stricmp(mText, other.mText) == 0; }
    bool EqualsIgnoreCase(const UString &other, U32 length) const { return _strnicmp(mText, other.mText, length) == 0; }
    bool EqualsIgnoreCase(const char *text) const { return _stricmp(mText, text) == 0; }
    bool EqualsIgnoreCase(const char *text, U32 length) const { return _strnicmp(mText, text, length) == 0; }

    static void SetDefaultAllocationLength(U32 length) { sDefaultAllocationLength = length; }

private:
    char *mText;                // always there, null-terminated
    U32 mLength;
    U32 mAllocatedLength;       // of mText, with the terminator

    static U32 sDefaultAllocationLength;
};

#endif
