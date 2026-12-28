// The members of the library's vectors that are functions of their own in the
// original, once for each type (docs/DECOMPILING.md, "The STL"): those of plain
// types. The other files' copies of them differ, because of the inliner's budget.
//
// VC6 ignores `template void Vector::reserve(size_t);`, so pointers to the
// members ask for them. Nothing uses the pointers.
#ifndef PORT
#define DINKUM_BODIES
#undef DINKUM_INLINE_DEEPER
#define DINKUM_MADE_IN_PLACE

#include "../lle/GERasterizer.h"
#include "../lle/GEScreen.h"

#include <vector>

class DX7Screen;
class GESurface;

typedef std::vector<DX7Screen *> Screens;               // those of all pointers are folded with it
typedef std::vector<GESurface *> Surfaces;
typedef std::vector<GEVideoMode> VideoModes;

struct TransformStackInstances : GERasterizer {         // its type is protected
    typedef std::vector<TransformStack> Stack;
    typedef void (Stack::*Insert)(Stack::iterator, size_t, const TransformStack &);
    typedef void (Stack::*PushBack)(const TransformStack &);
    typedef void (Stack::*PopBack)();
    static Insert sInsert;
    static PushBack sPushBack;
    static PopBack sPopBack;
};
TransformStackInstances::Insert TransformStackInstances::sInsert = &TransformStackInstances::Stack::insert;
TransformStackInstances::PushBack TransformStackInstances::sPushBack = &TransformStackInstances::Stack::push_back;
TransformStackInstances::PopBack TransformStackInstances::sPopBack = &TransformStackInstances::Stack::pop_back;

void (Screens::*gInsertScreen)(Screens::iterator, size_t, DX7Screen *const &) = &Screens::insert;
void (VideoModes::*gInsertVideoMode)(VideoModes::iterator, size_t, const GEVideoMode &) = &VideoModes::insert;

void (Screens::*gPushScreen)(DX7Screen *const &) = &Screens::push_back;
void (VideoModes::*gPushVideoMode)(const GEVideoMode &) = &VideoModes::push_back;
void (Surfaces::*gPushSurface)(GESurface *const &) = &Surfaces::push_back;
Screens::iterator (Screens::*gEraseScreen)(Screens::iterator) = &Screens::erase;
Surfaces::iterator (Surfaces::*gEraseSurface)(Surfaces::iterator) = &Surfaces::erase;

#endif
