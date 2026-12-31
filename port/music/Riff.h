// The chunks of a RIFF file, one after the other. What a file doesn't have reads as 0.
#ifndef TD_MUSIC_RIFF_H
#define TD_MUSIC_RIFF_H

#include <stddef.h>
#include <string.h>

struct Chunk {
    char mName[5];                  // of a list or a form its kind
    const unsigned char *mData;
    size_t mSize;

    bool Is(const char *name) const { return memcmp(mName, name, 4) == 0; }

    unsigned int Get(size_t at, unsigned int bytes) const
    {
        unsigned int value = 0;
        if (at + bytes > mSize)
            return 0;
        while (bytes-- > 0)
            value = value << 8 | mData[at + bytes];
        return value;
    }

    int GetShort(size_t at) const { return (short)Get(at, 2); }
    int GetInt(size_t at) const { return (int)Get(at, 4); }

    double GetDouble(size_t at) const
    {
        unsigned long long bits = (unsigned long long)Get(at + 4, 4) << 32 | Get(at, 4);
        double value;
        memcpy(&value, &bits, sizeof(value));
        return value;
    }
};

class ChunkReader {
public:
    ChunkReader(const unsigned char *data, size_t size) : mAt(data), mLeft(size) {}
    explicit ChunkReader(const Chunk &list) : mAt(list.mData), mLeft(list.mSize) {}

    bool Next(Chunk &chunk)
    {
        if (mLeft < 8)
            return false;
        Chunk header = { "", mAt, 8 };
        size_t size = header.Get(4, 4), left = mLeft - 8;
        if (size > left)
            size = left;
        memcpy(chunk.mName, mAt, 4);
        chunk.mName[4] = 0;
        chunk.mData = mAt + 8;
        chunk.mSize = size;
        size_t whole = size + (size & 1) > left ? left : size + (size & 1);
        mAt += 8 + whole;
        mLeft = left - whole;
        if ((chunk.Is("RIFF") || chunk.Is("LIST")) && size >= 4) {
            memcpy(chunk.mName, chunk.mData, 4);
            chunk.mData += 4;
            chunk.mSize -= 4;
        }
        return true;
    }

private:
    const unsigned char *mAt;
    size_t mLeft;
};

#endif
