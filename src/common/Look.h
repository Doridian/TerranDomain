// How the port's picture differs from the original's. Only in the port: `#ifdef PORT`. With all of it off, as every program
// but terrandomain has it, the picture is the original's. Nothing here changes the simulation.
#ifndef EE_COMMON_LOOK_H
#define EE_COMMON_LOOK_H

#ifdef PORT
#include "Types.h"

struct Look {
    bool mFillsWindow;              // the picture has the window's own pixels, menus included, and shows more to the sides
    bool mIsSmooth;                 // units move between two ticks
    bool mHasSmoothEdges;           // multisampling
    bool mHasShadows;               // cast by the light, on the ground and on each other, in place of painted ones
    bool mHasFineLight;             // for each pixel instead of each of a model's points
    bool mHasWaves;                 // on the water, which reflects the sky and the light
    bool mSeesFar;                  // the ground goes on to the horizon, and the camera can go twice as far away
    bool mIsSharp;                  // textures that are seen at a flat angle, such as the ground's, aren't blurred

    bool mHasComforts;              // port/Comforts.h
    U32 mBars;                      // whose hit points show: its kBarsOf..., from the settings

    // the picture's size while it fills the window, else 0
    U32 mWidth;
    U32 mHeight;

    bool mHasZBuffer;               // as the game last asked for it

    // the window's size in pixels; NULL without a window
    void (*mGetWindowSize)(U32 &width, U32 &height);
    // has the renderer offer this size, in place of the last one given
    void (*mAddMode)(U32 width, U32 height);

    // Shadows, from the renderer; NULL without one. What is drawn between the first two casts shadows, by a light that goes
    // in this direction; false if there are none now
    bool (*mBeginShadows)(const float *direction, float distance);
    void (*mEndShadows)();
    // Whether what is drawn from now on has shadows on it, and the share of its colour that is left in them, for what
    // has its light already
    void (*mUseShadows)(bool isOn, float rest);

    // what the water is under; NULL without a renderer
    void (*mSetSky)(const float *lightDirection, const float *lightColor, const float *horizon, const float *top);
};

extern Look gLook;

// The size that the picture is to have where the original has `width` by `height`: the window's, but never narrower than
// 4:3, as nothing is laid out for that. Changes nothing if the picture doesn't fill the window
void LookChooseSize(U32 &width, U32 &height);

// How much wider than 4:3 the picture is, in pixels: 0 for the original's look
U32 LookGetExcess(U32 width, U32 height);

// The width that a picture of this size would have at 4:3, by which everything is scaled that isn't to be stretched
inline U32 LookGetPlainWidth(U32 width, U32 height) { return width - LookGetExcess(width, height); }

// The size for a font of a fixed size, which the original laid out for a picture 768 pixels high. Letters never get smaller
// than four fifths of it, as nobody could read them
U32 LookGetTextSize(U32 original);

// The field of view for `original`, which is right at 4:3: as much from top to bottom, and more to the sides
float LookGetFieldOfView(float original);

// How far one sees, where the original has `original`; and how far the camera's zoom goes, which ends at 1 in the original
const float kLookDistance = 110.0f;
inline float LookGetDistance(float original) { return gLook.mSeesFar && original < kLookDistance ? kLookDistance : original; }
inline float LookGetMostZoom() { return gLook.mSeesFar ? 2.0f : 1.0f; }

// "original", or names of the above with + and - before them ("fill", "smooth", "edges", "sharp", "far", "shadows", "waves", "light", "comforts"); false if there is no such name
bool SetLook(const char *which);
#endif

#endif
