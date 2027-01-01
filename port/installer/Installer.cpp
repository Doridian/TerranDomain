// Inno Setup 5.6.2's format (Unicode), which all of GOG's installers of the game have (2.0.0.2974 and 2.0.0.3466), with the files as GOG's
// scripts name them. The layouts
// are as innoextract has them (NOTICES.md). Everything in the file is untrusted: lengths and places are checked.
#include "Installer.h"

#include "lzma/Lzma2Dec.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <memory>
#include <stdexcept>
#include <stdlib.h>
#include <string.h>
#include <system_error>
#include <vector>

const char kInstallerGame[] = "Empire Earth";
const char kInstallerConquest[] = "Empire Earth - The Art of Conquest";

typedef std::vector<uint8_t> Bytes;

static const char kVersion[] = "Inno Setup Setup Data (5.6.2) (u)";
static const uint8_t kOffsetsMark[12] = { 'r', 'D', 'l', 'P', 't', 'S', 0xcd, 0xe6, 0xd7, '{', 0x0b, '*' };
static const size_t kOffsetsSize = 44;
static const size_t kLookedThrough = 8 << 20;           // for the mark: Setup's own program is smaller
static const uint32_t kMaxHeaders = 64 << 20;
static const size_t kPart = 1 << 20;                    // read, and unpacked, at once

class Problem : public std::runtime_error {
public:
    explicit Problem(const std::string &text) : std::runtime_error(text) {}
};

static const char kDamaged[] = "The installer is damaged, or was not downloaded completely.";

class FileSource : public InstallerSource {
public:
    explicit FileSource(const std::string &path) : mFile(std::filesystem::u8path(path), std::ios::binary), mSize(0)
    {
        if (mFile.seekg(0, std::ios::end))
            mSize = (uint64_t)mFile.tellg();
    }
    bool IsOpen() const { return mFile.is_open(); }
    virtual uint64_t GetSize() { return mSize; }
    virtual bool Read(uint64_t at, void *data, size_t size)
    {
        mFile.clear();
        mFile.seekg((std::streamoff)at);
        return (bool)mFile.read((char *)data, (std::streamsize)size);
    }

private:
    std::ifstream mFile;
    uint64_t mSize;
};

InstallerSource *InstallerOpenFile(const std::string &path)
{
    std::error_code error;
    if (!std::filesystem::is_regular_file(std::filesystem::u8path(path), error))
        return NULL;
    FileSource *source = new FileSource(path);
    if (source->IsOpen())
        return source;
    delete source;
    return NULL;
}

static uint32_t Get32(const uint8_t *at) { return at[0] | at[1] << 8 | at[2] << 16 | (uint32_t)at[3] << 24; }
static uint64_t Get64(const uint8_t *at) { return Get32(at) | (uint64_t)Get32(at + 4) << 32; }

static uint32_t Crc32(const uint8_t *data, size_t size)
{
    uint32_t sum = 0xffffffff;
    for (size_t i = 0; i < size; i++) {
        sum ^= data[i];
        for (int bit = 0; bit < 8; bit++)
            sum = sum >> 1 ^ (sum & 1 ? 0xedb88320 : 0);
    }
    return ~sum;
}

class Sha1 {
public:
    Sha1() : mSize(0) { static const uint32_t kStart[5] = { 0x67452301, 0xefcdab89, 0x98badcfe, 0x10325476, 0xc3d2e1f0 }; memcpy(mState, kStart, sizeof(mState)); }

    void Add(const uint8_t *data, size_t size)
    {
        while (size > 0) {
            size_t used = mSize % 64, part = std::min(size, 64 - used);
            memcpy(mBlock + used, data, part);
            mSize += part;
            data += part;
            size -= part;
            if (mSize % 64 == 0)
                AddBlock();
        }
    }

    void Finish(uint8_t sum[20])
    {
        uint64_t bits = mSize * 8;
        uint8_t length[8], one = 0x80, zero = 0;
        for (int i = 0; i < 8; i++)
            length[i] = (uint8_t)(bits >> (56 - 8 * i));
        Add(&one, 1);
        while (mSize % 64 != 56)
            Add(&zero, 1);
        Add(length, 8);
        for (int i = 0; i < 20; i++)
            sum[i] = (uint8_t)(mState[i / 4] >> (24 - i % 4 * 8));
    }

private:
    static uint32_t Turn(uint32_t value, int by) { return value << by | value >> (32 - by); }

    void AddBlock()
    {
        uint32_t w[80], a = mState[0], b = mState[1], c = mState[2], d = mState[3], e = mState[4];
        for (int i = 0; i < 16; i++)
            w[i] = (uint32_t)mBlock[4 * i] << 24 | mBlock[4 * i + 1] << 16 | mBlock[4 * i + 2] << 8 | mBlock[4 * i + 3];
        for (int i = 16; i < 80; i++)
            w[i] = Turn(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
        for (int i = 0; i < 80; i++) {
            uint32_t f = i < 20 ? ((b & c) | (~b & d)) + 0x5a827999 : i < 40 ? (b ^ c ^ d) + 0x6ed9eba1
                       : i < 60 ? ((b & c) | (b & d) | (c & d)) + 0x8f1bbcdc : (b ^ c ^ d) + 0xca62c1d6;
            uint32_t next = Turn(a, 5) + f + e + w[i];
            e = d;
            d = c;
            c = Turn(b, 30);
            b = a;
            a = next;
        }
        mState[0] += a;
        mState[1] += b;
        mState[2] += c;
        mState[3] += d;
        mState[4] += e;
    }

    uint32_t mState[5];
    uint8_t mBlock[64];
    uint64_t mSize;
};

static void *Allocate(ISzAllocPtr, size_t size) { return malloc(size); }
static void Free(ISzAllocPtr, void *memory) { free(memory); }
static const ISzAlloc kMemory = { Allocate, Free };

static void ReadSource(InstallerSource &source, uint64_t at, void *data, size_t size)
{
    if (at > source.GetSize() || size > source.GetSize() - at || !source.Read(at, data, size))
        throw Problem(kDamaged);
}

// The headers' blocks: LZMA in parts of 4 KB, each behind its sum
static Bytes ReadBlock(InstallerSource &source, uint64_t &at)
{
    uint8_t head[9];
    ReadSource(source, at, head, sizeof(head));
    uint32_t stored = Get32(head + 4);
    if (Crc32(head + 4, 5) != Get32(head) || stored > kMaxHeaders)
        throw Problem(kDamaged);
    Bytes raw(stored), packed;
    ReadSource(source, at + sizeof(head), raw.data(), stored);
    at += sizeof(head) + stored;
    for (size_t i = 0; i < stored; i += 4 + 4096) {
        if (stored - i <= 4)
            throw Problem(kDamaged);
        size_t size = std::min<size_t>(stored - i - 4, 4096);
        if (Crc32(&raw[i + 4], size) != Get32(&raw[i]))
            throw Problem(kDamaged);
        packed.insert(packed.end(), raw.begin() + i + 4, raw.begin() + i + 4 + size);
    }
    if (head[8] == 0)
        return packed;
    if (packed.size() < LZMA_PROPS_SIZE)
        throw Problem(kDamaged);

    CLzmaDec decoder;
    LzmaDec_CONSTRUCT(&decoder)
    if (LzmaDec_Allocate(&decoder, packed.data(), LZMA_PROPS_SIZE, &kMemory) != SZ_OK)
        throw Problem(kDamaged);
    LzmaDec_Init(&decoder);
    Bytes out;
    size_t from = LZMA_PROPS_SIZE;
    for (;;) {
        size_t had = out.size();
        out.resize(had + kPart);
        SizeT made = kPart, used = packed.size() - from;
        ELzmaStatus status;
        SRes result = LzmaDec_DecodeToBuf(&decoder, &out[had], &made, packed.data() + from, &used, LZMA_FINISH_ANY, &status);
        out.resize(had + made);
        from += used;
        if (result != SZ_OK || out.size() > kMaxHeaders) {
            LzmaDec_Free(&decoder, &kMemory);
            throw Problem(kDamaged);
        }
        if (made == 0)
            break;
    }
    LzmaDec_Free(&decoder, &kMemory);
    return out;
}

class Reader {
public:
    explicit Reader(const Bytes &data) : mData(data), mAt(0) {}

    const uint8_t *Take(size_t size)
    {
        if (size > mData.size() - mAt)
            throw Problem(kDamaged);
        mAt += size;
        return mData.data() + mAt - size;
    }
    uint32_t Take32() { return Get32(Take(4)); }
    void SkipStrings(int count)
    {
        while (count-- > 0)
            Take(Take32());
    }
    // UTF-16, of which the game's names only have ASCII
    std::string TakeString()
    {
        uint32_t size = Take32();
        const uint8_t *from = Take(size);
        std::string text;
        for (uint32_t i = 0; i + 1 < size; i += 2)
            text += from[i + 1] == 0 && from[i] >= 0x20 && from[i] < 0x7f ? (char)from[i] : '?';
        return text;
    }

private:
    const Bytes &mData;
    size_t mAt;
};

// A part of a file, as GOG has them: packed by zlib, and maybe again in one of Inno Setup's chunks
struct Part {
    uint64_t mChunkAt;          // in the installer
    uint64_t mChunkSize;
    bool mIsPacked;             // the chunk is
    uint64_t mOffset;           // in the chunk, unpacked
    uint32_t mSize;
    uint8_t mSum[20];           // of it as zlib has it
    uint32_t mFullSize;
};

struct File {
    std::string mName;          // in the folder, with /
    std::vector<Part> mParts;
};

enum { kHeaderStrings = 34, kVersions = 20, kLZMA2 = 4, kDataSize = 74, kHasCalls = 1 << 4, kIsEncrypted = 1 << 6, kIsPacked = 1 << 7 };
static const uint32_t kMaxPart = 64 << 20;

// A name that stays in the folder
static bool IsPlainName(const std::string &name)
{
    if (name.empty() || name[0] == '/' || name.find_first_of(":?{}") != std::string::npos)
        return false;
    for (size_t at = 0; at <= name.size();) {
        size_t end = std::min(name.find('/', at), name.size());
        std::string part = name.substr(at, end - at);
        if (part.empty() || part == "." || part == "..")
            return false;
        at = end + 1;
    }
    return true;
}

// What a call in the installer's script is given: 'text' or a number. Empty if it isn't that function's
static std::vector<std::string> GetArguments(const std::string &call, const char *function)
{
    std::vector<std::string> arguments;
    size_t at = strlen(function);
    if (call.compare(0, at, function) != 0 || call.size() < at + 2 || call[at] != '(')
        return arguments;
    for (at++; at < call.size();) {
        size_t end;
        if (call[at] == '\'') {
            end = call.find('\'', at + 1);
            arguments.push_back(call.substr(at + 1, end == std::string::npos ? end : end - at - 1));
            end = call.find_first_of(",)", end);
        } else {
            end = call.find_first_of(",)", at);
            arguments.push_back(call.substr(at, end == std::string::npos ? end : end - at));
        }
        if (end == std::string::npos)
            throw Problem(kDamaged);
        at = call.find_first_not_of(' ', end + 1);
    }
    return arguments;
}

static std::vector<File> ReadHeaders(InstallerSource &source, const std::string &folder)
{
    Bytes start((size_t)std::min<uint64_t>(source.GetSize(), kLookedThrough));
    ReadSource(source, 0, start.data(), start.size());
    uint64_t headersAt = 0, dataAt = 0;
    for (Bytes::iterator at = start.begin(); headersAt == 0;) {
        at = std::search(at, start.end(), kOffsetsMark, kOffsetsMark + sizeof(kOffsetsMark));
        if ((size_t)(start.end() - at) < kOffsetsSize)
            throw Problem("That isn't GOG's installer of Empire Earth.");
        // the program has the mark in its code, too
        if (Crc32(&*at, kOffsetsSize - 4) == Get32(&*at + kOffsetsSize - 4)) {
            headersAt = Get32(&*at + 32);
            dataAt = Get32(&*at + 36);
        }
        ++at;
    }

    char version[64];
    ReadSource(source, headersAt, version, sizeof(version));
    if (strncmp(version, kVersion, sizeof(version)) != 0)
        throw Problem("This installer is of a kind that TerranDomain can't unpack. Install the game with it, and choose the folder.");
    headersAt += sizeof(version);
    Bytes first = ReadBlock(source, headersAt), second = ReadBlock(source, headersAt);

    Reader in(first);
    in.SkipStrings(kHeaderStrings);
    uint32_t languages = in.Take32(), messages = in.Take32(), permissions = in.Take32(), types = in.Take32();
    uint32_t components = in.Take32(), tasks = in.Take32(), folders = in.Take32(), files = in.Take32(), data = in.Take32();
    in.Take(7 * 4);                                         // icons and others, which come behind the files
    in.Take(kVersions + 4 + 4 + 1 + 20 + 8 + 8 + 4 + 5);    // to the kind of packing
    uint8_t packing = *in.Take(1);
    in.Take(1 + 1 + 1 + 1 + 8 + 6);
    struct { uint32_t mCount; int mStrings; size_t mRest; } const skipped[] = {
        { languages, 10, 21 }, { messages, 2, 4 }, { permissions, 1, 0 }, { types, 4, kVersions + 10 },
        { components, 5, kVersions + 22 }, { tasks, 6, kVersions + 6 }, { folders, 7, kVersions + 7 },
    };
    for (const auto &each : skipped) {
        for (uint32_t i = 0; i < each.mCount; i++) {
            in.SkipStrings(each.mStrings);
            in.Take(each.mRest);
        }
    }
    if (packing != kLZMA2 || (uint64_t)data * kDataSize != second.size())
        throw Problem(kDamaged);

    // GOG's scripts give the files their names: the first part's call has the name and how many parts there are
    std::vector<File> found;
    unsigned long left = 0;
    bool isWanted = false;
    for (uint32_t i = 0; i < files; i++) {
        in.SkipStrings(4 + 4);
        std::string after = in.TakeString(), before = in.TakeString();
        in.Take(kVersions);
        uint32_t location = in.Take32();
        in.Take(4 + 8 + 2 + 4 + 1);
        std::vector<std::string> first = GetArguments(before, "before_install"), part = GetArguments(after, "after_install");
        if (first.size() == 3) {
            std::string name = first[1];
            std::replace(name.begin(), name.end(), '\\', '/');
            if (left != 0)
                throw Problem(kDamaged);
            left = strtoul(first[2].c_str(), NULL, 10);
            isWanted = name.compare(0, folder.size() + 1, folder + "/") == 0;
            if (isWanted) {
                name.erase(0, folder.size() + 1);
                if (!IsPlainName(name))
                    throw Problem(kDamaged);
                found.push_back(File());
                found.back().mName = name;
            }
        }
        if (part.size() != 3)
            continue;
        if (left-- == 0 || location >= data)
            throw Problem(kDamaged);
        if (!isWanted)
            continue;
        const uint8_t *entry = &second[(size_t)location * kDataSize];
        uint32_t flags = entry[72] | entry[73] << 8;
        uint64_t size = Get64(entry + 20), fullSize = strtoull(part[2].c_str(), NULL, 10);
        // the first two: in other files than this one
        if (Get32(entry) != 0 || Get32(entry + 4) != 0 || (flags & (kIsEncrypted | kHasCalls)) != 0 || size > kMaxPart || fullSize > kMaxPart)
            throw Problem(kDamaged);
        Part one = { dataAt + Get32(entry + 8), Get64(entry + 28), (flags & kIsPacked) != 0, Get64(entry + 12), (uint32_t)size, {}, (uint32_t)fullSize };
        memcpy(one.mSum, entry + 36, sizeof(one.mSum));
        found.back().mParts.push_back(one);
    }
    if (found.empty() || left != 0)
        throw Problem("That isn't GOG's installer of Empire Earth.");
    return found;
}

// What a chunk unpacks to, from its start on
class Unpacker {
public:
    Unpacker(InstallerSource &source, const Part &part)
        : mSource(source), mAt(part.mChunkAt + 4), mLeft(part.mChunkSize), mIsPacked(part.mIsPacked), mIn(kPart), mUsed(0), mHas(0)
    {
        uint8_t mark[4], dictionary;
        Lzma2Dec_CONSTRUCT(&mDecoder)
        ReadSource(source, part.mChunkAt, mark, sizeof(mark));
        if (memcmp(mark, "zlb\x1a", 4) != 0)
            throw Problem(kDamaged);
        if (mIsPacked) {
            Fill();
            dictionary = mIn[mUsed++];
            if (Lzma2Dec_Allocate(&mDecoder, dictionary, &kMemory) != SZ_OK)
                throw Problem("There isn't enough memory to unpack the installer.");
            Lzma2Dec_Init(&mDecoder);
        }
    }
    ~Unpacker() { Lzma2Dec_Free(&mDecoder, &kMemory); }

    void Read(uint8_t *to, size_t size)
    {
        while (size > 0) {
            if (mUsed == mHas && mLeft > 0)
                Fill();
            SizeT made = size, used = mHas - mUsed;
            if (mIsPacked) {
                ELzmaStatus status;
                if (Lzma2Dec_DecodeToBuf(&mDecoder, to, &made, &mIn[0] + mUsed, &used, LZMA_FINISH_ANY, &status) != SZ_OK)
                    throw Problem(kDamaged);
            } else {
                made = used = std::min(made, used);
                memcpy(to, &mIn[0] + mUsed, made);
            }
            if (made == 0 && used == 0)
                throw Problem(kDamaged);
            mUsed += used;
            to += made;
            size -= made;
        }
    }

private:
    Unpacker(const Unpacker &);

    void Fill()
    {
        mHas = (size_t)std::min<uint64_t>(mLeft, mIn.size());
        mUsed = 0;
        if (mHas == 0)
            throw Problem(kDamaged);
        ReadSource(mSource, mAt, &mIn[0], mHas);
        mAt += mHas;
        mLeft -= mHas;
    }

    InstallerSource &mSource;
    uint64_t mAt, mLeft;
    bool mIsPacked;
    Bytes mIn;
    size_t mUsed, mHas;
    CLzma2Dec mDecoder;
};

// zlib's format (RFC 1950 and 1951), from memory to memory
class Inflater {
public:
    Inflater(const Bytes &in, Bytes &out) : mIn(in), mOut(out), mAt(0), mMade(0), mBits(0), mCount(0) {}

    // whether it was exactly as much as there is room for, and its sum is right
    bool Run()
    {
        if (mIn.size() < 6 || (mIn[0] & 15) != 8 || (mIn[0] << 8 | mIn[1]) % 31 != 0 || (mIn[1] & 32) != 0)
            return false;
        mAt = 2;
        for (bool isLast = false; !isLast;) {
            isLast = Take(1) != 0;
            uint32_t kind = Take(2);
            if (!(kind == 0 ? CopyStored() : kind == 1 ? ReadFixed() : kind == 2 ? ReadOwn() : false))
                return false;
        }
        size_t at = mAt - mCount / 8;
        if (mMade != mOut.size() || at > mIn.size() || mIn.size() - at < 4)
            return false;
        uint32_t a = 1, b = 0;
        for (size_t i = 0; i < mMade;) {
            for (size_t end = std::min(mMade, i + 5552); i < end; i++) {
                a += mOut[i];
                b += a;
            }
            a %= 65521;
            b %= 65521;
        }
        return (b << 16 | a) == ((uint32_t)mIn[at] << 24 | mIn[at + 1] << 16 | mIn[at + 2] << 8 | mIn[at + 3]);
    }

private:
    enum { kLongest = 15 };
    // for each of the next 15 bits what they begin with: the symbol, and above it the code's length, 0 if there is no such code
    typedef std::vector<uint16_t> Table;

    void Need(unsigned int count)
    {
        while (mCount < count) {            // zeros behind the end: what is made of them has the wrong size or sum
            mBits |= (uint64_t)(mAt < mIn.size() ? mIn[mAt] : 0) << mCount;
            mAt++;
            mCount += 8;
        }
    }
    uint32_t Take(unsigned int count)
    {
        Need(count);
        uint32_t value = (uint32_t)(mBits & ((1u << count) - 1));
        mBits >>= count;
        mCount -= count;
        return value;
    }

    static bool MakeTable(const uint8_t *lengths, int count, Table &table)
    {
        uint32_t code = 0;
        table.assign(1 << kLongest, 0);
        for (int length = 1; length <= kLongest; length++, code <<= 1) {
            for (int symbol = 0; symbol < count; symbol++) {
                if (lengths[symbol] != length)
                    continue;
                if (code >> length != 0)
                    return false;
                uint32_t turned = 0;
                for (int bit = 0; bit < length; bit++)
                    turned |= (code >> bit & 1) << (length - 1 - bit);
                for (uint32_t i = turned; i < table.size(); i += 1u << length)
                    table[i] = (uint16_t)(length << 12 | symbol);
                code++;
            }
        }
        return true;
    }
    int TakeSymbol(const Table &table)
    {
        Need(kLongest);
        uint32_t found = table[mBits & ((1 << kLongest) - 1)];
        uint32_t length = found >> 12;
        if (length == 0)
            return -1;
        mBits >>= length;
        mCount -= length;
        return found & 0xfff;
    }

    bool CopyStored()
    {
        Take(mCount % 8);
        uint32_t size = Take(16);
        if ((size ^ Take(16)) != 0xffff)
            return false;
        mAt -= mCount / 8;
        mBits = mCount = 0;
        if (mAt > mIn.size() || size > mIn.size() - mAt || size > mOut.size() - mMade)
            return false;
        memcpy(mOut.data() + mMade, mIn.data() + mAt, size);
        mAt += size;
        mMade += size;
        return true;
    }

    bool ReadFixed()
    {
        uint8_t lengths[288], distances[30];
        for (int i = 0; i < 288; i++)
            lengths[i] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8;
        memset(distances, 5, sizeof(distances));
        Table codes, places;
        return MakeTable(lengths, 288, codes) && MakeTable(distances, 30, places) && ReadCodes(codes, places);
    }

    bool ReadOwn()
    {
        static const uint8_t kOrder[19] = { 16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15 };
        uint8_t lengths[286 + 30] = {}, small[19] = {};
        int codeCount = Take(5) + 257, placeCount = Take(5) + 1, smallCount = Take(4) + 4;
        Table table, places;
        if (codeCount > 286 || placeCount > 30)
            return false;
        for (int i = 0; i < smallCount; i++)
            small[kOrder[i]] = (uint8_t)Take(3);
        if (!MakeTable(small, 19, table))
            return false;
        for (int i = 0; i < codeCount + placeCount;) {
            int symbol = TakeSymbol(table);
            if (symbol < 0 || (symbol == 16 && i == 0))
                return false;
            if (symbol < 16) {
                lengths[i++] = (uint8_t)symbol;
                continue;
            }
            uint8_t value = symbol == 16 ? lengths[i - 1] : 0;
            int count = symbol == 16 ? 3 + Take(2) : symbol == 17 ? 3 + Take(3) : 11 + Take(7);
            if (count > codeCount + placeCount - i)
                return false;
            while (count-- > 0)
                lengths[i++] = value;
        }
        return MakeTable(lengths, codeCount, table) && MakeTable(lengths + codeCount, placeCount, places) && ReadCodes(table, places);
    }

    bool ReadCodes(const Table &codes, const Table &places)
    {
        static const uint16_t kSizes[29] = { 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258 };
        static const uint8_t kSizeBits[29] = { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0 };
        static const uint16_t kBack[30] = { 1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073,
                                            4097, 6145, 8193, 12289, 16385, 24577 };
        for (;;) {
            int symbol = TakeSymbol(codes);
            if (symbol == 256)
                return true;
            if (symbol < 0 || symbol > 285 || mMade == mOut.size() || mAt > mIn.size() + 8)
                return false;
            if (symbol < 256) {
                mOut[mMade++] = (uint8_t)symbol;
                continue;
            }
            size_t size = kSizes[symbol - 257] + Take(kSizeBits[symbol - 257]);
            int place = TakeSymbol(places);
            if (place < 0 || place > 29)
                return false;
            size_t back = kBack[place] + Take(place < 4 ? 0 : place / 2 - 1);
            if (back > mMade || size > mOut.size() - mMade)
                return false;
            for (; size > 0; size--, mMade++)
                mOut[mMade] = mOut[mMade - back];
        }
    }

    const Bytes &mIn;
    Bytes &mOut;
    size_t mAt, mMade;
    uint64_t mBits;
    unsigned int mCount;
};

static void UnpackAll(InstallerSource &source, const std::string &folder, const std::string &to,
                      const std::function<void(uint64_t, uint64_t)> &progress)
{
    const std::vector<File> files = ReadHeaders(source, folder);
    const std::filesystem::path root = std::filesystem::u8path(to);
    std::error_code error;
    std::unique_ptr<Unpacker> chunk;
    uint64_t chunkAt = 0, at = 0, all = 0, done = 0;

    for (const File &file : files) {
        for (const Part &part : file.mParts)
            all += part.mFullSize;
    }
    for (const File &file : files) {
        const std::filesystem::path path = root / std::filesystem::u8path(file.mName);
        std::filesystem::create_directories(path.parent_path(), error);
        std::ofstream out(path, std::ios::binary | std::ios::trunc);
        for (const Part &part : file.mParts) {
            if (!chunk || chunkAt != part.mChunkAt || at > part.mOffset) {
                chunk.reset();
                chunk.reset(new Unpacker(source, part));
                chunkAt = part.mChunkAt;
                at = 0;
            }
            Bytes packed(kPart);
            for (; at < part.mOffset; at += packed.size()) {        // others that are before it
                packed.resize((size_t)std::min<uint64_t>(part.mOffset - at, kPart));
                chunk->Read(packed.data(), packed.size());
            }
            packed.resize(part.mSize);
            chunk->Read(packed.data(), packed.size());
            at += packed.size();
            Sha1 sum;
            uint8_t found[20];
            sum.Add(packed.data(), packed.size());
            sum.Finish(found);
            Bytes full(part.mFullSize);
            if (memcmp(found, part.mSum, sizeof(found)) != 0 || !Inflater(packed, full).Run())
                throw Problem(kDamaged);
            out.write((const char *)full.data(), (std::streamsize)full.size());
            done += full.size();
            progress(done, all);
        }
        out.close();
        if (!out)
            throw Problem("A file can't be written: " + file.mName + ". Is there enough room?");
    }
}

std::string InstallerUnpack(InstallerSource &source, const std::string &folder, const std::string &to,
                            const std::function<void(uint64_t, uint64_t)> &progress)
{
    try {
        UnpackAll(source, folder, to, progress);
    } catch (const std::bad_alloc &) {
        return "There isn't enough memory to unpack the installer.";
    } catch (const std::exception &problem) {
        return problem.what();
    }
    return "";
}
