// EESMEffect: one thing that a scenario's trigger does. (From RTTI. The names of fields are
// tools/scn.py's, from what the code does with them.)
#ifndef EE_EESMEFFECT_H
#define EE_EESMEFFECT_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UWideString.h"

#include <map>
#include <vector>

class FSFile;

// EESMEffect::mKind (our names)
enum {
    kEffectObject = 1,
    kEffectPlayer = 2,
    kEffectTrigger = 3,
    kEffectText = 4,
    kEffectWorld = 5,
    kEffectComputer = 6
};


const U32 kChangesProperty = 8;           // an EESMEffect::mObjectAction (our name)

class EESMEffect {
public:
    EESMEffect();
    ~EESMEffect();
    virtual S32 Load(U32 major, U32 minor, FSFile *file);
    virtual void FUN_005aedca(std::map<U32, U32> &places);    // areas have moved in their list
    virtual void FUN_005aeb75(U32 area, U32 other);                 // two changed places, or one is gone (-1)
    virtual void FUN_005aee0e(std::map<U32, U32> &places);    // the same for objects
    virtual void FUN_005aec46(U32 object, U32 other);
    virtual void FUN_005aee85(std::map<U32, U32> &places);    // and for triggers
    virtual void FUN_005aed8b(U32 trigger, U32 other);
    virtual S32 Save(U32 major, U32 minor, FSFile *file);

    std::vector<U32> mObjects;                  // 4
    void FUN_005ab388();                                            // empties it
    void FUN_005ac31b(const EESMEffect *other);                     // copies it, but for three of its fields
    void FUN_005ad29b(bool isCinematic);                            // does it
    // changes something of a player: how is 0 set, 1 add, 2 take away
    void FUN_005ac7f5(S32 player, U32 what, U32 how, S32 amount);
    void FUN_005b007c();                                            // moves the camera
    // what it does to computer players: 005ac03f, 005ab8be and 005ab55d give their combat manager orders
    void FUN_005ac03f();
    void FUN_005ab8be();
    void FUN_005ab55d();
    void FUN_005248d4() {}                                          // nothing: its code is EEPlayerOptions'
    void FUN_005b16ef();                                            // what they do and don't do at all
    void FUN_005b0581();
    void FUN_005b152a();                                            // the units they like best
    // what it does to objects
    void FUN_005ac64e();                                            // names them
    void FUN_005acc11();                                            // gives them to another player
    void FUN_005acd49();                                            // makes new ones
    void FUN_005aee9a();                                            // turns them
    void FUN_005af0bb(bool stops);                                  // stops them, and what they do on their own; or not
    void FUN_005af26f(bool isSeen);                                 // they die, or are only taken away
    void FUN_005b1f5b();
    void FUN_005b32cb();
    void FUN_005b1826();
    void FUN_005b1b4c();
#ifdef PORT
    UWideString GetFilledText() const;          // mText with the numbers it names. The Art of Conquest's, aoc:005bef17
#endif
    KEPT GetUnknown110() const { return mUnknown110; }             // (our name)
    const UWideString &FUN_005b4fac() const { return mUnknown8c; }

    UWideString mName;                          // 14
    UWideString mUnknown28;                     // 28
    UWideString mUnknown3c;                     // 3c
    UWideString mText;                          // 50
    UWideString mUnknown64;                     // 64
    UWideString mUnknown78;                     // 78
    UWideString mUnknown8c;                     // 8c
    UWideString mSound;                         // a0
    UWideString mObjective;                     // b4
    U32 mUnknownc8;                             // c8
    U32 mUnknowncc;                             // cc
    U32 mUnknownd0;                             // d0
    U32 mUnknownd4;                             // d4
    U32 mUnknownd8;                             // d8
    U32 mPlayers;                               // dc
    U32 mUnknowne0;                             // e0
    U32 mComputerAction;                        // e4
    U32 mUnknowne8;                             // e8
    U32 mUnknownec;                             // ec
    U32 mTextAction;                            // f0
    U32 mUnknownf4;                             // f4
    U32 mPlayerAction;                          // f8
    U32 mTriggerAction;                         // fc
    U32 mKind;                                  // 100
    U32 mObjectAction;                          // 104
    U32 mUnknown108;                            // 108
    S32 mTech;                                  // 10c
    float mUnknown110;                          // 110
    S32 mUnknown114;                            // 114
    S32 mUnknown118;                            // 118
    S32 mUnknown11c;                            // 11c
    U32 mArea120;                               // 120
    U32 mObject124;                             // 124
    U32 mUnknown128;                            // 128
    U32 mArea12c;                               // 12c
    U32 mObject130;                             // 130
    U32 mUnknown134;                            // 134
    U32 mUnknown138;                            // 138
    U32 mWorldAction;                           // 13c
    U32 mTextSeconds;                           // 140
    U32 mObjectiveList;                         // 144
    U32 mUnknown148;                            // 148
    U32 mUnknown14c;                            // 14c
    U32 mUnknown150;                            // 150
    U32 mUnknown154;                            // 154
    U32 mObject;                                // 158
    U32 mUnknown15c;                            // 15c
    U32 mUnknown160;                            // 160
    U32 mArea164;                               // 164
    U32 mObject168;                             // 168
    U32 mUnknown16c;                            // 16c
    U32 mUnknown170;                            // 170
    U32 mUnknown174;                            // 174
    U32 mArea178;                               // 178
    U32 mObject17c;                             // 17c
    U32 mTrigger;                               // 180
    U32 mID;                                    // 184
    bool mUnknown188;                           // 188
    bool mUnknown189;                           // 189
    bool mUnknown18a;                           // 18a
    bool mUnknown18b;                           // 18b
    bool mUnknown18c;                           // 18c
    bool mUnknown18d;                           // 18d
    bool mClearsList;                           // 18e
    bool mUnknown18f;                           // 18f
    bool mUnknown190;                           // 190
    bool mUnknown191;                           // 191
    bool mUnknown192;                           // 192
    bool mUnknown193;                           // 193
};

ASSERT_SIZE(EESMEffect, 0x194);

#endif
