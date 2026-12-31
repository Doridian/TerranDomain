// General MIDI's instruments. Some channels of the pieces have no instrument of the game's: they're for the set that
// Windows has with DirectMusic, gm.dls by Roland. Where that isn't, a SoundFont does, as Linux distributions have them.
// It's read as far as the synthesizer goes: one layer, the left one of two for a stereo sound, no filter.
#include "Instruments.h"

#include <math.h>
#include <stdlib.h>

#include <algorithm>
#include <map>

#include "Riff.h"

static const unsigned int kDrums = 0x80000000;

// $TD_GENERAL_MIDI, a .dls or .sf2, comes first
static bool Open(std::ifstream &file)
{
    static const char *kPlaces[] = { "/usr/share/soundfonts/default.sf2", "/usr/share/sounds/sf2/default-GM.sf2",
                                     "/usr/share/soundfonts/FluidR3_GM.sf2", "/usr/share/sounds/sf2/FluidR3_GM.sf2",
                                     "/usr/share/soundfonts/FluidR3_GM2-2.sf2",
                                     "/run/current-system/sw/share/soundfonts/FluidR3_GM2-2.sf2" };
    std::vector<std::string> places;
    const char *chosen = getenv("TD_GENERAL_MIDI"), *windows = getenv("SystemRoot");
    if (chosen != NULL)
        places.push_back(chosen);
    if (windows != NULL)
        places.push_back(std::string(windows) + "/System32/drivers/gm.dls");
    places.insert(places.end(), std::begin(kPlaces), std::end(kPlaces));
    for (const std::string &place : places) {
        file.open(place, std::ios::binary);
        if (file.good())
            return true;
        file.clear();
    }
    return false;
}

void InstrumentFile::ReadGeneral(const std::vector<unsigned int> &patches)
{
    std::ifstream file;
    unsigned char start[12] = {};
    if (!Open(file) || !file.read((char *)start, sizeof(start)))
        return;
    if (memcmp(start + 8, "sfbk", 4) == 0)
        ReadSoundFont(file, patches);
    else {
        std::vector<unsigned char> data;
        file.seekg(0, std::ios::end);
        data.resize((size_t)file.tellg());
        file.seekg(0);
        if (!file.read((char *)data.data(), data.size()) || !Read(data))
            return;
    }
    // what a file hasn't is played by the bank's first of the kind, or the drums' first
    std::vector<Instrument> stand;
    for (unsigned int patch : patches) {
        const Instrument *other = Find(patch);
        if (other == NULL)
            other = Find(patch & (kDrums | 0x7f));
        if (other == NULL && (patch & kDrums) != 0)
            other = Find(kDrums);
        if (other != NULL && other->mPatch != patch) {
            stand.push_back(*other);
            stand.back().mPatch = patch;
        }
    }
    mInstruments.insert(mInstruments.end(), stand.begin(), stand.end());
}

// --- SoundFonts: presets have zones, which have an instrument, which has zones, which have a sample. A zone is a list
// of generators: a number and a value. A preset's are added to the instrument's

enum { kStart = 0, kEnd = 1, kLoopStart = 2, kLoopEnd = 3, kStartCoarse = 4, kAttack = 34, kHold = 35, kDecay = 36,
       kSustain = 37, kRelease = 38, kInstrument = 41, kKeys = 43, kVelocities = 44, kLoopStartCoarse = 45,
       kAttenuation = 48, kLoopEndCoarse = 50, kCoarseTune = 51, kFineTune = 52, kSampleId = 53, kSampleMode = 54,
       kGroup = 57, kRoot = 58 };

typedef std::map<int, unsigned int> Zone;

struct FontTables {
    Chunk mPresets, mPresetZones, mPresetValues, mInstruments, mInstrumentZones, mInstrumentValues, mSamples;
};

// the zones of a preset or instrument, each with what the first says for all of them, if that has no TARGET
static std::vector<Zone> ZonesOf(const Chunk &zones, const Chunk &values, unsigned int from, unsigned int to, int target)
{
    std::vector<Zone> found;
    Zone all;
    for (unsigned int i = from; i < to && (i + 2) * 4 <= zones.mSize; i++) {
        Zone zone = all;
        bool hasTarget = false;
        for (unsigned int at = zones.Get(i * 4, 2); at < zones.Get(i * 4 + 4, 2); at++) {
            int what = (int)values.Get(at * 4, 2);
            zone[what] = values.Get(at * 4 + 2, 2);
            hasTarget = hasTarget || what == target;
        }
        if (hasTarget)
            found.push_back(zone);
        else if (i == from)
            all = zone;
    }
    return found;
}

static int ValueOf(const Zone &zone, int what, int otherwise)
{
    Zone::const_iterator found = zone.find(what);
    return found == zone.end() ? otherwise : (short)found->second;
}

static float TimeOf(const Zone &inner, const Zone &outer, int what)
{
    int value = ValueOf(inner, what, -12000) + ValueOf(outer, what, 0);
    return value <= -12000 ? (float)Articulation::kNoTime : (float)value;
}

static void NarrowRange(const Zone &zone, int what, int &lowest, int &highest)
{
    int range = ValueOf(zone, what, 0x7f00) & 0xffff;
    lowest = std::max(lowest, range & 0xff);
    highest = std::min(highest, range >> 8);
}

bool InstrumentFile::ReadSoundFont(std::ifstream &file, const std::vector<unsigned int> &patches)
{
    std::vector<unsigned char> data;
    size_t samples = 0, sampleBytes = 0;
    unsigned char header[12];
    for (size_t at = 12; file.seekg(at) && file.read((char *)header, sizeof(header));) {
        Chunk list = { "", header, sizeof(header) };
        size_t size = list.Get(4, 4);
        if (memcmp(header + 8, "sdta", 4) == 0 && file.read((char *)header, 8)) {
            samples = at + 20;
            sampleBytes = list.Get(4, 4);
        } else if (memcmp(header + 8, "pdta", 4) == 0 && size > 4 && size < 64 * 1024 * 1024) {
            data.resize(size - 4);
            if (!file.read((char *)data.data(), data.size()))
                return false;
        }
        at += 8 + size + (size & 1);
    }
    file.clear();
    if (data.empty() || samples == 0)
        return false;
    FontTables tables = {};
    Chunk chunk;
    for (ChunkReader reader(data.data(), data.size()); reader.Next(chunk);) {
        Chunk &to = chunk.Is("phdr") ? tables.mPresets : chunk.Is("pbag") ? tables.mPresetZones :
                    chunk.Is("pgen") ? tables.mPresetValues : chunk.Is("inst") ? tables.mInstruments :
                    chunk.Is("ibag") ? tables.mInstrumentZones : chunk.Is("igen") ? tables.mInstrumentValues : tables.mSamples;
        if (&to != &tables.mSamples || chunk.Is("shdr"))
            to = chunk;
    }
    std::map<unsigned int, unsigned int> there;         // the samples that are read, by their number in the file
    for (size_t preset = 0; (preset + 2) * 38 <= tables.mPresets.mSize; preset++) {
        unsigned int bank = tables.mPresets.Get(preset * 38 + 22, 2);
        Instrument instrument;
        instrument.mPatch = (bank == 128 ? kDrums : bank << 16) | tables.mPresets.Get(preset * 38 + 20, 2);
        bool isWanted = instrument.mPatch == kDrums;
        for (unsigned int patch : patches)
            isWanted = isWanted || instrument.mPatch == patch || instrument.mPatch == (patch & (kDrums | 0x7f));
        if (!isWanted || Find(instrument.mPatch) != NULL)
            continue;
        for (const Zone &outer : ZonesOf(tables.mPresetZones, tables.mPresetValues, tables.mPresets.Get(preset * 38 + 24, 2),
                                         tables.mPresets.Get(preset * 38 + 62, 2), kInstrument)) {
            unsigned int number = (unsigned int)ValueOf(outer, kInstrument, 0);
            for (const Zone &inner : ZonesOf(tables.mInstrumentZones, tables.mInstrumentValues,
                                             tables.mInstruments.Get(number * 22 + 20, 2),
                                             tables.mInstruments.Get(number * 22 + 42, 2), kSampleId)) {
                unsigned int id = (unsigned int)ValueOf(inner, kSampleId, 0) & 0xffff;
                size_t row = (size_t)id * 46;
                unsigned int from = tables.mSamples.Get(row + 20, 4), to = tables.mSamples.Get(row + 24, 4);
                enum { kRightSide = 2 };
                if (tables.mSamples.Get(row + 44, 2) == kRightSide || to <= from || (size_t)to * 2 > sampleBytes)
                    continue;
                if (there.find(id) == there.end()) {
                    Sample sample = { tables.mSamples.Get(row + 36, 4), std::vector<short>(to - from) };
                    std::vector<unsigned char> bytes((size_t)(to - from) * 2);
                    if (!file.seekg(samples + (size_t)from * 2) || !file.read((char *)bytes.data(), bytes.size()))
                        return false;
                    for (size_t i = 0; i < sample.mValues.size(); i++)
                        sample.mValues[i] = (short)(bytes[i * 2] | bytes[i * 2 + 1] << 8);
                    there[id] = (unsigned int)mSamples.size();
                    mSamples.push_back(sample);
                }
                Region region = {};
                region.mHighest = region.mHighestVelocity = 127;
                NarrowRange(inner, kKeys, region.mLowest, region.mHighest);
                NarrowRange(outer, kKeys, region.mLowest, region.mHighest);
                NarrowRange(inner, kVelocities, region.mLowestVelocity, region.mHighestVelocity);
                NarrowRange(outer, kVelocities, region.mLowestVelocity, region.mHighestVelocity);
                region.mGroup = ValueOf(inner, kGroup, 0);
                region.mIsOverlapping = true;
                region.mSample = there[id];
                int root = ValueOf(inner, kRoot, -1);
                if (root < 0)
                    root = tables.mSamples.Get(row + 40, 1);
                int cents = (signed char)tables.mSamples.Get(row + 41, 1) + ValueOf(inner, kFineTune, 0) +
                            ValueOf(outer, kFineTune, 0) +
                            (ValueOf(inner, kCoarseTune, 0) + ValueOf(outer, kCoarseTune, 0)) * 100;
                region.mKey = root - cents / 100.0f;
                // the first devices for SoundFonts took 0.4 of what a file says, and the files are made for that
                float down = (ValueOf(inner, kAttenuation, 0) + ValueOf(outer, kAttenuation, 0)) * 0.4f / 10.0f;
                region.mGain = powf(10.0f, -down / 20.0f);
                if (ValueOf(inner, kSampleMode, 0) & 1) {
                    int start = (int)(tables.mSamples.Get(row + 28, 4) - from) + ValueOf(inner, kLoopStart, 0) +
                                ValueOf(inner, kLoopStartCoarse, 0) * 32768;
                    int end = (int)(tables.mSamples.Get(row + 32, 4) - from) + ValueOf(inner, kLoopEnd, 0) +
                              ValueOf(inner, kLoopEndCoarse, 0) * 32768;
                    if (start >= 0 && end > start && end <= (int)(to - from)) {
                        region.mLoopStart = start;
                        region.mLoopLength = end - start;
                    }
                }
                Articulation &sound = region.mArticulation;
                sound = Articulation();
                sound.mAttack = TimeOf(inner, outer, kAttack);
                sound.mDecay = TimeOf(inner, outer, kDecay);
                sound.mRelease = TimeOf(inner, outer, kRelease);
                sound.mSustain = 1.0f - std::min<float>(960.0f, (float)std::max(0, ValueOf(inner, kSustain, 0) +
                                                                                       ValueOf(outer, kSustain, 0))) / 960.0f;
                instrument.mRegions.push_back(region);
            }
        }
        mInstruments.push_back(instrument);
    }
    return !mInstruments.empty();
}
