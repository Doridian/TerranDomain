// The members of the library's deques that are functions of their own in the original, once for each
// type (docs/DECOMPILING.md, "The STL").
#ifndef PORT
#define LLE_EXPORTS_NOTHING
#define DINKUM_BODIES
#define DINKUM_ASSIGN

#include "../common/Types.h"
#include "UIForm.h"
#include "UIManager.h"

#include <deque>

class NEMessage;

typedef std::deque<U32> Deque1;
typedef std::deque<NEMessage *> Deque2;
typedef std::deque<UIForm::DirtyRectangle> Deque3;
typedef std::deque<UIManager::TriggeredEvent> Deque4;

// Only a class of theirs asks for a copy constructor
template <class T>
struct Copied {
    static void Make(void *at, const T &from) { new (at) T(from); }
};

#define ASSIGN(N) Deque##N &(Deque##N::*gAssign##N)(const Deque##N &) = &Deque##N::operator=;
#define COPY(N) void (*gCopy##N)(void *, const Deque##N &) = &Copied<Deque##N>::Make;
ASSIGN(1)
COPY(1)
ASSIGN(2)
COPY(2)
ASSIGN(3)
COPY(3)
ASSIGN(4)
COPY(4)

#endif
