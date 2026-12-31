// Shadows (src/common/Look.h, mHasShadows): the game draws its units once as the light sees them, into a picture of
// their depths, before it draws the frame. Whoever is farther from the light than that picture says is in the shadow.
#include "Rasterizer.h"

#include "../../src/common/Look.h"

#include <math.h>

static const float kLowest = -1.0f, kHighest = 12.0f;       // between them is the ground that shadows fall on
static const float kReach = 40.0f;          // so far towards the light, and away from it, things are looked for
static const float kSteepest = 1.0f;        // the most tiles a shadow is long for each that something is high
static const float kSizeStep = 8.0f;        // the picture's size in tiles goes in such steps, so that it rarely changes
static const float kEdge = 0.035f;          // a shadow's edge, in tiles

static float Dot(const float *a, const float *b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }

static void Normalize(float *a)
{
    float length = sqrtf(Dot(a, a));
    for (U32 i = 0; i < 3; i++)
        a[i] /= length;
}

static void Cross(const float *a, const float *b, float *result)
{
    for (U32 i = 0; i < 3; i++)
        result[i] = a[(i + 1) % 3] * b[(i + 2) % 3] - a[(i + 2) % 3] * b[(i + 1) % 3];
}

static RenderMatrix Multiply(const RenderMatrix &a, const RenderMatrix &b)
{
    RenderMatrix result;
    for (U32 column = 0; column < 4; column++) {
        for (U32 row = 0; row < 4; row++) {
            result.mElements[column * 4 + row] = 0.0f;
            for (U32 i = 0; i < 4; i++)
                result.mElements[column * 4 + row] += a.mElements[i * 4 + row] * b.mElements[column * 4 + i];
        }
    }
    return result;
}

// of one that only turns, mirrors and moves
static RenderMatrix Invert(const RenderMatrix &from)
{
    RenderMatrix result = {};
    for (U32 row = 0; row < 3; row++) {
        for (U32 column = 0; column < 3; column++) {
            result.mElements[column * 4 + row] = from.mElements[row * 4 + column];
            result.mElements[12 + row] -= from.mElements[row * 4 + column] * from.mElements[12 + column];
        }
    }
    result.mElements[15] = 1.0f;
    return result;
}

bool RenderRasterizer::BeginShadows(const float *direction, float distance)
{
    if (gRenderDevice == NULL || mScreens.empty() || !(direction[2] < -0.01f))
        return false;
    GEViewport *viewport = mScreens[0];
    gRenderDevice->Enter();
    U32 pixels = gRenderDevice->BeginShadows();
    gRenderDevice->Leave();
    if (pixels == 0)
        return false;

    // The light's three axes. A low one makes shadows no longer than kSteepest says
    float axes[3][3];
    float *way = axes[2];
    float flat = sqrtf(direction[0] * direction[0] + direction[1] * direction[1]);
    float shorter = flat > -direction[2] * kSteepest ? -direction[2] * kSteepest / flat : 1.0f;
    way[0] = direction[0] * shorter;
    way[1] = direction[1] * shorter;
    way[2] = direction[2];
    Normalize(way);
    static const float kNorth[3] = { 0.0f, 1.0f, 0.0f };
    Cross(kNorth, way, axes[0]);
    Normalize(axes[0]);
    Cross(way, axes[0], axes[1]);

    // what is seen of the ground, by the view's four edges
    std::vector<GE3DPoint> corners;
    viewport->GetFrustrumWorldPoints(corners, false);
    float least[3] = { 1e9f, 1e9f, 1e9f }, most[3] = { -1e9f, -1e9f, -1e9f };
    for (U32 i = 0; i + 1 < corners.size(); i += 2) {
        const GE3DPoint &from = corners[i], &to = corners[i + 1];
        float down = from.GetZ() - to.GetZ();
        float first = down > 0.0f && from.GetZ() > kHighest ? (from.GetZ() - kHighest) / down : 0.0f;
        float last = min(1.0f, distance / viewport->GetRearClippingDistance());
        if (down > 0.0f && from.GetZ() > kLowest)
            last = min(last, (from.GetZ() - kLowest) / down);
        for (float at : { min(first, last), last }) {
            float point[3] = { from.GetX() + (to.GetX() - from.GetX()) * at, from.GetY() + (to.GetY() - from.GetY()) * at,
                               from.GetZ() + (to.GetZ() - from.GetZ()) * at };
            for (U32 j = 0; j < 3; j++) {
                float value = Dot(axes[j], point);
                least[j] = min(least[j], value);
                most[j] = max(most[j], value);
            }
        }
    }
    float size = max(most[0] - least[0], most[1] - least[1]);
    size = ceilf(size / kSizeStep + 0.25f) * kSizeStep;
    float pixel = size / pixels;
    RenderMatrix &light = mShadowLight;
    for (U32 i = 0; i < 2; i++) {
        float middle = floorf((least[i] + most[i]) * 0.5f / pixel) * pixel;     // whole pixels, or the edges would crawl
        for (U32 j = 0; j < 3; j++)
            light.mElements[j * 4 + i] = axes[i][j] * 2.0f / size;
        light.mElements[12 + i] = -middle * 2.0f / size;
    }
    float depth = most[2] - least[2] + 2.0f * kReach;
    for (U32 j = 0; j < 3; j++) {
        light.mElements[j * 4 + 2] = way[j] / depth;
        light.mElements[j * 4 + 3] = 0.0f;
    }
    light.mElements[14] = (kReach - least[2]) / depth;
    light.mElements[15] = 1.0f;

    mHasViewportChanged = true;
    Set3DMode(0);
    mState.mToShadow = Multiply(light, Invert(mState.mView));
    mState.mShadowEnd = distance;
    mState.mShadowBlur = kEdge / size;
    mState.mShadow = kShadowCast;
    return true;
}

void RenderRasterizer::EndShadows()
{
    mState.mShadow = kShadowNone;
}

void RenderRasterizer::UseShadows(bool isOn, float rest)
{
    mState.mShadow = isOn ? kShadowReceive : kShadowNone;
    mState.mShadowRest = rest;
}

static RenderRasterizer *sRasterizer;

void RenderRasterizer::OfferShadows()
{
    sRasterizer = this;
    gLook.mBeginShadows = [](const float *direction, float distance) { return sRasterizer->BeginShadows(direction, distance); };
    gLook.mEndShadows = []() { sRasterizer->EndShadows(); };
    gLook.mUseShadows = [](bool isOn, float rest) { sRasterizer->UseShadows(isOn, rest); };
}
