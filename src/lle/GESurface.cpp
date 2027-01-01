#include "GESurface.h"

#include "ErrorSystem.h"
#include "FSFileSpec.h"
#include "GEPixelFormat.h"
#include "Libjpeg.h"

#include <windows.h>
#include <stdio.h>
#ifdef PORT
#include <setjmp.h>
#endif

#pragma pack(push, 1)
// how a TGA file begins
struct TGAHeader {
    unsigned char mIDLength;
    unsigned char mColorMapType;
    unsigned char mImageType;
    unsigned short mColorMapStart;
    unsigned short mColorMapLength;
    unsigned char mColorMapDepth;
    unsigned short mX;
    unsigned short mY;
    unsigned short mWidth;
    unsigned short mHeight;
    unsigned char mPixelDepth;
    unsigned char mDescriptor;
};
#pragma pack(pop)

ASSERT_SIZE(TGAHeader, 0x12);

enum { kTGATrueColor = 2, kTGARightToLeft = 0x10, kTGATopToBottom = 0x20 };

S32 GESurface::GetBMPFileAttributes(FSFileSpec &, U32 &, U32 &, U32 &)
{
    return kErrorFailed;
}

S32 GESurface::LoadBMP(FSFileSpec &)
{
    return kErrorFailed;
}

S32 GESurface::SaveAsBMP(FSFileSpec &file)
{
    U32 format = GetPixelFormat();
    U32 width = GetWidth();
    U32 height = GetHeight();
    bool wasOpen = file.GetIsOpen();
    S32 result;
    BITMAPFILEHEADER header;
    BITMAPINFOHEADER info;
    U32 written;
    U32 rowSize;
    unsigned char *row;

    if (wasOpen) {
        if (file.GetFileAccess() != kfsaWrite) {
            result = kErrorFailed;
            goto done;
        }
    } else {
        result = file.Open(kfsaWrite);
        if (result != keseOK)
            goto done;
    }
    rowSize = width * 3 + (width & 3);
    row = new unsigned char[rowSize];
    header.bfType = 0x4d42;
    header.bfSize = rowSize * width + sizeof(header) + sizeof(info) + sizeof(unsigned short);
    header.bfReserved1 = 0;
    header.bfReserved2 = 0;
    header.bfOffBits = sizeof(header) + sizeof(info);
    result = file.Write((unsigned char *)&header, sizeof(header), written);
    if (result == keseOK) {
        info.biSize = sizeof(info);
        info.biWidth = width;
        info.biHeight = height;
        info.biPlanes = 1;
        info.biBitCount = 24;
        info.biCompression = BI_RGB;
        info.biSizeImage = 0;
        info.biXPelsPerMeter = 2834;
        info.biYPelsPerMeter = 2834;
        info.biClrUsed = 0;
        info.biClrImportant = 0;
        result = file.Write((unsigned char *)&info, sizeof(info), written);
        if (result == keseOK) {
            result = Lock();
            if (result == keseOK) {
                U32 bytesPerRow = GetBytesPerRow();
                if (GetPixelDepth() == 32) {
                    U32 stride = bytesPerRow / 4;
                    U32 *pixel = (U32 *)GetMemoryAddress() + (height - 1) * stride;
                    for (U32 y = 0; y < height; y++) {
                        for (U32 x = 0; x < width; x++) {
                            row[x * 3 + 2] = GEUnpackRed(format, *pixel);
                            row[x * 3 + 1] = GEUnpackGreen(format, *pixel);
                            row[x * 3] = GEUnpackBlue(format, *pixel);
                            pixel++;
                        }
                        file.Write(row, rowSize, written);
                        pixel -= stride + width;
                    }
                } else {
                    U32 stride = bytesPerRow / 2;
                    U16 *pixel = (U16 *)GetMemoryAddress() + (height - 1) * stride;
                    for (U32 y = 0; y < height; y++) {
                        for (U32 x = 0; x < width; x++) {
                            row[x * 3 + 2] = GEUnpackRed(format, *pixel);
                            row[x * 3 + 1] = GEUnpackGreen(format, *pixel);
                            row[x * 3] = GEUnpackBlue(format, *pixel);
                            pixel++;
                        }
                        file.Write(row, rowSize, written);
                        pixel -= stride + width;
                    }
                }
                Unlock();
                result = file.Write((unsigned short)0);
            }
        }
    }
    delete row;
    if (!wasOpen)
        result = file.Close();
done:
    return result;
}

S32 GESurface::GetJPGFileAttributes(FSFileSpec &file, U32 &width, U32 &height, U32 &depth)
{
    S32 result = file.FOpen("rb");

    if (result == keseOK) {
        jpeg_decompress_struct info;
        jpeg_error_mgr errors;

        info.err = jpeg_std_error(&errors);
        jpeg_create_decompress(&info);
        FILE *stream = file;
        if (stream != NULL) {
            jpeg_stdio_src(&info, stream);
            jpeg_read_header(&info, TRUE);
            jpeg_start_decompress(&info);
            width = info.output_width;
            height = info.output_height;
            depth = info.output_components * 8;
            jpeg_destroy_decompress(&info);
        }
        result = file.Close();
    }
    return result;
}

S32 GESurface::GetJPG2FileAttributes(FSFileSpec &file, U32 &width, U32 &height, U32 &depth)
{
    S32 result = GetJPGFileAttributes(file, width, height, depth);

    depth = 32;
    return result;
}

#ifdef PORT
// The original writes a picture to the surface by the picture's size, so a larger one goes past its
// end, and libjpeg ends the program at a damaged one. Here it's cut at the surface's size, and a
// damaged one fails.
struct JPGErrors {
    jpeg_error_mgr mErrors;                 // the first, which libjpeg has a pointer to
    jmp_buf mFailed;
};

static void FailJPG(j_common_ptr info)
{
    longjmp(((JPGErrors *)info->err)->mFailed, 1);
}

static void DropJPGMessage(j_common_ptr)
{
}

// A picture into a locked surface; or only into its alpha, where the picture is grey
static bool ReadJPG(GESurface &surface, FILE *stream, bool isAlpha)
{
    jpeg_decompress_struct info;
    JPGErrors errors;
    U32 format = surface.GetPixelFormat();
    U32 pixelSize = surface.GetPixelDepth() / 8;

    info.err = jpeg_std_error(&errors.mErrors);
    errors.mErrors.error_exit = FailJPG;
    errors.mErrors.output_message = DropJPGMessage;
    if (setjmp(errors.mFailed)) {
        jpeg_destroy_decompress(&info);
        return false;
    }
    jpeg_create_decompress(&info);
    jpeg_stdio_src(&info, stream);
    jpeg_read_header(&info, TRUE);
    info.out_color_space = JCS_RGB;
    jpeg_start_decompress(&info);

    JSAMPARRAY row = (*info.mem->alloc_sarray)((j_common_ptr)&info, JPOOL_IMAGE, info.output_width * 3, 1);

    while (info.output_scanline < info.output_height) {
        U32 y = info.output_scanline;

        if (jpeg_read_scanlines(&info, row, 1) < 1)
            break;
        if (y >= surface.GetHeight())
            continue;

        unsigned char *pixel = (unsigned char *)surface.GetMemoryAddress() + y * surface.GetBytesPerRow();

        for (U32 x = 0; x < info.output_width && x < surface.GetWidth(); x++, pixel += pixelSize) {
            unsigned char red = row[0][x * 3];
            unsigned char green = row[0][x * 3 + 1];
            unsigned char blue = row[0][x * 3 + 2];
            unsigned char alpha = 255;

            if (isAlpha) {
                U32 old = pixelSize == 4 ? *(U32 *)pixel : *(U16 *)pixel;

                alpha = red;
                red = GEUnpackRed(format, old);
                green = GEUnpackGreen(format, old);
                blue = GEUnpackBlue(format, old);
            }
            if (pixelSize == 4)
                *(U32 *)pixel = (((((alpha << 8) | red) << 8) | green) << 8) | blue;
            else
                *(U16 *)pixel = (U16)GEPackColor(format, red, green, blue, alpha);
        }
    }
    jpeg_finish_decompress(&info);
    jpeg_destroy_decompress(&info);
    return true;
}
#endif

S32 GESurface::LoadJPG(FSFileSpec &file)
{
    U32 *pixel32 = NULL;
    U16 *pixel16 = NULL;
    U32 format = GetPixelFormat();
    S32 position = 0;
    bool wasOpen = file.GetIsOpen();
    S32 result;
#ifdef PORT
    bool isRead = true;
#endif

    if (wasOpen) {
        if (file.GetPosition(position) == keseOK)
            file.Close();
    }
    result = file.FOpen("rb");
    if (result == keseOK) {
        FILE *stream = file;
        fpos_t place;

        if (stream != NULL) {
#ifdef PORT
            fseek(stream, position, SEEK_SET);
            if (Lock() == keseOK) {
                isRead = ReadJPG(*this, stream, false);
                Unlock();
            }
#else
            jpeg_decompress_struct info;
            jpeg_error_mgr errors;

            place = position;
            fsetpos(stream, &place);
            info.err = jpeg_std_error(&errors);
            jpeg_create_decompress(&info);
            if (Lock() == keseOK) {
                U32 rowSize;
                JSAMPARRAY row;
                U32 skipped;

                jpeg_stdio_src(&info, stream);
                jpeg_read_header(&info, TRUE);
                jpeg_start_decompress(&info);
                rowSize = info.output_width * info.output_components;
                row = (*info.mem->alloc_sarray)((j_common_ptr)&info, JPOOL_IMAGE, rowSize, 1);
                if (GetPixelDepth() == 32) {
                    skipped = (GetBytesPerRow() - GetWidth() * 4) / 4;
                    pixel32 = (U32 *)GetMemoryAddress();
                } else {
                    skipped = (GetBytesPerRow() - GetWidth() * 2) / 2;
                    pixel16 = (U16 *)GetMemoryAddress();
                }
                while (info.output_scanline < info.output_height) {
                    if (jpeg_read_scanlines(&info, row, 1) < 1)
                        break;
                    for (U32 i = 0; i < rowSize; i += 3) {
                        unsigned char red = row[0][i];
                        unsigned char green = row[0][i + 1];
                        unsigned char blue = row[0][i + 2];

                        if (GetPixelDepth() == 32)
                            *pixel32++ = (((((0xff << 8) | red) << 8) | green) << 8) | blue;
                        else
                            *pixel16++ = (U16)GEPackColor(format, red, green, blue, 255);
                    }
                    if (GetPixelDepth() == 32)
                        pixel32 += skipped;
                    else
                        pixel16 += skipped;
                }
                jpeg_finish_decompress(&info);
                jpeg_destroy_decompress(&info);
                Unlock();
            }
#endif
        }
        if (wasOpen) {
            fgetpos(stream, &place);
            result = file.Close();
            if (result == keseOK) {
                result = file.Open(kfsaRead);
                if (result == keseOK) {
                    position = (S32)place;
                    result = file.SetPosition(position, kFSFromStart, false);
                }
            }
        } else
            result = file.Close();
    }
#ifdef PORT
    if (result == keseOK && !isRead)
        result = kErrorFailed;
#endif
    return result;
}

S32 GESurface::LoadJPG2(FSFileSpec &file)
{
    U32 i;
    U32 *pixel32 = NULL;
    U16 *pixel16 = NULL;
    U32 format = GetPixelFormat();
    S32 position = 0;
    S32 end = 0;
    bool wasOpen = file.GetIsOpen();
    unsigned char red;
    unsigned char green;
    unsigned char blue;
    unsigned char alpha;
#ifdef PORT
    bool isRead = true;
#endif

    if (wasOpen) {
        if (file.GetPosition(position) == keseOK)
            file.Close();
    }
    S32 result = file.FOpen("rb");
    if (result == keseOK) {
        FILE *stream = file;

        if (stream != NULL) {
#ifndef PORT
            jpeg_decompress_struct info;
            jpeg_error_mgr errors;
#endif

            fseek(stream, position, SEEK_SET);
            S32 alphaPosition = _getw(stream);
            end = _getw(stream);
#ifdef PORT
            if (Lock() == keseOK) {
                isRead = ReadJPG(*this, stream, false);
                if (isRead) {
                    fseek(stream, alphaPosition, SEEK_SET);
                    isRead = ReadJPG(*this, stream, true);
                }
                Unlock();
            }
#else
            info.err = jpeg_std_error(&errors);
            jpeg_create_decompress(&info);
            if (Lock() == keseOK) {
                U32 skipped;

                jpeg_stdio_src(&info, stream);
                jpeg_read_header(&info, TRUE);
                jpeg_start_decompress(&info);
                U32 rowSize = info.output_width * info.output_components;
                JSAMPARRAY row = (*info.mem->alloc_sarray)((j_common_ptr)&info, JPOOL_IMAGE, rowSize, 1);
                if (GetPixelDepth() == 32) {
                    skipped = (GetBytesPerRow() - GetWidth() * 4) / 4;
                    pixel32 = (U32 *)GetMemoryAddress();
                } else {
                    skipped = (GetBytesPerRow() - GetWidth() * 2) / 2;
                    pixel16 = (U16 *)GetMemoryAddress();
                }
                while (info.output_scanline < info.output_height) {
                    if (jpeg_read_scanlines(&info, row, 1) < 1)
                        break;
                    for (i = 0; i < rowSize; i += 3) {
                        red = row[0][i];
                        green = row[0][i + 1];
                        blue = row[0][i + 2];

                        if (GetPixelDepth() == 32)
                            *pixel32++ = (((((0xff << 8) | red) << 8) | green) << 8) | blue;
                        else
                            *pixel16++ = (U16)GEPackColor(format, red, green, blue, 255);
                    }
                    if (GetPixelDepth() == 32)
                        pixel32 += skipped;
                    else
                        pixel16 += skipped;
                }
                jpeg_finish_decompress(&info);
                jpeg_destroy_decompress(&info);

                // the alpha, as grey
                fseek(stream, alphaPosition, SEEK_SET);
                info.err = jpeg_std_error(&errors);
                jpeg_create_decompress(&info);
                jpeg_stdio_src(&info, stream);
                jpeg_read_header(&info, TRUE);
                jpeg_start_decompress(&info);
                rowSize = info.output_width * info.output_components;
                row = (*info.mem->alloc_sarray)((j_common_ptr)&info, JPOOL_IMAGE, rowSize, 1);
                if (GetPixelDepth() == 32) {
                    skipped = (GetBytesPerRow() - GetWidth() * 4) / 4;
                    pixel32 = (U32 *)GetMemoryAddress();
                } else {
                    skipped = (GetBytesPerRow() - GetWidth() * 2) / 2;
                    pixel16 = (U16 *)GetMemoryAddress();
                }
                while (info.output_scanline < info.output_height) {
                    if (jpeg_read_scanlines(&info, row, 1) < 1)
                        break;
                    for (i = 0; i < rowSize; i += 3) {
                        alpha = row[0][i];

                        if (GetPixelDepth() == 32) {
                            red = GEUnpackRed(format, *pixel32);
                            green = GEUnpackGreen(format, *pixel32);
                            blue = GEUnpackBlue(format, *pixel32);

                            *pixel32++ = (((((alpha << 8) | red) << 8) | green) << 8) | blue;
                        } else {
                            red = GEUnpackRed(format, *pixel16);
                            green = GEUnpackGreen(format, *pixel16);
                            blue = GEUnpackBlue(format, *pixel16);

                            *pixel16++ = (U16)GEPackColor(format, red, green, blue, alpha);
                        }
                    }
                    if (GetPixelDepth() == 32)
                        pixel32 += skipped;
                    else
                        pixel16 += skipped;
                }
                jpeg_finish_decompress(&info);
                jpeg_destroy_decompress(&info);
                Unlock();
            }
#endif
        }
        if (wasOpen) {
            result = file.Close();
            if (result == keseOK) {
                result = file.Open(kfsaRead);
                if (result == keseOK)
                    result = file.SetPosition(end, kFSFromStart, false);
            }
        } else
            result = file.Close();
    }
#ifdef PORT
    if (result == keseOK && !isRead)
        result = kErrorFailed;
#endif
    return result;
}

S32 GESurface::SaveAsJPG(FSFileSpec &file)
{
    U32 format = GetPixelFormat();
    U32 width = GetWidth();
    U32 height = GetHeight();
    S32 position = 0;
    bool wasOpen = file.GetIsOpen();
    S32 result;

    if (wasOpen) {
        result = file.GetPosition(position);
        if (result != keseOK)
            return result;
        result = file.Close();
        if (result != keseOK)
            return result;
        result = file.FOpen("ab");
    } else
        result = file.FOpen("wb");
    if (result == keseOK) {
        FILE *stream = file;
        fpos_t place;

        if (stream != NULL) {
            jpeg_compress_struct info;
            jpeg_error_mgr errors;
            JSAMPARRAY row;

            place = position;
            fsetpos(stream, &place);
            info.err = jpeg_std_error(&errors);
            jpeg_create_compress(&info);
            jpeg_stdio_dest(&info, stream);
            info.image_width = width;
            info.image_height = height;
            info.input_components = 3;
            info.in_color_space = JCS_RGB;
            jpeg_set_defaults(&info);
            jpeg_set_quality(&info, 80, TRUE);
            jpeg_start_compress(&info, TRUE);
            row = (*info.mem->alloc_sarray)((j_common_ptr)&info, JPOOL_IMAGE, width * 3 + (width & 3), 1);
#ifdef PORT
            bool isLocked = Lock() == keseOK;

            if (isLocked) {
#else
            if (Lock() == keseOK) {
#endif
                U32 bytesPerRow = GetBytesPerRow();

                if (GetPixelDepth() == 32) {
                    for (U32 y = 0; y < height; y++) {
                        U32 *pixel = (U32 *)GetMemoryAddress() + y * (bytesPerRow / 4);

                        for (U32 x = 0; x < width; x++) {
                            row[0][x * 3] = GEUnpackRed(format, *pixel);
                            row[0][x * 3 + 1] = GEUnpackGreen(format, *pixel);
                            row[0][x * 3 + 2] = GEUnpackBlue(format, *pixel);
                            pixel++;
                        }
                        jpeg_write_scanlines(&info, row, 1);
                    }
                } else {
                    for (U32 y = 0; y < height; y++) {
                        U16 *pixel = (U16 *)GetMemoryAddress() + y * (bytesPerRow / 2);

                        for (U32 x = 0; x < width; x++) {
                            row[0][x * 3] = GEUnpackRed(format, *pixel);
                            row[0][x * 3 + 1] = GEUnpackGreen(format, *pixel);
                            row[0][x * 3 + 2] = GEUnpackBlue(format, *pixel);
                            pixel++;
                        }
                        jpeg_write_scanlines(&info, row, 1);
                    }
                }
            }
            Unlock();
#ifdef PORT
            if (isLocked)               // else libjpeg ends the program: no line was written
#endif
            jpeg_finish_compress(&info);
            jpeg_destroy_compress(&info);
        }
        if (wasOpen) {
            fgetpos(stream, &place);
            result = file.Close();
            if (result == keseOK) {
                result = file.Open(kFSAppend);
                if (result == keseOK) {
                    position = (S32)place;
                    result = file.SetPosition(position, kFSFromStart, false);
                }
            }
        } else
            result = file.Close();
    }
    return result;
}

S32 GESurface::SaveAsJPG2(FSFileSpec &file)
{
    U32 format = GetPixelFormat();
    U32 width = GetWidth();
    U32 height = GetHeight();
    S32 position = 0;
    S32 alphaPosition = 0;
    S32 end = 0;
    bool wasOpen = file.GetIsOpen();
    S32 result;

    if (wasOpen) {
        result = file.GetPosition(position);
        if (result != keseOK)
            return result;
        result = file.Close();
        if (result != keseOK)
            return result;
        result = file.FOpen("ab");
    } else
        result = file.FOpen("wb");
    if (result == keseOK) {
        FILE *stream = file;

        if (stream != NULL) {
            jpeg_compress_struct info;
            jpeg_error_mgr errors;
            JSAMPARRAY row;
            U32 rowSize;
            U32 bytesPerRow;

            // written again when they are known
            _putw(alphaPosition, stream);
            _putw(end, stream);
            info.err = jpeg_std_error(&errors);
            jpeg_create_compress(&info);
            jpeg_stdio_dest(&info, stream);
            info.image_width = width;
            info.image_height = height;
            info.input_components = 3;
            info.in_color_space = JCS_RGB;
            jpeg_set_defaults(&info);
            jpeg_set_quality(&info, 80, TRUE);
            jpeg_start_compress(&info, TRUE);
            rowSize = width * 3 + (width & 3);
            row = (*info.mem->alloc_sarray)((j_common_ptr)&info, JPOOL_IMAGE, rowSize, 1);
#ifdef PORT
            bool isLocked = Lock() == keseOK;

            if (isLocked) {
#else
            if (Lock() == keseOK) {
#endif
                bytesPerRow = GetBytesPerRow();
                if (GetPixelDepth() == 32) {
                    for (U32 y = 0; y < height; y++) {
                        U32 *pixel = (U32 *)GetMemoryAddress() + y * (bytesPerRow / 4);

                        for (U32 x = 0; x < width; x++) {
                            row[0][x * 3] = GEUnpackRed(format, *pixel);
                            row[0][x * 3 + 1] = GEUnpackGreen(format, *pixel);
                            row[0][x * 3 + 2] = GEUnpackBlue(format, *pixel);
                            pixel++;
                        }
                        jpeg_write_scanlines(&info, row, 1);
                    }
                } else {
                    for (U32 y = 0; y < height; y++) {
                        U16 *pixel = (U16 *)GetMemoryAddress() + y * (bytesPerRow / 2);

                        for (U32 x = 0; x < width; x++) {
                            row[0][x * 3] = GEUnpackRed(format, *pixel);
                            row[0][x * 3 + 1] = GEUnpackGreen(format, *pixel);
                            row[0][x * 3 + 2] = GEUnpackBlue(format, *pixel);
                            pixel++;
                        }
                        jpeg_write_scanlines(&info, row, 1);
                    }
                }
            }
#ifdef PORT
            if (isLocked)               // else libjpeg ends the program: no line was written
#endif
            jpeg_finish_compress(&info);
            jpeg_destroy_compress(&info);
            alphaPosition = ftell(stream);

            // the alpha, as grey
            info.err = jpeg_std_error(&errors);
            jpeg_create_compress(&info);
            jpeg_stdio_dest(&info, stream);
            info.image_width = width;
            info.image_height = height;
            info.input_components = 3;
            info.in_color_space = JCS_RGB;
            jpeg_set_defaults(&info);
            jpeg_set_quality(&info, 80, TRUE);
            jpeg_start_compress(&info, TRUE);
            row = (*info.mem->alloc_sarray)((j_common_ptr)&info, JPOOL_IMAGE, rowSize, 1);
            bytesPerRow = GetBytesPerRow();
            if (GetPixelDepth() == 32) {
                for (U32 y = 0; y < height; y++) {
                    U32 *pixel = (U32 *)GetMemoryAddress() + y * (bytesPerRow / 4);

                    for (U32 x = 0; x < width; x++) {
                        row[0][x * 3] = GEUnpackAlpha(format, *pixel);
                        row[0][x * 3 + 1] = GEUnpackAlpha(format, *pixel);
                        row[0][x * 3 + 2] = GEUnpackAlpha(format, *pixel);
                        pixel++;
                    }
                    jpeg_write_scanlines(&info, row, 1);
                }
            } else {
                for (U32 y = 0; y < height; y++) {
                    U16 *pixel = (U16 *)GetMemoryAddress() + y * (bytesPerRow / 2);

                    for (U32 x = 0; x < width; x++) {
                        row[0][x * 3] = GEUnpackAlpha(format, *pixel);
                        row[0][x * 3 + 1] = GEUnpackAlpha(format, *pixel);
                        row[0][x * 3 + 2] = GEUnpackAlpha(format, *pixel);
                        pixel++;
                    }
                    jpeg_write_scanlines(&info, row, 1);
                }
            }
            Unlock();
            jpeg_finish_compress(&info);
            jpeg_destroy_compress(&info);
            end = ftell(stream);
        }
        if (wasOpen) {
            result = file.Close();
            if (result != keseOK)
                return result;
            result = file.Open(kfsaRead | kfsaWrite);
            if (result != keseOK)
                return result;
            result = file.SetPosition(position, kFSFromStart, false);
            if (result != keseOK)
                return result;
            result = file.Write(alphaPosition);
            if (result != keseOK)
                return result;
            result = file.Write(end);
            if (result != keseOK)
                return result;
            result = file.SetPosition(end, kFSFromStart, false);
        } else {
            result = file.Close();
            if (result != keseOK)
                return result;
            result = file.Open(kfsaRead | kfsaWrite);
            if (result != keseOK)
                return result;
            if (file.SetPosition(position, kFSFromStart, false) == keseOK) {
                if (file.Write(alphaPosition) == keseOK)
                    file.Write(end);
            }
            result = file.Close();
        }
    }
    return result;
}

S32 GESurface::GetTGAFileAttributes(FSFileSpec &file, U32 &width, U32 &height, U32 &depth)
{
    bool wasOpen = file.GetIsOpen();
    S32 result;
    TGAHeader header;
    U32 read;

    if (wasOpen) {
        if (file.GetFileAccess() != kfsaRead)
            return kErrorFailed;
    } else {
        result = file.Open(kfsaRead);
        if (result != keseOK)
            return result;
    }
    result = file.Read((unsigned char *)&header, sizeof(header), read);
    if (result == keseOK && read == sizeof(header)) {
        width = header.mWidth;
        height = header.mHeight;
        depth = header.mPixelDepth;
    }
    if (!wasOpen)
        result = file.Close();
    return result;
}

S32 GESurface::LoadTGA(FSFileSpec &file)
{
    U32 y;
    U32 format = GetPixelFormat();
    bool ignoresAlpha = GetSurfaceDescription().mIgnoresAlpha;
    bool wasOpen = file.GetIsOpen();
    S32 result;
    TGAHeader header;
    unsigned char red;
    unsigned char green;
    unsigned char blue;
    unsigned char alpha;
    U32 read;
    U32 pixelSize;
    bool isLeftToRight;
    bool isTopToBottom;

    if (wasOpen) {
        if (file.GetFileAccess() != kfsaRead) {
            result = kErrorFailed;
            goto done;
        }
    } else {
        result = file.Open(kfsaRead);
        if (result != keseOK)
            goto done;
    }
    result = file.Read((unsigned char *)&header, sizeof(header), read);
    pixelSize = header.mPixelDepth / 8;
    isLeftToRight = (header.mDescriptor & kTGARightToLeft) == 0;
    isTopToBottom = (header.mDescriptor & kTGATopToBottom) != 0;
#ifdef PORT
    // the original takes any other for 3
    if (result == keseOK && read == sizeof(header) && pixelSize != 3 && pixelSize != 4)
        result = kErrorFailed;
#endif
    if (result == keseOK && read == sizeof(header)) {
        result = file.SetPosition(header.mIDLength, kFSFromCurrent, true);
        if (result == keseOK) {
            U32 size = header.mPixelDepth / 8 * header.mHeight * header.mWidth;
            unsigned char *from = new unsigned char[size];

            if (from != NULL) {
                unsigned char *data = from;

                result = file.Read(from, size, read);
                if (result == keseOK && read == size) {
                    result = Lock();
                    if (result == keseOK) {
                        U32 stride = GetBytesPerRow();
                        U32 rowSize = header.mWidth * pixelSize;

                        if (!isTopToBottom)
                            from += (header.mHeight - 1) * rowSize;
                        if (!isLeftToRight)
                            from += rowSize - pixelSize;
#ifdef PORT
                        // cut at the surface's size: the original writes a larger one past its end
                        for (y = 0; y < header.mHeight && y < GetHeight(); y++) {
                            const unsigned char *pixel = from + (isTopToBottom ? (S32)y : -(S32)y) * (S32)rowSize;
                            unsigned char *to = (unsigned char *)GetMemoryAddress() + y * stride;

                            for (U32 x = 0; x < header.mWidth && x < GetWidth(); x++) {
                                alpha = pixelSize == 4 && !ignoresAlpha ? pixel[3] : 255;
                                if (GetPixelDepth() == 32)
                                    ((U32 *)to)[x] = (((((alpha << 8) | pixel[2]) << 8) | pixel[1]) << 8) | pixel[0];
                                else
                                    ((U16 *)to)[x] = (U16)GEPackColor(format, pixel[2], pixel[1], pixel[0], alpha);
                                pixel += isLeftToRight ? (S32)pixelSize : -(S32)pixelSize;
                            }
                        }
#else
                        if (GetPixelDepth() == 32) {
                            stride = (stride - GetWidth() * 4) / 4;
                            U32 *pixel = (U32 *)GetMemoryAddress();
                            if (pixelSize == 4) {
                                for (y = 0; y < header.mHeight; y++) {
                                    for (U32 x = 0; x < header.mWidth; x++) {
                                        blue = from[0];
                                        green = from[1];
                                        red = from[2];
                                        alpha = from[3];

                                        if (ignoresAlpha)
                                            alpha = 255;
                                        if (isLeftToRight)
                                            from += 4;
                                        else
                                            from -= 4;
                                        *pixel++ = (((((alpha << 8) | red) << 8) | green) << 8) | blue;
                                    }
                                    pixel += stride;
                                    if (!isLeftToRight)
                                        from += rowSize * 2;
                                    if (!isTopToBottom)
                                        from -= rowSize * 2;
                                }
                            } else {
                                for (y = 0; y < header.mHeight; y++) {
                                    for (U32 x = 0; x < header.mWidth; x++) {
                                        blue = from[0];
                                        green = from[1];
                                        red = from[2];

                                        if (isLeftToRight)
                                            from += 3;
                                        else
                                            from -= 3;
                                        *pixel++ = (((((0xff << 8) | red) << 8) | green) << 8) | blue;
                                    }
                                    pixel += stride;
                                    if (!isLeftToRight)
                                        from += rowSize * 2;
                                    if (!isTopToBottom)
                                        from -= rowSize * 2;
                                }
                            }
                        } else {
                            stride = (GetBytesPerRow() - GetWidth() * 2) / 2;
                            U16 *pixel = (U16 *)GetMemoryAddress();
                            if (pixelSize == 4) {
                                for (y = 0; y < header.mHeight; y++) {
                                    for (U32 x = 0; x < header.mWidth; x++) {
                                        blue = from[0];
                                        green = from[1];
                                        red = from[2];
                                        alpha = from[3];

                                        if (ignoresAlpha)
                                            alpha = 255;
                                        if (isLeftToRight)
                                            from += 4;
                                        else
                                            from -= 4;
                                        *pixel++ = (U16)GEPackColor(format, red, green, blue, alpha);
                                    }
                                    pixel += stride;
                                    if (!isLeftToRight)
                                        from += rowSize * 2;
                                    if (!isTopToBottom)
                                        from -= rowSize * 2;
                                }
                            } else {
                                for (y = 0; y < header.mHeight; y++) {
                                    for (U32 x = 0; x < header.mWidth; x++) {
                                        blue = from[0];
                                        green = from[1];
                                        red = from[2];

                                        if (isLeftToRight)
                                            from += 3;
                                        else
                                            from -= 3;
                                        *pixel++ = (U16)GEPackColor(format, red, green, blue, 255);
                                    }
                                    pixel += stride;
                                    if (!isLeftToRight)
                                        from += rowSize * 2;
                                    if (!isTopToBottom)
                                        from -= rowSize * 2;
                                }
                            }
                        }
#endif
                        result = Unlock();
                    }
                }
                delete[] data;
            } else
                result = kErrorNative;
        }
    }
    if (!wasOpen)
        result = file.Close();
done:
    return result;
}

S32 GESurface::SaveAsTGA(FSFileSpec &file)
{
    U32 format = GetPixelFormat();
    U32 width = GetWidth();
    U32 height = GetHeight();
    bool wasOpen = file.GetIsOpen();
    S32 result;
    TGAHeader header;
    U32 written;
    U32 rowSize;
    unsigned char *row;

    if (wasOpen) {
        if (file.GetFileAccess() != kfsaWrite) {
            result = kErrorFailed;
            goto done;
        }
    } else {
        result = file.Open(kfsaWrite);
        if (result != keseOK)
            goto done;
    }
    header.mColorMapLength = 0;
    header.mColorMapStart = 0;
    header.mColorMapDepth = 0;
    header.mColorMapType = 0;
    header.mIDLength = 0;
    header.mDescriptor = 0;
    // the wrong way round (docs/BUGS.md)
#ifdef PORT
    header.mWidth = (unsigned short)width;
#else
    header.mWidth = (unsigned short)height;
#endif
    header.mX = 0;
    header.mY = 0;
    header.mPixelDepth = 24;
#ifdef PORT
    header.mHeight = (unsigned short)height;
#else
    header.mHeight = (unsigned short)width;
#endif
    header.mImageType = kTGATrueColor;
    rowSize = width * 3 + (width & 3);
    row = new unsigned char[rowSize];
    result = file.Write((unsigned char *)&header, sizeof(header), written);
    if (result == keseOK) {
        if (Lock() == keseOK) {
            U32 bytesPerRow = GetBytesPerRow();
            if (GetPixelDepth() == 32) {
                U32 stride = bytesPerRow / 4;
                U32 *pixel = (U32 *)GetMemoryAddress() + (height - 1) * stride;
                for (U32 y = 0; y < height; y++) {
                    for (U32 x = 0; x < width; x++) {
                        row[x * 3] = GEUnpackBlue(format, *pixel);
                        row[x * 3 + 1] = GEUnpackGreen(format, *pixel);
                        row[x * 3 + 2] = GEUnpackRed(format, *pixel);
                        pixel++;
                    }
                    file.Write(row, rowSize, written);
                    pixel -= stride + width;
                }
            } else {
                U32 stride = bytesPerRow / 2;
                U16 *pixel = (U16 *)GetMemoryAddress() + (height - 1) * stride;
                for (U32 y = 0; y < height; y++) {
                    for (U32 x = 0; x < width; x++) {
                        row[x * 3] = GEUnpackBlue(format, *pixel);
                        row[x * 3 + 1] = GEUnpackGreen(format, *pixel);
                        row[x * 3 + 2] = GEUnpackRed(format, *pixel);
                        pixel++;
                    }
                    file.Write(row, rowSize, written);
                    pixel -= stride + width;
                }
            }
        }
        Unlock();
        result = file.Write((unsigned short)0);
    }
    delete row;
    if (!wasOpen)
        result = file.Close();
done:
    return result;
}

S32 GESurface::GetImageFileAttributes(FSFileSpec &file, unsigned char kind, U32 &width, U32 &height, U32 &depth)
{
    switch (kind) {
    case kImageFileTGA:
        return GetTGAFileAttributes(file, width, height, depth);
    case kImageFileBMP:
        return GetBMPFileAttributes(file, width, height, depth);
    case kImageFileJPG:
        return GetJPGFileAttributes(file, width, height, depth);
    case kImageFileJPG2:
        return GetJPG2FileAttributes(file, width, height, depth);
    default:
        return kErrorFailed;
    }
}

S32 GESurface::Load(FSFileSpec &file, unsigned char kind)
{
    switch (kind) {
    case kImageFileTGA:
        return LoadTGA(file);
    case kImageFileBMP:
        return LoadBMP(file);
    case kImageFileJPG:
        return LoadJPG(file);
    case kImageFileJPG2:
        return LoadJPG2(file);
    default:
        return kErrorFailed;
    }
}

S32 GESurface::Save(FSFileSpec &file, unsigned char kind)
{
    switch (kind) {
    case kImageFileTGA:
        return SaveAsTGA(file);
    case kImageFileBMP:
        return SaveAsBMP(file);
    case kImageFileJPG:
        return SaveAsJPG(file);
    case kImageFileJPG2:
        return SaveAsJPG2(file);
    default:
        return kErrorFailed;
    }
}
