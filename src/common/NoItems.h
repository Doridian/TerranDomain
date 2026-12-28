// An empty container for SPEND4() in functions that have none of their own: VC6 stops putting calls
// inline after so many of them, and calls whose results nobody uses count, too. The compiler drops
// the calls, so for VC6 the container needn't exist.
#ifndef COMMON_NOITEMS_H
#define COMMON_NOITEMS_H

#include "Types.h"

#include <vector>

#ifdef PORT
static const std::vector<S32> kNoItems;
#else
const std::vector<S32> *const kNoItemsAt = 0;
#define kNoItems (*kNoItemsAt)
#endif

#endif
