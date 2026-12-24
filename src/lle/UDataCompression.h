// UDataCompression: PKWARE's implode behind a header of 12 bytes (lle's
// exports). docs/FORMATS.md has the format.
#ifndef LLE_UDATACOMPRESSION_H
#define LLE_UDATACOMPRESSION_H

#include "LLEApi.h"
#include "../common/StaticAssert.h"

class LLE_API UDataCompression {
public:
    UDataCompression();
    virtual ~UDataCompression();

    // kErrorDoesNotFit: it wouldn't get smaller, or not fit into the buffer.
    S32 Compress(const char *data, U32 size, char *compressed, U32 bufferSize, U32 &compressedSize, U32 level);
    S32 Decompress(const char *compressed, U32 size, char *data, U32 bufferSize, U32 &dataSize);
    S32 GetDecompressedSize(const char *compressed, U32 size, U32 &dataSize);
    bool GetIsCompressed(const char *data, U32 size);

private:
    char *mCompressWork;        // PKWARE's work memory
    char *mDecompressWork;
};

ASSERT_SIZE(UDataCompression, 0xc);

#endif
