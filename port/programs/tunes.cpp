// Plays the music faster than it sounds, for tools/port.py and to compare with DirectMusic (docs/PORT.md):
//
//   tunes GAME                                 every piece at every level, a minute of each and then one at another: a
//                                              line with the piece, level, patterns, notes, and the mean and highest value
//   tunes GAME PIECE LEVEL SECONDS [FILE]      one: its patterns and notes, and the sound as floats in FILE
//
// $TD_REVERB: gain, mix, seconds and ratio, or "off"; $TD_CHANNEL: only this one;
// $TD_MOVE: after so many tenths of a second go on to this level.
#ifdef TD_HAS_SOUND
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include <filesystem>
#include <fstream>

#include "../music/Player.h"
#include "../platform/Platform.h"

class Listener : public PlayerListener {
public:
    explicit Listener(bool isLoud) : mIsLoud(isLoud), mPatterns(0), mNotes(0) {}

    void OnPattern(double at, const Pattern &pattern, int level) override
    {
        mPatterns++;
        if (mIsLoud)
            printf("pattern %.0f %s level %d length %d\n", at, pattern.mName.c_str(), level, pattern.mLength);
    }

    void OnNote(double at, unsigned int channel, int key, int velocity, int duration) override
    {
        mNotes++;
        if (mIsLoud)
            printf("note %.0f %u %d %d %d\n", at, channel, key, velocity, duration);
    }

    bool mIsLoud;
    unsigned int mPatterns, mNotes;
};

// moveAt: when to go to the piece again at another level, in tenths of a second, or -1
static bool Play(const std::string &folder, const std::string &name, int level, int moveAt, int moveTo, int seconds, std::ofstream *file, bool isLoud)
{
    PieceLoader loader;
    loader.SetFolder(folder);
    std::shared_ptr<Piece> piece = loader.Load(name);
    if (piece == NULL) {
        fprintf(stderr, "tunes: %s can't be read\n", name.c_str());
        return false;
    }
    const char *only = getenv("TD_CHANNEL"), *reverb = getenv("TD_REVERB");
    if (only != NULL) {
        for (size_t i = 0; i < piece->mVoices.size(); i++) {
            if (piece->mScore.mBand[i].mChannel != (unsigned int)atoi(only))
                piece->mVoices[i].mInstrument = NULL;
        }
    }
    Listener listener(isLoud);
    Player player(1);
    float style[4];
    if (reverb != NULL && sscanf(reverb, "%f,%f,%f,%f", &style[0], &style[1], &style[2], &style[3]) == 4)
        player.SetReverbStyle(style[0], style[1], style[2], style[3]);
    else if (reverb != NULL)
        player.SetReverb(false);
    player.SetListener(&listener);
    player.SetLevel(level);
    player.Play(piece, 100000);
    double sum = 0.0;
    float highest = 0.0f;
    std::vector<float> block(kMusicRate / 10 * 2);
    for (int i = 0; i < seconds * 10; i++) {
        if (i == moveAt) {
            player.SetLevel(moveTo);
            player.MoveTo(piece, 100000);
        }
        std::fill(block.begin(), block.end(), 0.0f);
        player.Mix(block.data(), kMusicRate / 10);
        for (float value : block) {
            sum += value * value;
            highest = max(highest, fabsf(value));
        }
        if (file != NULL)
            file->write((const char *)block.data(), block.size() * sizeof(float));
    }
    double mean = sqrt(sum / (block.size() * 10.0 * seconds));
    printf("%s\t%d\t%u\t%u\t%.4f\t%.4f\n", name.c_str(), level, listener.mPatterns, listener.mNotes, mean, highest);
    return isfinite(mean) && listener.mNotes > 0 && mean > 0.0;
}

int main(int count, char **arguments)
{
    if (count != 2 && count != 5 && count != 6) {
        fprintf(stderr, "tunes GAME [PIECE LEVEL SECONDS [FILE]]\n");
        return 2;
    }
    const std::string folder = "C:\\Data\\Music\\";
    PlatformMount('C', arguments[1], false);
    if (count >= 5) {
        std::ofstream file;
        if (count == 6)
            file.open(arguments[5], std::ios::binary);
        int moveAt = -1, moveTo = 0;
        if (getenv("TD_MOVE") != NULL)
            sscanf(getenv("TD_MOVE"), "%d,%d", &moveAt, &moveTo);
        return Play(folder, arguments[2], atoi(arguments[3]), moveAt, moveTo, atoi(arguments[4]), count == 6 ? &file : NULL, true) ? 0 : 1;
    }
    bool isGood = true;
    for (const auto &entry : std::filesystem::directory_iterator(std::string(arguments[1]) + "/Data/Music")) {
        for (int level = 0; entry.path().extension() == ".sgt" && level < 4; level++)
            isGood = Play(folder, entry.path().filename().string(), level, 600, 3 - level, 120, NULL, false) && isGood;
    }
    return isGood ? 0 : 1;
}
#else
int main() { return 2; }
#endif
