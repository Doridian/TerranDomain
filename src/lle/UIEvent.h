// UIEvent: what a control, a form or a hot key does when something happens to
// it (lle's exports). ee has a class for each.
#ifndef LLE_UIEVENT_H
#define LLE_UIEVENT_H

#include "UReferenceCounter.h"

class FSFileSpec;
class UIEntity;
class UIForm;
class UIManager;

// An event of the database, waiting for the control or the form to be made.
// The fields' names are ours.
struct UIEventData {
    U32 mEventID;               // for the callbacks of UIManager, which make the UIEvent
    U32 mTrigger;               // what fires it
};

class LLE_API UIEvent : public UReferenceCounter {
public:
    UIEvent() { mInitializeCount = 0; }
    virtual ~UIEvent() {}

    // the entity is a control, a hot key or 0
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity) = 0;

protected:
    virtual S32 InitializeEvent() { return 0; }
    virtual S32 UninitializeEvent() { return 0; }

public:
    // from tables of the UI's database, for UIControlsTable and UIForm
    static S32 CreateControlEvents(FSFileSpec &file);
    static S32 CreateFormEvents(FSFileSpec &file, UIManager *manager);

    bool GetIsInitialized() const { return mInitializeCount != 0; }
    // by all who set it: only the first and the last do something
    S32 Initialize();
    S32 Uninitialize();

private:
    U32 mInitializeCount;
};

ASSERT_SIZE(UIEvent, 0xc);

#endif
