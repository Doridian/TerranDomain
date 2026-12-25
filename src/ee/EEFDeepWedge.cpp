#include "EEFWedge.h"

static const float kSpacing = 1.0f;
static const float kAngle = 0.7853982f;

EEFDeepWedge::EEFDeepWedge()
    : EEFWedge(kFormationDeepWedge, kSpacing, kAngle, 21)
{
}

EEFDeepWedge::~EEFDeepWedge()
{
}
