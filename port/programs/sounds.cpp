// Reads every sound of an install's archives with the port's Wave (tools/port.py compares it with the files):
//
//   sounds GAME
//
// A line for each, between tabs: the archive, the name, the rate, the channels, the length in frames, and the CRC-32 of
// a wave file's values in 16 bits, or an MP3's loudest value: of its first five seconds, and of every tenth wholly.
#ifdef TD_HAS_SOUND
#include <math.h>

#include "../sound/Wave.h"

#include "Archives.h"

static bool Read(const UString &path)
{
    FSFileSpec file(path);
    FSArchive archive(file);
    if (archive.Open() != keseOK)
        return false;
    bool isGood = true;
    U32 count = 0;
    for (FSArchive::FAT::iterator at = archive.mFAT.begin(); at != archive.mFAT.end(); ++at) {
        const char *name = at->first;
        const char *ending = strrchr(name, '.');
        if (ending == NULL || (_stricmp(ending, ".wav") != 0 && _stricmp(ending, ".mp3") != 0))
            continue;
        FSMemoryFile *member = NULL;
        U32 size = 0;
        if (archive.FindFile(at->first, member) != keseOK || member->GetLength(size) != keseOK)
            return false;
        Wave wave(std::vector<unsigned char>(member->GetData(), member->GetData() + size));
        delete member;
        if (!wave.IsValid()) {
            fprintf(stderr, "sounds: %s: %s can't be read\n", (const char *)path, name);
            isGood = false;
            continue;
        }
        bool isMp3 = _stricmp(ending, ".mp3") == 0;
        size_t frames = isMp3 && count++ % 10 != 0 ? min(wave.GetFrames(), (size_t)wave.GetRate() * 5) : wave.GetFrames();
        std::vector<short> values;
        float loudest = 0.0f;
        for (size_t frame = 0; frame < frames; frame++) {
            for (U32 channel = 0; channel < wave.GetChannels(); channel++) {
                float value = wave.Get(frame, channel);
                loudest = max(loudest, fabsf(value));
                values.push_back((short)(value * 32768.0f));
            }
        }
        printf("%s\t%s\t%u\t%u\t%zu\t", (const char *)path, name, wave.GetRate(), wave.GetChannels(), wave.GetFrames());
        if (isMp3)
            printf("%.4f\n", loudest);
        else
            printf("%08x\n", Checksum((unsigned char *)values.data(), (U32)(values.size() * 2)));
    }
    return isGood;
}

int main(int count, char **arguments)
{
    if (count != 2) {
        fprintf(stderr, "sounds GAME\n");
        return 2;
    }
    PlatformMount('C', arguments[1], false);
    ESInitialize(NULL);
    FSInitialize("");
    std::vector<UString> archives;
    FindArchives(FSFileSpec(), archives);
    bool isGood = !archives.empty();
    for (size_t i = 0; i < archives.size(); i++)
        isGood = Read(archives[i]) && isGood;
    return isGood ? 0 : 1;
}
#else
int main() { return 2; }
#endif
