// EEPhysicsModel: how one kind of unit moves; one object of each subclass
// serves every unit. "Physics Thread\EEPhysicsModel.cpp" (the file's name is a
// guess). docs/PATHFINDING.md has what it does.
#ifndef EE_EEPHYSICSMODEL_H
#define EE_EEPHYSICSMODEL_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"

class EEComplexUnit;
class GE3DPoint;
class GEVector;

// where each subclass's object is
enum {
    kPhysicsModelLand,
    kPhysicsModelAirplane,
    kPhysicsModelHelicopter,
    kPhysicsModelHovercraft,
    kPhysicsModelNaval,
    kPhysicsModelSubmergedNaval,
    kPhysicsModelProjectile,
    kPhysicsModelMissile,
    kPhysicsModelBuilding,
    kPhysicsModelSeaAnimal,
    kPhysicsModelAirAnimal,
#ifdef PORT
    kPhysicsModelSpaceship,             // The Art of Conquest's
#endif
    kPhysicsModelCount
};

// what a unit does (EEComplexUnit::mCurrentPhysicsAction), and which function does it
enum {
    kPhysicsActionMove,                 // FUN_0054d7ae
    kPhysicsAction1,                    // FUN_0054da82
    kPhysicsAction2,                    // FUN_0054ddff
    kPhysicsAction3,                    // FUN_005488d1
    kPhysicsAction4,                    // FUN_0054de35
    kPhysicsAction5,                    // FUN_0054e0f1
    kPhysicsActionNone                  // only collides
};

// what a speed is to do: what FUN_00548645 and the two after it answer
enum {
    kPhysicsKeep = 2,
    kPhysicsFaster,
    kPhysicsSlower
};

class EEPhysicsModel {
public:
    virtual ~EEPhysicsModel() {}
    virtual void FUN_0054d7ae(EEComplexUnit *unit) {}
    virtual void FUN_0054c45c(EEComplexUnit *unit) {}
    virtual void FUN_00549a08(EEComplexUnit *unit);
    virtual void FUN_0054da82(EEComplexUnit *unit) {}
    virtual void FUN_005481a6(EEComplexUnit *unit, const GE3DPoint &from, const GE3DPoint &to, float distance,
                              float &velocity, float &pitch);
    virtual void FUN_005480a2(EEComplexUnit *unit, float pitch, float newPitch, float &velocity, float &result);
    virtual void FUN_005484d9(EEComplexUnit *unit, const GE3DPoint &from, const GE3DPoint &to, float &left,
                              float &velocity, float &yaw, bool isSideways);
    virtual KEPT FUN_0054858e(EEComplexUnit *unit, float distance, float angle);
    virtual S32 FUN_00548645(EEComplexUnit *unit, float distance, float angle);
    virtual S32 FUN_0054f7c7(EEComplexUnit *unit, float velocity, float angle);
    virtual S32 Slot2c(EEComplexUnit *unit, float velocity, float angle);
    virtual void FUN_0054ddff(EEComplexUnit *unit) {}
    virtual void FUN_005488d1(EEComplexUnit *unit);
    virtual void FUN_005498c4(EEComplexUnit *unit);
    virtual bool FUN_00549179(EEComplexUnit *unit, EEComplexUnit *other);
    virtual bool FUN_00548a3c(EEComplexUnit *unit, EEComplexUnit *other);
#ifdef PORT
    static bool IsFarFromItsGoal(EEComplexUnit *unit);
#endif
    virtual void FUN_0054d136(EEComplexUnit *unit) {}
    virtual void FUN_00549e61(EEComplexUnit *unit);
    virtual void FUN_0054de35(EEComplexUnit *unit) {}
    virtual void FUN_0054e0f1(EEComplexUnit *unit) {}
    virtual bool FUN_00549ff3(EEComplexUnit *unit, const GEVector &offset, GE3DPoint &location, float &yaw);

    static EEPhysicsModel *Get(S32 model) { return DAT_00919bd0[model]; }
    static void FUN_00547f3d();                                     // makes them all
    static void FUN_005488af();                                     // deletes them
    void FUN_00549f82(EEComplexUnit *unit);                         // a tick of a unit

    static EEPhysicsModel *DAT_00919bd0[kPhysicsModelCount];

protected:
    void FUN_00548266(EEComplexUnit *unit, float from, float to, float &left, float &velocity, float &yaw,
                      bool isSideways);
    void FUN_00548920(EEComplexUnit *unit, float &velocity, float &yaw);
};

ASSERT_SIZE(EEPhysicsModel, 4);

#endif
