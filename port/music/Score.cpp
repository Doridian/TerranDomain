#include "Score.h"

#include <math.h>
#include <stdio.h>

#include <algorithm>
#include <map>

#include "Riff.h"

bool ReadWholeFile(const std::string &path, std::vector<unsigned char> &data)
{
    FILE *file = fopen(path.c_str(), "rb");
    if (file == NULL)
        return false;
    data.clear();
    unsigned char block[16384];
    size_t read;
    while ((read = fread(block, 1, sizeof(block), file)) > 0)
        data.insert(data.end(), block, block + read);
    fclose(file);
    return !data.empty();
}

// --- notes

static bool HasBit(unsigned int bits, int bit)
{
    return (bits >> bit & 1) != 0;
}

// A value has four digits: the octave, the note of the chord, steps of the scale above it, and half tones above or below
int Chord::KeyOf(unsigned int value, unsigned int playMode) const
{
    if (playMode == 0)
        return (int)value;
    int octave = value >> 12, position = value >> 8 & 15, steps = value >> 4 & 15, accidental = value & 15;
    if (octave == 15)
        octave = -1;
    if (accidental > 7)
        accidental -= 16;
    std::vector<int> notes;
    for (int i = 0; i < 24; i++) {
        if (HasBit(mNotes, i))
            notes.push_back(i);
    }
    if (notes.empty())
        return -1;
    int note = notes[position % notes.size()] + position / (int)notes.size() * 12 + mRoot;
    for (int left = 24; steps > 0 && left > 0; left--) {
        note++;
        steps -= HasBit(mScale, (note - mScaleRoot + 24) % 12);
    }
    return (octave - 1) * 12 + note + accidental;
}

float Curve::ValueAt(float part) const
{
    if (part >= 1.0f || mShape == kInstant)
        return mTo;
    if (part <= 0.0f)
        return mFrom;
    switch (mShape) {
    case kExponential:
        part = part * part * part * part;
        break;
    case kLogarithmic:
        part = sqrtf(part);
        break;
    case kSine:
        part = (1.0f - cosf(part * 3.14159265f)) * 0.5f;
        break;
    }
    return mFrom + (mTo - mFrom) * part;
}

// --- files

static std::string TextOf(const Chunk &chunk)           // UTF-16 in the files, whose names are plain ones
{
    std::string text;
    for (size_t at = 0; at + 2 <= chunk.mSize && chunk.Get(at, 2) != 0; at += 2)
        text += chunk.Get(at, 2) < 128 ? (char)chunk.Get(at, 2) : '?';
    return text;
}

static std::string FileOf(const Chunk &reference)
{
    ChunkReader reader(reference);
    Chunk chunk;
    while (reader.Next(chunk)) {
        if (chunk.Is("file"))
            return TextOf(chunk);
    }
    return "";
}

static void ReadBand(const Chunk &list, std::vector<BandEntry> &band)
{
    ChunkReader reader(list);
    Chunk chunk;
    while (reader.Next(chunk)) {
        if (chunk.Is("bins")) {
            BandEntry entry;
            entry.mPatch = chunk.Get(0, 4);
            entry.mChannel = chunk.Get(24, 4);
            entry.mFlags = chunk.Get(28, 4);
            entry.mPan = chunk.Get(32, 1);
            entry.mVolume = chunk.Get(33, 1);
            entry.mTransposition = chunk.GetShort(34);
            band.push_back(entry);
        } else if (chunk.Is("DMRF") && !band.empty())
            band.back().mFile = FileOf(chunk);
        else if (chunk.Is("lbdl") || chunk.Is("lbnd") || chunk.Is("DMBD") || chunk.Is("lbil") || chunk.Is("lbin"))
            ReadBand(chunk, band);
    }
}

// what starts all lists of entries: the size of one
static size_t FirstEntry(const Chunk &chunk, size_t &size)
{
    size = chunk.Get(0, 4);
    if (size == 0)
        size = chunk.mSize;
    return 4;
}

static void ReadTrack(const Chunk &list, Score &score, std::string &style)
{
    ChunkReader reader(list);
    Chunk chunk;
    size_t size;
    while (reader.Next(chunk)) {
        if (chunk.Is("cmnd"))
            score.mLevel = chunk.Get(FirstEntry(chunk, size) + 8, 1);
        else if (chunk.Is("tetr"))
            score.mTempo = chunk.GetDouble(FirstEntry(chunk, size) + 8);
        else if (chunk.Is("crdb")) {
            size_t first = FirstEntry(chunk, size) + size + 8;      // behind the number of chords in it and their size
            score.mChord.mNotes = chunk.Get(first, 4);
            score.mChord.mScale = chunk.Get(first + 4, 4);
            score.mChord.mRoot = chunk.Get(first + 16, 1);
            score.mChord.mScaleRoot = chunk.Get(first + 17, 1);
        } else if (chunk.Is("DMRF"))
            style = FileOf(chunk);
        else if (chunk.Is("DMBT"))
            ReadBand(chunk, score.mBand);
        else if (chunk.Is("cord") || chunk.Is("sttr") || chunk.Is("strf"))
            ReadTrack(chunk, score, style);
    }
}

struct Meter {
    int mBeats, mBeat, mGrids;      // a beat in ticks, and parted by grids

    explicit Meter(const Chunk &chunk, size_t at)
    {
        int unit = chunk.Get(at + 1, 1);
        mBeats = chunk.Get(at, 1);
        mBeat = 4 * kTicksPerQuarter / (unit > 0 ? unit : 4);
        mGrids = std::max(1, (int)chunk.Get(at + 2, 2));
    }

    int TimeOf(int grid, int offset) const { return grid / mGrids * mBeat + grid % mGrids * (mBeat / mGrids) + offset; }
};

static bool IsEarlier(const Note &a, const Note &b) { return a.mAt < b.mAt; }
static bool IsCurveEarlier(const Curve &a, const Curve &b) { return a.mAt < b.mAt; }

static Part ReadPart(const Chunk &list, std::string &id)
{
    Part part = { 0, 0, {}, {} };
    unsigned int playMode = 0;
    Meter meter(list, list.mSize);
    ChunkReader reader(list);
    Chunk chunk;
    while (reader.Next(chunk)) {
        if (chunk.Is("prth") && chunk.mSize >= 151) {
            meter = Meter(chunk, 0);
            for (int i = 0; i < 32; i++)
                part.mVariations |= (chunk.Get(4 + 4 * i, 4) != 0) << i;
            id.assign((const char *)chunk.mData + 132, 16);
            part.mLength = chunk.Get(148, 2) * meter.mBeats * meter.mBeat;
            playMode = chunk.Get(150, 1);
        } else if (chunk.Is("note")) {
            size_t size, at = FirstEntry(chunk, size);
            for (; at + size <= chunk.mSize; at += size) {
                Note note;
                note.mAt = meter.TimeOf(chunk.GetInt(at), chunk.GetShort(at + 12));
                note.mVariations = chunk.Get(at + 4, 4);
                note.mDuration = chunk.GetInt(at + 8);
                note.mValue = chunk.Get(at + 14, 2);
                note.mVelocity = chunk.Get(at + 16, 1);
                note.mTimeRange = chunk.Get(at + 17, 1);
                note.mDurationRange = chunk.Get(at + 18, 1);
                note.mVelocityRange = chunk.Get(at + 19, 1);
                note.mPlayMode = chunk.Get(at + 21, 1);
                if (note.mPlayMode & 16)
                    note.mPlayMode = playMode;              // the part's
                part.mNotes.push_back(note);
            }
        } else if (chunk.Is("crve")) {
            size_t size, at = FirstEntry(chunk, size);
            for (; at + size <= chunk.mSize; at += size) {
                Curve curve;
                curve.mAt = meter.TimeOf(chunk.GetInt(at), chunk.GetShort(at + 16));
                curve.mVariations = chunk.Get(at + 4, 4);
                curve.mDuration = chunk.GetInt(at + 8);
                curve.mFrom = chunk.GetShort(at + 18);
                curve.mTo = chunk.GetShort(at + 20);
                curve.mType = chunk.Get(at + 24, 1);
                curve.mShape = chunk.Get(at + 25, 1);
                curve.mController = chunk.Get(at + 26, 1);
                part.mCurves.push_back(curve);
            }
        }
    }
    std::stable_sort(part.mNotes.begin(), part.mNotes.end(), IsEarlier);
    std::stable_sort(part.mCurves.begin(), part.mCurves.end(), IsCurveEarlier);
    return part;
}

static Pattern ReadPattern(const Chunk &list, const std::map<std::string, unsigned int> &parts)
{
    Pattern pattern = { "", 0, 0, 0, 0, {} };
    ChunkReader reader(list);
    Chunk chunk, inner;
    while (reader.Next(chunk)) {
        ChunkReader innerReader(chunk);
        if (chunk.Is("ptnh")) {
            Meter meter(chunk, 0);
            pattern.mLowest = chunk.Get(4, 1);
            pattern.mHighest = chunk.Get(5, 1);
            pattern.mEmbellishment = chunk.Get(6, 2);
            pattern.mLength = chunk.Get(8, 2) * meter.mBeats * meter.mBeat;
        } else if (chunk.Is("UNFO")) {
            while (innerReader.Next(inner)) {
                if (inner.Is("UNAM"))
                    pattern.mName = TextOf(inner);
            }
        } else if (chunk.Is("pref")) {
            while (innerReader.Next(inner)) {
                if (!inner.Is("prfc") || inner.mSize < 18)
                    continue;
                auto found = parts.find(std::string((const char *)inner.mData, 16));
                if (found != parts.end())
                    pattern.mUses.push_back({ found->second, inner.Get(16, 2) });
            }
        }
    }
    return pattern;
}

bool Score::Read(const std::string &folder, const std::string &name)
{
    std::vector<unsigned char> segment, style;
    std::string styleName;
    Chunk file, chunk;
    *this = Score();
    if (!ReadWholeFile(folder + name, segment) || !ChunkReader(segment.data(), segment.size()).Next(file) || !file.Is("DMSG"))
        return false;
    ChunkReader reader(file);
    while (reader.Next(chunk)) {
        if (chunk.Is("segh"))
            mLength = chunk.GetInt(4);
        else if (chunk.Is("trkl")) {
            ChunkReader tracks(chunk);
            Chunk track;
            while (tracks.Next(track))
                ReadTrack(track, *this, styleName);
        }
    }
    if (!ReadWholeFile(folder + styleName, style) || !ChunkReader(style.data(), style.size()).Next(file) || !file.Is("DMST"))
        return false;
    std::map<std::string, unsigned int> ids;
    ChunkReader styleReader(file);
    while (styleReader.Next(chunk)) {
        if (chunk.Is("styh")) {
            Meter meter(chunk, 0);
            mMeasure = meter.mBeats * meter.mBeat;
        } else if (chunk.Is("part")) {
            std::string id;
            Part part = ReadPart(chunk, id);
            ids[id] = (unsigned int)mParts.size();
            mParts.push_back(part);
        } else if (chunk.Is("pttn"))
            mPatterns.push_back(ReadPattern(chunk, ids));
    }
    return mLength > 0 && mMeasure > 0 && mTempo > 0.0 && !mPatterns.empty();
}
