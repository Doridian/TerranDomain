// The controls of the scenario editor's page of the triggers (EESETriggerScreen; the classes from
// RTTI), and what they post.
#ifndef EE_EESETRIGGERCONTROLS_H
#define EE_EESETRIGGERCONTROLS_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UICheckBox.h"
#include "../lle/UIEvent.h"

// their numbers in the form (our names)
enum {
    kTriggersTabFirst = 0x7d0,                  // five of them, as kTriggersTabTriggers and so on
    kTriggersNew = 0x7d5,
    kTriggersDuplicate = 0x7d6,
    kTriggersDelete = 0x7d7,
    kTriggersUp = 0x7d8,
    kTriggersDown = 0x7d9,
    kTriggersList = 0x7da,
    kTriggersName = 0x7db,
    kTriggersNameLabel = 0x7dc,
    kTriggersSort = 0x7dd,
    kTriggersShowIDs = 0x7de,
    kTriggersAreaKind = 0x898,
    kTriggersAreaCenter = 0x89a,
    kTriggersAreaLabel = 0x89b,
    kTriggersDescriptionLabel = 0x962,
    kTriggersDescription = 0x963
};

// The form's groups of controls (our names)
enum {
    kTriggersGroupTriggers = 9,
    kTriggersGroupObjects = 0xa,
    kTriggersGroupAreas = 0xb,
    kTriggersGroupConditions = 0xc,
    kTriggersGroupEffects = 0xd,
    kTriggersGroup = 0xe                        // of all tabs
};

// The page's tabs (our names)
enum {
    kTriggersTabTriggers = 0,
    kTriggersTabConditions = 1,
    kTriggersTabEffects = 2,
    kTriggersTabObjects = 3,
    kTriggersTabAreas = 4,
    kTriggersTabCount = 5
};

// A tab was chosen
class EESEEShowTab : public UIEvent {
public:
    virtual ~EESEEShowTab() {}
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EESEEShowTab, 0xc);

// A line of the list was
class EESEESelectEntry : public UIEvent {
public:
    virtual ~EESEESelectEntry() {}
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EESEESelectEntry, 0xc);

// A new one
class EESEENewEntry : public UIEvent {
public:
    virtual ~EESEENewEntry() {}
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EESEENewEntry, 0xc);

// A copy of the one that is chosen
class EESEEDuplicateEntry : public UIEvent {
public:
    virtual ~EESEEDuplicateEntry() {}
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EESEEDuplicateEntry, 0xc);

// It goes
class EESEEDeleteEntry : public UIEvent {
public:
    virtual ~EESEEDeleteEntry() {}
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EESEEDeleteEntry, 0xc);

// It changes places with the one above
class EESEEIncPriority : public UIEvent {
public:
    virtual ~EESEEIncPriority() {}
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EESEEIncPriority, 0xc);

// Or below
class EESEEDecPriority : public UIEvent {
public:
    virtual ~EESEEDecPriority() {}
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EESEEDecPriority, 0xc);

// The list is sorted by the names
class EESEEAlphaSort : public UIEvent {
public:
    virtual ~EESEEAlphaSort() {}
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EESEEAlphaSort, 0xc);

// The names have their IDs with them, or not
class EESEEShowDebugIDs : public UIEvent {
public:
    virtual ~EESEEShowDebugIDs() {}
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EESEEShowDebugIDs, 0xc);

// The name was written: the list gets it
class EESEESelectName : public UIEvent {
public:
    virtual ~EESEESelectName() {}
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EESEESelectName, 0xc);

// What the area is: a rectangle, or all that is around a point
class EESEEAreaCheck : public UIEvent {
public:
    virtual ~EESEEAreaCheck() {}
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EESEEAreaCheck, 0xc);

// The camera goes to the area
class EESEECenterCameraOnArea : public UIEvent {
public:
    virtual ~EESEECenterCameraOnArea() {}
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EESEECenterCameraOnArea, 0xc);


// Whether the names have their IDs with them
class EESETSShowIDsCheckBox : public UICheckBox {
public:
    EESETSShowIDsCheckBox(U32 id, const UWideString &text, GEFont *font, const GE2DPoint &location, U32 width, U32 height,
                          UIForm *form, U32 index, U32 borderThickness, bool scalesBitmap)
        : UICheckBox(id, text, font, GERectangle(location, width, height), form, index, borderThickness, scalesBitmap) {}
    virtual ~EESETSShowIDsCheckBox() {}
};

ASSERT_SIZE(EESETSShowIDsCheckBox, 0x10c);

#endif
