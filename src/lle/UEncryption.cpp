#include "UEncryption.h"
#include "UWideString.h"

#include <stdio.h>

struct Key {
    U32 mShift;
    U32 mMask;
};

static const Key sKeys[] = {
    { 3, 0xb7b226bd },
    { 5, 0x35013685 },
    { 11, 0x007445a5 },
    { 21, 0x5c46fcc5 },
};

enum {
    kKeyUString = 0,
    kKeyAuthorizationCode = 2,
    kKeyExpiration = 3
};

#define SUM_OF_BYTES(value) \
    ((((value) >> 16) & 0xff) + (((value) >> 8) & 0xff) + ((value) & 0xff) + ((value) >> 24))

static void Encrypt(U32 value, U32 key, UString &encrypted)
{
    value = value << sKeys[key].mShift | value >> (32 - sKeys[key].mShift);
    value ^= sKeys[key].mMask;
    sprintf(encrypted, "%08X", value);
}

static void Decrypt(const UString &encrypted, U32 key, U32 &value)
{
    U32 bits;
    sscanf(encrypted, "%X", &bits);
    bits ^= sKeys[key].mMask;
    value = bits << (32 - sKeys[key].mShift) | bits >> sKeys[key].mShift;
}

void UEEncryptAuthorizationCode(UString &code, UString &encrypted)
{
    UString part;
    UString text;
    U32 value;

    part = code.GetSubstring(0, 8);
    sscanf(part, "%X", &value);
    Encrypt(value, kKeyAuthorizationCode, text);
    encrypted = text;
    part = code.GetSubstring(8, 8);
    sscanf(part, "%X", &value);
    Encrypt(value, kKeyAuthorizationCode, text);
    encrypted += text;
}

void UEDecryptAuthorizationCode(UString &encrypted, U32 &first, U32 &second)
{
    UString part;

    part = encrypted.GetSubstring(0, 8);
    Decrypt(part, kKeyAuthorizationCode, first);
    part = encrypted.GetSubstring(8, 8);
    Decrypt(part, kKeyAuthorizationCode, second);
}

void UEEncryptExpiration(U32 first, U32 second, UString &encrypted)
{
    UString text;

    Encrypt(first, kKeyExpiration, text);
    encrypted = text;
    Encrypt(second, kKeyExpiration, text);
    encrypted += text;
    Encrypt(SUM_OF_BYTES(first) + SUM_OF_BYTES(second), kKeyExpiration, text);
    encrypted += text;
}

bool UEDecryptExpiration(const UString &encrypted, U32 &first, U32 &second)
{
    UString part;
    U32 sum = 0;

    part = encrypted.GetSubstring(0, 8);
    Decrypt(part, kKeyExpiration, first);
    part = encrypted.GetSubstring(8, 8);
    Decrypt(part, kKeyExpiration, second);
    U32 expected = SUM_OF_BYTES(first) + SUM_OF_BYTES(second);
    part = encrypted.GetSubstring(16, 8);
    Decrypt(part, kKeyExpiration, sum);
    return sum == expected;
}

void UEEncryptGUID(U32 value, UString &string, U32 key, UString &encrypted)
{
    UString text;

    if (string.GetLength() % 4 == 1)
        string += "   ";
    else if (string.GetLength() % 4 == 2)
        string += "  ";
    else if (string.GetLength() % 4 == 3)
        string += " ";

    Encrypt(value, key, text);
    encrypted = text;
    Encrypt(string.GetLength(), key, text);
    encrypted = encrypted + text;
    int i;
    for (i = 0; i < string.GetLength(); i += 4) {
        U32 characters = string[i] << 8;
        characters = (characters | string[i + 1]) << 8;
        characters = (characters | string[i + 2]) << 8;
        characters |= string[i + 3];
        Encrypt(characters, key, text);
        encrypted += text;
    }

    U32 sum = SUM_OF_BYTES(value) + SUM_OF_BYTES(string.GetLength());
    for (i = 0; i < string.GetLength(); i++)
        sum += string[i];
    Encrypt(sum, key, text);
    encrypted += text;
}

bool UEDecryptGUID(const UString &encrypted, U32 key, U32 &value, UString &string)
{
    UString part;
    U32 sum = 0;
    U32 length;
    U32 characters;

    part = encrypted.GetSubstring(0, 8);
    Decrypt(part, key, value);
    part = encrypted.GetSubstring(8, 8);
    Decrypt(part, key, length);
    int i;
    for (i = 16; i < length * 2 + 16; i += 8) {
        part = encrypted.GetSubstring(i, 8);
        Decrypt(part, key, characters);
        sprintf(part, "%c%c%c%c", (char)(characters >> 24), (char)(characters >> 16), (char)(characters >> 8),
                (char)characters);
        string += part;
    }

    U32 expected = SUM_OF_BYTES(value) + SUM_OF_BYTES(length);
    for (i = 0; i < string.GetLength(); i++)
        expected += string[i];
    part = encrypted.GetSubstring(length * 2 + 16, 8);
    Decrypt(part, key, sum);
    return sum == expected;
}

// as the original appends here, through four UWideStrings
#define APPEND(string, text) \
    string = UString((const char *)UWideString(string) + UWideString(text))

void UEEncryptUString(const UString &string, UString &encrypted)
{
    UString padded(string);
    UString text;

    Encrypt(string.GetLength(), kKeyUString, text);
    encrypted = text;
    if (string.GetLength() % 4 == 1)
        APPEND(padded, "   ");
    else if (string.GetLength() % 4 == 2)
        padded += UString("  ");
    else if (string.GetLength() % 4 == 3)
        padded += UString(" ");

    Encrypt(padded.GetLength(), kKeyUString, text);
    APPEND(encrypted, text);
    int i;
    for (i = 0; i < padded.GetLength(); i += 4) {
        U32 characters = padded[i] << 8;
        characters = (characters | padded[i + 1]) << 8;
        characters = (characters | padded[i + 2]) << 8;
        characters |= padded[i + 3];
        Encrypt(characters, kKeyUString, text);
        APPEND(encrypted, text);
    }

    U32 sum = SUM_OF_BYTES(string.GetLength()) + SUM_OF_BYTES(padded.GetLength());
    for (i = 0; i < padded.GetLength(); i++)
        sum += padded[i];
    Encrypt(sum, kKeyUString, text);
    APPEND(encrypted, text);
}

bool UEDecryptUString(const UString &encrypted, UString &string)
{
    UString part;
    UString padded;
    U32 sum = 0;
    U32 length;
    U32 paddedLength;
    U32 characters;

    part = encrypted.GetSubstring(0, 8);
    Decrypt(part, kKeyUString, length);
    part = encrypted.GetSubstring(8, 8);
    Decrypt(part, kKeyUString, paddedLength);
    int i;
    for (i = 16; i < paddedLength * 2 + 16; i += 8) {
        part = encrypted.GetSubstring(i, 8);
        Decrypt(part, kKeyUString, characters);
        sprintf(part, "%c%c%c%c", (char)(characters >> 24), (char)(characters >> 16), (char)(characters >> 8),
                (char)characters);
        padded += part;
    }
    string = padded.GetSubstring(0, length);

    U32 expected = SUM_OF_BYTES(length) + SUM_OF_BYTES(paddedLength);
    for (i = 0; i < padded.GetLength(); i++)
        expected += padded[i];
    part = encrypted.GetSubstring(paddedLength * 2 + 16, 8);
    Decrypt(part, kKeyUString, sum);
    return sum == expected;
}
