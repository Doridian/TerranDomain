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
    void FUN_005ad29b(bool isCinematic);                            // does it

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
