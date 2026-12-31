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
    bool mSeesFar;                  // the ground goes on to the horizon, and the camera can go twice as far away
    bool mIsSharp;                  // textures that are seen at a flat angle, such as the ground's, aren't blurred

    // the picture's size while it fills the window, else 0
    U32 mWidth;
    U32 mHeight;

    bool mHasZBuffer;               // as the game last asked for it

    // the window's size in pixels; NULL without a window
    void (*mGetWindowSize)(U32 &width, U32 &height);
    // has the renderer offer this size, in place of the last one given
    void (*mAddMode)(U32 width, U32 height);
};

extern Look gLook;

// The size that the picture is to have where the original has `width` by `height`: the window's, but never narrower than
// 4:3, as nothing is laid out for that. Changes nothing if the picture doesn't fill the window
void LookChooseSize(U32 &width, U32 &height);

// How much wider than 4:3 the picture is, in pixels: 0 for the original's look
U32 LookGetExcess(U32 width, U32 height);

// The width that a picture of this size would have at 4:3, by which everything is scaled that isn't to be stretched
inline U32 LookGetPlainWidth(U32 width, U32 height) { return width - LookGetExcess(width, height); }

// The field of view for `original`, which is right at 4:3: as much from top to bottom, and more to the sides
float LookGetFieldOfView(float original);

// How far one sees, where the original has `original`; and how far the camera's zoom goes, which ends at 1 in the original
const float kLookDistance = 110.0f;
inline float LookGetDistance(float original) { return gLook.mSeesFar && original < kLookDistance ? kLookDistance : original; }
inline float LookGetMostZoom() { return gLook.mSeesFar ? 2.0f : 1.0f; }

// "original", or names of the above with + and - before them ("fill", "smooth", "edges", "sharp", "far"); false if there is no such name
bool SetLook(const char *which);
#endif

#endif
