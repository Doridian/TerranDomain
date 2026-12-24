// The tests see private members as public, and so do the inline functions
// compiled with them, whose static variables then have other mangled names.
// Nothing uses these: ours come first for the linker.
#include "../difftest/Difftest.h"

#define private public
#include "../../src/lle/UString.h"
#include "../../src/lle/UWideString.h"

U32 UString::sDefaultAllocationLength;
U32 UWideString::sDefaultAllocationLength;
