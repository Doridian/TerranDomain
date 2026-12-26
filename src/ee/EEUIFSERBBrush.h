// EEUIFSERBBrush: the button of a size of the scenario editor's brush (from RTTI).
#ifndef EE_EEUIFSERBBRUSH_H
#define EE_EEUIFSERBBRUSH_H

#include "../common/StaticAssert.h"
#include "../lle/UIRadioButton.h"

class Class_005900bb;

class EEUIFSERBBrush : public UIRadioButton {
public:
    EEUIFSERBBrush(Class_005900bb *brush, U32 size, U32 id, const UWideString &text, GEFont *font,
                   const GE2DPoint &location, UIForm *form, U32 index, bool isChecked);
    virtual ~EEUIFSERBBrush() {}

    virtual void Check();

    Class_005900bb *mBrush;                     // 114 (these are our names)
    U32 mSize;                                  // 118 the tiles around the one in the middle
};

ASSERT_SIZE(EEUIFSERBBrush, 0x11c);

#endif
