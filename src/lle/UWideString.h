// UWideString: the engine's string of multibyte characters (lle's exports,
// ??_7UWideString): text in the system's code page, counted in characters.
#ifndef LLE_UWIDESTRING_H
#define LLE_UWIDESTRING_H

#include "../common/StaticAssert.h"
#include "LLEApi.h"

#include <tchar.h>
#include <vector>

class ESChecksum;
class FSFile;

class LLE_API UWideString {
public:
    UWideString();
    UWideString(const UWideString &other);
    UWideString(const char *text);
    UWideString(U32 characters);        // room for that many
    virtual ~UWideString();

    UWideString &operator=(const UWideString &other);
    UWideString &operator=(const char *text);
    char operator[](int index) const;
    UWideString &operator+=(const UWideString &other);
    UWideString &operator+=(const char *text);

    operator const char *() const { return mText; }
    U32 GetLength() const { return mLength; }
    U32 GetTCHARLength() const { return mTCHARLength; }
    U32 GetAllocatedLength() const { return mAllocatedLength; }

    void Clear()
    {
        mText[0] = '\0';
        mLength = 0;
        mTCHARLength = 0;
    }
    bool Equals(const UWideString &other) const { return _tcscmp(mText, other.mText) == 0; }
    bool Equals(const UWideString &other, U32 bytes) const { return _tcsncmp(mText, other.mText, bytes) == 0; }
    bool Equals(const char *text) const { return _tcscmp(mText, text) == 0; }
    bool Equals(const char *text, U32 bytes) const { return _tcsncmp(mText, text, bytes) == 0; }
    bool EqualsIgnoreCase(const UWideString &other) const { return _tcsicmp(mText, other.mText) == 0; }
    bool EqualsIgnoreCase(const UWideString &other, U32 bytes) const { return _tcsnicmp(mText, other.mText, bytes) == 0; }
    bool EqualsIgnoreCase(const char *text) const { return _tcsicmp(mText, text) == 0; }
    bool EqualsIgnoreCase(const char *text, U32 bytes) const { return _tcsnicmp(mText, text, bytes) == 0; }

    void CopyString(const UWideString &other, U32 characters);
    void CopyString(const char *text, U32 characters);
    // at a character's index; truncate drops what followed
    void InsertString(const UWideString &other, U32 at, bool truncate);
    void InsertString(const char *text, U32 at, bool truncate);
    void Reallocate(U32 bytes)
    {
        delete[] mText;
        mLength = 0;
        mTCHARLength = 0;
        mAllocatedLength = bytes + 1;
        mText = new char[mAllocatedLength];
        mText[0] = '\0';
    }
    void ToLower() { _tcslwr(mText); }
    void ToUpper() { _tcsupr(mText); }

    // the character's index, or GetLength() when it isn't there
    U32 Find(const UWideString &other, U32 start = 0) const;
    U32 Find(const char *text, U32 start = 0) const;
    UWideString GetIndexedSubstring(U32 first, U32 last) const;
    bool Tokenize(const UWideString &separators, std::vector<UWideString> &tokens) const;

    // for a network message: the size in bytes, the text, two zero bytes
    void Export(unsigned char *buffer) const;
    U32 Import(unsigned char *buffer);
    U32 GetExportSize() const;

    void GetChecksum(ESChecksum &checksum);
    S32 Load(FSFile &file);
    S32 Save(FSFile &file) const;
    U32 GetBytesUsedToSave() const;

    static void SetDefaultAllocationLength(U32 length) { sDefaultAllocationLength = length; }

private:
    friend LLE_API S32 sprintf(UWideString &string, const char *format, ...);
    friend LLE_API bool operator==(const UWideString &left, const UWideString &right);
    friend LLE_API bool operator==(const UWideString &left, const char *right);
    friend LLE_API bool operator!=(const UWideString &left, const UWideString &right);
    friend LLE_API bool operator!=(const UWideString &left, const char *right);
    friend LLE_API bool operator<(const UWideString &left, const UWideString &right);
    friend LLE_API bool operator<(const UWideString &left, const char *right);
    friend LLE_API bool operator<=(const UWideString &left, const UWideString &right);
    friend LLE_API bool operator<=(const UWideString &left, const char *right);
    friend LLE_API bool operator>(const UWideString &left, const UWideString &right);
    friend LLE_API bool operator>(const UWideString &left, const char *right);
    friend LLE_API bool operator>=(const UWideString &left, const UWideString &right);
    friend LLE_API bool operator>=(const UWideString &left, const char *right);

    char *mText;                // always there, null-terminated
    U32 mTCHARLength;           // in bytes
    U32 mLength;                // in characters
    U32 mAllocatedLength;       // of mText in bytes, with the terminator

    static U32 sDefaultAllocationLength;
};

LLE_API S32 sprintf(UWideString &string, const char *format, ...);

LLE_API UWideString operator+(const UWideString &left, const UWideString &right);
LLE_API UWideString operator+(const UWideString &left, const char *right);
LLE_API bool operator==(const UWideString &left, const UWideString &right);
LLE_API bool operator==(const UWideString &left, const char *right);
LLE_API bool operator!=(const UWideString &left, const UWideString &right);
LLE_API bool operator!=(const UWideString &left, const char *right);
LLE_API bool operator<(const UWideString &left, const UWideString &right);
LLE_API bool operator<(const UWideString &left, const char *right);
LLE_API bool operator<=(const UWideString &left, const UWideString &right);
LLE_API bool operator<=(const UWideString &left, const char *right);
LLE_API bool operator>(const UWideString &left, const UWideString &right);
LLE_API bool operator>(const UWideString &left, const char *right);
LLE_API bool operator>=(const UWideString &left, const UWideString &right);
LLE_API bool operator>=(const UWideString &left, const char *right);

class LLE_API UWSNoCaseAlphaSort {
public:
    UWSNoCaseAlphaSort() {}
    bool operator()(const UWideString &left, const UWideString &right) const { return _tcsicmp(left, right) < 0; }
};

ASSERT_SIZE(UWideString, 0x14);

#endif
