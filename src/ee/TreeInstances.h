// How the files *TreeInstances.cpp ask for members of the library's maps and
// sets (docs/DECOMPILING.md, "The STL"). Each reads its list, a .inl, twice, and
// this file before each: what the list's lines are first declares the members of
// TreeInstances, then defines them.
//
// VC6 ignores `template void Tree::clear();`, so pointers to the members ask
// for them. Nothing uses the pointers.
#ifndef TREE_VOID

#define TREE_VOID(N, Member) static void (Tree##N::*Member##N)();
#define TREE_BOUND(N, Member) static Tree##N::Node *(Tree##N::*Member##N)(const Key##N &) const;
#define TREE_FIND(N) static Tree##N::iterator (Tree##N::*find##N)(const Key##N &) const;
#define TREE_INSERT(N, Member) static std::pair<Tree##N::iterator, bool> (Tree##N::*Member##N)(const Value##N &);
#define TREE_ERASE(N) static Tree##N::size_type (Tree##N::*erase##N)(const Key##N &);

#else

#undef TREE_VOID
#undef TREE_BOUND
#undef TREE_FIND
#undef TREE_INSERT
#undef TREE_ERASE

#define TREE_VOID(N, Member) void (Tree##N::*TreeInstances::Member##N)() = &Tree##N::Member;
#define TREE_BOUND(N, Member) Tree##N::Node *(Tree##N::*TreeInstances::Member##N)(const Key##N &) const = &Tree##N::Member;
#define TREE_FIND(N) Tree##N::iterator (Tree##N::*TreeInstances::find##N)(const Key##N &) const = &Tree##N::find;
#define TREE_INSERT(N, Member) \
std::pair<Tree##N::iterator, bool> (Tree##N::*TreeInstances::Member##N)(const Value##N &) = &Tree##N::Member;
#define TREE_ERASE(N) Tree##N::size_type (Tree##N::*TreeInstances::erase##N)(const Key##N &) = &Tree##N::erase;

#endif
