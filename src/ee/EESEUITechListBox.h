// EESEUITechListBox: one of the scenario editor's two lists of technologies, of
// those a player has and those not (from RTTI).
#ifndef EE_EESEUITECHLISTBOX_H
#define EE_EESEUITECHLISTBOX_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UILBString.h"

#include <vector>

enum {      // the two controls (our names)
    kTechnologiesAvailable = 0x154,
    kTechnologiesUnavailable = 0x155
};

class EESEUITechListBox : public UILBString {
public:
    EESEUITechListBox(U32 id, UNCHANGED std::vector<UWideString> &lines, GEFont *font, bool autoSelect, const GE2DPoint &location,
                      U32 width, U32 height, UIForm *form, U32 index, U32 borderThickness);
    virtual ~EESEUITechListBox() {}

    virtual S32 CopyData();
    virtual S32 DrawPolygons();

    void FUN_005874d3(S32 id);                      // adds one, without a line
    void FUN_00587645();                            // empties it
    void FUN_00587781(U32 first, U32 last);         // moves those to the other list
    void FUN_00587a5f();                            // sorts them and makes their lines
    void Reserve(U32 count) { mTechnologies.reserve(count); }           // (our name)

private:
    std::vector<S32> mTechnologies;             // 13c of each line (our name)
    std::vector<S32> mUnknown14c;               // 14c the lines in view that have to do with the chosen one, from the first in view
};

ASSERT_SIZE(EESEUITechListBox, 0x15c);

#endif
