// EEUIBSavedGroup: the button of a group that was saved with a number (from RTTI): the picture of its first unit.
#ifndef EE_EEUIBSAVEDGROUP_H
#define EE_EEUIBSAVEDGROUP_H

#include "../common/StaticAssert.h"
#include "../lle/SESoundManager.h"
#include "../lle/UIButton.h"
#include "EmpireEarth.h"

class EEComplexUnit;
class GEBitmap;
class GETexture;
class UIControlsTable;

class EEUIBSavedGroup : public UIButton {
public:
    EEUIBSavedGroup(const UIControlsTable &data, const GERectangle &rectangle, UIForm *form);
    virtual ~EEUIBSavedGroup();

    virtual S32 CopyData();
    virtual S32 DrawPolygons();
#ifdef PORT
    virtual void StretchPictures(float x, float y);
#endif
    virtual S32 MouseLButtonDoublePressed();        // selects it, and goes there

protected:
    virtual S32 MouseLButtonUp();                   // selects it, saves the selection, or adds that to it (shift)
    virtual S32 MouseRButtonDown() { return UIButton::MouseLButtonDown(); }
    virtual S32 MouseRButtonUp();                   // forgets it

public:
    void FUN_0063f9c6();                            // the group has changed
    void FUN_0063fa2b(EEComplexUnit *unit);         // shows a unit's picture, or NULL

    // the names are ours
    void PlaySound(U32 sound) const { gSoundManager->Play(sound, 1.0f, 0.0f, 1.0f, false, NULL); }

    GEBitmap *mPicture;                             // 104
    GETexture *mTexture;                            // 108 of the picture, with a reference
    float mLeft;                                    // 10c where that is in the texture
    float mTop;                                     // 110
    bool mHasGroup;                                 // 114
    bool mCopiedHasGroup;                           // 115
};

ASSERT_SIZE(EEUIBSavedGroup, 0x118);

#endif
