// EEUIFSEMainGroup: a page of the scenario editor (from RTTI).
#ifndef EE_EEUIFSEMAINGROUP_H
#define EE_EEUIFSEMAINGROUP_H

#include "../common/Types.h"

class GE2DPoint;
class GERectangle;

// The names of the virtual functions are those of one that does something
class EEUIFSEMainGroup {
public:
    virtual ~EEUIFSEMainGroup() {}
    virtual void FUN_0058b9f4() {}                              // before each frame
    virtual void FUN_0058bd25() {}                              // the page is left
    virtual void FUN_0058be5d(const GERectangle &) {}           // draws its background
    virtual void FUN_0056cc5a() {}                              // the world's place on the screen begins to change,
    virtual void FUN_005662ca() {}                              // it shows what is there now
    virtual void FUN_0058bf37() {}                              // the page is opened
    virtual void FUN_0056643d() {}                              // what was written goes into the scenario
    virtual void FUN_0056d0d7() {}                              // and has changed
    virtual void FUN_0058c4f1(const GE2DPoint &mouse) = 0;      // the mouse, when no control has it
    virtual void FUN_0058c780() {}                              // the keys, likewise
};

#endif
