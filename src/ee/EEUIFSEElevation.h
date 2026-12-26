// EEUIFSEElevation: the page of the scenario editor for the ground's elevation (from RTTI).
#ifndef EE_EEUIFSEELEVATION_H
#define EE_EEUIFSEELEVATION_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "EEUIFSEMainGroup.h"

class Class_005900bb;
class EEAScroll;
class EEUIFSEESElevation;
class EEUIFSEPaintElevation;
class GEFont;
class UIForm;
class UIRadioButton;
class UISlider;
class UITextLabel;

// The page's controls (these are our names)
enum {
    kElevationLevels = 0x96,                    // the tool that paints an elevation
    kElevationMountains = 0x97,                 // the one that paints one of the mountains', four steps each
    kElevationTitle = 0x98,
    kElevationTitle2 = 0x99,
    kElevationLevelSlider = 0x9d,
    kElevationValue = 0x9f,
    kElevationSmooth = 0xa0,                    // the third tool, which has no elevation
    kElevationWorld = 0xa1,
    kElevationMountainSlider = 0xa2
};

const S32 kElevationLowest = 0x18;              // below 0, in steps (these are our names)
const S32 kElevationHighest = 0x28;

class EEUIFSEElevation : public EEUIFSEMainGroup {
public:
    EEUIFSEElevation(EEAScroll *scroll, Class_005900bb *brush, U32 &index, UIForm *form, GEFont *font);
    virtual ~EEUIFSEElevation();

    virtual void FUN_0058b9f4();
    virtual void FUN_0058c4f1(const GE2DPoint &mouse);

private:
    UIRadioButton *mLevels;                     // 4  (these are our names)
    UIRadioButton *mMountains;                  // 8
    UIRadioButton *mSmooth;                     // c
    EEUIFSEESElevation *mLevelSlider;           // 10
    unsigned char mUnknown14[4];
    UISlider *mMountainSlider;                  // 18
    EEUIFSEPaintElevation *mWorld;              // 1c
    UITextLabel *mValue;                        // 20
    UITextLabel *mTitle;                        // 24
    UITextLabel *mTitle2;                       // 28
    unsigned char mUnknown2c[8];
};

ASSERT_SIZE(EEUIFSEElevation, 0x34);

#endif
