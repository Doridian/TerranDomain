// EEUIFMGAttribute: a picture of one of the selected unit's attributes; a click improves it (from RTTI). How many
// improvements are queued is on it.
#ifndef EE_EEUIFMGATTRIBUTE_H
#define EE_EEUIFMGATTRIBUTE_H

#include "../common/StaticAssert.h"
#include "../lle/GEText.h"
#include "EEUIBUpgrade.h"

class EEUIFMGAttribute : public EEUIBUpgrade {
public:
    EEUIFMGAttribute(GEFont *font, UIForm *form, const GERectangle &rectangle, U32 index, U32 id, const GEColor &color,
        bool isEditor, U32 borderThickness);
    virtual ~EEUIFMGAttribute();

    virtual S32 CopyData();
    virtual S32 DrawText();
#ifdef PORT
    virtual void StretchPictures(float x, float y);
#endif

protected:
    virtual void TabbedTo() {}
    virtual void TabbedFrom() {}

public:
    virtual S32 UpdateKeyboard() { return 0; }

    GERectangle FUN_00651218() const;           // where the picture is: 16 by 16 when the screen is wide

private:
    GEText *mCountText;                         // 130
    bool mHasCount;                             // 134
};

ASSERT_SIZE(EEUIFMGAttribute, 0x138);

#endif
