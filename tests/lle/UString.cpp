#include "../difftest/Difftest.h"

#define private public
#include "../../src/lle/FSMemoryFile.h"
#include "../../src/lle/UEncryption.h"
#include "../../src/lle/UString.h"

static void PutString(Test &t, const UString &string)
{
    t.Put(string.mLength);
    t.Put(string.mAllocatedLength);
    t.Put((const char *)string);
}

// Some text, in more room than it needs or not. Strings are the same on both
// sides, as their memory is from one heap: these are of our making.
static UString RandomString(Test &t, S32 maximumLength, const char *characters = 0)
{
    static char text[100001];
    t.RandomText(text, maximumLength, characters);
    if (t.OneIn(2))
        return UString(text);
    UString string((U32)(strlen(text) + 1 + t.Random(0, 80)));
    string = text;
    // something left behind the end
    U32 length = string.GetLength();
    U32 rest = string.GetAllocatedLength() - length - 1;
    if (rest > 0) {
        t.RandomText(string.mText + length + 1, rest - 1, characters);
        string.mText[length + rest] = '\0';
    }
    return UString(string);                 // a copy, whether or not the compiler could do without
}

DIFFTEST(StringAssign, "??4UString@@QAEAAV0@ABV0@@Z")
{
    UString &(UString::*assign)(const UString &);
    t.Function(assign);
    while (t.Case(20000)) {
        UString string = RandomString(t, 100);
        UString other = RandomString(t, 100);
        if (t.OneIn(20)) {
            // 0 text, which the function looks for, isn't something a
            // constructor leaves
            operator delete(other.mText);
            other.mText = 0;
            string = "x";
            other.mAllocatedLength = t.Random(0, 1);
        }
        const UString &from = t.OneIn(20) ? string : other;
        t.Put(&(string.*assign)(from) == &string);
        PutString(t, string);
        t.Put(string.mText, string.mAllocatedLength);
        PutString(t, from);
    }
}

DIFFTEST(StringLoad, "UString::Load")
{
    S32 (UString::*load)(FSFile &);
    t.Function(load);
    while (t.Case(5000)) {
        // what Save writes, or a size that's more than there is, or 0, or
        // less than a size
        FSMemoryFile file;
        U32 written;
        char text[300];
        t.RandomText(text, 200);
        U32 size = strlen(text) + 1;
        U32 stored = t.OneIn(5) ? t.Random(0, size + 20) : t.OneIn(10) ? 0 : size;
        if (t.OneIn(5))
            text[t.Random(0, size)] = '\0';
        if (t.OneIn(20)) {
            file.Write((const unsigned char *)&stored, 3, written);
        } else {
            file.Write((const unsigned char *)&stored, 4, written);
            file.Write(text, size, written);
        }
        file.SetPosition(0, kFSFromStart, true);
        UString string = RandomString(t, 50);
        S32 position = 0;
        t.Put((string.*load)(file));
        PutString(t, string);
        file.GetPosition(position);
        t.Put(position);
    }
}

static void PutStrings(Test &t, const std::vector<UString> &strings)
{
    t.Put(strings.size());
    for (U32 i = 0; i < strings.size(); i++)
        PutString(t, strings[i]);
}

DIFFTEST(StringTokenize, "UString::Tokenize")
{
    bool (UString::*tokenize)(const UString &, std::vector<UString> &) const;
    t.Function(tokenize);
    while (t.Case(5000)) {
        UString string = RandomString(t, 60, t.OneIn(10) ? 0 : "ab ,;");
        UString separators = t.OneIn(10) ? RandomString(t, 5) : RandomString(t, 3, " ,;b");
        std::vector<UString> tokens;
        if (t.OneIn(3))
            tokens.push_back(UString("before"));
        t.Put((string.*tokenize)(separators, tokens));
        PutStrings(t, tokens);
        PutString(t, string);
    }
}

DIFFTEST(StringNestedTokenize, "UString::NestedTokenize")
{
    bool (UString::*tokenize)(const UString &, const UString &, std::vector<UString> &) const;
    t.Function(tokenize);
    while (t.Case(20000)) {
        UString string = RandomString(t, 60, t.OneIn(10) ? 0 : t.OneIn(2) ? "ab ,()" : "a (b)");
        UString separators = t.OneIn(10) ? RandomString(t, 5) : RandomString(t, 3, " ,;b");
        UString brackets(t.OneIn(10) ? "((" : t.OneIn(10) ? "a)" : t.OneIn(10) ? ") " : "()");
        std::vector<UString> tokens;
        if (t.OneIn(3))
            tokens.push_back(UString("before"));
        t.Put((string.*tokenize)(separators, brackets, tokens));
        PutStrings(t, tokens);
        PutString(t, string);
    }
}

DIFFTEST(EncryptString, "UEEncryptUString")
{
    void (*encrypt)(const UString &, UString &);
    bool (*decrypt)(const UString &, UString &);
    t.Function(encrypt);
    t.Find("UEDecryptUString", decrypt);
    while (t.Case(5000)) {
        // UWideString's functions stop at half a character of two bytes, on
        // both sides
        S32 most = t.OneIn(20) ? 1000 : 60;
        UString string = RandomString(t, most, t.OneIn(4) ? 0 : "abc XYZ019~\x01");
        UString encrypted = RandomString(t, 30);
        encrypt(string, encrypted);
        PutString(t, string);
        PutString(t, encrypted);
        UString again((U32)1200);
        t.Put(decrypt(encrypted, again));
        PutString(t, again);
    }
}

DIFFTEST(EncryptGUID, "UEEncryptGUID")
{
    void (*encrypt)(U32, UString &, U32, UString &);
    t.Function(encrypt);
    while (t.Case(10000)) {
        // short of room, it cuts. Long ones for the bytes of the length: few, as it copies all it
        // has for every four characters
        bool isLong = t.OneIn(2000);
        UString string = RandomString(t, isLong ? 100000 : 60, t.OneIn(4) ? 0 : "0123456789ABCDEF-{}");
        UString encrypted((U32)(isLong ? 300000 : t.Random(1, 300)));
        U32 key = t.OneIn(5) ? t.Random(0, 3) : t.Random();
        encrypt(key, string, t.Random(0, 3), encrypted);
        PutString(t, string);
        PutString(t, encrypted);
    }
}
