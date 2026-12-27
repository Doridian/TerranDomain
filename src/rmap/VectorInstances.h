// How the files *VectorInstances.cpp ask for the vector's members for a type.
//
// VC6 ignores `template void Vector::reserve(size_t);`, so pointers to the
// members ask for them. Nothing uses the pointers.
#ifndef RMAP_VECTORINSTANCES_H
#define RMAP_VECTORINSTANCES_H

#include "Areas.h"
#include "Clumps.h"
#include "FlatClumps.h"
#include "LandClumps.h"
#include "Positions.h"
#include "Shallows.h"
#include "../common/RandomMap.h"
#include "../lle/UString.h"

#include <vector>

#define INSTANCES(Name, T) \
typedef std::vector<T > Name; \
typedef Name::iterator (Name::*Name##Erase)(Name::iterator, Name::iterator); \
void (Name::*gInsert##Name)(Name::iterator, size_t, T const &) = &Name::insert; \
void (Name::*gPush##Name)(T const &) = &Name::push_back; \
void (Name::*gPop##Name)() = &Name::pop_back; \
void (Name::*gClear##Name)() = &Name::clear; \
void (Name::*gResize##Name)(size_t) = &Name::resize; \
Name##Erase gErase##Name = &Name::erase;

#endif
