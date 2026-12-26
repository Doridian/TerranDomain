// URandom: the engine's random numbers, a linear congruential generator
// (lle's exports). The game's simulation has to draw the same ones everywhere.
#ifndef LLE_URANDOM_H
#define LLE_URANDOM_H

#include "LLEApi.h"
#include "UFloat.h"

class LLE_API URandom {
public:
    URandom(U32 seed = 1)
        : mMultiplier(214013), mModulus(0x80000000), mIncrement(2531011)
    {
        if (seed == 0)
            mSeed = 1;
        else
            mSeed = seed;
    }

    URandom &operator=(const URandom &other)
    {
        mSeed = other.mSeed;
        mMultiplier = other.mMultiplier;
        mModulus = other.mModulus;
        mIncrement = other.mIncrement;
        return *this;
    }

    // [0, 1), or 1 when the division rounds up. Divided in double, then rounded
    float Generate() { return (float)((double)NextInSeries() / (double)mModulus); }
    float Generate(float low, float high) { return Generate() * (high - low) + low; }
    U32 GetSeed() { return mSeed; }
    void SetSeed(U32 seed) { mSeed = seed; }

private:
    U32 NextInSeries()
    {
        mSeed = (mSeed * mMultiplier + mIncrement) % mModulus;
        return mSeed;
    }

    U32 mSeed;
    U32 mMultiplier;
    U32 mModulus;
    U32 mIncrement;
};

// its base from what GEModel's optimizers do: they set the seed
class LLE_API URandomIntegers : public URandom {
public:
    URandomIntegers() : URandom(0) {}

    S32 Generate(S32 low, S32 high)     // both included
    {
        S32 end = high + 1;
        S32 result = URound(URandom::Generate() * (end - low) + low);
        if (result == end)
            result = high;
        return result;
    }
};

#endif
