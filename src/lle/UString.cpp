#include "UString.h"

#include "FSFile.h"

#include <stdarg.h>
#include <stdio.h>

U32 UString::sDefaultAllocationLength = 256;

UString operator+(const UString &left, const UString &right)
{
    UString result(left.GetLength() + right.GetLength() + 1);
    result = left;
    result += right;
    return result;
}

UString operator+(const UString &left, const char *right)
{
    UString result(left.GetLength() + strlen(right) + 1);
    result = left;
    result += right;
    return result;
}

bool operator==(const UString &left, const UString &right)
{
    return strcmp(left.mText, right.mText) == 0;
}

bool operator==(const UString &left, const char *right)
{
    return strcmp(left.mText, right) == 0;
}

bool operator!=(const UString &left, const UString &right)
{
    return strcmp(left.mText, right.mText) != 0;
}

bool operator!=(const UString &left, const char *right)
{
    return strcmp(left.mText, right) != 0;
}

bool operator<(const UString &left, const UString &right)
{
    return strcmp(left.mText, right.mText) < 0;
}

bool operator<(const UString &left, const char *right)
{
    return strcmp(left.mText, right) < 0;
}

bool operator<=(const UString &left, const UString &right)
{
    return strcmp(left.mText, right.mText) <= 0;
}

bool operator<=(const UString &left, const char *right)
{
    return strcmp(left.mText, right) <= 0;
}

bool operator>(const UString &left, const UString &right)
{
    return strcmp(left.mText, right.mText) > 0;
}

bool operator>(const UString &left, const char *right)
{
    return strcmp(left.mText, right) > 0;
}

bool operator>=(const UString &left, const UString &right)
{
    return strcmp(left.mText, right.mText) >= 0;
}

bool operator>=(const UString &left, const char *right)
{
    return strcmp(left.mText, right) >= 0;
}

S32 sprintf(UString &string, const char *format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    S32 result = vsprintf(string.mText, format, arguments);
    string.mLength = strlen(string.mText);
    return result;
}

UString::UString()
{
    mAllocatedLength = sDefaultAllocationLength;
    mText = new char[sDefaultAllocationLength];
    mLength = 0;
    mText[0] = '\0';
}

UString::UString(const UString &other)
{
    mLength = other.mLength;
    mAllocatedLength = other.mAllocatedLength;
    mText = new char[mAllocatedLength];
    strcpy(mText, other.mText);
}

UString::UString(const char *text)
{
    mLength = strlen(text);
    mAllocatedLength = mLength + 1;
    mText = new char[mAllocatedLength];
    strcpy(mText, text);
}

UString::UString(U32 allocatedLength)
{
    mAllocatedLength = allocatedLength;
    mText = new char[mAllocatedLength];
    mLength = 0;
    mText[0] = '\0';
}

UString::~UString()
{
    delete[] mText;
}

UString &UString::operator=(const UString &other)
{
    U32 length = other.mAllocatedLength;
    if (length > mAllocatedLength) {
        delete[] mText;
        mText = new char[other.mAllocatedLength];
        mAllocatedLength = other.mAllocatedLength;
        length = other.mAllocatedLength;
    }
    if (other.mText != 0)
        memcpy(mText, other.mText, length);
    if (length > 0) {
        mText[length - 1] = '\0';
        mLength = strlen(mText);
    }
    return *this;
}

UString &UString::operator=(const char *text)
{
    U32 length;
    if (strlen(text) < mAllocatedLength - 1) {
        length = strlen(text) + 1;
    } else {
        delete[] mText;
        mText = new char[strlen(text) + 1];
        mAllocatedLength = strlen(text) + 1;
        length = mAllocatedLength;
    }
    memcpy(mText, text, length);
    if (length > 0) {
        mText[length - 1] = '\0';
        mLength = strlen(mText);
    }
    return *this;
}

char UString::operator[](int index) const
{
    if (index >= 0 && index < (S32)mLength)
        return mText[index];
    return '\0';
}

// what doesn't fit is cut
UString &UString::operator+=(const UString &other)
{
    U32 room = mAllocatedLength - mLength - 1;
    if (room != 0) {
        U32 length = other.mLength < room ? other.mLength : room;
        memcpy(mText + mLength, other.mText, length);
        mText[mLength + length] = '\0';
        mLength = strlen(mText);
    }
    return *this;
}

UString &UString::operator+=(const char *text)
{
    U32 room = mAllocatedLength - mLength - 1;
    if (room != 0) {
        U32 length = strlen(text);
        if (length < room)
            room = length;
        memcpy(mText + mLength, text, room);
        mText[mLength + room] = '\0';
        mLength = strlen(mText);
    }
    return *this;
}

void UString::Compact()
{
    char *text = new char[mLength + 1];
    mAllocatedLength = mLength + 1;
    memcpy(text, mText, mLength);
    text[mLength] = '\0';
    delete[] mText;
    mText = text;
}

UString &UString::Copy(const UString &other, U32 start, U32 length, U32 at, bool reallocate)
{
    if (start < other.mAllocatedLength) {
        if (reallocate && mAllocatedLength != length) {
            delete[] mText;
            mAllocatedLength = length + 1;
            mText = new char[mAllocatedLength];
            mLength = 0;
            mText[0] = '\0';
        }
        if (start + length >= other.mAllocatedLength)
            length = other.mAllocatedLength - start;
        if (at < mAllocatedLength) {
            U32 copied = mAllocatedLength - at - 1;
            if (copied > length)
                copied = length;
            memcpy(mText + at, other.mText + start, copied);
            mText[at + copied] = '\0';
            mLength = strlen(mText);
        }
    }
    return *this;
}

// unlike the other, this one may write a character past the end
UString &UString::Copy(const char *text, U32 start, U32 length, U32 at, bool reallocate)
{
    U32 textLength = strlen(text);
    if (start < textLength) {
        if (reallocate && mAllocatedLength != length) {
            delete[] mText;
            mAllocatedLength = length + 1;
            mText = new char[mAllocatedLength];
            mLength = 0;
            mText[0] = '\0';
        }
        if (start + length > textLength)
            length = textLength - start;
        if (at < mAllocatedLength) {
            U32 copied = mAllocatedLength - at;
            if (copied > length)
                copied = length;
            memcpy(mText + at, text + start, copied);
            mText[at + copied] = '\0';
            mLength = strlen(mText);
        }
    }
    return *this;
}

U32 UString::Find(const UString &other, U32 start) const
{
    U32 result = mLength;
    if (other.mLength <= mLength - start) {
        for (U32 i = start; i <= mLength - other.mLength; i++) {
            if (strncmp(mText + i, other.mText, other.mLength) == 0) {
                result = i;
                break;
            }
        }
    }
    return result;
}

U32 UString::Find(const char *text, U32 start) const
{
    U32 length = strlen(text);
    U32 result = mLength;
    if (length <= mLength - start) {
        for (U32 i = start; i <= mLength - length; i++) {
            if (strncmp(mText + i, text, length) == 0) {
                result = i;
                break;
            }
        }
    }
    return result;
}

U32 UString::FindBackwards(const UString &other, U32 start) const
{
    U32 result = mLength;
    if (start > mLength)
        start = mLength;
    for (S32 i = start - other.mLength; i >= 0; i--) {
        if (strncmp(mText + i, other.mText, other.mLength) == 0) {
            result = i;
            break;
        }
    }
    return result;
}

U32 UString::FindBackwards(const char *text, U32 start) const
{
    U32 length = strlen(text);
    U32 result = mLength;
    if (start > mLength)
        start = mLength;
    for (S32 i = start - length; i >= 0; i--) {
        if (strncmp(mText + i, text, length) == 0) {
            result = i;
            break;
        }
    }
    return result;
}

U32 UString::GetBytesUsedToSave() const
{
    return mLength + 1 + sizeof(U32);
}

UString UString::GetSubstring(U32 start, U32 length) const
{
    UString result(length + 1);
    result.Copy(*this, start, length);
    return result;
}

UString UString::GetIndexedSubstring(U32 first, U32 last) const
{
    UString result(last - first + 2);
    result.Copy(*this, first, last - first + 1);
    return result;
}

S32 UString::Load(FSFile &file)
{
    U32 size;
    U32 read;
    bool loaded = false;
    S32 result = file.Read(size);
    if (result == 0 && size != 0) {
        mAllocatedLength = size + 1;
        delete[] mText;
        mText = new char[mAllocatedLength];
        result = file.Read(mText, size, read);
        if (result == 0) {
            if (read == size) {
                mText[size] = '\0';
                mLength = strlen(mText);
                loaded = true;
            } else {
                result = 9;
            }
        }
    }
    if (!loaded) {
        if (mText != 0)
            mText[0] = '\0';
        mLength = 0;
    }
    return result;
}

bool UString::NestedTokenize(const UString &separators, const UString &brackets, std::vector<UString> &tokens) const
{
    U32 notFound = separators.mLength;
    bool inBrackets = false;
    U32 depth = 0;
    U32 first = 0;
    bool between = true;
    tokens.clear();
    char character[2];
    character[1] = '\0';
    for (S32 i = 0; i < mLength + 1; i++) {
        character[0] = mText[i];
        if (between) {
            if (separators.Find(character) == notFound) {
                between = false;
                first = i;
                inBrackets = character[0] == brackets.mText[0];
                if (inBrackets)
                    depth = 1;
            }
        } else {
            if (character[0] == brackets.mText[0])
                depth++;
            else if (character[0] == brackets.mText[1] && depth > 0)
                depth--;
            if (depth == 0 && (separators.Find(character) != notFound || i == mLength)) {
                S32 last = i - 1;
                if (inBrackets && mText[last] == brackets.mText[1]) {
                    first++;
                    last--;
                }
                if (first <= last)
                    tokens.push_back(GetIndexedSubstring(first, last));
                inBrackets = false;
                between = true;
            }
        }
    }
    return true;
}

S32 UString::Save(FSFile &file) const
{
    U32 written;
    U32 size = mLength + 1;
    S32 result = file.Write(size);
    if (result == 0) {
        result = file.Write(mText, mLength + 1, written);
        if (result == 0 && written < mLength + 1)
            result = 9;
    }
    return result;
}

bool UString::Tokenize(const UString &separators, std::vector<UString> &tokens) const
{
    const U32 &none = 0;
    U32 notFound = separators.mLength;
    U32 first = none;
    bool between = true;
    tokens.clear();
    char character[2];
    character[1] = '\0';
    for (U32 i = 0; i < mLength + 1; i++) {
        character[0] = mText[i];
        if (between) {
            if (separators.Find(character) == notFound) {
                between = false;
                first = i;
            }
        } else if (separators.Find(character) != notFound || i == mLength) {
            tokens.push_back(GetIndexedSubstring(first, i - 1));
            between = true;
        }
    }
    return true;
}
