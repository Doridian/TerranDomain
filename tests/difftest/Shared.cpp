// What the program under Wine and the native one have in common: the tests'
// random numbers, and what they Put. VC6 and clang both compile it.
#include "Difftest.h"
#include "Record.h"

#include <stdlib.h>
#include <string.h>

void Test::Start(const char *name, bool isOriginal, U32 mostCases)
{
    mName = name;
    mIsOriginal = isOriginal;
    mCase = 0;
    mSeed = 1;
    mSize = 0;
    mRoom = 1 << 20;
    mData = (char *)malloc(mRoom);
    mCases = (U32 *)malloc(mostCases * sizeof(U32));
    mRecordSize = 0;
    mRecordRoom = 1 << 20;
    mRecord = (char *)malloc(mRecordRoom);
    mRecordCases = (U32 *)malloc(mostCases * sizeof(U32));
    mIsLeftOut = false;
}

bool Test::NextCase(U32 count)
{
    mIsLeftOut = false;
    if (mCase >= count)
        return false;
    mRecordCases[mCase] = mRecordSize;
    mCases[mCase++] = mSize;
    mSeed = mCase * 0x9e3779b9;
    if (mSeed == 0)
        mSeed = 1;
    Random();
    Random();
    return true;
}

U32 Test::Random()
{
    // xorshift: nothing of the generators under test
    mSeed ^= mSeed << 13;
    mSeed ^= mSeed >> 17;
    mSeed ^= mSeed << 5;
    return mSeed;
}

S32 Test::Random(S32 low, S32 high)
{
    U32 count = (U32)(high - low) + 1;
    return count == 0 ? (S32)Random() : low + (S32)(Random() % count);
}

float Test::RandomFloat()
{
    static const U32 kSpecial[] = {
        0x00000000, 0x80000000, 0x3f800000, 0xbf800000, 0x3f7fffff, 0x3f800001, 0xbf7fffff, 0xbf800001,
        0x00000001, 0x80000001, 0x007fffff, 0x00800000, 0x7f7fffff, 0xff7fffff, 0x7f800000, 0xff800000,
        0x7fc00000, 0xffc00000, 0x40490fdb, 0xc0490fdb, 0x3fc90fdb, 0xbfc90fdb, 0x3f000000, 0xbf000000,
    };
    U32 bits = OneIn(4) ? kSpecial[Random(0, sizeof(kSpecial) / sizeof(*kSpecial) - 1)] : Random();
    if ((bits & 0x7f800000) == 0x7f800000 && (bits & 0x7fffff) != 0)
        bits |= 0x400000;       // a signalling NaN changes when it's passed on
    if ((bits & 0x7f800000) == 0x7f800000)
        LeaveOut();
    float value;
    memcpy(&value, &bits, sizeof(value));
    return value;
}

float Test::RandomFloat(float low, float high)
{
    return (float)(low + (double)Random() / 4294967295.0 * ((double)high - low));
}

void Test::RandomText(char *text, S32 maximumLength, const char *characters)
{
    S32 length = Random(0, maximumLength);
    S32 count = characters != 0 ? strlen(characters) : 0;
    for (S32 i = 0; i < length; i++)
        text[i] = count > 0 ? characters[Random(0, count - 1)] : (char)Random(1, 255);
    text[length] = '\0';
}

// from the record, on both of its ends; the case goes on
void Test::LeaveOut()
{
    if (mIsLeftOut || mCase == 0)
        return;
    mRecordSize = mRecordCases[mCase - 1];
    Record(kRecordLeftOut, 0, 0);
    mIsLeftOut = true;
}

// what the two sides under Wine are compared by, bit for bit
void Test::Keep(const void *data, U32 size)
{
#ifndef PORT
    if (mSize + size > mRoom) {
        mRoom = (mSize + size) * 2;
        mData = (char *)realloc(mData, mRoom);
    }
    memcpy(mData + mSize, data, size);
    mSize += size;
#endif
}

void Test::Record(U32 kind, const void *data, U32 size)
{
    if (mIsLeftOut)
        return;
    if (mRecordSize + size + 5 > mRecordRoom) {
        mRecordRoom = (mRecordSize + size + 5) * 2;
        mRecord = (char *)realloc(mRecord, mRecordRoom);
    }
    mRecord[mRecordSize++] = (char)kind;
    if (kind == kRecordBytes || kind == kRecordFloats || kind == kRecordText) {
        memcpy(mRecord + mRecordSize, &size, 4);
        mRecordSize += 4;
    }
    if (size > 0)
        memcpy(mRecord + mRecordSize, data, size);
    mRecordSize += size;
}

S32 MeasureText(const char *text, S32 length)
{
    S32 width = 0;
    for (S32 i = 0; i < length; i++)
        width += 3 + (unsigned char)text[i] * 7 % 11;
    return width;
}

// FNV-1a
void HashRecord(const char *record, U32 size, U32 *hash)
{
    unsigned __int64 value = ((unsigned __int64)0xcbf29ce4 << 32) + 0x84222325;
    const unsigned __int64 kPrime = ((unsigned __int64)1 << 40) + 0x1b3;
    for (U32 i = 0; i < size; i++)
        value = (value ^ (unsigned char)record[i]) * kPrime;
    hash[0] = (U32)value;
    hash[1] = (U32)(value >> 32);
}

// Which NaN comes out of a calculation is the processor's matter: one for all
static U32 OneNaN(U32 bits)
{
    return (bits & 0x7fffffff) > 0x7f800000 ? 0x7fc00000 : bits;
}

void Test::PutNumber(U32 value)
{
    Keep(&value, sizeof(value));
    Record(kRecordNumber, &value, sizeof(value));
}

void Test::Put(const void *data, U32 size)
{
    Keep(data, size);
    Record(kRecordBytes, data, size);
}

void Test::PutOwn(const void *data, U32 size)
{
    Keep(data, size);
}

void Test::PutFloats(const void *data, U32 size)
{
    Keep(data, size);
    U32 at = mRecordSize + 5;
    Record(kRecordFloats, data, size);
    for (U32 i = 0; i + 4 <= size && !mIsLeftOut; i += 4) {
        U32 bits;
        memcpy(&bits, mRecord + at + i, 4);
        bits = OneNaN(bits);
        memcpy(mRecord + at + i, &bits, 4);
    }
}

void Test::Put(float value)
{
    U32 bits;
    Keep(&value, sizeof(value));
    memcpy(&bits, &value, sizeof(bits));
    bits = OneNaN(bits);
    Record(kRecordFloat, &bits, sizeof(bits));
}

void Test::PutFloat(double value)
{
    volatile float rounded = (float)value;
    float result = rounded;
    U32 bits;
    Keep(&value, sizeof(value));
    memcpy(&bits, &result, sizeof(bits));
    bits = OneNaN(bits);
    Record(kRecordFloat, &bits, sizeof(bits));
}

void Test::Put(double value)
{
    U32 bits[2];
    Keep(&value, sizeof(value));
    memcpy(bits, &value, sizeof(bits));
    if ((bits[1] & 0x7ff00000) == 0x7ff00000 && ((bits[1] & 0xfffff) | bits[0]) != 0) {
        bits[0] = 0;
        bits[1] = 0x7ff80000;
    }
    Record(kRecordDouble, bits, sizeof(bits));
}

void Test::Put(const char *text)
{
    if (text == 0) {
        Put((S32)-1);
        return;
    }
    Keep(text, strlen(text) + 1);
    Record(kRecordText, text, strlen(text) + 1);
}
