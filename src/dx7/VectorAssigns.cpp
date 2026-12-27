// vector's operator=, a function of its own in the original, once for each type
// (docs/DECOMPILING.md, "The STL").
#ifndef PORT
#define DINKUM_ASSIGN
#undef DINKUM_INLINE_DEEPER
#define DINKUM_MADE_IN_PLACE

#include "DX7Screen.h"

#include <vector>

typedef std::vector<DX7Screen *> Screens;               // those of all pointers are folded with it
typedef std::vector<GEVideoMode> VideoModes;

Screens &(Screens::*gAssignScreens)(const Screens &) = &Screens::operator=;
VideoModes &(VideoModes::*gAssignVideoModes)(const VideoModes &) = &VideoModes::operator=;

#endif
