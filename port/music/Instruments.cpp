#include "Instruments.h"

#include <math.h>

#include <algorithm>
#include <map>

#include "Riff.h"
#include "Score.h"

Articulation::Articulation()
    : mAttack(kNoTime), mDecay(kNoTime), mRelease(kNoTime), mSustain(1.0f), mAttackByVelocity(0.0f), mDecayByKey(0.0f),
      mVibratoRate(-851.0f), mVibratoDelay(kNoTime), mVibratoPitch(0.0f), mVibratoPitchByWheel(0.0f), mVibratoVolume(0.0f)
{
}

const Region *Instrument::Find(int key, int velocity) const
{
    for (const Region &region : mRegions) {
        if (key >= region.mLowest && key <= region.mHighest && velocity >= region.mLowestVelocity &&
            velocity <= region.mHighestVelocity)
            return &region;
    }
    return NULL;
}

const Instrument *InstrumentFile::Find(unsigned int patch) const
{
    for (const Instrument &instrument : mInstruments) {
        if (instrument.mPatch == patch)
            return &instrument;
    }
    return NULL;
}

static void ReadArticulation(const Chunk &list, Articulation &to)
{
    enum { kNone = 0, kVibrato = 1, kVelocity = 2, kKey = 3, kWheel = 0x81 };
    ChunkReader reader(list);
    Chunk chunk;
    while (reader.Next(chunk)) {
        if (!chunk.Is("art1"))
            continue;
        size_t at = chunk.Get(0, 4);
        for (unsigned int left = chunk.Get(4, 4); left > 0 && at + 12 <= chunk.mSize; left--, at += 12) {
            unsigned int source = chunk.Get(at, 2), control = chunk.Get(at + 2, 2), what = chunk.Get(at + 4, 2);
            int scale = chunk.GetInt(at + 8);
            float value = scale == (int)0x80000000 ? (float)Articulation::kNoTime : scale / 65536.0f;
            if (source == kNone && control == kNone) {
                switch (what) {
                case 0x104: to.mVibratoRate = value; break;
                case 0x105: to.mVibratoDelay = value; break;
                case 0x206: to.mAttack = value; break;
                case 0x207: to.mDecay = value; break;
                case 0x209: to.mRelease = value; break;
                case 0x20a: to.mSustain = std::min<float>(1.0f, std::max<float>(0.0f, value / 1000.0f)); break;
                }
            } else if (source == kVelocity && what == 0x206)
                to.mAttackByVelocity = value;
            else if (source == kKey && what == 0x207)
                to.mDecayByKey = value;
            else if (source == kVibrato && what == 0x001)
                to.mVibratoVolume = value / 10.0f;
            else if (source == kVibrato && what == 0x003)
                (control == kWheel ? to.mVibratoPitchByWheel : to.mVibratoPitch) = value;
        }
    }
}

struct Tuning {                     // a "wsmp" chunk
    bool mIsThere = false;
    float mKey = 60.0f, mGain = 1.0f;
    unsigned int mLoopStart = 0, mLoopLength = 0;

    void Read(const Chunk &chunk)
    {
        mIsThere = true;
        mKey = chunk.Get(4, 2) - chunk.GetShort(6) / 100.0f;
        mGain = powf(10.0f, chunk.GetInt(8) / 65536.0f / 200.0f);
        size_t loop = chunk.Get(0, 4);
        if (chunk.Get(16, 4) > 0) {
            mLoopStart = chunk.Get(loop + 8, 4);
            mLoopLength = chunk.Get(loop + 12, 4);
        }
    }
};

static Region ReadRegion(const Chunk &list, const Articulation &articulation, Tuning &tuning)
{
    Region region = {};
    region.mArticulation = articulation;
    ChunkReader reader(list);
    Chunk chunk;
    while (reader.Next(chunk)) {
        if (chunk.Is("rgnh")) {
            region.mLowest = chunk.Get(0, 2);
            region.mHighest = chunk.Get(2, 2);
            region.mLowestVelocity = chunk.Get(4, 2);
            region.mHighestVelocity = chunk.Get(6, 2);
            region.mIsOverlapping = (chunk.Get(8, 2) & 1) != 0;
            region.mGroup = chunk.Get(10, 2);
            if (region.mHighestVelocity == 0)
                region.mHighestVelocity = 127;
        } else if (chunk.Is("wsmp"))
            tuning.Read(chunk);
        else if (chunk.Is("wlnk"))
            region.mSample = chunk.Get(8, 4);
        else if (chunk.Is("lart")) {
            region.mArticulation = Articulation();
            ReadArticulation(chunk, region.mArticulation);
        }
    }
    return region;
}

static bool ReadSample(const Chunk &list, Sample &sample, Tuning &tuning)
{
    unsigned int bits = 0, channels = 0;
    ChunkReader reader(list);
    Chunk chunk;
    while (reader.Next(chunk)) {
        if (chunk.Is("fmt ")) {
            channels = chunk.Get(0, 2) == 1 ? chunk.Get(2, 2) : 0;
            sample.mRate = chunk.Get(4, 4);
            bits = chunk.Get(14, 2);
        } else if (chunk.Is("wsmp"))
            tuning.Read(chunk);
        else if (chunk.Is("data") && channels == 1 && (bits == 8 || bits == 16)) {
            sample.mValues.resize(chunk.mSize / (bits / 8));
            for (size_t i = 0; i < sample.mValues.size(); i++)
                sample.mValues[i] = (short)(bits == 16 ? chunk.GetShort(i * 2) : ((int)chunk.mData[i] - 128) * 256);
        }
    }
    return sample.mRate > 0 && !sample.mValues.empty();
}

bool InstrumentFile::Read(const std::string &path)
{
    std::vector<unsigned char> data;
    return ReadWholeFile(path, data) && Read(data);
}

bool InstrumentFile::Read(const std::vector<unsigned char> &data)
{
    Chunk file, chunk, part;
    if (!ChunkReader(data.data(), data.size()).Next(file) || !file.Is("DLS "))
        return false;
    std::map<unsigned int, unsigned int> places;            // of the samples, by where they start
    std::vector<unsigned int> table;
    std::vector<Tuning> tunings, regionTunings;
    ChunkReader reader(file);
    while (reader.Next(chunk)) {
        if (chunk.Is("ptbl")) {
            for (unsigned int i = 0; i < chunk.Get(4, 4) && (i + 1) * 4 <= chunk.mSize; i++)
                table.push_back(chunk.Get(chunk.Get(0, 4) + i * 4, 4));
        } else if (chunk.Is("wvpl")) {
            ChunkReader waves(chunk);
            while (waves.Next(part)) {
                Sample sample = { 0, {} };
                Tuning tuning;
                places[(unsigned int)(part.mData - 12 - chunk.mData)] = (unsigned int)mSamples.size();
                ReadSample(part, sample, tuning);
                mSamples.push_back(sample);
                tunings.push_back(tuning);
            }
        } else if (chunk.Is("lins")) {
            ChunkReader instruments(chunk);
            while (instruments.Next(part)) {
                Instrument instrument;
                Articulation articulation;
                Chunk inner, region;
                for (ChunkReader inners(part); inners.Next(inner);) {
                    if (inner.Is("insh")) {
                        unsigned int bank = inner.Get(4, 4);
                        instrument.mPatch = (bank & 0x80000000) | (bank & 0x7f00) << 8 | (bank & 0x7f) << 8 | inner.Get(8, 1);
                    } else if (inner.Is("lart"))
                        ReadArticulation(inner, articulation);
                }
                for (ChunkReader inners(part); inners.Next(inner);) {
                    if (!inner.Is("lrgn"))
                        continue;
                    for (ChunkReader regions(inner); regions.Next(region);) {
                        Tuning tuning;
                        instrument.mRegions.push_back(ReadRegion(region, articulation, tuning));
                        regionTunings.push_back(tuning);
                    }
                }
                mInstruments.push_back(instrument);
            }
        }
    }
    // the instruments come before the samples in a file, so what they have of these is known only now
    size_t next = 0;
    for (Instrument &instrument : mInstruments) {
        std::vector<Region> good;
        for (Region region : instrument.mRegions) {
            Tuning tuning = regionTunings[next++];
            auto place = region.mSample < table.size() ? places.find(table[region.mSample]) : places.end();
            if (place == places.end() || mSamples[place->second].mValues.empty())
                continue;
            region.mSample = place->second;
            if (!tuning.mIsThere)
                tuning = tunings[region.mSample];
            size_t length = mSamples[region.mSample].mValues.size();
            region.mKey = tuning.mKey;
            region.mGain = tuning.mGain;
            if (tuning.mLoopStart < length) {
                region.mLoopStart = tuning.mLoopStart;
                region.mLoopLength = std::min(tuning.mLoopLength, (unsigned int)(length - tuning.mLoopStart));
            }
            good.push_back(region);
        }
        instrument.mRegions = good;
    }
    return !mInstruments.empty();
}
