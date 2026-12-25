// The containers of ee's sources whose members src/dinkum only declares, where
// nothing says where the original's are (make difftest names them).
#include "../difftest/Dinkum.inl"

#include "../../src/common/Types.h"

template class std::set<U32>;
template class std::tree<U32, U32, std::less<U32>, std::allocator<U32> >;

typedef std::pair<const unsigned char, unsigned char> SlotPair;
typedef std::tree<unsigned char, SlotPair, std::less<unsigned char>, std::allocator<SlotPair> > SlotTree;
template class std::tree<unsigned char, SlotPair, std::less<unsigned char>, std::allocator<SlotPair> >;
// VC6 doesn't instantiate a nested class's member that's defined outside
void SlotTree::iterator::Next() { mNode = std::TreeNext(mNode); }
