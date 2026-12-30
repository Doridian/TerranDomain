// The colours in a pixel of each of src/lle/GESurface.h's formats, as graphics cards have them: the most of few bits is
// the most of 8, which it isn't for the engine's GEUnpackRed().
#ifndef TD_PIXELFORMATS_H
#define TD_PIXELFORMATS_H

struct Channel {
    unsigned int mShift, mBits;
};

// red, green, blue and alpha
static const Channel kChannels[8][4] = {
    { { 16, 8 }, { 8, 8 }, { 0, 8 }, { 24, 8 } },       // A8R8G8B8
    { { 16, 8 }, { 8, 8 }, { 0, 8 }, { 0, 0 } },        // X8R8G8B8
    { { 8, 4 }, { 4, 4 }, { 0, 4 }, { 12, 4 } },        // A4R4G4B4
    { { 10, 5 }, { 5, 5 }, { 0, 5 }, { 15, 1 } },       // A1R5G5B5
    { { 11, 5 }, { 6, 5 }, { 1, 5 }, { 0, 1 } },        // R5G5B5A1
    { { 10, 5 }, { 5, 5 }, { 0, 5 }, { 0, 0 } },        // X1R5G5B5
    { { 11, 5 }, { 6, 5 }, { 1, 5 }, { 0, 0 } },        // R5G5B5X1
    { { 11, 5 }, { 5, 6 }, { 0, 5 }, { 0, 0 } },        // R5G6B5
};

static inline unsigned int PixelBytes(unsigned int format) { return format <= 1 ? 4 : 2; }

// 0 to 255; a colour that the format hasn't got is 255
static inline unsigned char ExpandChannel(unsigned int pixel, const Channel &channel)
{
    if (channel.mBits == 0)
        return 255;
    unsigned int most = (1u << channel.mBits) - 1;
    return (unsigned char)(((pixel >> channel.mShift & most) * 255 + most / 2) / most);
}

// The pixel with another value, 0 to 255, in one colour
static inline unsigned int WithChannel(unsigned int pixel, const Channel &channel, unsigned int value)
{
    unsigned int most = (1u << channel.mBits) - 1;
    return (pixel & ~(most << channel.mShift)) | ((value * most + 127) / 255) << channel.mShift;
}

#endif
