// EESETSArea: the tab of the areas on the scenario editor's page of the triggers (from RTTI): a
// rectangle that the mouse draws on the map, or a point.
#ifndef EE_EESETSAREA_H
#define EE_EESETSAREA_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/GE2DPoint.h"
#include "../lle/GERectangle.h"
#include "EESETSBaseObject.h"

class EESEAPaintArea;
class GEFont;
class UIButton;
class UIComboBox;
class UIForm;
class UITextLabel;

// the first areas of a scenario are always there, and aren't in the list (our name)
const U32 kFixedAreaCount = 2;

class EESETSArea : public EESETSBaseObject {
public:
    EESETSArea(GEFont *font, UIForm *form, U32 &index);
    virtual ~EESETSArea();
    virtual void FUN_0056d787();
    virtual void FUN_0056d792();
    virtual void FUN_0056d87c();
    virtual void FUN_0056d8a0();
    virtual void FUN_0056d8c4();
    virtual void FUN_0056d8d5();
    virtual void FUN_0056da2f(std::vector<UWideString> &names);
    virtual void FUN_0056d8e7();
    virtual void FUN_0056d919();
    virtual void FUN_0056da41();
    virtual void FUN_0056da64();
    virtual void FUN_0056d88e();
    virtual void FUN_0056dbe0();
    virtual void FUN_0056dc8d();
    virtual void FUN_0056dccf(const GE2DPoint &mouse);

    bool FUN_0056d9f3(GE2DPoint &middle);       // false if it has no place yet
    void FUN_0056dbeb(bool isRectangle);        // a rectangle or a point is shown

private:
    // these are our names
    GERectangle mRectangle;                     // c  in tiles
    GE2DPoint mPoint;                           // 1c
    UIComboBox *mKind;                          // 24 EESMArea's mUnknown5c
    UIButton *mCenter;                          // 28
    UITextLabel *mLabel;                        // 2c instead of it, while it has no place
    EESEAPaintArea *mPaint;                     // 30 while the mouse draws it
    bool mIsRectangle;                          // 34 that is to be drawn, or a point
    bool mHasRectangle;                         // 35
    bool mHasPoint;                             // 36
};

ASSERT_SIZE(EESETSArea, 0x38);

#endif
