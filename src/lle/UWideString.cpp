#include "UWideString.h"
#include "NEPacket.h"

#include "ESChecksum.h"
#include "FSFile.h"
#include "UString.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

// the length in characters, and of that many characters in bytes
#define MEASURE() \
    mLength = _tcsclen(mText); \
    mTCHARLength = _tcsnbcnt(mText, mLength)

U32 UWideString::sDefaultAllocationLength = 256;

UWideString operator+(const UWideString &left, const UWideString &right)
{
    UWideString result(left.GetLength() + right.GetLength() + 1);
    result = left;
    result += right;
    return result;
}

UWideString operator+(const UWideString &left, const char *right)
{
    UWideString result(left.GetLength() + _tcslen(right) + 1);
    result = left;
    result += right;
    return result;
}

bool operator==(const UWideString &left, const UWideString &right)
{
    return _tcscmp(left.mText, right.mText) == 0;
}

bool operator==(const UWideString &left, const char *right)
{
    return _tcscmp(left.mText, right) == 0;
}

bool operator!=(const UWideString &left, const UWideString &right)
{
    return _tcscmp(left.mText, right.mText) != 0;
}

bool operator!=(const UWideString &left, const char *right)
{
    return _tcscmp(left.mText, right) != 0;
}

bool operator<(const UWideString &left, const UWideString &right)
{
    return _tcscmp(left.mText, right.mText) < 0;
}

bool operator<(const UWideString &left, const char *right)
{
    return _tcscmp(left.mText, right) < 0;
}

bool operator<=(const UWideString &left, const UWideString &right)
{
    return _tcscmp(left.mText, right.mText) <= 0;
}

bool operator<=(const UWideString &left, const char *right)
{
    return _tcscmp(left.mText, right) <= 0;
}

bool operator>(const UWideString &left, const UWideString &right)
{
    return _tcscmp(left.mText, right.mText) > 0;
}

bool operator>(const UWideString &left, const char *right)
{
    return _tcscmp(left.mText, right) > 0;
}

bool operator>=(const UWideString &left, const UWideString &right)
{
    return _tcscmp(left.mText, right.mText) >= 0;
}

bool operator>=(const UWideString &left, const char *right)
{
    return _tcscmp(left.mText, right) >= 0;
}

S32 sprintf(UWideString &string, const char *format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    S32 result = vsprintf(string.mText, format, arguments);
    string.mLength = _tcsclen(string.mText);
    string.mTCHARLength = _tcsnbcnt(string.mText, string.mLength);
    return result;
}

UWideString::UWideString()
{
    mAllocatedLength = sDefaultAllocationLength;
    mText = new char[mAllocatedLength];
    mLength = 0;
    mTCHARLength = 0;
    _tcscpy(mText, "");
}

UWideString::UWideString(const UWideString &other)
{
    mLength = other.mLength;
    mTCHARLength = other.mTCHARLength;
    mAllocatedLength = other.mAllocatedLength;
    mText = new char[mAllocatedLength];
    _tcscpy(mText, other.mText);
}

UWideString::UWideString(const char *text)
{
    mLength = _tcsclen(text);
    mTCHARLength = _tcsnbcnt(text, mLength);
    mAllocatedLength = mLength * 2 + 2;
    mText = new char[mAllocatedLength];
    _tcscpy(mText, text);
}

UWideString::UWideString(U32 characters)
{
    mAllocatedLength = characters * 2 + 2;
    mText = new char[mAllocatedLength];
    mLength = 0;
    mTCHARLength = 0;
    _tcscpy(mText, "");
}

UWideString::~UWideString()
{
    delete[] mText;
}

// the memory grows to what's needed, and shrinks when that saves a block of
// sDefaultAllocationLength or more
UWideString &UWideString::operator=(const UWideString &other)
{
#ifdef PORT
    if (this == &other)
        return *this;           // strcpy may not copy a text onto itself
#endif
    if (other.mLength == 0) {
        mText[0] = '\0';
        mLength = 0;
        mTCHARLength = 0;
        return *this;
    }
    if (other.mAllocatedLength != mAllocatedLength) {
        if (other.mAllocatedLength > mAllocatedLength) {
            delete[] mText;
            mAllocatedLength = other.mAllocatedLength;
            mText = new char[mAllocatedLength];
        } else {
            U32 blocks = (other.mAllocatedLength - 1) / sDefaultAllocationLength + 1;
            S32 saved = (mAllocatedLength - 1) / sDefaultAllocationLength + 1 - blocks;
            if (saved > 0) {
                delete[] mText;
                mAllocatedLength = blocks * sDefaultAllocationLength;
                mText = new char[mAllocatedLength];
            }
        }
    }
    if (other.mText != 0)
        _tcscpy(mText, other.mText);
    MEASURE();
    return *this;
}

UWideString &UWideString::operator=(const char *text)
{
    U32 needed = _tcsnbcnt(text, _tcsclen(text)) + 2;
    if (needed != mAllocatedLength) {
        if (needed > mAllocatedLength) {
            delete[] mText;
            mAllocatedLength = needed;
            mText = new char[mAllocatedLength];
        } else {
            U32 blocks = (needed - 1) / sDefaultAllocationLength + 1;
            S32 saved = (mAllocatedLength - 1) / sDefaultAllocationLength + 1 - blocks;
            if (saved > 0) {
                delete[] mText;
                mAllocatedLength = blocks * sDefaultAllocationLength;
                mText = new char[mAllocatedLength];
            }
        }
    }
    _tcscpy(mText, text);
    MEASURE();
    return *this;
}

void UWideString::CopyString(const UWideString &other, U32 characters)
{
    if (other.mLength == 0) {
        mText[0] = '\0';
        mLength = 0;
        mTCHARLength = 0;
        return;
    }
    if (other.mAllocatedLength != mAllocatedLength) {
        if (other.mAllocatedLength > mAllocatedLength) {
            delete[] mText;
            mAllocatedLength = other.mAllocatedLength;
            mText = new char[mAllocatedLength];
        } else {
            U32 blocks = (other.mAllocatedLength - 1) / sDefaultAllocationLength + 1;
            S32 saved = (mAllocatedLength - 1) / sDefaultAllocationLength + 1 - blocks;
            if (saved > 0) {
                delete[] mText;
                mAllocatedLength = blocks * sDefaultAllocationLength;
                mText = new char[mAllocatedLength];
            }
        }
    }
    _tcsnccpy(mText, other.mText, characters);
    char *end = _tcsninc(mText, characters);
    _tcscpy(end, "");
    MEASURE();
}

void UWideString::CopyString(const char *text, U32 characters)
{
    U32 needed = _tcsnbcnt(text, characters) + 1;
    if (needed != mAllocatedLength) {
        if (needed > mAllocatedLength) {
            delete[] mText;
            mAllocatedLength = needed;
            mText = new char[mAllocatedLength];
        } else {
            U32 blocks = (needed - 1) / sDefaultAllocationLength + 1;
            S32 saved = (mAllocatedLength - 1) / sDefaultAllocationLength + 1 - blocks;
            if (saved > 0) {
                delete[] mText;
                mAllocatedLength = blocks * sDefaultAllocationLength;
                mText = new char[mAllocatedLength];
            }
        }
    }
    _tcsnccpy(mText, text, characters);
    char *end = _tcsninc(mText, characters);
    _tcscpy(end, "");
    MEASURE();
}

char UWideString::operator[](int index) const
{
    if (index >= 0 && index < (S32)mLength)
        return *_tcsninc(mText, index);
    return '\0';
}

UWideString &UWideString::operator+=(const UWideString &other)
{
    U32 length = _tcsclen(mText);
    const char *text = mText;
    U32 otherBytes = _tcsnbcnt(other.mText, _tcsclen(other.mText));
    U32 needed = _tcsnbcnt(text, length) + otherBytes + 2;
    const char *current = mText;
    if (needed < mAllocatedLength - _tcsnbcnt(current, _tcsclen(current)) + 2) {
        _tcscat(mText, other.mText);
    } else {
        mAllocatedLength = needed;
        char *joined = new char[needed];
        _tcscpy(joined, mText);
        _tcscat(joined, other.mText);
        delete mText;
        mText = joined;
    }
    MEASURE();
    return *this;
}

UWideString &UWideString::operator+=(const char *other)
{
    U32 length = _tcsclen(mText);
    const char *text = mText;
    U32 otherBytes = _tcsnbcnt(other, _tcsclen(other));
    U32 needed = _tcsnbcnt(text, length) + otherBytes + 2;
    const char *current = mText;
    if (needed < mAllocatedLength - _tcsnbcnt(current, _tcsclen(current)) + 2) {
        _tcscat(mText, other);
    } else {
        mAllocatedLength = needed;
        char *joined = new char[needed];
        _tcscpy(joined, mText);
        _tcscat(joined, other);
        delete mText;
        mText = joined;
    }
    MEASURE();
    return *this;
}

void UWideString::Export(unsigned char *buffer) const
{
    U32 length = _tcslen(mText);
    U32 size = length + 2;
    U32 terminator = 0;
    memcpy(buffer, &size, sizeof size);
    memcpy(buffer + 4, mText, length);
    memcpy(buffer + 4 + length, &terminator, 2);
}

U32 UWideString::Find(const UWideString &other, U32 start) const
{
    U32 index = start;
    U32 length = _tcsclen(other.mText);
    U32 lastStart = (S32)(mLength - other.mLength) > 0 ? mLength - other.mLength : 0;
    U32 result = mLength;
    if (mLength >= length) {
        const char *at = _tcsninc(mText, start);
        while (index <= lastStart) {
            if (_tcsnccmp(at, other.mText, other.mLength) == 0) {
                result = index;
                break;
            }
            index++;
            at = _tcsinc(at);
        }
    }
    return result;
}

U32 UWideString::Find(const char *text, U32 start) const
{
    U32 index = start;
    U32 length = _tcsclen(text);
    U32 lastStart = (S32)(mLength - length) > 0 ? mLength - length : 0;
    U32 result = mLength;
    if (mLength >= length) {
        const char *at = _tcsninc(mText, start);
        while (index <= lastStart) {
            if (_tcsnccmp(at, text, length) == 0) {
                result = index;
                break;
            }
            index++;
            at = _tcsinc(at);
        }
    }
    return result;
}

U32 UWideString::GetBytesUsedToSave() const
{
    return _tcsnbcnt(mText, mLength) + 1 + sizeof(U32);
}

void UWideString::GetChecksum(ESChecksum &checksum)
{
    U32 sum = 0;
    UString name;
    for (U32 i = 0; i < mLength; i++)
        sum += mText[i] * (i + 2);
    sum *= mLength;
    sprintf(name, "UWideString (%s)", mText);
    checksum.AddChecksum(name, sum);
}

U32 UWideString::GetExportSize() const
{
    return _tcslen(mText) + 2 + sizeof(U32);
}

UWideString UWideString::GetIndexedSubstring(U32 first, U32 last) const
{
    UWideString result;
    result = _tcsninc(mText, first);
    char *end = _tcsninc(result.mText, last - first + 1);
    _tcscpy(end, "");
    return result;
}

U32 UWideString::Import(unsigned char *buffer)
{
    U32 size;
#ifdef PORT
    // it ends in two zeros, so that half a character before them doesn't take the end along
    if (NEPacket::HasRoom(buffer, 4)) {
        memcpy(&size, buffer, sizeof size);
        if (NEPacket::HasRoom(buffer + 4, size) && (size < 2 || buffer[size + 2] != 0 || buffer[size + 3] != 0))
            NEPacket::Refuse();
    }
    if (NEPacket::IsRefused())
        return 4;
#endif
    unsigned char *text = buffer + 4;
    U32 length = _tcsclen((char *)text);
    memcpy(&size, buffer, sizeof size);
    if (mAllocatedLength < size)
        Reallocate(size);
    memcpy(mText, text, size);
    mLength = length;
    mTCHARLength = _tcsnbcnt(mText, mLength);
    return size + 4;
}

void UWideString::InsertString(const UWideString &other, U32 at, bool truncate)
{
    U32 needed;
    if (truncate) {
        const char *text = mText;
        U32 otherBytes = _tcsnbcnt(other.mText, _tcsclen(other.mText));
        needed = _tcsnbcnt(text, at) + otherBytes + 2;
    } else {
        U32 length = _tcsclen(mText);
        const char *text = mText;
        U32 otherBytes = _tcsnbcnt(other.mText, _tcsclen(other.mText));
        needed = _tcsnbcnt(text, length) + otherBytes + 2;
    }
    const char *current = mText;
    U32 room = mAllocatedLength - _tcsnbcnt(current, _tcsclen(current)) + 2;
    if (needed > room)
        mAllocatedLength = room;
    char *joined = new char[mAllocatedLength];
    _tcsnccpy(joined, mText, at);
    char *inserted = _tcsninc(joined, at);
    _tcscpy(inserted, other.mText);
    char *rest = _tcsninc(mText, at);
    if (!truncate)
        _tcscat(inserted, rest);
    char *old = mText;
    mText = joined;
    delete old;
    MEASURE();
}

void UWideString::InsertString(const char *other, U32 at, bool truncate)
{
    U32 needed;
    if (truncate) {
        const char *text = mText;
        U32 otherBytes = _tcsnbcnt(other, _tcsclen(other));
        needed = _tcsnbcnt(text, at) + otherBytes + 2;
    } else {
        U32 length = _tcsclen(mText);
        const char *text = mText;
        U32 otherBytes = _tcsnbcnt(other, _tcsclen(other));
        needed = _tcsnbcnt(text, length) + otherBytes + 2;
    }
    const char *current = mText;
    U32 room = mAllocatedLength - _tcsnbcnt(current, _tcsclen(current)) + 2;
    if (needed > room)
        mAllocatedLength = room;
    char *joined = new char[mAllocatedLength];
    _tcsnccpy(joined, mText, at);
    char *inserted = _tcsninc(joined, at);
    _tcscpy(inserted, other);
    char *rest = _tcsninc(mText, at);
    if (!truncate)
        _tcscat(inserted, rest);
    char *old = mText;
    mText = joined;
    delete old;
    MEASURE();
}

S32 UWideString::Load(FSFile &file)
{
    U32 size;
    U32 read;
    S32 result = file.Read(size);
    if (result == 0) {
        if (mAllocatedLength < size + 1) {
            mAllocatedLength = size + 1;
            delete[] mText;
            mText = new char[mAllocatedLength];
        }
        memset(mText, 0, size + 1);
        result = file.Read(mText, size, read);
        if (result == 0) {
            _tcscpy(mText + size, "");
            MEASURE();
            if (read != size)
                result = 9;
        }
    }
    if (result != 0) {
        mText[0] = '\0';
        mLength = 0;
        mTCHARLength = 0;
    }
    return result;
}

S32 UWideString::Save(FSFile &file) const
{
    U32 size = _tcsnbcnt(mText, mLength) + 1;
    U32 written;
    S32 result = file.Write(size);
    if (result == 0) {
        result = file.Write(mText, size, written);
        if (result == 0 && written < size)
            result = 9;
    }
    return result;
}

bool UWideString::Tokenize(const UWideString &separators, std::vector<UWideString> &tokens) const
{
    U32 notFound = separators.mLength;
    U32 first = 0;
    bool between = true;
    tokens.clear();
    char character[3];
    memset(character, 0, sizeof character);
    const char *at = mText;
    for (U32 i = 0; i <= mLength; i++) {
        if (between) {
            _tcsnccpy(character, at, 1);
            char *end = _tcsninc(character, 1);
            _tcscpy(end, "");
            if (separators.Find(character) == notFound) {
                between = false;
                first = i;
            }
        } else {
            _tcsnccpy(character, at, 1);
            char *end = _tcsninc(character, 1);
            _tcscpy(end, "");
            if (separators.Find(character) != notFound || i == mLength) {
                tokens.push_back(GetIndexedSubstring(first, i - 1));
                between = true;
            }
        }
        at = _tcsinc(at);
    }
    return true;
}
