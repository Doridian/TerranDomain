// EESETSCondition: the tab of the conditions on the scenario editor's page of the triggers, with a class
// for each kind of condition, which shows the controls that it needs (from RTTI).
#ifndef EE_EESETSCONDITION_H
#define EE_EESETSCONDITION_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UIEvent.h"
#include "EESETSBaseObject.h"

#include <vector>

class Class_0056e14f;
class EESMCondition;
class GEFont;
class UIComboBox;
class UIForm;
class UITextLabel;

// A kind of condition. It keeps nothing of one. (The names of the functions are the chat's)
class EESETSConditionType {
public:
    virtual ~EESETSConditionType() {}
    virtual void FUN_0056f6ba(EESMCondition *condition, Class_0056e14f *controls) = 0;     // writes what the controls have
    virtual void FUN_0056f6f5(Class_0056e14f *controls) = 0;                               // hides them
    virtual void FUN_0056f711(EESMCondition *condition, Class_0056e14f *controls) = 0;     // they show what it has
    virtual void FUN_0056f729(Class_0056e14f *controls) = 0;                               // shows them, in their places
};

ASSERT_SIZE(EESETSConditionType, 4);

class EESETSCTAlwaysTrue : public EESETSConditionType {
public:
    virtual void FUN_0056f6ba(EESMCondition *, Class_0056e14f *) {}
    virtual void FUN_0056f6f5(Class_0056e14f *controls);
    virtual void FUN_0056f711(EESMCondition *, Class_0056e14f *) {}
    virtual void FUN_0056f729(Class_0056e14f *controls);
};

class EESETSCTChatMessage : public EESETSConditionType {
public:
    virtual void FUN_0056f6ba(EESMCondition *condition, Class_0056e14f *controls);
    virtual void FUN_0056f6f5(Class_0056e14f *controls);
    virtual void FUN_0056f711(EESMCondition *condition, Class_0056e14f *controls);
    virtual void FUN_0056f729(Class_0056e14f *controls);
};

class EESETSCTDiplomacy : public EESETSConditionType {
public:
    virtual void FUN_0056f6ba(EESMCondition *condition, Class_0056e14f *controls);
    virtual void FUN_0056f6f5(Class_0056e14f *controls);
    virtual void FUN_0056f711(EESMCondition *condition, Class_0056e14f *controls);
    virtual void FUN_0056f729(Class_0056e14f *controls);
};

// The difficulty, the time of the game and that of the day
class EESETSCTGame : public EESETSConditionType {
public:
    virtual void FUN_0056f6ba(EESMCondition *condition, Class_0056e14f *controls);
    virtual void FUN_0056f6f5(Class_0056e14f *controls);
    virtual void FUN_0056f711(EESMCondition *condition, Class_0056e14f *controls);
    virtual void FUN_0056f729(Class_0056e14f *controls);
};

class EESETSCTPlayerResearch : public EESETSConditionType {
public:
    virtual ~EESETSCTPlayerResearch() {}
    virtual void FUN_0056f6ba(EESMCondition *condition, Class_0056e14f *controls);
    virtual void FUN_0056f6f5(Class_0056e14f *controls);
    virtual void FUN_0056f711(EESMCondition *condition, Class_0056e14f *controls);
    virtual void FUN_0056f729(Class_0056e14f *controls);

private:
    std::vector<S32> mTechs;                    // 4  the list's, by their names (our name)

    static bool DAT_00919e60;                   // whether they have been looked up
};

ASSERT_SIZE(EESETSCTPlayerResearch, 0x14);

// The amount, or the other player's, is shown
class EESEEConditionPlayerResource : public UIEvent {
public:
    virtual ~EESEEConditionPlayerResource() {}
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EESEEConditionPlayerResource, 0xc);

class EESETSCTPlayerResource : public EESETSConditionType {
public:
    EESETSCTPlayerResource();
    virtual ~EESETSCTPlayerResource() { mEvent->Dereference(); }
    virtual void FUN_0056f6ba(EESMCondition *condition, Class_0056e14f *controls);
    virtual void FUN_0056f6f5(Class_0056e14f *controls);
    virtual void FUN_0056f711(EESMCondition *condition, Class_0056e14f *controls);
    virtual void FUN_0056f729(Class_0056e14f *controls);

private:
    UIEvent *mEvent;                            // 4  (our name)
};

ASSERT_SIZE(EESETSCTPlayerResource, 8);

class EESETSCTTriggerAttribute : public EESETSConditionType {
public:
    virtual void FUN_0056f6ba(EESMCondition *condition, Class_0056e14f *controls);
    virtual void FUN_0056f6f5(Class_0056e14f *controls);
    virtual void FUN_0056f711(EESMCondition *condition, Class_0056e14f *controls);
    virtual void FUN_0056f729(Class_0056e14f *controls);
};

// Another kind was chosen
class EESEEChangeConditionType : public UIEvent {
public:
    virtual ~EESEEChangeConditionType() {}
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EESEEChangeConditionType, 0xc);

// Those of the objects aren't among these, and neither is the first, which always holds
class EESETSCondition : public EESETSBaseObject {
public:
    EESETSCondition(GEFont *font, UIForm *form, U32 &index);
    virtual ~EESETSCondition();
    virtual void FUN_0056d787();
    virtual void FUN_0056d87c();
    virtual void FUN_0056d8a0();
    virtual void FUN_0056d8c4() {}
    virtual void FUN_0056d8d5();
    virtual void FUN_0056da2f(std::vector<UWideString> &names);
    virtual void FUN_0056d8e7();
    virtual void FUN_0056d919();
    virtual void FUN_0056da41();
    virtual void FUN_0056da64();
    virtual void FUN_0056d88e();
    virtual void FUN_0056dbe0();
    virtual void FUN_0056dc8d();
    virtual void FUN_0056f1b0();                // it gets another name, unless it has one of its own

    void FUN_0056eeb9();                        // another kind was chosen

private:
    // these are our names
    U32 mKind;                                  // c  EESMCondition's
    EESETSConditionType *mKinds[8];             // 10 by that; none for the objects'
    Class_0056e14f *mControls;                  // 30
    UITextLabel *mKindLabel;                    // 34
    UIComboBox *mKindList;                      // 38 from the third kind on
};

ASSERT_SIZE(EESETSCondition, 0x3c);

#endif
