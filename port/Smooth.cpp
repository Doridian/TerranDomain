// first, as the game has macros that the standard headers trip over: min and max
#include <atomic>
#include <chrono>
#include <math.h>
#include <mutex>
#include <unordered_map>

#include "Smooth.h"

#include "../src/ee/EERenderObject.h"
#include "../src/lle/GETransformation.h"

typedef std::chrono::steady_clock Clock;

// further than anything moves in a tick, in tiles: it has been put there
static const float kLeap = 3.0f;
// more than an element of a turn changes in a tick, unless it's turned at once
static const float kTurn = 0.5f;
static const float kHalfTurn = 3.14159265f;

static float MillisecondsSince(Clock::time_point start)
{
    return std::chrono::duration<float, std::milli>(Clock::now() - start).count();
}

static bool IsLeap(const GETransformation &from, const GETransformation &to)
{
    float x = to.GetX() - from.GetX();
    float y = to.GetY() - from.GetY();
    float z = to.GetZ() - from.GetZ();
    if (x * x + y * y + z * z > kLeap * kLeap)
        return true;
    for (U32 row = 0; row < 3; row++) {
        for (U32 column = 0; column < 3; column++) {
            if (fabsf(to.GetElement(row, column) - from.GetElement(row, column)) > kTurn)
                return true;
        }
    }
    return false;
}

static void Mix(const GETransformation &from, GETransformation &to, float share)
{
    for (U32 row = 0; row < 3; row++) {
        for (U32 column = 0; column < 4; column++) {
            float before = from.GetElement(row, column);
            to.SetElement(row, column, before + (to.GetElement(row, column) - before) * share);
        }
    }
}

// --- the ticks

static std::atomic<U32> sTick;
static std::atomic<U32> sInterval(22);
static std::atomic<Clock::time_point> sTickStart;

void SmoothTick(U32 interval)
{
    sInterval = max(interval, 1u);
    sTickStart = Clock::now();
    sTick++;
}

// --- the camera

static std::mutex sCameraAccess;
static GETransformation sFrom;
static GETransformation sTo;
static Clock::time_point sCameraStart;
static float sCameraTime = 1.0f;                    // that it takes from the one to the other
static GETransformation sShown;                     // only for the thread that draws

static GETransformation CameraNow()
{
    GETransformation camera = sTo;
    float share = MillisecondsSince(sCameraStart) / sCameraTime;
    if (share < 1.0f)
        Mix(sFrom, camera, share);
    return camera;
}

void SmoothSetCamera(const GETransformation &camera, bool isAtOnce)
{
    std::lock_guard<std::mutex> lock(sCameraAccess);
    GETransformation now = CameraNow();
    float since = MillisecondsSince(sCameraStart);
    sFrom = isAtOnce || IsLeap(now, camera) ? camera : now;
    sTo = camera;
    // as long as it was since the last time; after a rest a tick
    sCameraTime = since > 100.0f ? (float)sInterval : max(since, 1.0f);
    sCameraStart = Clock::now();
}

bool SmoothBeginFrame()
{
    std::lock_guard<std::mutex> lock(sCameraAccess);
    GETransformation camera = CameraNow();
    if (sShown == camera)
        return false;
    sShown = camera;
    return true;
}

const GETransformation &SmoothGetCamera() { return sShown; }

// --- the units

struct Pose {
    GETransformation mPlace;
    EEGraphicObject *mGraphic;
    U32 mAnimation;
    S32 mFrame;
    S32 mNextFrame;
    float mFrameFraction;
    std::vector<float> mTurretAngles;
    std::vector<float> mOrbitalAngles;
    std::vector<float> mWheelAngles;
};

struct Track {
    U32 mTick;                                      // of mNow
    bool mHasBefore;
    Pose mBefore;
    Pose mNow;
};

static std::unordered_map<U32, Track> sTracks;      // by the units' IDs

static void Copy(const RenderUnit &unit, Pose &pose)
{
    pose.mPlace = unit.mTransform;
    pose.mGraphic = unit.mGraphic;
    pose.mAnimation = unit.mAnimation;
    pose.mFrame = unit.mFrame;
    pose.mNextFrame = unit.mNextFrame;
    pose.mFrameFraction = unit.mFrameFraction;
    pose.mTurretAngles = unit.mTurretAngles;
    pose.mOrbitalAngles = unit.mOrbitalAngles;
    pose.mWheelAngles = unit.mWheelAngles;
}

static void MixAngles(const std::vector<float> &from, std::vector<float> &to, float share)
{
    if (from.size() != to.size())
        return;
    for (size_t i = 0; i < to.size(); i++)
        to[i] = from[i] + remainderf(to[i] - from[i], 2.0f * kHalfTurn) * share;
}

static void MixFrames(const Pose &from, RenderUnit &to, float share)
{
    if (from.mGraphic != to.mGraphic || from.mAnimation != to.mAnimation)
        return;
    if (from.mFrame == to.mFrame && from.mNextFrame == to.mNextFrame && from.mFrameFraction <= to.mFrameFraction) {
        to.mFrameFraction = from.mFrameFraction + (to.mFrameFraction - from.mFrameFraction) * share;
    } else if (from.mNextFrame == to.mFrame) {
        float rest = 1.0f - from.mFrameFraction;
        float way = (rest + to.mFrameFraction) * share;
        if (way < rest) {
            to.mFrame = from.mFrame;
            to.mNextFrame = from.mNextFrame;
            to.mFrameFraction = from.mFrameFraction + way;
        } else
            to.mFrameFraction = way - rest;
    }
}

// Those that haven't been seen for some time
static void ForgetOthers(U32 tick)
{
    static U32 sLast;
    if (tick - sLast < 500)
        return;
    sLast = tick;
    for (auto i = sTracks.begin(); i != sTracks.end();)
        i = tick - i->second.mTick > 100 ? sTracks.erase(i) : std::next(i);
}

void SmoothUnit(RenderUnit &unit)
{
    U32 tick = sTick;
    float share = MillisecondsSince(sTickStart) / sInterval;

    ForgetOthers(tick);
    auto found = sTracks.try_emplace(unit.mID);
    Track &track = found.first->second;
    if (found.second)
        track.mHasBefore = false;
    else if (track.mTick != tick) {
        // pictures may be fewer than ticks, but a unit that was out of sight begins anew
        track.mHasBefore = tick - track.mTick <= 5;
        std::swap(track.mBefore, track.mNow);
    }
    track.mTick = tick;
    Copy(unit, track.mNow);
    if (!track.mHasBefore || share >= 1.0f || IsLeap(track.mBefore.mPlace, unit.mTransform))
        return;
    Mix(track.mBefore.mPlace, unit.mTransform, share);
    MixAngles(track.mBefore.mTurretAngles, unit.mTurretAngles, share);
    MixAngles(track.mBefore.mOrbitalAngles, unit.mOrbitalAngles, share);
    MixAngles(track.mBefore.mWheelAngles, unit.mWheelAngles, share);
    MixFrames(track.mBefore, unit, share);
}
