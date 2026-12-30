// Class_005900bb: the sizes of the scenario editor's brush, for the pages of the elevation and the
// terrain (its class's name isn't known).
#ifndef EE_CLASS_005900BB_H
#define EE_CLASS_005900BB_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/GERectangle.h"

class EEUIFSERBBrush;
class GE2DPoint;
class GEFont;
class UIControl;
class UIForm;
class UITextLabel;

class Class_005900bb {
public:
    enum { kSizeCount = 5 };                    // (our name)

    Class_005900bb(U32 &index, const GE2DPoint &location, UIForm *form, GEFont *font);
    ~Class_005900bb();

    // moves it to there, in tiles. Between four of them it covers an even number each way
    void FUN_0059051e(PASSED x, PASSED y, bool isBetween);

    void SetIsShown(bool isShown) { mIsShown = isShown; }      // (our name)

    GERectangle mArea;                          // 0  of the tiles to show (our name)
    EEUIFSERBBrush *mSizes[kSizeCount];         // 10
    UITextLabel *mLabel;                        // 24
    U32 mSize;                                  // 28 the tiles around the one in the middle
    bool mIsShown;                              // 2c on the ground, too
    bool mIsBetween;                            // 2d in the middle of a tile's corner
};

ASSERT_SIZE(Class_005900bb, 0x30);

#endif
