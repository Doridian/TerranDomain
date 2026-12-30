// std::sort, stable_sort and random_shuffle as Dinkumware's library for VC6 has them, for src/ built natively: which of
// two equal elements comes first is each library's own affair, and the game goes by it (docs/PORT.md). The rest of
// the library, and the containers, are the compiler's.
// src/dinkum/algorithm in namespace std, with other names for what the compiler's library has, too.
#ifndef TD_ALGORITHMS_H
#define TD_ALGORITHMS_H

#include <iterator>

// in place of its memory.inl
#define DINKUM_MEMORY
namespace std {

template <class It>
inline typename iterator_traits<It>::value_type *ValueType(It) { return 0; }

template <class It>
inline typename iterator_traits<It>::iterator_category IteratorCategory(It) { return typename iterator_traits<It>::iterator_category(); }

template <class It, class Size>
inline void Distance(It first, It last, Size &count) { count += distance(first, last); }

template <class T>
inline void Destroy(T *at) { at->~T(); }

}

#define adjacent_find td_adjacent_find
#define binary_search td_binary_search
#define find td_find
#define find_if td_find_if
#define for_each td_for_each
#define iter_swap td_iter_swap
#define lower_bound td_lower_bound
#define make_heap td_make_heap
#define max_element td_max_element
#define merge td_merge
#define pop_heap td_pop_heap
#define random_shuffle td_random_shuffle
#define remove_copy_if td_remove_copy_if
#define remove_if td_remove_if
#define reverse td_reverse
#define rotate td_rotate
#define sort td_sort
#define sort_heap td_sort_heap
#define stable_sort td_stable_sort
#define swap td_swap
#define unique td_unique
#define unique_copy td_unique_copy
#define upper_bound td_upper_bound
#include "../../src/dinkum/algorithm"
#undef adjacent_find
#undef binary_search
#undef find
#undef find_if
#undef for_each
#undef iter_swap
#undef lower_bound
#undef make_heap
#undef max_element
#undef merge
#undef pop_heap
#undef remove_copy_if
#undef remove_if
#undef reverse
#undef rotate
#undef sort_heap
#undef swap
#undef unique
#undef unique_copy
#undef upper_bound
// random_shuffle, sort and stable_sort stay

#endif
