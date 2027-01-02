// EEScenarioManager: a scenario's triggers with their conditions, effects, objects and areas,
// the effects that wait, the cinematic, and who has won. (From RTTI.)
//
// Conditions, effects and so on refer to each other by their place in these lists. In
// those of conditions, effects and objects place 0 is "none", in that of areas so are 0 and 1.
#ifndef EE_EESCENARIOMANAGER_H
#define EE_EESCENARIOMANAGER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/FSPersistent.h"
#include "../lle/UString.h"
#include "../lle/UWideString.h"
#include "EECameraControl.h"
#include "EESMDialogMessage.h"
#include "EESMMediaStrings.h"

#include <map>
#include <vector>

class EESMArea;
class EESMCondition;
class EESMEffect;
class EESMObject;
class EESMTrigger;
class EEPlayer;
class FSFile;
class FSFileSpec;

// An effect that waits for its time (its class's name isn't known)
struct EESMPendingEffect {
    U32 mEffect;                                // 0 its place in the list
    U32 mDue;                                   // 4 ms, by mElapsed
    bool mIsCinematic;                          // 8 goes on in a cinematic
    bool mIsDone;                               // 9
};

ASSERT_SIZE(EESMPendingEffect, 0xc);

// The one that is due first comes first (our name)
struct EESMPendingOrder {
    bool operator()(EESMPendingEffect left, EESMPendingEffect right) const
    {
        return left.mDue < right.mDue;
    }
};

// A kind of unit whose media the scenario needs (its class's name isn't known)
struct EESMPreload {
    U32 mPlayer;                                // 0
    U32 mUnitClass;                             // 4 dbobjects.index
};

class EEScenarioManager : public FSPersistent {
public:
    EEScenarioManager();
    virtual S32 Load(U32 major, U32 minor, FSFile *file);
    virtual S32 Save(U32 major, U32 minor, FSFile *file);
    virtual ~EEScenarioManager();
    virtual FSPersistent *CreateDefault() const;
    virtual void FUN_005a26ac();                                    // loads what the effects will need
    // something has moved in its list, or two have changed places, or one is gone (-1)
    virtual void FUN_005a2f27(std::map<U32, U32> &places);    // areas
    virtual void FUN_005a2e70(U32 area, U32 other);
    virtual void FUN_005a2b0d(std::map<U32, U32> &places);    // conditions
    virtual void FUN_005a2ac8(U32 condition, U32 other);
    virtual void FUN_005a2c1f(std::map<U32, U32> &places);    // effects
    virtual void FUN_005a2b4e(U32 effect, U32 other);
    virtual void FUN_005a2d8d(std::map<U32, U32> &places);    // objects
    virtual void FUN_005a2c9e(U32 object, U32 other);
    virtual void FUN_005a2a1b(std::map<U32, U32> &places);    // triggers
    virtual void FUN_005a2964(U32 trigger, U32 other);
    virtual void FUN_005a2fd4(U32 unit, U32 other);             // another in the place of a unit

    void FUN_005a2659();                                        // starts
    // the players that a condition or an effect means, and -1 if any of them will do
    S32 FUN_005a23f6(U32 which, std::vector<U32> *players, bool onlyOne);
    void FUN_0059fe04(const EESMEffect *effect);                // a copy of one goes before the first tick, too
    void FUN_0059fe52(U32 effect, U32 due, bool isCinematic);   // has an effect wait
    EESMCondition *FUN_005a3019(U32 id);                        // the one with an ID, or NULL
    EESMEffect *FUN_005a3055(U32 id);
    U32 FUN_005a3094(const EESMObject *object);                 // its place in the list, or -1
#ifdef PORT
    EESMObject *FindObject(U32 id);                             // the one with an ID, or NULL. aoc:005b32a8
#endif
    void FUN_0059f9a8();                                        // empties the lists, with what is always in them
    void FUN_0059fdf2(const EESMDialogMessage &message);        // one more to be said
    void FUN_005a0fbd(U32 place);                               // drops an effect that waits
    void FUN_005a1c33();                                        // the end of a cinematic
    void FUN_005a1cda();                                        // starts one
    EESMEffect *FUN_005a9cdb(U32 place)                         // an effect that waits
    {
        EESMEffect *effect = NULL;
        if (place < mPending.size())
            effect = mEffects[mPending[place].mEffect];
        return effect;
    }
    // for the editor: the lists sorted by name, but for what is always in them
    void FUN_0059feb8();                                        // areas
    void FUN_0059ff9d();                                        // conditions, apart from those of objects
    void FUN_005a00ed();                                        // effects
    void FUN_005a0213();                                        // objects, and their conditions
    void FUN_005a046b();                                        // triggers
    // a new one at the end, with a name of its own
    EESMArea *FUN_005a0543();
    EESMCondition *FUN_005a05c9();                              // before the objects' conditions
    EESMEffect *FUN_005a0793();
    EESMObject *FUN_005a081f();                                 // with its condition
    EESMTrigger *FUN_005a095c();
    // changes places with the next
    void FUN_005a09e2(U32 area);
    void FUN_005a0a3c(U32 condition);
    void FUN_005a0ad5(U32 effect);
    void FUN_005a0b2e(U32 object);
    void FUN_005a0c5d(U32 trigger);
    // deletes it, unless it's always there
    bool FUN_005a0cb2(U32 area);
    bool FUN_005a0d2b(U32 condition);
    bool FUN_005a0da1(U32 effect);
    bool FUN_005a0e1f(U32 object);                              // and its condition
    bool FUN_005a0ed9(U32 trigger);
    void FUN_005a0f46(U32 effect);                              // it no longer waits
    // a copy at the end, with a name that says so
    EESMArea *FUN_005a0ff9(U32 area);
    EESMCondition *FUN_005a1144(U32 condition);
    EESMEffect *FUN_005a1393(U32 effect);
    EESMObject *FUN_005a1505(U32 object);
    EESMTrigger *FUN_005a1764(U32 trigger);
    // adds the names, with their IDs if mShowsIDs
    void FUN_005a30c7(std::vector<UWideString> &names);         // areas without those that are always there
    void FUN_005a3187(std::vector<UWideString> &names);         // areas
    void FUN_005a3246(std::vector<UWideString> &names);         // conditions
    void FUN_005a3406(std::vector<UWideString> &names);         // conditions without the first and the objects'
    void FUN_005a34d6(std::vector<UWideString> &names);         // effects without the first
    void FUN_005a3599(std::vector<UWideString> &names);         // effects
    void FUN_005a365b(std::vector<UWideString> &names);         // objects without the first
    void FUN_005a371b(std::vector<UWideString> &names);         // objects
    void FUN_005a37da(std::vector<UWideString> &names);         // triggers
    // changes places with the one before
    void FUN_005a3c25(U32 area);
    void FUN_005a3c59(U32 condition);
    void FUN_005a3c8d(U32 effect);
    void FUN_005a3cc1(U32 object);
    void FUN_005a3dc7(U32 trigger);
    // the texts, as a file for who translates them
    S32 FUN_005a21c8(FSFileSpec &file);                         // writes it
    S32 FUN_005a3899(FSFileSpec &file, U32 version, bool isChecked);    // reads it; version 0 has other labels
    S32 FUN_005a43eb(const UString &label, U32 version, U32 &id, UWideString &name);
    S32 FUN_005a446f(const UString &label, U32 version, U32 &id, UWideString &name);
    S32 FUN_005a4546(const UString &label, U32 version, U32 &id, UWideString &name);
    S32 FUN_005a4845(std::vector<UString> &names, U32 version, std::vector<UWideString> &texts);
    S32 FUN_005a506b(std::vector<UString> &names, U32 version, std::vector<UWideString> &texts);
    void FUN_005a4f23();                                        // moves the camera of the test mode
    void FUN_005a437b(EESMEffect *effect, bool isDone);         // the one of the effect that waits is done, or isn't
    U32 FUN_005b47a8() const { return mDialog.size(); }
#ifdef PORT
    // The same on every machine of a network game (kFixCinematicsEndByTicks)
    enum { kMostPlayers = 17 };                                 // as RTSWorld's
    void AddLine(U32 player, bool isCinematic);
    void HasHeard(EEPlayer *player);
    void ForgetLines(bool isCinematic);
    bool HasLines() const;
#endif
    void FUN_005a18d0();                                        // skips the rest of the cinematic
    void FUN_005a1ed2();                                        // a tick
    void FUN_005a45ca();                                        // the next line of the dialogue, or none

    U32 GetTriggerCount() const { return mTriggers.size(); }                        // these four (our names)
    EESMTrigger *GetTriggerAt(U32 place) { return mTriggers[place]; }
    U32 GetAreaCount() const { return mAreas.size(); }
    EESMArea *GetAreaAt(U32 place) { return mAreas[place]; }
    // the same without a look at the end (our names)
    EESMTrigger *GetTrigger(U32 place) const { return mTriggers[place]; }
    EESMCondition *GetCondition(U32 place) const { return mConditions[place]; }
    EESMEffect *GetEffect(U32 place) const { return mEffects[place]; }
    EESMObject *GetScenarioObject(U32 place) const { return mObjects[place]; }
    EESMArea *GetArea(U32 place) const { return mAreas[place]; }
    EESMEffect *GetStartEffect(U32 place) const { return mStartEffects[place]; }
    // what is at a place in a list, NULL past its end
    EESMTrigger *FUN_0057ed54(U32 place)
    {
        EESMTrigger *trigger = NULL;
        if (place < mTriggers.size())
            trigger = mTriggers[place];
        return trigger;
    }
    EESMCondition *FUN_0056d186(U32 place)
    {
        EESMCondition *condition = NULL;
        if (place < mConditions.size())
            condition = mConditions[place];
        return condition;
    }
    EESMEffect *FUN_00573183(U32 place)
    {
        EESMEffect *effect = NULL;
        if (place < mEffects.size())
            effect = mEffects[place];
        return effect;
    }
    EESMObject *FUN_00579460(U32 place)
    {
        EESMObject *object = NULL;
        if (place < mObjects.size())
            object = mObjects[place];
        return object;
    }
    EESMArea *FUN_0056dfb7(U32 place)
    {
        EESMArea *area = NULL;
        if (place < mAreas.size())
            area = mAreas[place];
        return area;
    }

    EECameraWaypoint mCamera;                                   // 8 where it was before a cinematic
    UWideString mUnknownac;                                     // ac
    UWideString mChat;                                          // c0 the last line of it
    std::vector<EESMPreload> mPreloads;                         // d4
    std::vector<EESMTrigger *> mTriggers;                       // e4
    std::vector<EESMCondition *> mConditions;                   // f4
    std::vector<EESMEffect *> mEffects;                         // 104
    std::vector<EESMObject *> mObjects;                         // 114
    std::vector<EESMArea *> mAreas;                             // 124
    std::vector<EESMEffect *> mStartEffects;                    // 134 that go before the first tick
    std::vector<EESMDialogMessage> mDialog;                     // 144
    std::vector<UWideString> mUnknown154;                       // 154
    std::vector<EESMPendingEffect> mPending;                    // 164
    EESMMediaStrings mMedia;                                    // 174
    U32 mUnknown200;                                            // 200 1 once the game is won, 2 lost
    float mCameraZoom;                                          // 204 before the cinematic
    float mUnknown208;                                          // 208
    float mUnknown20c;                                          // 20c
    float mElapsed;                                             // 210 ms
    float mSinceTest;                                           // 214 ms since the triggers were tested
    float mCinematicStart;                                      // 218
    S32 mCameraMode;                                            // 21c before the cinematic
    U32 mLastTriggerID;                                         // 220
    U32 mLastConditionID;                                       // 224
    U32 mLastEffectID;                                          // 228
    U32 mLastObjectID;                                          // 22c
    U32 mLastAreaID;                                            // 230
    bool mUnknown234;                                           // 234
    bool mUnknown235;                                           // 235 it moves the camera itself
    bool mShowsIDs;                                             // 236
    bool mUnknown237;                                           // 237 somebody is speaking
    bool mUnknown238;                                           // 238
#ifdef PORT
    float mFadeStart;                                           // as mElapsed
    U32 mLines[kMostPlayers][2];                   // by player, that they have yet to hear; of a cinematic, too: [1]
#endif
};

ASSERT_SIZE(EEScenarioManager, 0x23c);

#endif
