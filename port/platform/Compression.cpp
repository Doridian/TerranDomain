// PKWARE's Data Compression Library, as src/lle/UDataCompression.cpp calls it, over our own (tools/dcl.c):
// it writes the same bytes as the library in the original.
// first: they aren't meant for windows.h's min and max
#include <vector>

#include "Platform.h"

#include "../../src/lle/Pkware.h"

extern "C" {
size_t dcl_explode_up_to(const unsigned char *in, size_t size, unsigned char *out, size_t room, size_t *made);
size_t dcl_implode(const unsigned char *in, size_t size, unsigned window, unsigned char *out, size_t room);
}

typedef std::vector<unsigned char> Bytes;

static void ReadAll(PkwareRead read, void *parameter, Bytes &data)
{
    char part[4096];
    for (;;) {
        unsigned size = sizeof(part);
        unsigned count = read(part, &size, parameter);
        if (count == 0)
            return;
        data.insert(data.end(), part, part + count);
    }
}

static void WriteAll(PkwareWrite write, void *parameter, Bytes &data, size_t size)
{
    for (size_t at = 0; at < size;) {
        unsigned count = (unsigned)min(size - at, (size_t)4096);
        write((char *)&data[at], &count, parameter);
        at += count;
    }
}

unsigned explode(PkwareRead read, PkwareWrite write, char *, void *parameter)
{
    Bytes compressed;
    ReadAll(read, parameter, compressed);
    Bytes data(compressed.size() * 8 + 4096);
    size_t size;
    while (dcl_explode_up_to(compressed.data(), compressed.size(), &data[0], data.size(), &size) == 0) {
        if (size <= data.size())
            return 3;           // the stream is wrong
        data.resize(data.size() * 4);
    }
    WriteAll(write, parameter, data, size);
    return 0;
}

unsigned implode(PkwareRead read, PkwareWrite write, char *, void *parameter, unsigned *type, unsigned *dictionarySize)
{
    if (*type != CMP_BINARY)
        return 2;
    Bytes data;
    ReadAll(read, parameter, data);
    Bytes compressed(data.size() + data.size() / 4 + 64);   // 9 bits for a byte at worst
    size_t size = dcl_implode(data.data(), data.size(), *dictionarySize, &compressed[0], compressed.size());
    if (size == 0)
        return 1;               // no such window
    WriteAll(write, parameter, compressed, size);
    return 0;
}
