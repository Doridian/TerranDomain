// vector's constructor and destructor, which the interpreter of the script (FUN_1000dfb6) calls and all others
// have inline. They have no address to ask for them by, so an object of each type does.
#ifndef PORT
#include "../common/Types.h"
#include "../lle/UString.h"

#include <vector>

#pragma inline_depth(0)

static std::vector<S32> gLongs;
static std::vector<UString> gStrings;

#pragma inline_depth()          // for their members, which the compiler makes at the end

#endif
