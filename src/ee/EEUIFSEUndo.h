// EEUIFSEUndo: the button that undoes the last action (from RTTI).
#ifndef EE_EEUIFSEUNDO_H
#define EE_EEUIFSEUNDO_H

#include "../common/StaticAssert.h"
#include "../lle/UIButton.h"
#include "EEAUndo.h"

class GE2DPoint;

class EEUIFSEUndo : public UIButton {
public:
    EEUIFSEUndo(U32 id, GEBitmap *normal, GEBitmap *focused, GEBitmap *pressed, const GE2DPoint &location,
                U32 width, U32 height, UIForm *form, U32 index);
    virtual ~EEUIFSEUndo() { mAction->Dereference(); }

protected:
    virtual void ButtonUp();

private:
    EEAUndo *mAction;                           // 104 (our name)
};

ASSERT_SIZE(EEUIFSEUndo, 0x108);

#endif
