// The Art of Conquest's priest tower is a building, and calls EEUCBasicPriest's functions with itself, which
// isn't one. Here they are compiled a second time, for a class that is a building.
#include "EEUCSpaceship.h"

#define EEUCBasicPriest EEUCBuildingAsPriest
#include "../ee/EEUCBasicPriest.cpp"
