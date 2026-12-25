#include "EEFLine.h"

static const float kSpacing = 1.0f;
static const float kStagger = 0.0f;

EEFShortLine::EEFShortLine()
    : EEFLine(kFormationShortLine, kSpacing, kStagger, 5, 5)
{
}

EEFShortLine::~EEFShortLine()
{
}
