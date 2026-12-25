// The plug-in's compiler inlines some of the vectors' members a call deeper
// than ours does (docs/DECOMPILING.md). These say the same with a call less,
// where it did.
#ifndef DX7_DX7INLINING_H
#define DX7_DX7INLINING_H

#define AT(items, index) (*((items).begin() + (index)))
#define LAST(items) (*((items).end() - 1))

#endif
