// More pictures than ticks (src/common/Look.h, mIsSmooth): what is drawn is between the last two ticks, by the time since
// the last one, so it's one tick late. Only copies that the drawing makes are mixed; the simulation knows nothing of it.
#ifndef TD_SMOOTH_H
#define TD_SMOOTH_H

#include "../src/common/Types.h"

class GETransformation;
struct RenderUnit;

// A tick begins, and the next is due so many milliseconds later
void SmoothTick(U32 interval);

// The camera has been moved; `isAtOnce` if it's to be there without a way
void SmoothSetCamera(const GETransformation &camera, bool isAtOnce);

// For the thread that draws: begins a frame, and says whether its camera is another than the last one's
bool SmoothBeginFrame();
const GETransformation &SmoothGetCamera();

// Sets a unit's entry back by what is left of the way to the last tick
void SmoothUnit(RenderUnit &unit);

#endif
