// EEUIFSERedo: the button that does the last undone action again (from RTTI).
#ifndef EE_EEUIFSEREDO_H
#define EE_EEUIFSEREDO_H

#include "../common/StaticAssert.h"
#include "../lle/UIButton.h"

class EEARedo;
class GE2DPoint;

class EEUIFSERedo : public UIButton {
public:
    EEUIFSERedo(U32 id, GEBitmap *normal, GEBitmap *focused, GEBitmap *pressed, const GE2DPoint &location,
                U32 width, U32 height, UIForm *form, U32 index);
    virtual ~EEUIFSERedo();

protected:
    virtual void ButtonUp();

private:
    EEARedo *mAction;                           // 104 (our name)
};

ASSERT_SIZE(EEUIFSERedo, 0x108);

#endif
