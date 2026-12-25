#include "EEFLine.h"

static const float kSpacing = 2.0f;
static const float kStagger = 0.0f;

EEFLooseLine::EEFLooseLine()
    : EEFLine(kFormationLooseLine, kSpacing, kStagger, 5, 5)
{
}

EEFLooseLine::~EEFLooseLine()
{
}
