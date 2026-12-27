// EEEffectManager: the effects there are: projectiles, smoke, fire. Each has a
// number, which stays good when it ends. What starts them asks the effect's row
// (its mField_6c) which class to make.
// "Empire Earth\\Graphics Thread\\EEEffectManager.cpp".
#ifndef EE_EEEFFECTMANAGER_H
#define EE_EEEFFECTMANAGER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/FSRestorable.h"
#include "../lle/U2DPoint.h"
#include "../lle/UString.h"
#include "EEGraphicalGoal.h"

#include <map>
#include <vector>

class EEEffect;
class EEGraphicEffect;
class EEComplexUnit;
class EEUnit;
class GE3DLine;
class GE3DPoint;
class GETransformation;

extern U32 DAT_0091941c;                        // how much detail of effects is shown: their mField_e4 is at most this

class EEEffectManager : public FSRestorable {
public:
    EEEffectManager();
    virtual S32 Load(U32 major, U32 minor, FSFile *file);
    virtual S32 RepairPointers(U32 major, U32 minor);
    virtual S32 Save(U32 major, U32 minor, FSFile *file);
    virtual ~EEEffectManager();
    virtual void FUN_004fc92e(EEUnit *unit, EEUnit *other);     // another in the place of a unit

    void FUN_004fbe75();                                // ends them all
    void FUN_004fc94e();                                // a tick
    void FUN_004fc9c7(S32 left, S32 top, S32 right, S32 bottom);    // the ground there has changed, for each of them
    EEEffect *FUN_004fbe3e(U32 effect);                 // by its id, or NULL
    S32 FUN_004fbeb2(U32 effect);                       // ends one, in the next tick
    S32 FUN_004fae07(EEUnit *unit, EEGraphicEffect *effect, U32 *id, bool keepsUnit, U32 weapon, U32 queue);     // starts one at a unit
    S32 FUN_004fb4df(EEComplexUnit *unit, EEUnit *target, EEGraphicEffect *effect, U32 *id);    // from one to another
    S32 FUN_004fb6d4(EEUnit *unit, const GE3DPoint &target, EEGraphicEffect *effect, U32 *id, U32 queue);  // to a place
    S32 FUN_004fb842(const GE3DPoint &location, EEGraphicEffect *effect, U32 *id);              // at a place
    S32 FUN_004fbd2a(const std::vector<U2DPoint<S32> > &tiles, EEGraphicEffect *effect, U32 *id);      // on some tiles
    S32 FUN_004fbb11(const GETransformation &location, EEGraphicEffect *effect, U32 *id);
    S32 FUN_004fbc68(const GE3DPoint &from, const GE3DPoint &to, EEGraphicEffect *effect, U32 *id);    // from place to place
    S32 FUN_004fbb82(const GE3DLine &line, EEGraphicEffect *effect, U32 *id);   // from a place, with a velocity

private:
    void FUN_004fadab(EEEffect *effect, bool isNew);    // adds one, with a new number or its own
    S32 FUN_004fbdba();                                 // ends those that are to be
    void FUN_004fc7ce(EEEffect *effect);                // takes one out of the list

    std::map<U32, EEEffect *> mEffects;                 // 4  by their numbers
    std::vector<U32> mEnding;                           // 10 the numbers of those to be ended
    EEEffect *mFirst;                                   // 20 the head of the list of them
    EEGraphicalGoalManager mGoals;                      // 24

    static UString DAT_008d26a8;
    static U32 DAT_008d26b8;                            // the last number given
    static const U32 DAT_0082c234;                      // no number: 0
};

ASSERT_SIZE(EEEffectManager, 0x34);

#endif
