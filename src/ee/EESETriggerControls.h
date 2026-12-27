// The controls of the scenario editor's page of the triggers (EESETriggerScreen; the classes from
// RTTI), and what they post.
#ifndef EE_EESETRIGGERCONTROLS_H
#define EE_EESETRIGGERCONTROLS_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UICheckBox.h"
#include "../lle/UIEvent.h"
#include "../lle/UWideString.h"

#include <vector>

class EESETSEScenarioComboBox;
class UIControl;
class UITextLabel;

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
    kTriggersObjectSelect = 0x834,              // the two ways that an object finds its units: by a list,
    kTriggersObjectFind = 0x835,                // or by what the rest describes
    kTriggersObjectUnitList = 0x836,
    kTriggersObjectFrom = 0x837,
    kTriggersObjectTo = 0x838,
    kTriggersObjectFromLabel = 0x839,
    kTriggersObjectToLabel = 0x83a,
    kTriggersObjectLabel = 0x83e,               // of each list at the right
    kTriggersObjectPlayers = 0x841,             // these lists, too
    kTriggersObjectFindsAnew = 0x844,
    kTriggersObjectUnitsLabel = 0x845,
    kTriggersObjectInArea = 0x846,              // the boxes, with what there is to choose for each
    kTriggersObjectArea = 0x847,
    kTriggersObjectIsNear = 0x848,
    kTriggersObjectNear = 0x849,                // both of its lists
    kTriggersObjectInRange = 0x84a,             // and its first number
    kTriggersObjectProperty = 0x84b,            // and a label
    kTriggersObjectRangeTo = 0x84c,
    kTriggersObjectRangeToLabel = 0x84d,
    kTriggersObjectIsVisible = 0x84e,
    kTriggersObjectVisiblePlayers = 0x84f,
    kTriggersObjectIsDoing = 0x850,
    kTriggersObjectState = 0x851,
    kTriggersObjectIsSelected = 0x852,
    kTriggersObjectSelectedPlayers = 0x853,
    kTriggersObjectSelectUnits = 0x855,
    kTriggersObjectPercentLabel = 0x856,
    kTriggersObjectInPercent = 0x857,
    kTriggersObjectAmong = 0x859,
    kTriggersAreaKind = 0x898,
    kTriggersAreaCenter = 0x89a,
    kTriggersAreaLabel = 0x89b,
    kTriggersConditionKindLabel = 0x8fc,
    kTriggersConditionKind = 0x8fd,
    kTriggersConditionLabelFirst = 0x906,       // five of them; the kinds of conditions share these
    kTriggersConditionNumberFirst = 0x910,      // two
    kTriggersConditionText = 0x915,
    kTriggersConditionRadioFirst = 0x91a,       // two
    kTriggersConditionCheckFirst = 0x924,       // three
    kTriggersConditionPlayersFirst = 0x92e,     // two
    kTriggersConditionListFirst = 0x933,        // three
    kTriggersConditionReferenceFirst = 0x936,   // four
    kTriggersConditionSlider = 0x942,
    kTriggersEffectKindLabel = 0x960,
    kTriggersEffectKind = 0x961,
    kTriggersDescriptionLabel = 0x962,
    kTriggersDescription = 0x963,
    kTriggersEffectLabelFirst = 0x96a,          // thirteen of them; the kinds of effects share these
    kTriggersEffectNumberFirst = 0x979,         // two
    kTriggersEffectTextFirst = 0x97e,           // two
    kTriggersEffectLine = 0x983,
    kTriggersEffectRadioFirst = 0x988,          // six
    kTriggersEffectPlayersFirst = 0x992,        // three
    kTriggersEffectActionFirst = 0x997,         // four
    kTriggersEffectListFirst = 0x99b,           // two
    kTriggersEffectReferenceFirst = 0x99d,      // four
    kTriggersEffectSliderFirst = 0x9a6,         // four
    kTriggersEffectName = 0x9ab,
    kTriggersEffectCheckFirst = 0x9b5,          // two
    kTriggersEffectStringsFirst = 0x9bf,        // two
    // a trigger's: two of its conditions and two of its effects are shown at a time
    kTriggersIfLabel = 0x9c4,
    kTriggersThenLabel = 0x9c5,
    kTriggersStatementLabel = 0x9c6,
    kTriggersDelayLabelFirst = 0x9c7,
    kTriggersNotLabelFirst = 0x9c9,
    kTriggersHoldLabel = 0x9cb,
    kTriggersNotFirst = 0x9cc,
    kTriggersConditionFirst = 0x9ce,
    kTriggersConditionConnectiveFirst = 0x9d0,  // what is between it and the next
    kTriggersDelayFirst = 0x9d2,
    kTriggersEffectFirst = 0x9d4,
    kTriggersEffectConnectiveFirst = 0x9d6,
    kTriggersRemoveConditionFirst = 0x9d8,
    kTriggersRemoveEffectFirst = 0x9da,
    kTriggersFirstConditionsUp = 0x9dc,         // to those before and after
    kTriggersFirstConditionsDown = 0x9dd,
    kTriggersFirstEffectsUp = 0x9de,
    kTriggersFirstEffectsDown = 0x9df,
    kTriggersIsEnabled = 0x9e0,
    kTriggersHolds = 0x9e1,                     // whether the conditions have to hold for some time,
    kTriggersHoldSeconds = 0x9e2,               // and how long
    kTriggersRepeats = 0x9e3,
    kTriggersConditionPlaceFirst = 0x9e4,       // their numbers
    kTriggersEffectPlaceFirst = 0x9e6,
    kTriggersInCinematic = 0x9e8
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


// Controls are only there while a box is checked
class EESEECheckDisplay : public UIEvent {
public:
    EESEECheckDisplay() {}
    virtual ~EESEECheckDisplay() {}
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);

    void AddControl(UIControl *control) { mControls.push_back(control); }       // (our name)

private:
    std::vector<UIControl *> mControls;         // c  (our name)
};

ASSERT_SIZE(EESEECheckDisplay, 0x1c);

// What is between a trigger's conditions or effects was chosen
class EESEETriggerOperator : public UIEvent {
public:
    virtual ~EESEETriggerOperator() {}
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EESEETriggerOperator, 0xc);

// Whether a trigger's conditions have to hold for some time
class EESEETriggerConditionTimer : public UIEvent {
public:
    virtual ~EESEETriggerConditionTimer() {}
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EESEETriggerConditionTimer, 0xc);

// Others of a trigger's conditions or effects are shown
class EESEETriggerChangeIndex : public UIEvent {
public:
    virtual ~EESEETriggerChangeIndex() {}
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EESEETriggerChangeIndex, 0xc);

// One of them is removed
class EESEETriggerRemove : public UIEvent {
public:
    virtual ~EESEETriggerRemove() {}
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EESEETriggerRemove, 0xc);

// A label shows a slider's number
class EESEESliderChange : public UIEvent {
public:
    EESEESliderChange(UITextLabel *label, UWideString format, float modifier, float offset)
    {
        mLabel = label;
        mFormat = format;
        mModifier = modifier;
        mOffset = offset;
    }
    virtual ~EESEESliderChange() {}
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);

private:
    // these are our names
    UITextLabel *mLabel;                        // c
    UWideString mFormat;                        // 10 sprintf's, for a double
    float mModifier;                            // 24
    float mOffset;                              // 28
};

ASSERT_SIZE(EESEESliderChange, 0x2c);

// A list has the areas or the objects, by the button that was pressed
class EESEEUseObjectArea : public UIEvent {
public:
    EESEEUseObjectArea(UITextLabel *label, EESETSEScenarioComboBox *list, UIControl *area)
        : mLabel(label), mList(list), mArea(area) {}
    virtual ~EESEEUseObjectArea() {}
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);

private:
    // these are our names
    UITextLabel *mLabel;                        // c
    EESETSEScenarioComboBox *mList;             // 10
    UIControl *mArea;                           // 14
};

ASSERT_SIZE(EESEEUseObjectArea, 0x18);

// the names of the areas or the objects, and what they are
void FUN_0056054d(EESETSEScenarioComboBox *list, UITextLabel *label, bool isArea);

// Whether the names have their IDs with them
class EESETSShowIDsCheckBox : public UICheckBox {
public:
    EESETSShowIDsCheckBox(U32 id, const UWideString &text, GEFont *font, const GE2DPoint &location, U32 width, U32 height,
                          UIForm *form, U32 index, U32 borderThickness, bool scalesBitmap)
        : UICheckBox(id, text, font, GERectangle(location, width, height), form, index, borderThickness, scalesBitmap) {}
    virtual ~EESETSShowIDsCheckBox() {}
};

ASSERT_SIZE(EESETSShowIDsCheckBox, 0x10c);

// Another kind of effect was chosen,
class EESEEChangeEffectType : public UIEvent {
public:
    virtual ~EESEEChangeEffectType() {}
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EESEEChangeEffectType, 0xc);

// and what it does
class EESEEChangeEffectAction : public UIEvent {
public:
    virtual ~EESEEChangeEffectAction() {}
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EESEEChangeEffectAction, 0xc);

#endif
