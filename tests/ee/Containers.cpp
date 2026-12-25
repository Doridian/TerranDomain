// The containers of ee's sources whose members src/dinkum only declares, where
// nothing says where the original's are (make difftest names them).
#include "../difftest/Dinkum.inl"

#include "../../src/common/Types.h"

template class std::set<U32>;
template class std::tree<U32, U32, std::less<U32>, std::allocator<U32> >;
