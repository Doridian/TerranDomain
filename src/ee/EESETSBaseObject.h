// EESETSBaseObject: one tab of the scenario editor's page of the triggers (from RTTI): what it
// shows of one trigger, condition, effect, object or area, and what the page's list and buttons
// do with those.
#ifndef EE_EESETSBASEOBJECT_H
#define EE_EESETSBASEOBJECT_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UWideString.h"

#include <vector>

class GE2DPoint;

// Those that do nothing here have the names of the areas', or of the first that does something
class EESETSBaseObject {
public:
    EESETSBaseObject() { mSelection = 0; mHasSelection = false; }
    virtual ~EESETSBaseObject() {}
    virtual void FUN_0056d787() = 0;            // sorts them by their names
    virtual void FUN_0056d792() {}              // before each frame
    virtual void FUN_0056d87c() = 0;            // it changes places with the next
    virtual void FUN_0056d8a0() = 0;            // deletes it
    virtual void FUN_0056d8c4() = 0;            // the tab is left
    virtual void FUN_0056d8d5() = 0;            // makes a copy of it
    virtual void FUN_0056da2f(std::vector<UWideString> &names) = 0;     // adds their names
    virtual void FUN_0056d8e7() = 0;            // the tab is opened
    virtual void FUN_0056d919() = 0;            // writes what the controls have
    virtual void FUN_0056da41() = 0;            // hides the controls
    virtual void FUN_0056da64() = 0;            // they show what is chosen
    virtual void FUN_0056d88e() = 0;            // it changes places with the one before
    virtual void FUN_0056dbe0() = 0;            // makes a new one
    virtual void FUN_0056dc8d() = 0;            // shows the controls
    virtual void FUN_00582d09() {}              // the keys
    virtual void FUN_0056dccf(const GE2DPoint &) {}     // the mouse, when no control has it
    virtual void FUN_0056f1b0() {}              // others have changed

    // (our names)
    U32 GetSelection() const { return mSelection; }
    void SetSelection(U32 selection) { mSelection = selection; }
    bool GetHasSelection() const { return mHasSelection; }
    void SetHasSelection(bool hasSelection) { mHasSelection = hasSelection; }

    U32 mSelection;                             // 4 its line in the list
    bool mHasSelection;                         // 8
};

ASSERT_SIZE(EESETSBaseObject, 0xc);

#endif
