// What our lle takes from the original's: the tables of UMath (a port computes
// them), and the libraries': PKWARE's and libjpeg.
#include "../difftest/Difftest.h"
#include "../../src/lle/Libjpeg.h"
#include "../../src/lle/Pkware.h"

#include <string.h>

void operator delete[](void *memory) { operator delete(memory); }
void *operator new[](size_t size) { return operator new(size); }

extern const float sArcCosines[32768 + 1] = { 0.0f };
extern const float sCosines[16384 + 1] = { 0.0f };

static unsigned (*sImplode)(PkwareRead, PkwareWrite, char *, void *, unsigned *, unsigned *);
static unsigned (*sExplode)(PkwareRead, PkwareWrite, char *, void *);

unsigned implode(PkwareRead read, PkwareWrite write, char *work, void *parameter, unsigned *type,
                 unsigned *dictionarySize)
{
    return sImplode(read, write, work, parameter, type, dictionarySize);
}

unsigned explode(PkwareRead read, PkwareWrite write, char *work, void *parameter)
{
    return sExplode(read, write, work, parameter);
}

// name, parameters, arguments
#define JPEG(type, name, parameters, arguments) \
    static type (*s_##name) parameters; \
    extern "C" type name parameters { return s_##name arguments; }
#define JPEG_VOID(name, parameters, arguments) \
    static void (*s_##name) parameters; \
    extern "C" void name parameters { s_##name arguments; }

JPEG(jpeg_error_mgr *, jpeg_std_error, (jpeg_error_mgr *errors), (errors))
JPEG_VOID(jpeg_CreateCompress, (j_compress_ptr info, S32 version, U32 size), (info, version, size))
JPEG_VOID(jpeg_stdio_dest, (j_compress_ptr info, FILE *stream), (info, stream))
JPEG_VOID(jpeg_set_defaults, (j_compress_ptr info), (info))
JPEG_VOID(jpeg_set_quality, (j_compress_ptr info, S32 quality, boolean forceBaseline), (info, quality, forceBaseline))
JPEG_VOID(jpeg_start_compress, (j_compress_ptr info, boolean writeAllTables), (info, writeAllTables))
JPEG(JDIMENSION, jpeg_write_scanlines, (j_compress_ptr info, JSAMPARRAY rows, JDIMENSION count), (info, rows, count))
JPEG_VOID(jpeg_finish_compress, (j_compress_ptr info), (info))
JPEG_VOID(jpeg_destroy_compress, (j_compress_ptr info), (info))
JPEG_VOID(jpeg_CreateDecompress, (j_decompress_ptr info, S32 version, U32 size), (info, version, size))
JPEG_VOID(jpeg_stdio_src, (j_decompress_ptr info, FILE *stream), (info, stream))
JPEG(S32, jpeg_read_header, (j_decompress_ptr info, boolean requireImage), (info, requireImage))
JPEG(boolean, jpeg_start_decompress, (j_decompress_ptr info), (info))
JPEG(JDIMENSION, jpeg_read_scanlines, (j_decompress_ptr info, JSAMPARRAY rows, JDIMENSION count), (info, rows, count))
JPEG(boolean, jpeg_finish_decompress, (j_decompress_ptr info), (info))
JPEG_VOID(jpeg_destroy_decompress, (j_decompress_ptr info), (info))

static void Fill(const float *ours, const char *name, U32 size)
{
    DWORD old;
    VirtualProtect((void *)ours, size, PAGE_READWRITE, &old);
    memcpy((void *)ours, Original(name), size);
}

void SetUp()
{
    Fill(sArcCosines, "sArcCosines", sizeof(sArcCosines));
    Fill(sCosines, "sCosines", sizeof(sCosines));
    *(void **)&sImplode = Original("implode");
    *(void **)&sExplode = Original("explode");
    *(void **)&s_jpeg_std_error = Original("jpeg_std_error");
    *(void **)&s_jpeg_CreateCompress = Original("jpeg_CreateCompress");
    *(void **)&s_jpeg_stdio_dest = Original("jpeg_stdio_dest");
    *(void **)&s_jpeg_set_defaults = Original("jpeg_set_defaults");
    *(void **)&s_jpeg_set_quality = Original("jpeg_set_quality");
    *(void **)&s_jpeg_start_compress = Original("jpeg_start_compress");
    *(void **)&s_jpeg_write_scanlines = Original("jpeg_write_scanlines");
    *(void **)&s_jpeg_finish_compress = Original("jpeg_finish_compress");
    *(void **)&s_jpeg_destroy_compress = Original("jpeg_destroy_decompress");      // the same code
    *(void **)&s_jpeg_CreateDecompress = Original("jpeg_CreateDecompress");
    *(void **)&s_jpeg_stdio_src = Original("jpeg_stdio_src");
    *(void **)&s_jpeg_read_header = Original("jpeg_read_header");
    *(void **)&s_jpeg_start_decompress = Original("jpeg_start_decompress");
    *(void **)&s_jpeg_read_scanlines = Original("jpeg_read_scanlines");
    *(void **)&s_jpeg_finish_decompress = Original("jpeg_finish_decompress");
    *(void **)&s_jpeg_destroy_decompress = Original("jpeg_destroy_decompress");
}
