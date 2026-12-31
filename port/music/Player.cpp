#include "Player.h"

#include <math.h>

#include <algorithm>

std::shared_ptr<Piece> PieceLoader::Load(const std::string &name)
{
    std::shared_ptr<Piece> piece = std::make_shared<Piece>();
    if (!piece->mScore.Read(mFolder, name))
        return NULL;
    std::vector<unsigned int> general;
    for (const BandEntry &entry : piece->mScore.mBand) {
        if (entry.mFile.empty() && (entry.mFlags & BandEntry::kHasPatch))
            general.push_back(entry.mPatch);
    }
    std::shared_ptr<InstrumentFile> generalFile = std::make_shared<InstrumentFile>();
    if (!general.empty())
        generalFile->ReadGeneral(general);
    for (const BandEntry &entry : piece->mScore.mBand) {
        Piece::Voice voice = { generalFile, generalFile->Find(entry.mPatch) };
        if (!entry.mFile.empty()) {
            std::shared_ptr<InstrumentFile> &file = mFiles[entry.mFile];
            if (file == NULL) {
                file = std::make_shared<InstrumentFile>();
                file->Read(mFolder + entry.mFile);
            }
            voice.mFile = file;
            voice.mInstrument = file->Find(entry.mPatch);
        }
        piece->mVoices.push_back(voice);
    }
    return piece;
}

Player::Player(unsigned int seed)
    : mListener(NULL), mRandom(seed), mLevel(0), mRepeats(0), mLength(0), mNow(0.0), mPatternStart(0.0), mPatternEnd(0.0),
      mNextEvent(0), mNextId(0), mTranspositions(), mNextRepeats(0), mNextAt(0.0), mIsBetween(false)
{
}

// --- what the game asks for

void Player::Play(const std::shared_ptr<Piece> &piece, unsigned int repeats)
{
    std::lock_guard<std::mutex> lock(mLock);
    mSynthesizer.EndAllNotes();
    mNext = NULL;
    mIsBetween = false;
    Start(piece, repeats, piece->mScore.mLength);
}

void Player::MoveTo(const std::shared_ptr<Piece> &piece, unsigned int repeats)
{
    static const double kAhead = 1.05;          // DirectMusic has its notes ready so many seconds before
    std::lock_guard<std::mutex> lock(mLock);
    if (mPiece == NULL) {
        Start(piece, repeats, piece->mScore.mLength);
        return;
    }
    mNext = piece;
    mNextRepeats = repeats;
    if (mIsBetween)
        return;
    const Score &score = mPiece->mScore;
    double soonest = mNow + kAhead * score.mTempo / 60.0 * kTicksPerQuarter;
    mNextAt = ceil(soonest / score.mMeasure) * score.mMeasure;
}

void Player::Stop()
{
    std::lock_guard<std::mutex> lock(mLock);
    mSynthesizer.EndAllNotes();
    mEndings.clear();
    mMoving.clear();
    mPiece = mNext = NULL;
    mIsBetween = false;
}

std::shared_ptr<Piece> Player::GetPlaying()
{
    std::lock_guard<std::mutex> lock(mLock);
    return mPiece;
}

void Player::SetLevel(int level)
{
    std::lock_guard<std::mutex> lock(mLock);
    mLevel = level;
}

void Player::SetVolume(float gain)
{
    std::lock_guard<std::mutex> lock(mLock);
    mSynthesizer.SetVolume(gain);
}

void Player::SetReverb(bool isOn)
{
    std::lock_guard<std::mutex> lock(mLock);
    mSynthesizer.SetReverb(isOn);
}

void Player::SetReverbStyle(float gain, float mix, float seconds, float highRatio)
{
    std::lock_guard<std::mutex> lock(mLock);
    mSynthesizer.GetReverb().Set(gain, mix, seconds, highRatio);
}

// --- the course of a piece

void Player::Start(const std::shared_ptr<Piece> &piece, unsigned int repeats, int length)
{
    mPiece = piece;
    mRepeats = repeats;
    mLength = length;
    mNow = 0.0;
    mEndings.clear();
    mMoving.clear();
    mEvents.clear();
    mNextEvent = 0;
    mPatternStart = mPatternEnd = 0.0;
    ApplyBand();
}

void Player::ApplyBand()
{
    const std::vector<BandEntry> &band = mPiece->mScore.mBand;
    for (size_t i = 0; i < band.size(); i++) {
        const BandEntry &entry = band[i];
        if (entry.mChannel >= kMusicChannels)
            continue;
        if (mPiece->mVoices[i].mFile != NULL)
            mFiles.insert(mPiece->mVoices[i].mFile);
        mSynthesizer.SetInstrument(entry.mChannel, mPiece->mVoices[i].mFile.get(), mPiece->mVoices[i].mInstrument);
        if (entry.mFlags & BandEntry::kHasVolume)
            mSynthesizer.SetController(entry.mChannel, 7, (float)entry.mVolume);
        if (entry.mFlags & BandEntry::kHasPan)
            mSynthesizer.SetController(entry.mChannel, 10, (float)entry.mPan);
        mTranspositions[entry.mChannel] = entry.mFlags & BandEntry::kHasTransposition ? entry.mTransposition : 0;
    }
}

int Player::Chance(int range)
{
    if (range > 190)                            // the longer ones are written in steps of 5, 10 and 50
        range = range <= 212 ? (range - 190) * 5 + 190 : range <= 232 ? (range - 212) * 10 + 300 : (range - 232) * 50 + 500;
    return range > 0 ? (int)(mRandom() % range) - range / 2 : 0;
}

// Some notes of a pattern begin before its bar line, so it's drawn as much sooner
static const double kEarly = kTicksPerQuarter / 2;

void Player::NextPattern()
{
    const Score &score = mPiece->mScore;
    int level = std::max(1, std::min(100, score.mLevel + mLevel));
    std::vector<const Pattern *> fitting;
    int distance = 1000;
    for (const Pattern &pattern : score.mPatterns) {            // those nearest to the level, if none is for it
        int away = std::max(0, std::max(pattern.mLowest - level, level - pattern.mHighest));
        if (pattern.mEmbellishment != 0 || pattern.mLength <= 0 || away > distance)
            continue;
        if (away < distance)
            fitting.clear();
        distance = away;
        fitting.push_back(&pattern);
    }
    mPatternStart = mPatternEnd;
    mEvents.erase(mEvents.begin(), mEvents.begin() + mNextEvent);
    mNextEvent = 0;
    if (fitting.empty()) {
        mPatternEnd = mLength;
        return;
    }
    const Pattern &pattern = *fitting[mRandom() % fitting.size()];
    mPatternEnd = mPatternStart + pattern.mLength;
    if (mListener != NULL)
        mListener->OnPattern(mPatternStart, pattern, level);
    for (const Pattern::Use &use : pattern.mUses) {
        const Part &part = score.mParts[use.mPart];
        if (part.mLength <= 0)
            continue;
        std::vector<unsigned int> variations;
        for (int i = 0; i < 32; i++) {
            if (part.mVariations >> i & 1)
                variations.push_back(1u << i);
        }
        if (variations.empty())
            continue;
        for (int start = 0; start < pattern.mLength; start += part.mLength) {
            unsigned int variation = variations[mRandom() % variations.size()];
            for (const Note &note : part.mNotes) {
                if (note.mVariations & variation)
                    mEvents.push_back({ mPatternStart + start + note.mAt + Chance(note.mTimeRange), use.mChannel, &note, NULL });
            }
            for (const Curve &curve : part.mCurves) {
                if (curve.mVariations & variation)
                    mEvents.push_back({ mPatternStart + start + curve.mAt, use.mChannel, NULL, &curve });
            }
        }
    }
    std::stable_sort(mEvents.begin(), mEvents.end(), [](const Event &a, const Event &b) { return a.mAt < b.mAt; });
}

void Player::Do(const Event &event)
{
    if (event.mCurve != NULL) {
        const Curve &curve = *event.mCurve;
        if (curve.mType != Curve::kController && curve.mType != Curve::kPitchBend)
            return;
        for (size_t i = mMoving.size(); i-- > 0;) {             // instead of one that is on its way
            if (mMoving[i].mChannel == event.mChannel && mMoving[i].mCurve->mType == curve.mType &&
                mMoving[i].mCurve->mController == curve.mController)
                mMoving.erase(mMoving.begin() + i);
        }
        mMoving.push_back({ mNow, (double)std::max(1, curve.mDuration), event.mChannel, &curve });
        return;
    }
    const Note &note = *event.mNote;
    int key = mPiece->mScore.mChord.KeyOf(note.mValue, note.mPlayMode);
    int velocity = std::max(1, std::min(127, note.mVelocity + Chance(note.mVelocityRange)));
    int duration = std::max(1, note.mDuration + Chance(note.mDurationRange));
    if (key < 0 || key > 127)
        return;
    if (mListener != NULL)
        mListener->OnNote(mNow, event.mChannel, key, velocity, duration);
    key += event.mChannel < kMusicChannels ? mTranspositions[event.mChannel] : 0;
    mSynthesizer.StartNote(event.mChannel, key, velocity, ++mNextId);
    mEndings.push_back({ mNow + duration, mNextId });
}

void Player::DoAllUntilNow()
{
    for (;;) {
        if (mNext != NULL && !mIsBetween && mNow >= mNextAt) {
            // a bar of the music as it will be, then the next piece from its start
            mIsBetween = true;
            mSynthesizer.EndAllNotes();
            Start(mPiece, 0, mPiece->mScore.mMeasure);
        }
        if (mNow >= mLength) {
            std::shared_ptr<Piece> next = mNext;
            if (mIsBetween) {
                mNext = NULL;
                mIsBetween = false;
                mSynthesizer.EndAllNotes();
                Start(next, mNextRepeats, next->mScore.mLength);
            } else if (mRepeats > 0) {
                // the notes that sound go on
                mRepeats--;
                mNow -= mLength;
                for (Ending &ending : mEndings)
                    ending.mAt -= mLength;
                for (Moving &moving : mMoving)
                    moving.mStart -= mLength;
                mNextAt -= mLength;
                mPatternEnd = 0.0;
                mEvents.clear();
                mNextEvent = 0;
                ApplyBand();
            } else {
                mSynthesizer.EndAllNotes();
                mPiece = NULL;
                return;
            }
        }
        for (size_t i = mEndings.size(); i-- > 0;) {
            if (mEndings[i].mAt <= mNow) {
                mSynthesizer.EndNote(mEndings[i].mId);
                mEndings[i] = mEndings.back();
                mEndings.pop_back();
            }
        }
        while (mNextEvent < mEvents.size() && mEvents[mNextEvent].mAt <= mNow)
            Do(mEvents[mNextEvent++]);
        if (mNow < mPatternEnd - kEarly || mPatternEnd >= mLength)
            return;
        NextPattern();
    }
}

void Player::Move()
{
    for (size_t i = mMoving.size(); i-- > 0;) {
        const Moving moving = mMoving[i];
        float part = (float)((mNow - moving.mStart) / moving.mLength);
        float value = moving.mCurve->ValueAt(part);
        if (moving.mCurve->mType == Curve::kPitchBend)
            mSynthesizer.SetPitchBend(moving.mChannel, value);
        else
            mSynthesizer.SetController(moving.mChannel, moving.mCurve->mController, value);
        if (part >= 1.0f)
            mMoving.erase(mMoving.begin() + i);
    }
}

void Player::Mix(float *to, unsigned int frames)
{
    std::lock_guard<std::mutex> lock(mLock);
    while (frames > 0) {
        unsigned int now = std::min(frames, 64u);
        if (mPiece != NULL)
            DoAllUntilNow();
        if (mPiece != NULL) {
            double ticks = mPiece->mScore.mTempo / 60.0 * kTicksPerQuarter / kMusicRate;       // in a frame
            Move();
            double next = mLength;
            if (mPatternEnd < mLength)
                next = std::max<double>(mNow, mPatternEnd - kEarly);
            if (mNextEvent < mEvents.size())
                next = std::min<double>(next, mEvents[mNextEvent].mAt);
            if (mNext != NULL && !mIsBetween)
                next = std::min<double>(next, mNextAt);
            for (const Ending &ending : mEndings)
                next = std::min<double>(next, ending.mAt);
            now = std::min(now, (unsigned int)std::max<double>(1.0, std::min<double>(1000.0, ceil((next - mNow) / ticks))));
            mNow += now * ticks;
        }
        mSynthesizer.Mix(to, now);
        to += now * 2;
        frames -= now;
    }
}
