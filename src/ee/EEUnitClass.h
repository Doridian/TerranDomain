// EEUnitClass: a kind of unit, made from a row of dbobjects. What its units do
// in each state of their unit AI is here and in its subclasses, one for each
// kind of movement or purpose (EEUC*.h); mClassType says which.
//
// A field from the row has the row's name (config/dat/fields.tsv), any other
// is mUnknown<offset>. The numbers at the right are the offsets.
#ifndef EE_EEUNITCLASS_H
#define EE_EEUNITCLASS_H

#include "../common/Edition.h"
#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/U2DPoint.h"
#include "../lle/UReferenceCounter.h"
#include "../lle/UString.h"
#include "EEUnitAction.h"

#include <vector>

class EEAIContinent;
class EEButtonObject;
class EEComplexUnit;
class EEGraphicEffect;
class EEGraphicObject;
class EEMap;
class EEPhysicsModel;
class EEPlayer;
class EESoundObject;
class EEUCUpgradeTable;
class EEUnit;
class EEUnitBehavior;
class EEUnitGoal;
class GE3DPoint;
class GETerrainMesh;
class GETransformation;
struct DbObjectRow;
struct Passable_0061e60c;

#ifdef PORT
const S32 kUnitClassRoom = 871;                  // kUnitClassCount is in Edition.h: more in The Art of Conquest
#else
const S32 kUnitClassCount = 768;
const S32 kUnitClassRoom = kUnitClassCount;
#endif
const S32 kNoTechnology = 100000;                // in place of a dbtechtree.id

// units by dbobjects.index (our names)
enum {
    kUnitFarm = 42,
    kUnitAirport = 66,
    kUnitSiegeTower = 103,                             // these two unload anywhere
    kUnitHeavySiegeTower = 308,
    kUnitPathPoint = 223,                              // a simple unit that's made as a complex one
    kUnitAirportPart = 240
};

// Whether a dbobjects.index is a farm; The Art of Conquest has robotic ones as well (our name)
#ifdef PORT
#define IS_FARM(index) ((index) == kUnitFarm || (index) == 826)
#else
#define IS_FARM(index) ((index) == kUnitFarm)
#endif

// dbobjects.class_type: which subclass is made
enum {
    kClassAmbient,
    kClassResource,
    kClassBuilding,
    kClassAirplane,
    kClassNaval,
    kClassLand,
    kClassLandCitizen,
    kClassHelicopter,
    kClassLand8,                       // an EEUCLand, too
    kClassProjectile,
    kClassSubmergedNaval,
    kClassBomb,
    kClassMissile,
    kClassLandPriest,
    kClassNavalPriest,
    kClassLand15,                       // an EEUCLand, too
    kClassLandTransport,
    kClassHelicopterTransport,
    kClassNavalTransport,
    kClassBuilding19,                  // an EEUCBuilding, too
    kClassTorpedo,
    kClassNavalBuilding,
    kClassNavalCitizen,
    kClassLandMilitaryHero,
    kClassMiningBuilding,
    kClassGate,
    kClassHelicopterPriest,
    kClassSeaAnimal,
    kClassAirAnimal,
    kClassFortress,
#ifdef PORT
    kClassPriestTower,                  // The Art of Conquest's, after its units (our names)
    kClassCapitalShip,
    kClassSpaceCarrier,
    kClassSpaceTransport,
    kClassSpaceFighter,
    kClassTypeRoom                      // kClassTypeCount is in Edition.h
#else
    kClassTypeCount,
    kClassTypeRoom = kClassTypeCount
#endif
};

// EEUnitClass::mTerrain
enum {
    kUnitInAir = 1,
    kUnitOnLand = 2,
    kUnitOnWater = 4,
    kUnitInSpace = 8                    // in The Art of Conquest
};

// EEUnitClass::mField_344 of planes: what they land on. The Art of Conquest adds navy yards and space carriers
#ifdef PORT
inline bool IsCarrierKind(S32 kind) { return kind == 2 || kind == 4; }      // (our names)
inline bool IsAirportKind(S32 kind) { return kind == 1 || kind == 3; }
// classes that it treats alike: planes, and the buildings that move
inline bool IsPlaneClass(S32 classType) { return classType == kClassAirplane || classType == kClassSpaceFighter; }
inline bool IsShipClass(S32 classType) { return classType == kClassNavalBuilding || classType == kClassSpaceCarrier; }
#else
#define IsPlaneClass(classType) ((classType) == kClassAirplane)
#define IsShipClass(classType) ((classType) == kClassNavalBuilding)
#define IsCarrierKind(kind) ((kind) == 2)
#define IsAirportKind(kind) ((kind) == 1)
#endif

// EEUnitClass::mField_bc: how many weapons there are (named by the same check as
// GetWeapon)
enum { keeucwTotal = 6 };

// What armour is against: mArmor's.
enum {
    kArmorShock,
    kArmorArrow,
    kArmorPierce,
    kArmorGun,
    kArmorLaser,
    kArmorMissile,
    kArmorCount
};

class EEUnitClass : public UReferenceCounter {
public:
    EEUnitClass(S32 isComplex, DbObjectRow &row, EEPhysicsModel *physicsModel);
    virtual ~EEUnitClass();
    KEPT GetField_3a0() const { return mField_3a0; }
    KEPT GetField_39c() const { return mField_39c; }
    KEPT GetField_3a8() const { return mField_3a8; }
    virtual void FUN_00608392(GE3DPoint &point);
    virtual void FUN_0060839e(GE3DPoint &point, U32 *x, U32 *y);    // the tile below a point, seen from the camera
    virtual void FUN_006070b8(EEUnit *unit, std::vector<GE3DPoint> *path, bool); // smooths a path
    virtual bool Slot10();
    virtual void Slot14(EEUnit *container, EEUnit *unit);
    virtual void FUN_00601e22(EEUnit *container, EEUnit *unit);
    virtual void Slot1c(EEUnit *container, EEUnit *unit);
    virtual void FUN_00601fc5(EEUnit *gate, EEUnit *unit);
    virtual KEPT FUN_00605655(EEComplexUnit *unit, GE3DPoint &point); // the height it should have there
    virtual void FUN_0061e60c(EEUnit *unit, Passable_0061e60c &passable); // what kinds of tiles it can be on
    virtual void FUN_0061e737(EEUnit *unit, EESoundObject *sound, float *volume, float *pan, float *pitch);
    virtual EEUnit *FUN_0061ed60(S32 x, S32 y, U32 player, bool isPreloading, EEUnit *after); // makes a unit
    virtual EEUnit *FUN_0061eb9d(const GETransformation &transformation, U32 player, bool isPreloading, EEUnit *after); // makes a unit
    virtual EEUnit *FUN_0061e7ba(EEPlayer *player, U32 x, U32 y, EEMap *map, float yaw); // makes a unit; map may be NULL
    virtual EEUnit *FUN_0061e99b(EEPlayer *player, float x, float y, EEMap *map, float yaw); // the same
    virtual void FUN_00620687(EEComplexUnit *unit);
    virtual void FUN_00620a1c(EEUnit *unit, std::vector<U2DPoint<S32> > *tiles, bool isPastWalls, bool add); // the tiles around it
    virtual bool Slot48();
    virtual bool Slot4c(EEUnit *unit);
    virtual void Slot50(EEUnit *unit);
    virtual bool Slot54();
    virtual bool FUN_00602d37(EEUnit *unit);
    virtual bool FUN_006264ed();
    virtual bool FUN_0062646d();
    virtual bool FUN_00626487(EEUnit *unit);
    virtual bool FUN_00605664();
    virtual S32 FUN_00605692();
    virtual S32 FUN_006264c1();
    virtual void FUN_0061ad41(EEComplexUnit *unit);                 // enters its state
    virtual void FUN_0062113b(EEComplexUnit *unit);                 // starts a unit
    virtual void FUN_006211d7(EEUnit *unit);                        // starts a simple unit
    virtual void FUN_006211ec(EEUnit *unit);                        // into the map's region
    virtual void FUN_00621259(EEUnit *unit);                        // into its tile's list
    virtual bool FUN_006213d8(EEComplexUnit *unit, float distance);   // whether it's at its waypoint
    virtual void FUN_006058a0(EEUnit *unit);
    virtual void FUN_00622544(EEUnit *unit);                        // out of the map's region
    virtual void FUN_006225d3(EEUnit *unit);                        // out of its tile's list
    virtual void FUN_0062371e(EEComplexUnit *unit);
    virtual S32 FUN_0061b677(EEComplexUnit *unit, U32 trigger);    // whether a trigger of its state is true
    virtual void FUN_00621544(EEPlayer *player);
    virtual void FUN_00621605(EEPlayer *player);                    // loads its media
    virtual bool FUN_00606109(EEComplexUnit *unit, const GE3DPoint &target);
    virtual void FUN_00623d3e(EEPlayer *player);
    virtual void FUN_00623dff(EEPlayer *player);                    // lets go of its media
    virtual void FUN_00604e69(EEComplexUnit *unit);                 // each tick
    virtual void FUN_00606844(EEComplexUnit *unit);
    virtual S32 FUN_0062462b(EEComplexUnit *unit);                  // its model's next frame: how many have passed
    virtual void FUN_00620122(EEUnit *unit);                        // it dies
    virtual void FUN_00620207(EEComplexUnit *unit);
    virtual void FUN_00620c31(EEComplexUnit *unit);                 // state GetNextMoveWaypoint
    virtual void FUN_00621019(EEComplexUnit *unit);
    virtual void FUN_006222a8(EEComplexUnit *unit);                 // state FindPath
    virtual void FUN_006225e7(EEComplexUnit *unit);                 // state RepathAroundObstacle
    virtual void FUN_00623450(EEComplexUnit *unit);

    bool FUN_00404aee();                                            // whether it is a building to store at
    static void FUN_0062188d();                                     // makes them all
    static void FUN_0062251a(EEUnitClass *unitClass);
    bool FUN_00404b37() const                                       // whether its units carry others
    {
        return mClassType == kClassLandTransport || mClassType == kClassHelicopterTransport
#ifdef PORT
            || mClassType == kClassNavalTransport || mClassType == kClassFortress
            || mClassType == kClassSpaceTransport;
#else
            || mClassType == kClassNavalTransport || mClassType == kClassFortress;
#endif
    }
    bool FUN_0061e45d(U32 flag);
    void FUN_006238f3(EEComplexUnit *unit);                         // leaves its mField_384
    static EEUnitClass *FUN_005e7c16(S32 index) { return DAT_009418a0[index]; }
    void FUN_0061e11c(EEComplexUnit *unit);                         // the unit fires
    bool FUN_0061fc51(EEComplexUnit *unit, EEUnit *target, bool);   // whether the unit can fire that way
    bool FUN_0061fcaf(EEComplexUnit *unit, const GE3DPoint &target, bool);
    bool FUN_0061ac11(EEComplexUnit *unit, EEUnitGoal *goal);       // looks for a new target: whether it has one
    static bool FUN_0061c251(EEComplexUnit *unit);                  // whether one of its orders is to go, whatever comes
    bool FUN_00620a68(EEComplexUnit *unit, PASSED distance, EEComplexUnit *&found);  // finds one near it to heal
    void FUN_006220e8(EEComplexUnit *unit);
    EEUnitAction *FUN_00622017(U32 state);                          // NULL without
    void FUN_00622501();                                            // one of its units is gone

    // adds a waypoint above the ground; isForced takes the closest tile if there's none there
    void FUN_0061d72c(EEComplexUnit *unit, float x, float y, float height, bool isForced);
    void FUN_0061d80b(GETerrainMesh &terrain, U32 x, U32 y, float &z);  // levels the ground for a building: z on it
    // hurts what is in the radius, but not the target
    void FUN_0061dae6(EEComplexUnit *unit, float radius, float attack, S32 ammoType, S32 weapon, EEUnit *target);
    void FUN_0061de61(EEComplexUnit *unit, EEUnit *target);         // hurts the target, and what's around it
    bool FUN_0061e3e7(EEUnitClass *unitClass);                      // whether it can be loaded into one
    KEPT FUN_0061e500(EEComplexUnit *unit, EEComplexUnit *target);        // the damage's factor for how high they are
    void FUN_0061efd9(EEUnit *granary, EEPlayer *player);           // makes the farms around it
    void FUN_0061f0de(EEComplexUnit *unit, EEPlayer *player, bool isPreloading);    // makes an airport's other parts
    // level the ground for an airport, one for each direction
    static void FUN_0061f2c1(EEComplexUnit *unit);
    static void FUN_0061f3b6(EEComplexUnit *unit);
    static void FUN_0061f4a4(EEComplexUnit *unit);
    static void FUN_0061f59a(EEComplexUnit *unit);
    static void FUN_0061f68f();                                     // lets go of them all
    EEComplexUnit *FUN_0061f6a4(EEComplexUnit *projectile);         // what it hits, or NULL
    bool FUN_0061fee0(EEComplexUnit *unit, const GE3DPoint &target, bool isAnywhere);   // whether its turrets point there
#ifdef PORT
    // fires its mField_dc, or the one given
    void FUN_0062028b(EEComplexUnit *unit, EEUnit *target, const GE3DPoint &location, EEComplexUnit *carried = NULL);
    void LaunchMissile(EEComplexUnit *base);                        // one that it carries. aoc:0060e50c (our name)
#else
    void FUN_0062028b(EEComplexUnit *unit, EEUnit *target, const GE3DPoint &location);  // fires its mField_dc
#endif
    void FUN_00620830(EEComplexUnit *unit);                         // ripples on the water
    EEAIContinent *FUN_00620b3a(EEUnit *unit, EEUnit *other);       // the land next to a unit, other's if it's on some
    U32 FUN_00620eed();                                             // how many queues of orders its units have
    static void FUN_00620f1e(S32 set, std::vector<EEUnitClass *> &classes); // those in a set
    bool FUN_00620f6b(U32 unitClass);                               // whether both are of the same few
    void FUN_00621277(EEComplexUnit *unit, const GE3DPoint &from, const GE3DPoint &to, bool isForced);  // waypoints on the way
    void FUN_00622050(EEComplexUnit *unit);                         // turns its turrets back
    static void FUN_006225b1(U32 index);
    void FUN_00623a53(EEComplexUnit *unit, EEUnit *target, const GE3DPoint &location);  // the same from a turret
    void FUN_0062405b(EEComplexUnit *unit, S32 passed, U32 frame);  // fires at the animation's frame
    void FUN_006048ab(EEComplexUnit *unit);                         // empty
    void FUN_006240d8(EEComplexUnit *unit);                         // whether a cloaked unit can be seen
    void FUN_0062428c(EEComplexUnit *unit);                         // turns its turrets to the target
    void FUN_00624ced(EEComplexUnit *unit);
    void FUN_00624d47(EEComplexUnit *unit);                         // now and then ripples
    void FUN_00624df8(EEComplexUnit *unit);                         // a tick of a building
    void FUN_006256fb(EEComplexUnit *unit);                         // a tick of what moves
    void FUN_00625842(EEComplexUnit *unit);                         // how much of a cloaked unit is seen
    void FUN_00625904(EEComplexUnit *unit);                         // moves its sound along
    void FUN_00625a31(EEComplexUnit *unit);                         // heals those in it
    void FUN_00625b47(EEComplexUnit *unit);                         // heals itself

    EEGraphicEffect *GetField_24c() const { return mField_24c; }
    EEGraphicEffect *GetField_260() const { return mField_260; }
    EEGraphicEffect *GetField_250() const { return mField_250; }
    const UString &FUN_004973e0() const { return mName; }
    S32 GetTech() const { return mTech; }
    EEUCUpgradeTable *GetUpgradeTable() const { return mUpgrade; }  // (our name)
    S32 GetNameString() const { return mNameString; }               // (our name)
    U32 GetIndex() const { return mIndex; }
    S32 GetField_348() const { return mField_348; }                 // (our name)
    bool IsCarrier() const { return mIndex == 126 || mIndex == 127; }       // (our name)
#ifdef PORT
    bool HoldsPlanes() const;                                       // an airport or a carrier (our name)
    // what a priest does (our names): EEUCBasicPriest's functions, for The Art of Conquest's towers, too
    virtual bool CanConvert(EEComplexUnit *unit, EEUnit *target, bool *isProtected) { return false; }
    virtual S32 GetPowerToConvert(EEComplexUnit *unit) { return 0; }
#endif
    const float &GetMinRange() const { return mMinRange; }
    bool GetIsBelow() const                                         // whether its units are under water
    {
        return mClassType == kClassSubmergedNaval || mClassType == kClassSeaAnimal;
    }
    KEPT GetInnerCollisionSphere() const { return mInnerCollisionSphere; }
    U32 GetWeapon() const { return mField_bc; }     // named by a check in EEUGAttackUnit.cpp
    KEPT GetField_e8() const { return mField_e8; }
    bool GetField_1c8() const { return mField_1c8; }
    bool GetField_1c9() const { return mField_1c9; }
    KEPT GetField_1cc() const { return mField_1cc; }
    KEPT GetField_1d4() const { return mField_1d4; }
    KEPT GetField_2c8() const { return mField_2c8; }
    KEPT GetField_358() const { return mField_358; }
    KEPT GetField_b0() const { return mField_b0; }
    KEPT GetField_1f4() const { return mField_1f4; }
    KEPT GetField_1fc() const { return mField_1fc; }
    KEPT GetRange() const { return mRange; }
    KEPT GetAreaEffect() const { return mAreaEffect; }
    KEPT GetLineOfSight() const { return mLineOfSight; }
    KEPT GetAcceleration() const { return mAcceleration; }
    KEPT GetSpeed() const { return mSpeed; }
    S32 GetAttack() const { return mAttack; }                       // from here our names
    S32 GetReloadTime() const { return mReloadTime; }
    KEPT GetField_360() const { return mField_360; }
    S32 GetHitPoints() const { return mHitPoints; }
    S32 GetFlightTime() const { return mFlightTime; }
#ifdef PORT
    bool MakeForFree(EEComplexUnit *unit, EEUnitClass *unitClass);      // one more for its player, out of a building
    static void FadeInSpace(EEComplexUnit *unit);       // what fell off a planet, as The Art of Conquest shows it
#endif
    U32 GetAmmunition() const { return mAmmunition; }          // (our name)
    S32 GetLeadership() const { return mLeadership; }
    S32 GetField_38c() const { return mField_38c; }
    S32 GetArmor(U32 kind) const { return mArmor[kind]; }
    KEPT GetAngularAcceleration() const { return mAngularAcceleration; }
    KEPT GetMaxAngularVelocity() const { return mMaxAngularVelocity; }
    KEPT GetTurretMaxAngularVelocity() const { return mTurretMaxAngularVelocity; }
    KEPT GetField_240() const { return mField_240; }
    KEPT GetOuterCollisionSphere() const { return mOuterCollisionSphere; }
    S32 GetClassType() const { return mClassType; }
    S32 GetFamily() const { return mFamily; }
    S32 GetAmmoType() const { return mAmmoType; }                   // (our name)
    bool FUN_00409835(U32 index) const                              // whether it's made against a class
    {
        S32 kind = DAT_009418a0[index]->mField_224;

        return kind != 0 && (kind == mField_228 || kind == mField_22c || kind == mField_230);
    }
    S32 GetEpoch() const { return mEpoch; }
    S32 GetField_224() const { return mField_224; }
    bool GetUnknown623() const { return mUnknown623; }
    bool GetField_3af() const { return mField_3af; }
    S32 GetField_194() const { return mField_194; }
    S32 GetField_344() const { return mField_344; }
    bool GetIsCitizen() const { return mClassType == kClassLandCitizen || mClassType == kClassNavalCitizen; }
    bool GetIsPriest() const
    {
#ifdef PORT
        return mClassType == kClassLandPriest || mClassType == kClassNavalPriest || mClassType == kClassHelicopterPriest
            || mClassType == kClassPriestTower;
#else
        return mClassType == kClassLandPriest || mClassType == kClassNavalPriest || mClassType == kClassHelicopterPriest;
#endif
    }
    EEUnitBehavior *GetBehavior() const { return mBehavior; }
    KEPT GetConversionPercent() const { return mConversionPercent; }
    KEPT GetUnknown444() const { return mUnknown444; }
    KEPT GetUnknown44c() const { return mUnknown44c; }
    KEPT GetUnknown428() const { return mUnknown428; }
    S32 GetField_2f0(S32 index) const { return index < 4 ? mField_2f0[index] : 0; }

    bool IsGranary() const { return mIndex == 698 || mIndex == 52; }    // (our name)

    static EEUnitClass *Get(S32 index)              // NULL without; there's no number 0 (our name)
    {
        return index > 0 && index < (S32)kUnitClassCount ? DAT_009418a0[index] : NULL;
    }
    static std::vector<U32> GetAll() { return DAT_00941890; }      // sorted by name (our name)
    static bool GetExists(U32 index) { return index < kUnitClassCount && DAT_009418a0[index] != NULL; }
    void FUN_00623cc5();                                        // lets go of what it has loaded
    bool FUN_00620ff4(S32 index) const;                         // whether it does for another: a citizen, a farmer
    void FUN_006214cb();                                        // collects what it has loaded
    static S32 GetTechOf(U32 index)
    {
        return DAT_009418a0[index] != NULL ? DAT_009418a0[index]->mTech : kNoTechnology;
    }


    static EEUnitClass *DAT_009418a0[kUnitClassRoom];              // by dbobjects.index; NULL for a deleted row
    static const float DAT_00832060;                                // -10000: no yaw
    static const float DAT_00832064;
    static const float DAT_00832068;
    static S32 DAT_008abc7c;                                        // how long a unit waits for an obstacle, ms
    static std::vector<U32> DAT_00941890;                           // their indices, sorted by name

    UString mScript;                            // 8  its .tai
    UString mName;                              // 18  the row's
    S32 mField_344;                             // 28
    S32 mBuildTechs[200];                       // 2c  dbtechtree.id: mBuildTechCount of them
    S32 mField_16c[9];                          // 34c  field_16c to field_18c
    EEUnitActionMap *mActions;                  // 370  its script's states, by their numbers
    EEGraphicEffect *mField_274;                // 374
    EEGraphicEffect *mField_24c;                // 378
    EEGraphicEffect *mField_250;                // 37c
    EEGraphicEffect *mField_264;                // 380
    EEGraphicEffect *mField_268;                // 384
    EEGraphicEffect *mField_258;                // 388
    EEGraphicEffect *mField_254;                // 38c
    EEGraphicEffect *mField_25c;                // 390
    EEGraphicEffect *mField_260;                // 394
    EEGraphicEffect *mField_26c;                // 398
    EEGraphicEffect *mField_270;                // 39c
    EEGraphicEffect *mField_278;                // 3a0
    EEGraphicEffect *mField_27c;                // 3a4
    EEGraphicEffect *mField_280;                // 3a8
    EEGraphicEffect *mField_284;                // 3ac
    EEGraphicEffect *mField_288;                // 3b0
    EEGraphicEffect *mField_28c;                // 3b4
    EEGraphicEffect *mField_290;                // 3b8
    EEGraphicEffect *mField_294;                // 3bc
    EEGraphicEffect *mField_298;                // 3c0
    EEGraphicEffect *mField_29c;                // 3c4
    EEGraphicEffect *mField_2a0;                // 3c8
    EEGraphicEffect *mField_2a4;                // 3cc
    EEGraphicEffect *mField_2ac;                // 3d0
    EEGraphicEffect *mField_2a8;                // 3d4
    EEGraphicEffect *mField_2b0;                // 3d8
    EEGraphicObject *mGraphic;                  // 3dc
    EEButtonObject *mButton;                    // 3e0
    EESoundObject *mField_150;                  // 3e4
    EESoundObject *mField_154[2];               // 3e8  field_154, field_158
    EESoundObject *mField_15c[2];               // 3f0  field_15c, field_160
    EESoundObject *mField_164;                  // 3f8
    EEUnitClass *mField_dc;                     // 3fc
    EEUnitClass *mField_324;                    // 400
    EEUnitClass *mField_328;                    // 404
    EEUnitClass *mField_384;                    // 408
    EEPhysicsModel *mPhysicsModel;              // 40c  how it moves; NULL for a simple unit
    EEUCUpgradeTable *mUpgrade;                 // 410
    EEUnitBehavior *mBehavior;                  // 414
    float mField_1d4;                           // 418
    float mMinRange;                            // 41c
    float mRange;                               // 420
    float mAreaEffect;                          // 424
    float mUnknown428;                          // 428  1
    float mField_e8;                            // 42c  0 if it is tiny
    float mSpeed;                               // 430
    float mUnknown434;                          // 434  0
    float mAcceleration;                        // 438
    float mAngularAcceleration;                 // 43c
    float mMaxAngularVelocity;                  // 440
    float mUnknown444;                          // 444  1
    float mTurretMaxAngularVelocity;            // 448
    float mUnknown44c;                          // 44c  1
    float mField_360;                           // 450
    float mField_1cc;                           // 454
    float mField_b0;                            // 458
    float mField_b4;                            // 45c
    float mLineOfSight;                         // 460  32 at most
    float mField_1f4;                           // 464
    float mField_1f8;                           // 468
    float mField_1fc;                           // 46c
    float mOuterCollisionSphere;                // 470
    float mInnerCollisionSphere;                // 474
    float mField_210;                           // 478  radians
    S32 mField_220;                             // 47c
    float mField_240;                           // 480
    float mConversionPercent;                   // 484  1 for 100
    float mField_354;                           // 488
    float mField_358;                           // 48c
    float mField_2c8;                           // 490  radians
    float mField_35c;                           // 494
    float mField_368;                           // 498  -20 for 0
    float mField_3a0;                           // 49c
    float mField_39c;                           // 4a0
    float mField_398;                           // 4a4
    float mField_3a4;                           // 4a8
    float mField_3a8;                           // 4ac
    S32 mIsComplex;                             // 4b0  its units are EEComplexUnit
    S32 mClassType;                             // 4b4
    U32 mIndex;                                 // 4b8
    S32 mCombatReaction;                        // 4bc  always 0
    S32 mField_bc;                              // 4c0
    S32 mFamily;                                // 4c4
    S32 mAmmoType;                              // 4c8
    S32 mField_224;                             // 4cc
    S32 mField_228;                             // 4d0
    S32 mField_22c;                             // 4d4
    S32 mField_230;                             // 4d8
    U32 mUnknown4dc;                            // 4dc  flags, by the class type
    S32 mTech;                                  // 4e0
    S32 mField_340;                             // 4e4
    S32 mField_7c;                              // 4e8
    S32 mArmor[kArmorCount];                    // 4ec
    S32 mField_6c;                              // 504
    S32 mEpoch;                                 // 508  its technology's
    S32 mReloadTime;                            // 50c  ms
    S32 mAttack;                                // 510
    S32 mWorkRate;                              // 514  ms
    S32 mTimes[7];                              // 518  ms: field_144, 140, 13c, 134, 148, 14c, 138
    S32 mFlightTime;                            // 534  ms
    S32 mLeadership;                            // 538
    S32 mMaxObjectsCarried;                     // 53c
    S32 mField_370;                             // 540  1 if it is 0 and it can attack
    S32 mBuildTechCount;                        // 544
    S32 mField_1a8;                             // 548  ms
    S32 mField_1b0;                             // 54c
    S32 mField_338;                             // 550
    S32 mRepairRate;                            // 554
    S32 mField_1ac;                             // 558
    S32 mHitPoints;                             // 55c
    S32 mNameString;                            // 560
    S32 mField_1dc;                             // 564
    S32 mField_198;                             // 568
    S32 mField_19c;                             // 56c
    S32 mCarryAmount;                           // 570
    S32 mHealingPoints;                         // 574
    S32 mField_1e4;                             // 578
    S32 mField_38c;                             // 57c
    S32 mPower;                                 // 580
    S32 mField_21c;                             // 584
    S32 mMissileDelayTime;                      // 588  ms
    S32 mField_194;                             // 58c
    S32 mField_330;                             // 590
    S32 mField_320;                             // 594
    S32 mField_32c;                             // 598
    S32 mField_348;                             // 59c
    S32 mAmmunition;                            // 5a0
    S32 mUnitCount;                             // 5a4  those of it there are
    U32 mUnknown5a8;                            // 5a8  when the last one was deleted
    S32 mField_334;                             // 5ac
    S32 mField_33c;                             // 5b0
    S32 mField_34c;                             // 5b4
    S32 mField_350;                             // 5b8
    S32 mField_394;                             // 5bc
    S32 mField_2f0[4];                          // 5c0  field_2f0, 2f4, 2f8, 2fc: dbareaeffect's
    S32 mAnimal;                                // 5d0  dbanimals.index; 1000 for none
    unsigned char mTerrain;                     // 5d4  kUnitInAir and so on
    bool mUnknown5d5;                           // 5d5  true
    bool mCanEnter[17];                         // 5d6  tiles of each terrain type: field_2dc on, 2dc again for 5
    bool mAffectedByGravity;                    // 5e7
    bool mField_218;                            // 5e8
    bool mShootsHigh;                           // 5e9
    bool mField_1b4;                            // 5ea
    bool mField_1b5;                            // 5eb
    bool mField_1b6;                            // 5ec
    bool mField_1b7;                            // 5ed
    bool mField_1b8;                            // 5ee
    bool mField_1b9;                            // 5ef
    bool mField_1ba;                            // 5f0
    bool mField_1bb;                            // 5f1
    bool mField_1bc;                            // 5f2
    bool mField_1c8;                            // 5f3
    bool mField_1c9;                            // 5f4
    bool mField_b8;                             // 5f5
    bool mField_3af;                            // 5f6
    bool mField_219;                            // 5f7
    bool mField_318;                            // 5f8
    bool mInGame;                               // 5f9
    bool mField_1a0;                            // 5fa
    bool mField_249;                            // 5fb
    bool mFireWhileMoving;                      // 5fc
    bool mField_a8;                             // 5fd
    bool mField_319;                            // 5fe
    bool mBuildOnElevation;                     // 5ff
    bool mField_37c;                            // 600
    bool mField_1e9;                            // 601
    bool mField_1e8;                            // 602
    bool mField_1ea;                            // 603
    bool mField_2e3;                            // 604
    bool mField_381;                            // 605
    bool mField_208;                            // 606
    bool mField_234;                            // 607
    bool mField_209;                            // 608
    bool mField_245;                            // 609
    bool mConvertBuilding;                      // 60a  "Base Convert Blg"
    bool mConvertPriest;                        // 60b  "Base Conver Priest"
    bool mField_244;                            // 60c
    bool mField_246;                            // 60d
    bool mField_37d;                            // 60e
    bool mField_37e;                            // 60f
    bool mField_37f;                            // 610
    bool mField_380;                            // 611
    bool mIsInSet9;                             // 612  EEUnitSetManager's
    bool mField_248;                            // 613
    bool mField_36c;                            // 614
    bool mField_2eb;                            // 615
    bool mField_2ec;                            // 616
    bool mField_3ac;                            // 617
    bool mField_3ae;                            // 618
    bool mUnknown619;                           // 619  mField_198 is 3
    bool mField_3b0;                            // 61a
    bool mField_3ad;                            // 61b
    bool mIsInSet71;                            // 61c  EEUnitSetManager's
    bool mIsInSet6e;                            // 61d  EEUnitSetManager's
    bool mUnknown61e;                           // 61e  a building that ships are made at?
    bool mUnknown61f;                           // 61f  one of its technologies has the event 5
    bool mIsProjectile;                         // 620  or a bomb, a missile, a torpedo
    bool mUnknown621;                           // 621  one of mField_16c is 0x1d
    bool mIsInSet38;                            // 622  EEUnitSetManager's
    bool mUnknown623;                           // 623  one of mField_16c is 0x12, and its script has a state 8020
    bool mIsInSet81;                            // 624  EEUnitSetManager's
    bool mIsInSet86;                            // 625  EEUnitSetManager's
    bool mIsInSet8a;                            // 626  EEUnitSetManager's
    volatile bool mUnknown627;                  // 627  set while something's loaded
#ifdef PORT
    bool mConquest327;                          // The Art of Conquest's: it has a special shot
    EEGraphicEffect *mConquestMarks;            // and what it leaves on the ground where it hits it,
    EEGraphicEffect *mConquestBlood;            // and where it rots
#endif
};

ASSERT_SIZE(EEUnitClass, 0x628);

// Whether a unit can be on a terrain, and go through woods (our names)
#ifdef PORT
#define CAN_ENTER(unit, terrain) ((unit)->mUpgrade->CanEnter(terrain))
#define GOES_THROUGH_WOODS(unit) ((unit)->mUpgrade->CanEnter(EEUnitClassUpgrade::kThroughWoods))
#define REGENERATION(unit, unitClass) ((unit)->mUpgrade->mRegeneration)
#else
#define CAN_ENTER(unit, terrain) ((unit)->mClass->mCanEnter[terrain])
#define GOES_THROUGH_WOODS(unit) ((unit)->mClass->mField_3ac)
#define REGENERATION(unit, unitClass) ((unitClass)->mField_1e4)
#endif

#endif
