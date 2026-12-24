// UString: the engine's 8-bit string (lle's exports, ??_7UString).
#ifndef LLE_USTRING_H
#define LLE_USTRING_H

#include "../common/StaticAssert.h"
#include "LLEApi.h"

#include <ctype.h>
#include <string.h>
#include <vector>

#ifdef PORT
#include <strings.h>
#define _stricmp strcasecmp
#define _strnicmp strncasecmp
#endif

class FSFile;

class LLE_API UString {
public:
    UString();
    UString(const UString &other);
    UString(const char *text);
    UString(U32 allocatedLength);
    virtual ~UString();

    UString &operator=(const UString &other);
    UString &operator=(const char *text);
    char operator[](int index) const;
    UString &operator+=(const UString &other);
    UString &operator+=(const char *text);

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

    // length characters of other from its index start on, to our index at. It
    // cuts what doesn't fit, unless reallocate makes room (and drops our text)
    UString &Copy(const UString &other, U32 start, U32 length, U32 at = 0, bool reallocate = false);
    UString &Copy(const char *text, U32 start, U32 length, U32 at = 0, bool reallocate = false);
    void Compact();
    void ToLower()
    {
        for (U32 i = 0; i < mLength; i++)
            mText[i] = (char)tolower(mText[i]);
    }
    void ToUpper()
    {
        for (U32 i = 0; i < mLength; i++)
            mText[i] = (char)toupper(mText[i]);
    }

    // the index, or GetLength() when it isn't there
    U32 Find(const UString &other, U32 start = 0) const;
    U32 Find(const char *text, U32 start = 0) const;
    U32 FindBackwards(const UString &other, U32 start) const;
    U32 FindBackwards(const char *text, U32 start) const;
    UString GetSubstring(U32 start, U32 length) const;
    UString GetIndexedSubstring(U32 first, U32 last) const;
    // cut at any of separators; NestedTokenize not inside a pair of brackets
    bool Tokenize(const UString &separators, std::vector<UString> &tokens) const;
    bool NestedTokenize(const UString &separators, const UString &brackets, std::vector<UString> &tokens) const;

    S32 Load(FSFile &file);
    S32 Save(FSFile &file) const;
    U32 GetBytesUsedToSave() const;
    U32 SizeOf() { return mAllocatedLength + 12; }

    static void SetDefaultAllocationLength(U32 length) { sDefaultAllocationLength = length; }

private:
    friend LLE_API S32 sprintf(UString &string, const char *format, ...);
    friend LLE_API bool operator==(const UString &left, const UString &right);
    friend LLE_API bool operator==(const UString &left, const char *right);
    friend LLE_API bool operator!=(const UString &left, const UString &right);
    friend LLE_API bool operator!=(const UString &left, const char *right);
    friend LLE_API bool operator<(const UString &left, const UString &right);
    friend LLE_API bool operator<(const UString &left, const char *right);
    friend LLE_API bool operator<=(const UString &left, const UString &right);
    friend LLE_API bool operator<=(const UString &left, const char *right);
    friend LLE_API bool operator>(const UString &left, const UString &right);
    friend LLE_API bool operator>(const UString &left, const char *right);
    friend LLE_API bool operator>=(const UString &left, const UString &right);
    friend LLE_API bool operator>=(const UString &left, const char *right);

    char *mText;                // always there, null-terminated
    U32 mLength;
    U32 mAllocatedLength;       // of mText, with the terminator

    static U32 sDefaultAllocationLength;
};

LLE_API S32 sprintf(UString &string, const char *format, ...);

LLE_API UString operator+(const UString &left, const UString &right);
LLE_API UString operator+(const UString &left, const char *right);
LLE_API bool operator==(const UString &left, const UString &right);
LLE_API bool operator==(const UString &left, const char *right);
LLE_API bool operator!=(const UString &left, const UString &right);
LLE_API bool operator!=(const UString &left, const char *right);
LLE_API bool operator<(const UString &left, const UString &right);
LLE_API bool operator<(const UString &left, const char *right);
LLE_API bool operator<=(const UString &left, const UString &right);
LLE_API bool operator<=(const UString &left, const char *right);
LLE_API bool operator>(const UString &left, const UString &right);
LLE_API bool operator>(const UString &left, const char *right);
LLE_API bool operator>=(const UString &left, const UString &right);
LLE_API bool operator>=(const UString &left, const char *right);

ASSERT_SIZE(UString, 0x10);

#endif
