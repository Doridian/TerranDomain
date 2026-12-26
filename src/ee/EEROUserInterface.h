// EEROUserInterface: draws the interface over the world (docs/GRAPHICS.md).
#ifndef EE_EEROUSERINTERFACE_H
#define EE_EEROUSERINTERFACE_H

#include "EERenderObject.h"

class UIManager;

class EEROUserInterface : public EERenderObject {
public:
    EEROUserInterface(UIManager *manager);
    virtual void FUN_00506fb9();
    virtual void FUN_005067d4();
    virtual void FUN_00508390();
    virtual void FUN_0050dc3a();
    virtual ~EEROUserInterface();

    UIManager *mManager;                            // 4

    static bool DAT_00912ff0;                       // something is selected: the panel for it is shown
    static GEViewport DAT_00912d68;                 // all of the screen
};

ASSERT_SIZE(EEROUserInterface, 8);

#endif
