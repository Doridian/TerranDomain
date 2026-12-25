#include "EEFLine.h"

static const float kSpacing = 1.5f;
static const float kStagger = 0.75f;

EEFStaggeredLine::EEFStaggeredLine()
    : EEFLine(kFormationStaggeredLine, kSpacing, kStagger, 5, 5)
{
}

EEFStaggeredLine::~EEFStaggeredLine()
{
}
