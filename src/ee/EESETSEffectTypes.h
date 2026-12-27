// What effects can do (from RTTI): a class each for the scenario editor's page of the triggers, that shows
// the controls which it needs. EESETSEffect.h has the kinds, which pick one of these.
#ifndef EE_EESETSEFFECTTYPES_H
#define EE_EESETSEFFECTTYPES_H

#include "EESETSEffect.h"

class EESETSEScenarioComboBox;
class UILBString;
class UITextLabel;

// ---- objects

// These need no more than the object:
class EESETSETObjectCreate : public EESETSEffectType {
public:
    virtual void FUN_0057e83f(EESMEffect *, Class_00571b93 *) {}
    virtual void FUN_0057e86d(Class_00571b93 *) {}
    virtual void FUN_0057e8a6(EESMEffect *, Class_00571b93 *) {}
    virtual void FUN_0057e942(Class_00571b93 *) {}
};

ASSERT_SIZE(EESETSETObjectCreate, 0x4);

class EESETSETFreezeObject : public EESETSEffectType {
public:
    virtual void FUN_0057e83f(EESMEffect *, Class_00571b93 *) {}
    virtual void FUN_0057e86d(Class_00571b93 *) {}
    virtual void FUN_0057e8a6(EESMEffect *, Class_00571b93 *) {}
    virtual void FUN_0057e942(Class_00571b93 *) {}
};

ASSERT_SIZE(EESETSETFreezeObject, 0x4);

class EESETSETKillObject : public EESETSEffectType {
public:
    virtual void FUN_0057e83f(EESMEffect *, Class_00571b93 *) {}
    virtual void FUN_0057e86d(Class_00571b93 *) {}
    virtual void FUN_0057e8a6(EESMEffect *, Class_00571b93 *) {}
    virtual void FUN_0057e942(Class_00571b93 *) {}
};

ASSERT_SIZE(EESETSETKillObject, 0x4);

class EESETSETRemoveObject : public EESETSEffectType {
public:
    virtual void FUN_0057e83f(EESMEffect *, Class_00571b93 *) {}
    virtual void FUN_0057e86d(Class_00571b93 *) {}
    virtual void FUN_0057e8a6(EESMEffect *, Class_00571b93 *) {}
    virtual void FUN_0057e942(Class_00571b93 *) {}
};

ASSERT_SIZE(EESETSETRemoveObject, 0x4);

// How many of its units, or all
class EESETSETLogObject : public EESETSEffectType {
public:
    virtual void FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e86d(Class_00571b93 *controls);
    virtual void FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e942(Class_00571b93 *controls);
};

ASSERT_SIZE(EESETSETLogObject, 0x4);

// What its units do to another
class EESETSETObjectToObject : public EESETSEffectType {
public:
    virtual ~EESETSETObjectToObject() {}
    virtual void FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e86d(Class_00571b93 *controls);
    virtual void FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e942(Class_00571b93 *controls);

private:
    std::vector<U32> mActions;                  // 4  by the lines of the list; from 6 on, a calamity (our name)
};

ASSERT_SIZE(EESETSETObjectToObject, 0x14);

// and in an area
class EESETSETObjectToArea : public EESETSEffectType {
public:
    virtual ~EESETSETObjectToArea() {}
    virtual void FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e86d(Class_00571b93 *controls);
    virtual void FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e942(Class_00571b93 *controls);

private:
    std::vector<U32> mActions;                  // 4  by the lines of the list; from 6 on, a calamity (our name)
};

ASSERT_SIZE(EESETSETObjectToArea, 0x14);

class EESETSETSetObjectOwner : public EESETSEffectType {
public:
    virtual void FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e86d(Class_00571b93 *controls);
    virtual void FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e942(Class_00571b93 *controls);
};

ASSERT_SIZE(EESETSETSetObjectOwner, 0x4);

class EESETSETSetObjectAttribute : public EESETSEffectType {
public:
    virtual void FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e86d(Class_00571b93 *controls);
    virtual void FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e942(Class_00571b93 *controls);
};

ASSERT_SIZE(EESETSETSetObjectAttribute, 0x4);

// The same for its class: the attributes from kClassAttributeFirst on
class EESETSETSetObjectClassAttribute : public EESETSEffectType {
public:
    virtual void FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e86d(Class_00571b93 *controls);
    virtual void FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e942(Class_00571b93 *controls);
};

ASSERT_SIZE(EESETSETSetObjectClassAttribute, 0x4);

class EESETSETSetObjectStance : public EESETSEffectType {
public:
    EESETSETSetObjectStance();
    virtual ~EESETSETSetObjectStance();
    virtual void FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e86d(Class_00571b93 *controls);
    virtual void FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e942(Class_00571b93 *controls);

private:
    UIEvent *mEvent;                            // 4  not used (our name)
};

ASSERT_SIZE(EESETSETSetObjectStance, 0x8);

class EESETSETSetObjectName : public EESETSEffectType {
public:
    virtual void FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e86d(Class_00571b93 *controls);
    virtual void FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e942(Class_00571b93 *controls);
};

ASSERT_SIZE(EESETSETSetObjectName, 0x4);

// ---- players

// These need no more than the player:
class EESETSETPlayerVictory : public EESETSEffectType {
public:
    virtual void FUN_0057e83f(EESMEffect *, Class_00571b93 *) {}
    virtual void FUN_0057e86d(Class_00571b93 *) {}
    virtual void FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e942(Class_00571b93 *controls);
};

ASSERT_SIZE(EESETSETPlayerVictory, 0x4);

class EESETSETPCameraFadeIn : public EESETSEffectType {
public:
    virtual void FUN_0057e83f(EESMEffect *, Class_00571b93 *) {}
    virtual void FUN_0057e86d(Class_00571b93 *) {}
    virtual void FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e942(Class_00571b93 *controls);
};

ASSERT_SIZE(EESETSETPCameraFadeIn, 0x4);

class EESETSETPCameraFadeOut : public EESETSEffectType {
public:
    virtual void FUN_0057e83f(EESMEffect *, Class_00571b93 *) {}
    virtual void FUN_0057e86d(Class_00571b93 *) {}
    virtual void FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e942(Class_00571b93 *controls);
};

ASSERT_SIZE(EESETSETPCameraFadeOut, 0x4);

class EESETSETPVisibility : public EESETSEffectType {
public:
    virtual void FUN_0057e83f(EESMEffect *, Class_00571b93 *) {}
    virtual void FUN_0057e86d(Class_00571b93 *) {}
    virtual void FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e942(Class_00571b93 *controls);
};

ASSERT_SIZE(EESETSETPVisibility, 0x4);

class EESETSETPlayerDiplomacy : public EESETSEffectType {
public:
    virtual void FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e86d(Class_00571b93 *controls);
    virtual void FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e942(Class_00571b93 *controls);
};

ASSERT_SIZE(EESETSETPlayerDiplomacy, 0x4);

class EESETSETPlayerResource : public EESETSEffectType {
public:
    virtual void FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e86d(Class_00571b93 *controls);
    virtual void FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e942(Class_00571b93 *controls);
};

ASSERT_SIZE(EESETSETPlayerResource, 0x4);

class EESETSETPlayerTechnology : public EESETSEffectType {
public:
    virtual ~EESETSETPlayerTechnology() {}
    virtual void FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e86d(Class_00571b93 *controls);
    virtual void FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e942(Class_00571b93 *controls);

private:
    std::vector<S32> mTechs;                    // 4  the list's, by their names (our name)

    static bool DAT_00919e64;                   // whether they have been looked up
};

ASSERT_SIZE(EESETSETPlayerTechnology, 0x14);

class EESETSETPlayerView : public EESETSEffectType {
public:
    virtual void FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e86d(Class_00571b93 *controls);
    virtual void FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e942(Class_00571b93 *controls);
};

ASSERT_SIZE(EESETSETPlayerView, 0x4);

class EESETSETPlayerCivPoint : public EESETSEffectType {
public:
    virtual void FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e86d(Class_00571b93 *controls);
    virtual void FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e942(Class_00571b93 *controls);
};

ASSERT_SIZE(EESETSETPlayerCivPoint, 0x4);

class EESETSETMiniMapFlare : public EESETSEffectType {
public:
    virtual void FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e86d(Class_00571b93 *controls);
    virtual void FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e942(Class_00571b93 *controls);
};

ASSERT_SIZE(EESETSETMiniMapFlare, 0x4);

// The list has the areas or the objects, by the button that was pressed: for a place on the small map,
class EESEEUseAreaObject : public UIEvent {
public:
    virtual ~EESEEUseAreaObject() {}
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EESEEUseAreaObject, 0xc);

// the camera's
class EESEEMoveAreaObject : public UIEvent {
public:
    virtual ~EESEEMoveAreaObject() {}
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EESEEMoveAreaObject, 0xc);

// and what it looks at
class EESEEFaceAreaObject : public UIEvent {
public:
    virtual ~EESEEFaceAreaObject() {}
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EESEEFaceAreaObject, 0xc);

// ---- what is seen and heard

// A sound file's or a picture's name
class EESETSETMediaPlayGraphic : public EESETSEffectType {
public:
    EESETSETMediaPlayGraphic(bool isSound) : mIsSound(isSound) {}
    virtual void FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e86d(Class_00571b93 *controls);
    virtual void FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e942(Class_00571b93 *controls);

private:
    bool mIsSound;                              // 4 (our name)
};

ASSERT_SIZE(EESETSETMediaPlayGraphic, 0x8);

// A line for the objectives, or none of them any more
class EESETSETMediaChangeText : public EESETSEffectType {
public:
    virtual void FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e86d(Class_00571b93 *controls);
    virtual void FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e942(Class_00571b93 *controls);
};

ASSERT_SIZE(EESETSETMediaChangeText, 0x4);

class EESETSETMediaSendDialog : public EESETSEffectType {
public:
    void FUN_00577855(Class_00571b93 *controls);        // the slider's value is shown

    virtual void FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e86d(Class_00571b93 *controls);
    virtual void FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e942(Class_00571b93 *controls);
};

ASSERT_SIZE(EESETSETMediaSendDialog, 0x4);

class EESETSETMediaSendMessage : public EESETSEffectType {
public:
    virtual void FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e86d(Class_00571b93 *controls);
    virtual void FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e942(Class_00571b93 *controls);
};

ASSERT_SIZE(EESETSETMediaSendMessage, 0x4);

// Only a line to add needs its text
class EESEEClearAddLine : public UIEvent {
public:
    virtual ~EESEEClearAddLine() {}
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EESEEClearAddLine, 0xc);

// The slider of the dialogue
class EESETSETMSDCameraScrollChange : public UIEvent {
public:
    EESETSETMSDCameraScrollChange(EESETSETMediaSendDialog *type, Class_00571b93 *controls)
        : mType(type), mControls(controls) {}
    virtual ~EESETSETMSDCameraScrollChange() {}
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);

private:
    // these are our names
    EESETSETMediaSendDialog *mType;             // c
    Class_00571b93 *mControls;                  // 10
};

ASSERT_SIZE(EESETSETMSDCameraScrollChange, 0x14);

// ---- the world and the cinematics

class EESETSETGameDayNight : public EESETSEffectType {
public:
    virtual void FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e86d(Class_00571b93 *controls);
    virtual void FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e942(Class_00571b93 *controls);
};

ASSERT_SIZE(EESETSETGameDayNight, 0x4);

class EESETSETGameCycleTime : public EESETSEffectType {
public:
    virtual void FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e86d(Class_00571b93 *controls);
    virtual void FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e942(Class_00571b93 *controls);
};

ASSERT_SIZE(EESETSETGameCycleTime, 0x4);

class EESETSETGameCalamity : public EESETSEffectType {
public:
    virtual ~EESETSETGameCalamity() {}
    virtual void FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e86d(Class_00571b93 *controls);
    virtual void FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e942(Class_00571b93 *controls);

private:
    std::vector<U32> mCalamities;               // 4  by the lines of the list (our name)
};

ASSERT_SIZE(EESETSETGameCalamity, 0x14);

class EESETSETGameGraphicEffect : public EESETSEffectType {
public:
    virtual ~EESETSETGameGraphicEffect() {}
    virtual void FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e86d(Class_00571b93 *controls);
    virtual void FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e942(Class_00571b93 *controls);

private:
    std::vector<U32> mEffects;                  // 4  by the lines of the list (our name)
};

ASSERT_SIZE(EESETSETGameGraphicEffect, 0x14);

class EESETSETGameStartCinematic : public EESETSEffectType {
public:
    virtual void FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e86d(Class_00571b93 *controls);
    virtual void FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e942(Class_00571b93 *controls);
};

ASSERT_SIZE(EESETSETGameStartCinematic, 0x4);

class EESETSETGameEndCinematic : public EESETSEffectType {
public:
    virtual void FUN_0057e83f(EESMEffect *, Class_00571b93 *) {}
    virtual void FUN_0057e86d(Class_00571b93 *) {}
    virtual void FUN_0057e8a6(EESMEffect *, Class_00571b93 *) {}
    virtual void FUN_0057e942(Class_00571b93 *) {}
};

ASSERT_SIZE(EESETSETGameEndCinematic, 0x4);

class EESETSETGameAmbientWeather : public EESETSEffectType {
public:
    virtual void FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e86d(Class_00571b93 *controls);
    virtual void FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e942(Class_00571b93 *controls);
};

ASSERT_SIZE(EESETSETGameAmbientWeather, 0x4);

// The list has the areas or the objects, by the button that was pressed: a calamity's
class EESEEGCPlace : public UIEvent {
public:
    virtual ~EESEEGCPlace() {}
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EESEEGCPlace, 0xc);

// and a graphic effect's
class EESEEPlace : public UIEvent {
public:
    virtual ~EESEEPlace() {}
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EESEEPlace, 0xc);

// ---- computer players

class EESETSETModifyAIMilitaryTarget : public EESETSEffectType {
public:
    virtual void FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e86d(Class_00571b93 *controls);
    virtual void FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e942(Class_00571b93 *controls);
};

ASSERT_SIZE(EESETSETModifyAIMilitaryTarget, 0x4);

class EESETSETCreateAIMilitaryGroup : public EESETSEffectType {
public:
    virtual ~EESETSETCreateAIMilitaryGroup() {}
    void FUN_00573a09(U32 line, UILBString *others, UILBString *group);     // an object joins it,
    void FUN_00573f1c(U32 line, UILBString *others, UILBString *group);     // or leaves

    virtual void FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e86d(Class_00571b93 *controls);
    virtual void FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e942(Class_00571b93 *controls);

private:
    std::vector<U32> mOthers;                   // 4  the objects that aren't in it, in order (our name)
    std::vector<U32> mGroup;                    // 14 those that are (our name)
};

ASSERT_SIZE(EESETSETCreateAIMilitaryGroup, 0x24);

class EESETSETBuildObject : public EESETSEffectType {
public:
    virtual void FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e86d(Class_00571b93 *controls);
    virtual void FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e942(Class_00571b93 *controls);
};

ASSERT_SIZE(EESETSETBuildObject, 0x4);

class EESETSETMaintainObject : public EESETSEffectType {
public:
    virtual void FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e86d(Class_00571b93 *controls);
    virtual void FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e942(Class_00571b93 *controls);
};

ASSERT_SIZE(EESETSETMaintainObject, 0x4);

class EESETSETToggleAI : public EESETSEffectType {
public:
    virtual void FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e86d(Class_00571b93 *controls);
    virtual void FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e942(Class_00571b93 *controls);
};

ASSERT_SIZE(EESETSETToggleAI, 0x4);

class EESETSETSetAIAttribute : public EESETSEffectType {
public:
    virtual ~EESETSETSetAIAttribute() {}
    void FUN_0057d409(U32 line, Class_00571b93 *controls);      // the controls for one

    virtual void FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e86d(Class_00571b93 *controls);
    virtual void FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e942(Class_00571b93 *controls);

private:
    std::vector<U32> mAttributes;               // 4  DbCPBehaviorRow::index by the lines of the list (our name)
};

ASSERT_SIZE(EESETSETSetAIAttribute, 0x14);

class EESETSETSetFavoriteUnit : public EESETSEffectType {
public:
    virtual ~EESETSETSetFavoriteUnit() {}
    virtual void FUN_0057e83f(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e86d(Class_00571b93 *controls);
    virtual void FUN_0057e8a6(EESMEffect *effect, Class_00571b93 *controls);
    virtual void FUN_0057e942(Class_00571b93 *controls);

private:
    std::vector<U32> mAir;                      // 4  the classes by the lines of the lists (our name)
    std::vector<U32> mLand;                     // 14 (our name)
    std::vector<U32> mWater;                    // 24 (our name)
};

ASSERT_SIZE(EESETSETSetFavoriteUnit, 0x34);

// A line of the group or of the others was chosen
class EESETSETCAMGModifyObject : public UIEvent {
public:
    EESETSETCAMGModifyObject(EESETSETCreateAIMilitaryGroup *type, UILBString *others, UILBString *group)
        : mType(type), mOthers(others), mGroup(group) {}
    virtual ~EESETSETCAMGModifyObject() {}
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);

private:
    // these are our names
    EESETSETCreateAIMilitaryGroup *mType;       // c
    UILBString *mOthers;                        // 10
    UILBString *mGroup;                         // 14
};

ASSERT_SIZE(EESETSETCAMGModifyObject, 0x18);

// Another attribute was
class EESETSETSAAAttributeChange : public UIEvent {
public:
    EESETSETSAAAttributeChange(EESETSETSetAIAttribute *type, Class_00571b93 *controls)
        : mType(type), mControls(controls) {}
    virtual ~EESETSETSAAAttributeChange() {}
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);

private:
    // these are our names
    EESETSETSetAIAttribute *mType;              // c
    Class_00571b93 *mControls;                  // 10
};

ASSERT_SIZE(EESETSETSAAAttributeChange, 0x14);

#endif
