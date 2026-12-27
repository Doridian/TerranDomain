// EESETSEffect: the tab of the effects on the scenario editor's page of the triggers, with a class for
// each kind of effect and for most of what such a kind can do, which shows the controls that it needs
// (from RTTI).
#ifndef EE_EESETSEFFECT_H
#define EE_EESETSEFFECT_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UIEvent.h"
#include "EESETSBaseObject.h"

#include <vector>

class Class_00571b93;
class EESMEffect;
class GEFont;
class UIComboBox;
class UIForm;
class UITextLabel;

// A kind of effect, or something that one can do. It keeps nothing of one. (The names of the functions are
// the triggers')
class EESETSEffectType {
public:
    virtual ~EESETSEffectType() {}
    virtual void FUN_0057e7e2(EESMEffect *, Class_00571b93 *) {}    // something else to do was chosen
    virtual void FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls) = 0;        // writes what the controls have
    virtual void FUN_0057e86d(Class_00571b93 *controls) = 0;                            // hides them
    virtual void FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls) = 0;        // they show what it has
    virtual void FUN_0057e942(Class_00571b93 *controls) = 0;                            // shows them, in their places
    virtual void FUN_0057ebe1(EESMEffect *, Class_00571b93 *) {}    // names it, unless it has a name of its own
};

ASSERT_SIZE(EESETSEffectType, 4);

// The first effect, which does nothing
class EESETSETNoEffect : public EESETSEffectType {
public:
    virtual void FUN_0057e83f(EESMEffect *, Class_00571b93 *) {}
    virtual void FUN_0057e86d(Class_00571b93 *controls);
    virtual void FUN_0057e8a6(EESMEffect *, Class_00571b93 *) {}
    virtual void FUN_0057e942(Class_00571b93 *controls);
};

ASSERT_SIZE(EESETSETNoEffect, 0x4);

class EESETSETTrigger : public EESETSEffectType {
public:
    virtual void FUN_0057e7e2(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e86d(Class_00571b93 *controls);
    virtual void FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e942(Class_00571b93 *controls);
    virtual void FUN_0057ebe1(EESMEffect *effect, Class_00571b93 *controls);
};

ASSERT_SIZE(EESETSETTrigger, 0x4);

// What is done to objects,
class EESETSETObject : public EESETSEffectType {
public:
    EESETSETObject();
    virtual ~EESETSETObject();
    virtual void FUN_0057e7e2(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e86d(Class_00571b93 *controls);
    virtual void FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e942(Class_00571b93 *controls);
    virtual void FUN_0057ebe1(EESMEffect *effect, Class_00571b93 *controls);

private:
    // these are our names
    EESETSEffectType *mActions[13];                // 4 by what it does
    UIEvent *mEvent;                            // 38 another was chosen
    U32 mAction;                                // 3c
};

ASSERT_SIZE(EESETSETObject, 0x40);

// to players,
class EESETSETPlayer : public EESETSEffectType {
public:
    EESETSETPlayer();
    virtual ~EESETSETPlayer();
    virtual void FUN_0057e7e2(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e86d(Class_00571b93 *controls);
    virtual void FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e942(Class_00571b93 *controls);
    virtual void FUN_0057ebe1(EESMEffect *effect, Class_00571b93 *controls);

private:
    // these are our names
    EESETSEffectType *mActions[12];                // 4 by what it does
    UIEvent *mEvent;                            // 34 another was chosen
    U32 mAction;                                // 38
};

ASSERT_SIZE(EESETSETPlayer, 0x3c);

// what is seen and heard,
class EESETSETMedia : public EESETSEffectType {
public:
    EESETSETMedia();
    virtual ~EESETSETMedia();
    virtual void FUN_0057e7e2(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e86d(Class_00571b93 *controls);
    virtual void FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e942(Class_00571b93 *controls);
    virtual void FUN_0057ebe1(EESMEffect *effect, Class_00571b93 *controls);

private:
    // these are our names
    EESETSEffectType *mActions[4];                 // 4 by what it does
    UIEvent *mEvent;                            // 14 another was chosen
    U32 mAction;                                // 18
};

ASSERT_SIZE(EESETSETMedia, 0x1c);

// the world and the cinematics,
class EESETSETGame : public EESETSEffectType {
public:
    EESETSETGame();
    virtual ~EESETSETGame();
    virtual void FUN_0057e7e2(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e86d(Class_00571b93 *controls);
    virtual void FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e942(Class_00571b93 *controls);
    virtual void FUN_0057ebe1(EESMEffect *effect, Class_00571b93 *controls);

private:
    // these are our names
    EESETSEffectType *mActions[7];                 // 4 by what it does
    UIEvent *mEvent;                            // 20 another was chosen
    U32 mAction;                                // 24
};

ASSERT_SIZE(EESETSETGame, 0x28);

// and what computer players do
class EESETSETAI : public EESETSEffectType {
public:
    EESETSETAI();
    virtual ~EESETSETAI();
    virtual void FUN_0057e7e2(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e86d(Class_00571b93 *controls);
    virtual void FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e942(Class_00571b93 *controls);
    virtual void FUN_0057ebe1(EESMEffect *effect, Class_00571b93 *controls);

private:
    // these are our names
    EESETSEffectType *mActions[7];                 // 4 by what it does
    UIEvent *mEvent;                            // 20 another was chosen
    U32 mAction;                                // 24
};

ASSERT_SIZE(EESETSETAI, 0x28);

class EESETSEffect : public EESETSBaseObject {
public:
    EESETSEffect(GEFont *font, UIForm *form, U32 &index);
    virtual ~EESETSEffect();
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

    void FUN_00572e3c();                        // something else to do was chosen,
    void FUN_00572e6a();                        // or another kind

private:
    // these are our names
    U32 mKind;                                  // c  EESMEffect's
    EESETSEffectType *mKinds[7];                // 10 by that
    Class_00571b93 *mControls;                  // 2c
    UITextLabel *mKindLabel;                    // 30
    UIComboBox *mKindList;                      // 34 from the second kind on
};

ASSERT_SIZE(EESETSEffect, 0x38);

#endif
