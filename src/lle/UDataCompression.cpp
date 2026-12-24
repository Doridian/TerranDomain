#include "UDataCompression.h"

#include "ErrorSystem.h"
#include "Pkware.h"

#include <string.h>
#include <vector>       // declares the operators new[] and delete[] that lle has

// In front of the compressed data: the magic, the size of the data, and 0.
static const char kMagic[4] = { 'P', 'K', '0', '1' };
static const U32 kHeaderSize = 12;

// What the library's callbacks read from and write to.
struct Buffers {
    const char *mSource;
    U32 mSourceSize;
    char *mDestination;
    U32 mDestinationSize;
    U32 mRead;
    U32 mWritten;               // or would have, if it didn't fit
};

static unsigned ReadSource(char *buffer, unsigned *size, void *parameter);
static void WriteDestination(char *buffer, unsigned *size, void *parameter);

UDataCompression::UDataCompression()
{
    mCompressWork = new char[CMP_IMPLODE_WORK_SIZE];
    mDecompressWork = new char[CMP_EXPLODE_WORK_SIZE];
}

UDataCompression::~UDataCompression()
{
    delete[] mCompressWork;
    delete[] mDecompressWork;
}

S32 UDataCompression::Compress(const char *data, U32 size, char *compressed, U32 bufferSize, U32 &compressedSize, U32 level)
{
    S32 result;
    unsigned dictionarySize = level;
    unsigned type;
    if (GetIsCompressed(data, size) == true) {
        compressedSize = 0;
        result = kErrorAlreadyCompressed;
    } else {
        U32 dataSize;
        U32 reserved;
        Buffers buffers;
        memcpy(compressed, kMagic, sizeof(kMagic));
        dataSize = size;
        memcpy(compressed + 4, &dataSize, sizeof(dataSize));
        reserved = 0;
        memcpy(compressed + 8, &reserved, sizeof(reserved));
        buffers.mSource = data;
        buffers.mSourceSize = size;
        buffers.mDestination = compressed + kHeaderSize;
        buffers.mDestinationSize = bufferSize - kHeaderSize;
        buffers.mRead = 0;
        buffers.mWritten = 0;
        type = CMP_BINARY;
        memset(mCompressWork, 0, CMP_IMPLODE_WORK_SIZE);
        if (implode(ReadSource, WriteDestination, mCompressWork, &buffers, &type, &dictionarySize) == 0) {
            if (buffers.mWritten <= buffers.mDestinationSize) {
                result = keseOK;
                compressedSize = buffers.mWritten + kHeaderSize;
            } else {
                result = kErrorDoesNotFit;
                compressedSize = 0;
            }
        } else {
            result = kErrorCompression;
            compressedSize = 0;
            ES_VERIFY_AT(ES_SOURCE("Utilities\\UDataCompression.cpp"), 143, NULL == "PKWARE implode() error!");
        }
    }
    return result;
}

S32 UDataCompression::Decompress(const char *compressed, U32 size, char *data, U32 bufferSize, U32 &dataSize)
{
    S32 result;
    if (!GetIsCompressed(compressed, size)) {
        result = kErrorNotCompressed;
        dataSize = 0;
    } else {
        Buffers buffers;
        buffers.mSource = compressed + kHeaderSize;
        buffers.mSourceSize = size - kHeaderSize;
        buffers.mDestination = data;
        buffers.mDestinationSize = bufferSize;
        buffers.mRead = 0;
        buffers.mWritten = 0;
        memset(mDecompressWork, 0, CMP_EXPLODE_WORK_SIZE);
        if (explode(ReadSource, WriteDestination, mDecompressWork, &buffers) == 0) {
            result = keseOK;
            dataSize = buffers.mWritten;
        } else {
            result = kErrorCompression;
            dataSize = 0;
        }
    }
    return result;
}

S32 UDataCompression::GetDecompressedSize(const char *compressed, U32 size, U32 &dataSize)
{
    S32 result;
    if (!GetIsCompressed(compressed, size)) {
        result = kErrorNotCompressed;
        dataSize = 0;
    } else {
        result = keseOK;
        memcpy(&dataSize, compressed + 4, sizeof(dataSize));
    }
    return result;
}

bool UDataCompression::GetIsCompressed(const char *data, U32 size)
{
    bool result = false;
    if (size > kHeaderSize && memcmp(data, kMagic, sizeof(kMagic)) == 0)
        result = true;
    return result;
}

static unsigned ReadSource(char *buffer, unsigned *size, void *parameter)
{
    Buffers *buffers = (Buffers *)parameter;
    unsigned read;
    if (buffers->mRead >= buffers->mSourceSize)
        read = 0;
    else if (buffers->mSourceSize - buffers->mRead < *size) {
        memcpy(buffer, buffers->mSource + buffers->mRead, buffers->mSourceSize - buffers->mRead);
        read = buffers->mSourceSize - buffers->mRead;
        buffers->mRead = buffers->mSourceSize;
    } else {
        memcpy(buffer, buffers->mSource + buffers->mRead, *size);
        read = *size;
        buffers->mRead += read;
    }
    return read;
}

static void WriteDestination(char *buffer, unsigned *size, void *parameter)
{
    Buffers *buffers = (Buffers *)parameter;
    if (buffers->mWritten + *size <= buffers->mDestinationSize)
        memcpy(buffers->mDestination + buffers->mWritten, buffer, *size);
    buffers->mWritten += *size;
}
