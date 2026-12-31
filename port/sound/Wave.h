// A sound file in memory: wave files with 8 or 16 bits, and MP3, which is all that the game has.
#ifndef TD_SOUND_WAVE_H
#define TD_SOUND_WAVE_H

#include <stddef.h>
#include <stdint.h>

#include <vector>

struct mpg123_handle_struct;

class Wave {
public:
    explicit Wave(std::vector<unsigned char> &&file);
    ~Wave();
    Wave(const Wave &) = delete;
    Wave &operator=(const Wave &) = delete;

    bool IsValid() const { return mChannels != 0; }
    unsigned int GetRate() const { return mRate; }
    unsigned int GetChannels() const { return mChannels; }
    unsigned int GetBytes() const { return mBytes; }        // of a frame, in the file; of an MP3's, once decoded
    size_t GetFrames() const { return mFrames; }

    // A frame of the left or the right channel, -1 to 1; 0 past the end. An MP3 is decoded up to there.
    float Get(size_t frame, unsigned int channel);

private:
    void ReadRiff();
    void OpenMp3();
    void Decode(size_t frames);

    std::vector<unsigned char> mFile;
    size_t mStart;              // of a wave file's data
    size_t mRead;               // how far mDecoder has read the file
    std::vector<int16_t> mDecoded;
    mpg123_handle_struct *mDecoder;     // until the end is reached
    unsigned int mRate;
    unsigned int mChannels;
    unsigned int mBytes;
    size_t mFrames;

    static ptrdiff_t ReadFile(void *wave, void *to, size_t size);
    static int64_t Seek(void *wave, int64_t offset, int whence);
};

#endif
