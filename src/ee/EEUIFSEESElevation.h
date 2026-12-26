// EEUIFSEESElevation: the slider of the elevation to paint, which shows its value beside it (from RTTI).
#ifndef EE_EEUIFSEESELEVATION_H
#define EE_EEUIFSEESELEVATION_H

#include "../common/StaticAssert.h"
#include "../lle/UISlider.h"

class EEUIFSEESElevation : public UISlider {
public:
    EEUIFSEESElevation(U32 id, const GE2DPoint &location, U32 height, UIForm *form, U32 index);
    virtual ~EEUIFSEESElevation();

protected:
    virtual void ChangeRange(U32 value);
};

ASSERT_SIZE(EEUIFSEESElevation, 0xf8);

#endif
