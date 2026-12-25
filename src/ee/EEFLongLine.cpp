#include "EEFLine.h"

static const float kSpacing = 1.0f;
static const float kStagger = 0.0f;

EEFLongLine::EEFLongLine()
    : EEFLine(kFormationLongLine, kSpacing, kStagger, 10, 5)
{
}

EEFLongLine::~EEFLongLine()
{
}
