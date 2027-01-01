// The Art of Conquest's classes of units in space, and its priest tower (factory aoc:006358b1; names by RTTI).
#ifndef AOC_EEUCSPACESHIP_H
#define AOC_EEUCSPACESHIP_H

#include "../ee/EEPhysicsModel.h"
#include "../ee/EEUCAirplane.h"
#include "../ee/EEUCBasicPriest.h"
#include "../ee/EEUCBuilding.h"
#include "../ee/EEUCHelicopter.h"
#include "../ee/EEUCHelicopterTransport.h"
#include "../ee/EEUCNavalBuilding.h"
#include "../ee/EEUCNavalTransport.h"

// A capital ship or corvette (class type 31). What it has of its own are its states; its height is a helicopter's
class EEUCSpaceship : public EEUCHelicopter {
public:
    EEUCSpaceship(DbObjectRow &row) : EEUCHelicopter(row, EEPhysicsModel::Get(kPhysicsModelSpaceship)) {}
    virtual bool FUN_006264ed() { return false; }
    virtual void FUN_0061ad41(EEComplexUnit *unit);                 // aoc:0061a436
    virtual S32 FUN_0061b677(EEComplexUnit *unit, U32 trigger);     // aoc:0061a59e
    virtual void FUN_00604e69(EEComplexUnit *unit);                 // aoc:0061a5dd
};

// A ship that carries others, and is a carrier of fighters (class type 32)
class EEUCSpaceBuilding : public EEUCNavalBuilding {
public:
    EEUCSpaceBuilding(DbObjectRow &row) : EEUCNavalBuilding(row, EEPhysicsModel::Get(kPhysicsModelSpaceship)) {}
    virtual void FUN_00608392(GE3DPoint &point);                    // aoc:00619fe3
    virtual void FUN_0060839e(GE3DPoint &point, U32 *x, U32 *y);    // aoc:00619ff3
    virtual EEUnit *FUN_0061ed60(S32 x, S32 y, U32 player, bool isPreloading, EEUnit *after);   // aoc:0061a0dd
    virtual EEUnit *FUN_0061eb9d(const GETransformation &transformation, U32 player, bool isPreloading, EEUnit *after); // aoc:0061a0a0
    virtual void FUN_00606844(EEComplexUnit *unit) {}
    virtual bool FUN_00606b3a(EEComplexUnit *unit) { return true; }     // aoc:004b3257
};

// A transport between planets (class type 33)
class EEUCSpaceTransport : public EEUCNavalTransport {
public:
    EEUCSpaceTransport(DbObjectRow &row) : EEUCNavalTransport(row, kPhysicsModelSpaceship) {}
    virtual bool Slot10() { return false; }
    virtual void FUN_00608392(GE3DPoint &point) { EEUnitClass::FUN_00608392(point); }
    virtual void FUN_0060839e(GE3DPoint &point, U32 *x, U32 *y) { EEUnitClass::FUN_0060839e(point, x, y); }
    virtual void FUN_006070b8(EEUnit *unit, std::vector<GE3DPoint> *path, bool isSmoothed)
    {
        EEUnitClass::FUN_006070b8(unit, path, isSmoothed);
    }
    virtual KEPT FUN_00605655(EEComplexUnit *unit, GE3DPoint &point);           // aoc:0061a80d
    virtual void FUN_0061e737(EEUnit *unit, EESoundObject *sound, float *volume, float *pan, float *pitch);     // aoc:0061a81d
    virtual EEUnit *FUN_0061ed60(S32 x, S32 y, U32 player, bool isPreloading, EEUnit *after)
    {
        return EEUnitClass::FUN_0061ed60(x, y, player, isPreloading, after);
    }
    virtual EEUnit *FUN_0061eb9d(const GETransformation &transformation, U32 player, bool isPreloading, EEUnit *after)
    {
        return EEUnitClass::FUN_0061eb9d(transformation, player, isPreloading, after);
    }
    virtual void FUN_0062113b(EEComplexUnit *unit);                 // aoc:0061aa74
    virtual bool FUN_006213d8(EEComplexUnit *unit, float distance) { return EEUnitClass::FUN_006213d8(unit, distance); }
    virtual S32 FUN_0061b677(EEComplexUnit *unit, U32 trigger);     // aoc:0061ab3b
    virtual bool FUN_0060a15b(EEUnit *container, U32 x, U32 y);     // aoc:0061a8aa
};

// A fighter that starts from a space carrier (class type 34)
class EEUCPlanetSpaceship : public EEUCAirplane {
public:
    EEUCPlanetSpaceship(DbObjectRow &row) : EEUCAirplane(row, EEPhysicsModel::Get(kPhysicsModelAirplane)) {}
    virtual void FUN_0061ad41(EEComplexUnit *unit);                 // aoc:00618e34
};

// EEUCBasicPriest's functions for a building (our name): EEUCBuildingAsPriest.cpp
class EEUCBuildingAsPriest : public EEUCBuilding {
public:
    EEUCBuildingAsPriest(DbObjectRow &row, EEPhysicsModel *model) : EEUCBuilding(row, model) {}
    S32 FUN_005ffeea(EEComplexUnit *unit);
    void FUN_005fff1b(EEComplexUnit *unit);
    void FUN_006000c6(EEComplexUnit *unit, EEUnit *target);
    virtual bool Slot10();
    virtual void FUN_0061ad41(EEComplexUnit *unit);
    virtual void FUN_0062113b(EEComplexUnit *unit);
    virtual S32 FUN_0061b677(EEComplexUnit *unit, U32 trigger);
    virtual void FUN_00621605(EEPlayer *player);
    virtual void FUN_00623dff(EEPlayer *player);
    virtual void FUN_00604e69(EEComplexUnit *unit);
    virtual void FUN_00606844(EEComplexUnit *unit);
    virtual bool FUN_00600381(EEComplexUnit *unit, EEUnit *target, bool *isProtected);
    virtual bool CanConvert(EEComplexUnit *unit, EEUnit *target, bool *isProtected)
    {
        return FUN_00600381(unit, target, isProtected);
    }
    virtual S32 GetPowerToConvert(EEComplexUnit *unit) { return FUN_005ffeea(unit); }
};

// A tower that converts (class type 30): a building in most, a priest in what it does
class EEUCBuildingPriest : public EEUCBuildingAsPriest {
public:
    EEUCBuildingPriest(DbObjectRow &row) : EEUCBuildingAsPriest(row, EEPhysicsModel::Get(kPhysicsModelBuilding)) {}
    virtual bool Slot10() { return EEUCBuilding::Slot10(); }
    virtual void FUN_0061ad41(EEComplexUnit *unit);                 // aoc:0061005e
    virtual void FUN_0062113b(EEComplexUnit *unit) { EEUCBuilding::FUN_0062113b(unit); }
    virtual S32 FUN_0061b677(EEComplexUnit *unit, U32 trigger);     // aoc:006100c1
    virtual void FUN_00604e69(EEComplexUnit *unit);                 // aoc:0061010c
    virtual void FUN_00606844(EEComplexUnit *unit) { EEUCBuilding::FUN_00606844(unit); }
};

#endif
