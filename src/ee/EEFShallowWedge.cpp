#include "EEFWedge.h"

static const float kSpacing = 1.0f;
static const float kAngle = 1.3962635f;

EEFShallowWedge::EEFShallowWedge()
    : EEFWedge(kFormationShallowWedge, kSpacing, kAngle, 21)
{
}

EEFShallowWedge::~EEFShallowWedge()
{
}
