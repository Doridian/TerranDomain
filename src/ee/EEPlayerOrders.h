// What players' orders call outside of any class. The files they're from aren't
// known, and they aren't decompiled yet: this is only what others need of them.
#ifndef EE_EEPLAYERORDERS_H
#define EE_EEPLAYERORDERS_H

#include "../common/Types.h"

#include <vector>

class Class_00409914;
class UWideString;

void FUN_006022e3(const Class_00409914 &tile, U32 player, S32 technology, S32 direction);  // a gate into a wall
void FUN_00668783(unsigned char player, const UWideString &name,
                  const std::vector<unsigned short> &upgrades);     // buys a civilization's upgrades

#endif
