#include "Wave.h"

#include <mpg123.h>
#include <string.h>

static unsigned int Read(const unsigned char *at, unsigned int size)
{
    unsigned int value = 0;
    while (size-- > 0)
        value = value << 8 | at[size];
    return value;
}

Wave::Wave(std::vector<unsigned char> &&file)
    : mFile(std::move(file)), mStart(0), mRead(0), mDecoder(NULL), mRate(0), mChannels(0), mBytes(0), mFrames(0)
{
    if (mFile.size() >= 12 && memcmp(mFile.data(), "RIFF", 4) == 0 && memcmp(mFile.data() + 8, "WAVE", 4) == 0)
        ReadRiff();
    else
        OpenMp3();
}

Wave::~Wave()
{
    if (mDecoder != NULL)
        mpg123_delete(mDecoder);
}

void Wave::ReadRiff()
{
    unsigned int format = 0, channels = 0, bits = 0;
    for (size_t at = 12; at + 8 <= mFile.size();) {
        const unsigned char *chunk = mFile.data() + at;
        size_t left = mFile.size() - at - 8;
        size_t size = Read(chunk + 4, 4);
        if (memcmp(chunk, "fmt ", 4) == 0 && size >= 16 && left >= 16) {
            format = Read(chunk + 8, 2);
            channels = Read(chunk + 10, 2);
            mRate = Read(chunk + 12, 4);
            bits = Read(chunk + 22, 2);
        } else if (memcmp(chunk, "data", 4) == 0) {
            if (format != 1 || channels < 1 || channels > 2 || (bits != 8 && bits != 16) || mRate == 0)
                return;
            mStart = at + 8;
            mChannels = channels;
            mBytes = channels * bits / 8;
            mFrames = (size < left ? size : left) / mBytes;
            return;
        }
        if (size >= left)
            return;
        at += 8 + size + (size & 1);
    }
}

ptrdiff_t Wave::ReadFile(void *handle, void *to, size_t size)
{
    Wave *wave = (Wave *)handle;
    size_t left = wave->mFile.size() - wave->mRead;
    if (size > left)
        size = left;
    memcpy(to, wave->mFile.data() + wave->mRead, size);
    wave->mRead += size;
    return (ptrdiff_t)size;
}

int64_t Wave::Seek(void *handle, int64_t offset, int whence)
{
    Wave *wave = (Wave *)handle;
    int64_t to = offset + (whence == SEEK_CUR ? (int64_t)wave->mRead : whence == SEEK_END ? (int64_t)wave->mFile.size() : 0);
    if (to < 0 || to > (int64_t)wave->mFile.size())
        return -1;
    wave->mRead = (size_t)to;
    return to;
}

void Wave::OpenMp3()
{
    static const int kIsReady = mpg123_init();
    long rate;
    int channels, encoding;
    if (kIsReady != MPG123_OK || (mDecoder = mpg123_new(NULL, NULL)) == NULL)
        return;
    mpg123_param(mDecoder, MPG123_ADD_FLAGS, MPG123_QUIET, 0.0);
    mpg123_format_none(mDecoder);
    static const long kRates[] = { 8000, 11025, 12000, 16000, 22050, 24000, 32000, 44100, 48000 };
    for (long each : kRates)
        mpg123_format(mDecoder, each, MPG123_MONO | MPG123_STEREO, MPG123_ENC_SIGNED_16);
    mpg123_replace_reader_handle(mDecoder, [](void *wave, void *to, size_t size) { return ReadFile(wave, to, size); },
                                 [](void *wave, off_t offset, int whence) { return (off_t)Seek(wave, offset, whence); }, NULL);
    off_t length;
    if (mpg123_open_handle(mDecoder, this) != MPG123_OK || mpg123_getformat(mDecoder, &rate, &channels, &encoding) != MPG123_OK
        || mpg123_scan(mDecoder) != MPG123_OK || (length = mpg123_length(mDecoder)) <= 0)
        return;
    mRate = (unsigned int)rate;
    mChannels = (unsigned int)channels;
    mBytes = mChannels * 2;
    mFrames = (size_t)length;
}

void Wave::Decode(size_t frames)
{
    while (mDecoder != NULL && mDecoded.size() < frames * mChannels) {
        size_t before = mDecoded.size();
        size_t done = 0;
        mDecoded.resize(before + 8192);
        int result = mpg123_read(mDecoder, (unsigned char *)&mDecoded[before], 8192 * sizeof(int16_t), &done);
        mDecoded.resize(before + done / sizeof(int16_t));
        if (result != MPG123_OK && result != MPG123_NEW_FORMAT) {
            mpg123_delete(mDecoder);
            mDecoder = NULL;
        }
    }
}

float Wave::Get(size_t frame, unsigned int channel)
{
    if (frame >= mFrames)
        return 0.0f;
    size_t index = frame * mChannels + (mChannels == 2 ? channel : 0);
    if (mStart != 0) {
        const unsigned char *data = mFile.data() + mStart;
        if (mBytes == mChannels)
            return (data[index] - 128) / 128.0f;
        return (int16_t)Read(data + index * 2, 2) / 32768.0f;
    }
    if (index >= mDecoded.size())
        Decode(frame + 1);
    return index < mDecoded.size() ? mDecoded[index] / 32768.0f : 0.0f;
}
