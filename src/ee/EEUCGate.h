// EEUCGate: a gate (class type 25).
#ifndef EE_EEUCGATE_H
#define EE_EEUCGATE_H

#include "EEUCBuilding.h"
#include "EEPhysicsModel.h"

// Which way a gate's five parts lie: the first is the least of these
enum {
    kGateAlongX = 1,
    kGateAlongY,
    kGateDownwards,                 // x more, y less
    kGateUpwards
};

const U32 kGateParts = 5;

class EEUCGate : public EEUCBuilding {
public:
    EEUCGate(DbObjectRow &row) : EEUCBuilding(row, EEPhysicsModel::Get(kPhysicsModelBuilding)) {}
    bool FUN_00414bea(EEComplexUnit *unit);                 // whether it is one of the last two parts, which never open
    bool FUN_00414c14(EEComplexUnit *unit);                 // whether it is the last but one
    EEComplexUnit *FUN_00602af1(EEComplexUnit *unit, S32 part);     // one of the five, from the middle one
    bool FUN_00602d70(EEComplexUnit *unit);                 // whether an enemy of a certain set is at it
    bool FUN_00602ecd(EEComplexUnit *unit);                 // or a friend that goes on land, too
    EEComplexUnit *FUN_006030ea(EEComplexUnit *unit);       // the last part but one
    EEComplexUnit *FUN_0060310e(EEComplexUnit *unit);       // the last part of a gate
    EEComplexUnit *FUN_006030fc(EEComplexUnit *unit);
    EEComplexUnit *FUN_00603123(EEComplexUnit *unit);
    virtual void FUN_00601fc5(EEUnit *gate, EEUnit *unit);
    virtual EEUnit *FUN_0061ed60(S32 x, S32 y, U32 player, bool isPreloading, EEUnit *after);
    virtual EEUnit *FUN_0061eb9d(const GETransformation &transformation, U32 player, bool isPreloading, EEUnit *after);
    virtual void FUN_00620a1c(EEUnit *unit, std::vector<U2DPoint<S32> > *tiles, bool isPastWalls, bool add);
    virtual bool FUN_00602d37(EEUnit *unit);
    virtual void FUN_0061ad41(EEComplexUnit *unit);
    virtual void FUN_0062113b(EEComplexUnit *unit);
    virtual S32 FUN_0061b677(EEComplexUnit *unit, U32 trigger);
    virtual void FUN_00604e69(EEComplexUnit *unit);
};

ASSERT_SIZE(EEUCGate, 0x628);

// Walls that can become a gate are marked with its colour and direction
bool FUN_006028df(EEUnit *unit, S32 direction, U32 set, std::vector<EEUnit *> &units);   // whether they can, with the unit in the middle
EEComplexUnit *FUN_006029a9(EEComplexUnit *unit);           // the first part
EEUnit *FUN_006029bc(std::vector<EEUnit *> &units);   // the one in the middle
S32 FUN_006029ef(GETransformation &place, S32 direction, S32 part);     // turns a part; its animation
void FUN_00602b38(const U2DPoint<S32> &middle, S32 direction, std::vector<U2DPoint<S32> > &tiles);  // the five tiles
bool FUN_00603069(const U2DPoint<S32> &tile, U32 &direction);           // that of the marked wall there; false without
void FUN_00603135(EEPlayer *player, U32 set);               // unmarks them
void FUN_0060331e(EEPlayer *player, U32 set);               // marks them
bool FUN_006036c7(const std::vector<U2DPoint<S32> > &tiles);            // whether the ground is flat enough

#endif
