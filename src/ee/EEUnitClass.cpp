#define GE3DPOINT_ASSIGN_IMPORTED
#define GE3DPOINT_COMPARE_IMPORTED
#define U2DPOINT_INLINE     // the inline constructor of U2DPoint
#include "EEUnitClass.h"
#ifdef PORT
#include "../aoc/EEUCSpaceship.h"
#endif

#include "../common/Fixes.h"
#include "../lle/ErrorSystem.h"
#include "../lle/FSFileSpec.h"
#include "../lle/FSPath.h"
#include "../lle/SESoundManager.h"
#include "../lle/GEViewport.h"
#include "../lle/TMTimer.h"
#include "../lle/UFloat.h"
#include "../lle/UMath.h"
#include "../lle/URandom.h"
#include "../lle/UResourceFile.h"
#include "../lle/UWideString.h"
#include "Class_0052aa81.h"
#include "DbFileNames.h"
#include "DbWeaponToHit.h"
#include "EEAnimal.h"
#include "EEButtonObject.h"
#include "EECalamityClass.h"
#include "EECalamityManager.h"
#include "EEComplexUnit.h"
#include "EEDatabase.h"
#include "EEEffectManager.h"
#include "EEGraphicEffect.h"
#include "EEGraphicObject.h"
#include "EEMap.h"
#include "EEPhysicsModel.h"
#include "EEPlayer.h"
#include "EESoundObject.h"
#include "EETechTree.h"
#include "EEUGAttackGround.h"
#include "EEUGAttackUnit.h"
#include "EEUGHealUnit.h"
#include "EEUGLocation.h"
#include "EEUGBuildRepair.h"
#include "EEUGGather.h"
#include "EEUGLoadGarrison.h"
#include "EEAirTrafficControl.h"
#include "EEAIContinent.h"
#include "EEAIContinentManager.h"
#include "EEMiniMap.h"
#include "EEPathManager.h"
#include "EESelectedGroup.h"
#include "EEUIManager.h"
#include "EEUIFMGGroup.h"
#include "EEFOFindNewTarget.h"
#include "EEAIGraphPathGoalModifiers.h"
#include "EEUCAirAnimal.h"
#include "EEUCAirplane.h"
#include "EEUCAmbient.h"
#include "EEUCBomb.h"
#include "EEUCBuilding.h"
#include "EEUCFortress.h"
#include "EEUCGate.h"
#include "EEUCHelicopter.h"
#include "EEUCHelicopterPriest.h"
#include "EEUCHelicopterTransport.h"
#include "EEUCLand.h"
#include "EEUCLandCitizen.h"
#include "EEUCLandMilitaryHero.h"
#include "EEUCLandPriest.h"
#include "EEUCLandTransport.h"
#include "EEUCMiningBuilding.h"
#include "EEUCMissile.h"
#include "EEUCNaval.h"
#include "EEUCNavalBuilding.h"
#include "EEUCNavalCitizen.h"
#include "EEUCNavalPriest.h"
#include "EEUCNavalTransport.h"
#include "EEUCProjectile.h"
#include "EEUCResource.h"
#include "EEUCSeaAnimal.h"
#include "EEUCSubmergedNaval.h"
#include "EEUCTorpedo.h"
#include "EEUCUpgradeTable.h"
#include "EEUnitBehavior.h"
#include "EEUnitClassUpgrade.h"
#include "EEActiveGroup.h"
#include "EEUnitSet.h"
#include "EEWorld.h"
#include "EEWorldTable.h"
#include "EmpireEarth.h"
#include "ModelPoints.h"
#include "Passable.h"
#include "RTSTile.h"
#include "UnitClassRows.h"
#include "UnitFunctions.h"
#include "../common/Spend.h"

#include <algorithm>
#include <float.h>
#include <stdlib.h>
#include <string.h>

#define VERIFY_AT(line, condition) \
    if (!(condition)) \
        ESVerify("C:\\sssi development\\Empire Earth\\Units\\EEUnitClass.cpp", line, #condition)

const float kMostLineOfSight = 32.0f;

// how much a cloaked unit shows, and how fast it changes
const float kChangeTime = 750.0f;                   // ms
const float kMostShown = 1.0f;
const float kLeastShown = 0.6f;
const KEPT DAT_009424ac = 1.0f / kChangeTime;
const KEPT DAT_009424a8 = kMostShown - kLeastShown;
#define RADIANS_PER_DEGREE 0.017453292f
const S32 kNoAnimal = 1000;
#define kPi 3.1415927f
#define kTwoPi 6.2831855f
#define kAimed 0.043633234f                         // 2.5 degrees: near enough to shoot
const float kHeightUnit = 0.40824828f;              // the heights in db\\dbworld.dat are in these
const KEPT DAT_009424a4 = kHeightUnit * 0.5f;
const KEPT DAT_009424a0 = kHeightUnit * 4.0f;
const KEPT kAboveGround = 0.01f;                   // a building stands so much higher

// By their names in the language the game is in.
struct UnitClassLess {
    bool operator()(U32 a, U32 b)
    {
        UWideString nameA;
        UWideString nameB;

        gResource->GetString(EEUnitClass::DAT_009418a0[a]->mNameString, nameA);
        gResource->GetString(EEUnitClass::DAT_009418a0[b]->mNameString, nameB);
        return nameA < nameB;
    }
};

EEUnitClass *EEUnitClass::DAT_009418a0[kUnitClassRoom];
std::vector<U32> EEUnitClass::DAT_00941890;

EEUnitClass::EEUnitClass(S32 isComplex, DbObjectRow &row, EEPhysicsModel *physicsModel)
{
    U32 i;

    mPhysicsModel = physicsModel;
    memcpy(mBuildTechs, row.buildTechs, sizeof mBuildTechs);
    for (i = 0; i < 7; i++)
        mTimes[i] = 0;
    mUnknown627 = false;
    mIsInSet38 = false;
    mIsInSet6e = false;
    mUnitCount = 0;
    mUnknown5a8 = 0;
    mIsComplex = isComplex;
    mClassType = row.classType;
    mIndex = row.index;
    mField_198 = row.field_198;
    mFamily = row.family;
    mField_6c = row.field_6c;
    mField_32c = row.field_32c;
    mTech = row.tech;
    mButton = EEButtonObject::FUN_005bb037(row.button);
    mGraphic = EEGraphicObject::FUN_00406a4f(row.graphic);
    mField_150 = EESoundObject::FUN_00405a58(row.field_150);
    mField_154[0] = EESoundObject::FUN_00405a58(row.field_154);
    mField_154[1] = EESoundObject::FUN_00405a58(row.field_158);
    mField_15c[0] = EESoundObject::FUN_00405a58(row.field_15c);
    mField_15c[1] = EESoundObject::FUN_00405a58(row.field_160);
    mField_164 = EESoundObject::FUN_00405a58(row.field_164);
    mMinRange = row.minRange;
    mRange = row.range;
    mLineOfSight = row.lineOfSight;
    if (mLineOfSight > kMostLineOfSight) {
        mLineOfSight = kMostLineOfSight;
        ESDebugOut("EEUnitClass::EEUnitClass: unit %s has an LOS of %f.\n", row.name, row.lineOfSight);
    }
    mAreaEffect = row.areaEffect;
    mField_e8 = row.field_e8 > 0.0001f ? row.field_e8 : 0.0f;
    mAcceleration = row.acceleration;
    mSpeed = row.speed;
    mUnknown434 = 0.0f;
    mMaxAngularVelocity = row.maxAngularVelocity;
    mAngularAcceleration = row.angularAcceleration;
    mTurretMaxAngularVelocity = row.turretMaxAngularVelocity;
    mField_19c = (S32)row.field_19c;
    mCarryAmount = (S32)row.carryAmount;
    mWorkRate = (S32)row.field_130;
    mTimes[0] = (S32)row.field_144;
    mTimes[1] = (S32)row.field_140;
    mTimes[2] = (S32)row.field_13c;
    mTimes[3] = (S32)row.field_134;
    mTimes[4] = (S32)row.field_148;
    mTimes[6] = (S32)row.field_138;
    mTimes[5] = (S32)row.field_14c;
    mReloadTime = (S32)(row.reloadTime * 1000.0f);
    mField_b0 = row.field_b0;
    mField_b4 = row.field_b4;
    if (row.field_b4 == 0.0f)
        mField_b4 = 0.34906587f;      // 20 degrees
    mField_bc = row.field_bc;
    mAttack = row.attack;
    mArmor[kArmorShock] = row.armorShock;
    mArmor[kArmorArrow] = row.armorArrow;
    mArmor[kArmorPierce] = row.armorPierce;
    mArmor[kArmorGun] = row.armorGun;
    mArmor[kArmorLaser] = row.armorLaser;
    mArmor[kArmorMissile] = row.armorMissile;
    mFlightTime = row.flightTime * 1000;
    mLeadership = row.leadership;
    mMaxObjectsCarried = row.maxObjectsCarried;
    mBuildTechCount = row.buildTechCount;
    mField_1a8 = (S32)(row.field_1a8 * 1000.0f);
    mUnknown44c = 1.0f;
    mUnknown444 = 1.0f;
    mUnknown428 = 1.0f;
    mAmmoType = row.ammoType;
    mRepairRate = row.repairRate;
    mHitPoints = row.hitPoints;
    mCombatReaction = 0;
    mField_244 = row.field_244;
    mField_246 = row.field_246;
    mField_194 = row.field_194;
    mField_7c = row.field_7c;
    mIsInSet9 = false;
    mIsInSet71 = false;
    mField_3a4 = row.field_3a4;
    mField_3a8 = row.field_3a8;
    mCanEnter[0] = row.field_2dc;
    mCanEnter[1] = row.field_2dd;
    mCanEnter[2] = row.field_2de;
    mCanEnter[3] = row.field_2df;
    mCanEnter[4] = row.field_2e2;
    mCanEnter[5] = row.field_2dc;
    mCanEnter[6] = row.field_2e4;
    mCanEnter[7] = row.field_2e5;
    mCanEnter[8] = row.field_2e6;
    mCanEnter[9] = row.field_2e7;
    mCanEnter[10] = row.field_2e8;
    mCanEnter[11] = row.field_2ea;
#ifdef PORT
    mCanEnter[kTerrainSpace] = row.field_aoc_2eb;
#endif
    mField_3ac = row.field_3ac;
    mField_249 = row.field_249;
    mField_b8 = row.field_b8;
    mField_219 = row.field_219;
    mField_3af = row.field_3af;
    mField_3b0 = row.field_3b0;
    mField_3ad = row.field_3ad;
    mField_318 = row.field_318;
    mInGame = row.inGame;
    mField_1a0 = row.field_1a0;
    mFireWhileMoving = row.fireWhileMoving;
    mField_a8 = row.field_a8;
    mField_319 = row.field_319;
    mBuildOnElevation = row.buildOnElevation;
    mField_1b0 = row.field_1b0;
    mField_1ac = row.field_1ac;
    mField_1c8 = row.field_1c8;
    mField_1c9 = row.field_1c9;
    mField_1b4 = row.field_1b4;
    mField_1b8 = row.field_1b8;
    mField_1ba = row.field_1ba;
    mField_1bb = row.field_1bb;
    mField_1bc = row.field_1bc;
    mField_1b9 = row.field_1b9;
    mField_1b7 = row.field_1b7;
    mField_1b5 = row.field_1b5;
    mField_1b6 = row.field_1b6;
    mScript.Copy(row.script, 0, strlen(row.script), 0, true);
    mField_368 = row.field_368;
    if (mField_368 == 0.0f)
        mField_368 = -20.0f;
    mField_1cc = row.field_1cc;
    mField_1d4 = row.field_1d4;
    mField_1dc = row.field_1dc;
    mNameString = row.nameString;
    mHealingPoints = row.healingPoints;
    mField_1e4 = row.field_1e4;
    mField_1e9 = row.field_1e9;
    mField_1e8 = row.field_1e8;
    mField_1ea = row.field_1ea;
    mField_2e3 = row.field_2e3;
    mField_1f4 = row.field_1f4;
    mField_1fc = row.field_1fc;
    mField_1f8 = row.field_1f8;
    mOuterCollisionSphere = row.outerCollisionSphere;
    mInnerCollisionSphere = row.innerCollisionSphere;
    mField_208 = row.field_208;
    mAmmunition = row.ammunition;
    mField_218 = row.field_218;
    mAffectedByGravity = row.affectedByGravity;
    mShootsHigh = row.shootsHigh;
    mField_21c = row.field_21c;
    mField_220 = row.field_220;
    if (mClassType == kClassMissile)
        ESDebugOut("found a missile\n");
    mMissileDelayTime = (S32)(row.missileDelayTime * 1000.0f);
    mField_210 = row.field_210 * RADIANS_PER_DEGREE;
    mField_234 = row.field_234;
    mField_224 = row.field_224;
    mField_228 = row.field_228;
    mField_22c = row.field_22c;
    mField_230 = row.field_230;
    mField_209 = row.field_209;
    mField_245 = row.field_245;
    mConvertBuilding = false;
    mConvertPriest = false;
    mName.Copy(row.name, 0, strlen(row.name), 0, true);
    mField_240 = row.field_240;
    mConversionPercent = row.conversionPercent * (float)(1.0f / 100.0f);
    mField_320 = row.field_320;
    mField_354 = row.field_354;
    mField_358 = row.field_358;
    mField_2c8 = row.field_2c8 * RADIANS_PER_DEGREE;
    mField_37d = row.field_37d;
    mField_330 = row.field_330;
    mField_37e = row.field_37e;
    mField_380 = row.field_380;
    mField_37f = row.field_37f;
    mField_334 = row.field_334;
    mField_344 = row.field_344;
    mField_248 = row.field_248;
    mField_34c = row.field_34c;
    mField_350 = row.field_350;
    mField_36c = row.field_36c;
    mField_2ec = row.field_2ec;
    mField_2eb = row.field_2eb;
    mField_7c = row.field_7c;
    mField_38c = row.field_38c;
    mPower = row.power;
    mField_3a0 = row.field_3a0;
    mField_39c = row.field_39c;
    mField_398 = row.field_398;
    mField_394 = row.field_394;
    mIsInSet86 = false;
    if (mIndex == 47 || mIndex > 460 && mIndex <= 466)
        mUnknown61e = true;
    else
        mUnknown61e = false;
    mTerrain = 0;
    if (mClassType == kClassLand || mClassType == kClassLandCitizen || mClassType == kClassLandPriest
        || mClassType == kClassLandTransport || mClassType == kClassLandMilitaryHero
        || mClassType == kClassBuilding && (mUnknown61e || mIndex == 67))
        mTerrain = kUnitOnLand;
    if (mClassType == kClassAirplane || mClassType == kClassHelicopter || mClassType == kClassHelicopterTransport
        || mClassType == kClassHelicopterPriest || mClassType == kClassAirAnimal)
        mTerrain |= kUnitInAir;
    if (mClassType == kClassNaval || mClassType == kClassNavalCitizen || mClassType == kClassLand8
        || mClassType == kClassSubmergedNaval || mClassType == kClassNavalPriest
        || mClassType == kClassNavalTransport || mClassType == kClassNavalBuilding || mClassType == kClassSeaAnimal)
        mTerrain |= kUnitOnWater;
#ifdef PORT
    if (mClassType == kClassCapitalShip || mClassType == kClassSpaceTransport || mClassType == kClassSpaceCarrier
        || mClassType == kClassSpaceFighter)
        mTerrain |= kUnitInSpace;
    if (IsConquest() && mClassType == kClassBuilding && mIndex == 749)
        mTerrain |= kUnitOnLand;
#endif
    if (mIndex == 314 || mIndex == 661)
        mField_208 = false;
    EEAnimal *animal = EEAnimal::FUN_004cfad2(mIndex);
    if (animal != NULL)
        mAnimal = animal->mIndex;
    else
        mAnimal = kNoAnimal;
    animal = EEAnimal::FUN_004cfad2(mIndex);
    if (animal != NULL)
        mAnimal = animal->mIndex;
    else
        mAnimal = kNoAnimal;
    mField_370 = row.field_370;
    if (mField_370 == 0 && row.attack > 0)
        mField_370 = 1;
    mField_381 = row.field_381;
    mField_338 = row.field_338;
    mField_33c = row.field_33c;
    mField_340 = row.field_340;
    mField_360 = row.field_360;
    EETechTreeNode *tech = DAT_00917de8.FUN_004019a1(mTech);
    mEpoch = tech != NULL ? tech->mEpoch : row.epoch;
    mUnknown61f = false;
    if (mBuildTechCount != 0) {
        for (i = 0; i < mBuildTechCount && !mUnknown61f; i++) {
            tech = DAT_00917de8.FUN_004019a1(mBuildTechs[i]);
            mUnknown61f = tech != NULL && tech->mData->mKind == 5;
        }
    }
    mIsProjectile = mClassType == kClassProjectile || mClassType == kClassBomb || mClassType == kClassMissile
        || mClassType == kClassTorpedo;
    mField_2f0[0] = row.field_2f0;
    mField_2f0[1] = row.field_2f4;
    mField_2f0[2] = row.field_2f8;
    mField_2f0[3] = row.field_2fc;
    EEUCUpgradeTable *upgrade = EEUCUpgradeTable::DAT_008d2028[row.upgrade];
    if (upgrade != NULL)
        mUpgrade = upgrade;
    else
        mUpgrade = NULL;
    mField_348 = row.field_348;
    switch (mClassType) {
    case kClassAmbient:
        if (mIndex == 223)
            mUnknown4dc = 0x20;
        else
            mUnknown4dc = 0;
        break;
    case kClassLandCitizen:
        mUnknown4dc = 1;
        break;
    case kClassNavalCitizen:
        mUnknown4dc = 0x40;
        break;
    case kClassBuilding:
    case kClassBuilding19:
    case kClassNavalBuilding:
    case kClassMiningBuilding:
    case kClassGate:
#ifdef PORT
    case kClassSpaceCarrier:
        if (HoldsPlanes() || (IsConquest() && mIndex == 749)) {
            mUnknown4dc = 2;
            break;
        }
#endif
        if (mUnknown61e || mIndex == 67 || mIndex == 126 || mIndex == 127 || mIndex == 66 || mIndex == 606)
            mUnknown4dc = 2;
        else
            mUnknown4dc = 0x10;
        break;
    case kClassAirplane:
    case kClassNaval:
    case kClassLand:
    case kClassHelicopter:
    case kClassLand8:
    case kClassSubmergedNaval:
    case kClassLand15:
    case kClassLandMilitaryHero:
#ifdef PORT
    case kClassCapitalShip:
    case kClassSpaceFighter:
#endif
        mUnknown4dc = 2;
        if (mRange > mLineOfSight)
            mUnknown4dc = 0x8002;
        break;
    case kClassLandPriest:
    case kClassNavalPriest:
    case kClassHelicopterPriest:
        if (mIndex == 216)
            mUnknown4dc = 2;
        else
            mUnknown4dc = 4;
        break;
    case kClassLandTransport:
        mUnknown4dc = 0x100;
        break;
    case kClassFortress:
        mUnknown4dc = 0x4000;
        break;
    case kClassHelicopterTransport:
        mUnknown4dc = 0x80;
        break;
    case kClassNavalTransport:
        mUnknown4dc = 0x200;
        break;
#ifdef PORT
    case kClassPriestTower:
        mUnknown4dc = 0x14;
        break;
    case kClassSpaceTransport:
        mUnknown4dc = 0x10000;
        break;
#endif
    case kClassResource:
        mUnknown4dc = 8;
        break;
    default:
        mUnknown4dc = 0;
        break;
    }
    if (mField_1e9)
        mUnknown4dc |= 0x400;
    if (mField_1e8)
        mUnknown4dc |= 0x800;
    if (mField_1ea)
        mUnknown4dc |= 0x1000;
    if (mField_2e3)
        mUnknown4dc |= 0x2000;
    mField_24c = EEGraphicEffect::FUN_00404c83(row.field_24c);
    if (mField_24c != NULL)
        mField_24c->Reference();
    mField_250 = EEGraphicEffect::FUN_00404c83(row.field_250);
    if (mField_250 != NULL)
        mField_250->Reference();
    mField_264 = EEGraphicEffect::FUN_00404c83(row.field_264);
    if (mField_264 != NULL)
        mField_264->Reference();
    mField_268 = EEGraphicEffect::FUN_00404c83(row.field_268);
    if (mField_268 != NULL)
        mField_268->Reference();
    mField_258 = EEGraphicEffect::FUN_00404c83(row.field_258);
    if (mField_258 != NULL)
        mField_258->Reference();
    mField_254 = EEGraphicEffect::FUN_00404c83(row.field_254);
    if (mField_254 != NULL)
        mField_254->Reference();
    mField_25c = EEGraphicEffect::FUN_00404c83(row.field_25c);
    if (mField_25c != NULL)
        mField_25c->Reference();
    mField_260 = EEGraphicEffect::FUN_00404c83(row.field_260);
    if (mField_260 != NULL)
        mField_260->Reference();
    mField_26c = EEGraphicEffect::FUN_00404c83(row.field_26c);
    if (mField_26c != NULL)
        mField_26c->Reference();
    mField_270 = EEGraphicEffect::FUN_00404c83(row.field_270);
    if (mField_270 != NULL)
        mField_270->Reference();
    mField_274 = EEGraphicEffect::FUN_00404c83(row.field_274);
    if (mField_274 != NULL)
        mField_274->Reference();
    mField_278 = EEGraphicEffect::FUN_00404c83(row.field_278);
    if (mField_278 != NULL)
        mField_278->Reference();
    mField_27c = EEGraphicEffect::FUN_00404c83(row.field_27c);
    if (mField_27c != NULL)
        mField_27c->Reference();
    mField_280 = EEGraphicEffect::FUN_00404c83(row.field_280);
    if (mField_280 != NULL)
        mField_280->Reference();
    mField_284 = EEGraphicEffect::FUN_00404c83(row.field_284);
    if (mField_284 != NULL)
        mField_284->Reference();
    mField_288 = EEGraphicEffect::FUN_00404c83(row.field_288);
    if (mField_288 != NULL)
        mField_288->Reference();
    mField_28c = EEGraphicEffect::FUN_00404c83(row.field_28c);
    if (mField_28c != NULL)
        mField_28c->Reference();
    mField_290 = EEGraphicEffect::FUN_00404c83(row.field_290);
    if (mField_290 != NULL)
        mField_290->Reference();
    mField_294 = EEGraphicEffect::FUN_00404c83(row.field_294);
    if (mField_294 != NULL)
        mField_294->Reference();
    mField_298 = EEGraphicEffect::FUN_00404c83(row.field_298);
    if (mField_298 != NULL)
        mField_298->Reference();
    mField_29c = EEGraphicEffect::FUN_00404c83(row.field_29c);
    if (mField_29c != NULL)
        mField_29c->Reference();
    mField_2a0 = EEGraphicEffect::FUN_00404c83(row.field_2a0);
    if (mField_2a0 != NULL)
        mField_2a0->Reference();
    mField_2a4 = EEGraphicEffect::FUN_00404c83(row.field_2a4);
    if (mField_2a4 != NULL)
        mField_2a4->Reference();
    mField_2ac = EEGraphicEffect::FUN_00404c83(row.field_2ac);
    if (mField_2ac != NULL)
        mField_2ac->Reference();
    mField_2a8 = EEGraphicEffect::FUN_00404c83(row.field_2a8);
    if (mField_2a8 != NULL)
        mField_2a8->Reference();
    mField_2b0 = EEGraphicEffect::FUN_00404c83(row.field_2b0);
    if (mField_2b0 != NULL)
        mField_2b0->Reference();
    mField_35c = row.field_35c;
    mUnknown5d5 = true;
    mField_dc = NULL;
    mField_324 = NULL;
    mField_328 = NULL;
    mField_384 = NULL;
    mField_37c = row.field_37c;
    if (mScript.GetLength() > 0)
        mActions = EEUnitAction::FUN_00619ac0(mScript);
    else
        mActions = NULL;
    mField_16c[0] = row.field_16c;
    mField_16c[1] = row.field_170;
    mField_16c[2] = row.field_174;
    mField_16c[3] = row.field_178;
    mField_16c[4] = row.field_17c;
    mField_16c[5] = row.field_180;
    mField_16c[6] = row.field_184;
    mField_16c[7] = row.field_188;
    mField_16c[8] = row.field_18c;
    mUnknown621 = false;
    for (i = 0; i < 8; i++) {
        if (mField_16c[i] == 0x1d) {
            mUnknown621 = true;
            break;
        }
    }
    mUnknown623 = false;
    for (i = 0; i < 8; i++) {
        if (mField_16c[i] == 0x12 && FUN_00622017(8020) != NULL) {
            mUnknown623 = true;
            break;
        }
    }
    mField_3ae = row.field_3ae;
    mUnknown619 = mField_198 == 3;
    mBehavior = EEUnitBehavior::DAT_008d2040[row.behavior];
}

EEUnitClass::~EEUnitClass()
{
    if (mField_274 != NULL)
        mField_274->Dereference();
    if (mField_24c != NULL)
        mField_24c->Dereference();
    if (mField_250 != NULL)
        mField_250->Dereference();
    if (mField_264 != NULL)
        mField_264->Dereference();
    if (mField_268 != NULL)
        mField_268->Dereference();
    if (mField_258 != NULL)
        mField_258->Dereference();
    if (mField_254 != NULL)
        mField_254->Dereference();
    if (mField_25c != NULL)
        mField_25c->Dereference();
    if (mField_260 != NULL)
        mField_260->Dereference();
    if (mField_26c != NULL)
        mField_26c->Dereference();
    if (mField_270 != NULL)
        mField_270->Dereference();
    if (mField_278 != NULL)
        mField_278->Dereference();
    if (mField_27c != NULL)
        mField_27c->Dereference();
    if (mField_280 != NULL)
        mField_280->Dereference();
    if (mField_284 != NULL)
        mField_284->Dereference();
    if (mField_288 != NULL)
        mField_288->Dereference();
    if (mField_28c != NULL)
        mField_28c->Dereference();
    if (mField_290 != NULL)
        mField_290->Dereference();
    if (mField_294 != NULL)
        mField_294->Dereference();
    if (mField_298 != NULL)
        mField_298->Dereference();
    if (mField_29c != NULL)
        mField_29c->Dereference();
    if (mField_2a0 != NULL)
        mField_2a0->Dereference();
    if (mField_2a4 != NULL)
        mField_2a4->Dereference();
    if (mField_2ac != NULL)
        mField_2ac->Dereference();
    if (mField_2a8 != NULL)
        mField_2a8->Dereference();
    if (mField_2b0 != NULL)
        mField_2b0->Dereference();
    mActions = NULL;
    if (mField_dc != NULL) {
        mField_dc->Dereference();
        mField_dc = NULL;
    }
    if (mField_324 != NULL) {
        mField_324->Dereference();
        mField_324 = NULL;
    }
    if (mField_328 != NULL) {
        mField_328->Dereference();
        mField_328 = NULL;
    }
    if (mField_384 != NULL) {
        mField_384->Dereference();
        mField_384 = NULL;
    }
}

void EEUnitClass::FUN_0061d72c(EEComplexUnit *unit, float x, float y, float height, bool isForced)
{
    GE3DPoint location;
    S32 tileX = UMFloor(x);
    S32 tileY = UMFloor(y);
    RTSTile *tile = EEWorld::DAT_00918300.GetMap()->GetTile(tileX, tileY);

    if (tile == NULL) {
        if (isForced != true)
            return;
        tile = EEWorld::DAT_00918300.GetMap()->FUN_005185ca(GE3DPoint(x, y, height), tileX, tileY);
        if (tile == NULL)
            return;
    }
    location.SetX(x);
    location.SetY(y);
    KEPT ground = tile->GetHeight();
    if (ground >= 0.0f)
        location.SetZ(ground + height);
    else
        location.SetZ(height);
    unit->FUN_005e8bac(location, isForced);
}

void EEUnitClass::FUN_0061d80b(GETerrainMesh &terrain, U32 x, U32 y, float &z)
{
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    float lowest = FLT_MAX;
    U32 i;
    U32 j;

    if (map == NULL || map->FUN_004039ac(x, y) == NULL)
        return;

    if (IsGranary()) {
        KEPT sum = 0.0f;
        U32 count = 0;

        for (i = x; i <= x + mField_194; i++) {
            for (j = y; j <= y + mField_194; j++) {
#ifdef PORT
                if (!terrain.GetIsValidPoint(i, j) && IsFixed(kFixBuildingsEndAtTheMapsEdge))
                    continue;
#endif
                sum += terrain.GetZ(i, j);
                count++;
            }
        }
        z = sum / count + kAboveGround;
    } else if (Slot54() && mField_194 > 1 && mIndex != 42 && mIndex != 366) {
        for (i = x; i <= x + mField_194; i++) {
            for (j = y; j <= y + mField_194; j++) {
#ifdef PORT
                if (!terrain.GetIsValidPoint(i, j) && IsFixed(kFixBuildingsEndAtTheMapsEdge))
                    continue;
#endif
                KEPT height = terrain.GetZ(i, j);
                if (height < lowest && height >= 0.0f)
                    lowest = height;
            }
        }
        if (lowest == FLT_MAX)
            lowest = 0.0f;
        for (i = x; i <= x + mField_194; i++) {
            for (j = y; j <= y + mField_194; j++) {
#ifdef PORT
                if (!terrain.GetIsValidPoint(i, j) && IsFixed(kFixBuildingsEndAtTheMapsEdge))
                    continue;
#endif
                if (terrain.GetZ(i, j) >= 0.0f)
                    terrain.SetZ(i, j, lowest);
            }
        }
        for (i = x; i < x + mField_194; i++) {
            for (j = y; j < y + mField_194; j++) {
                RTSTile *tile = map->GetTile(i, j);
                if (tile != NULL && tile->mHeight >= 0.0f)
                    tile->mHeight = lowest;
            }
        }
        z = lowest + kAboveGround;
        DAT_009128cb = false;
    } else if (Slot54() && mField_194 == 1 && mIndex != 42 && mIndex != 366 && mIndex != 359)
        z = terrain.GetZ(x, y);
}

// Damage that is raised or lowered by a factor changes by at least 1.
#define SCALE_DAMAGE(damage, factor)                                        \
    if (factor != 1.0f) {                                                   \
        if (factor > 1.0f)                                                  \
            damage = LARGER(factor * damage, damage + 1.0f);            \
        else if (factor < 1.0f)                                             \
            damage = SMALLER(factor * damage, damage - 1.0f);           \
    }

void EEUnitClass::FUN_0061dae6(EEComplexUnit *unit, float radius, float attack, S32 ammoType, S32 weapon, EEUnit *target)
{
    EEComplexUnit *other;
    std::vector<EEComplexUnit *> hurt;
    float distance = radius * radius;
    EEGraphicEffect *value = NULL;
    S32 tileX = unit->mTileX;
    S32 tileY = unit->mTileY;
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    EEUnitClass *unitClass = unit->mUnknown1c0 != NULL ? unit->mUnknown1c0 : this;
    S32 tiles;

    if (target != NULL && target->GetComplexUnit() != NULL)
        hurt.push_back(target->GetComplexUnit());
    tiles = UMCeil(radius);
    S32 lastX = tileX + tiles;
    S32 firstY = tileY - tiles;
    S32 firstX = tileX - tiles;
    S32 lastY = tileY + tiles;
    for (S32 x = firstX; x <= lastX; x++) {
        for (S32 y = firstY; y <= lastY; y++) {
            RTSTile *tile = map->FUN_004039ac(x, y);
            if (tile == NULL)
                continue;
            for (RTSTileUnit *link = tile->mFirstUnit; link != NULL; link = link->mNext) {
                other = ((EEUnit *)link->mUnit)->mComplexUnit;
                if (other == NULL || std::find(hurt.begin(), hurt.end(), other) != hurt.end()
                    || unit->FUN_00406d5e(other) > distance || !EEUUGetIsUnitClassTargetable(other->mClass)
                    || other->mPlayer == unit->mPlayer && !(unitClass->mField_35c > 0.0f))
                    continue;
                hurt.push_back(other);
                if (unit->mClass->mIndex == 367 && other->FUN_005ec289(3, value)) {
                    if (value != NULL)
                        EEWorld::DAT_00918300.mEffects->FUN_004fae07(other, value, 0, 0, 0, 0);
                    continue;
                }
                KEPT share = GetDamageFactor(weapon, ammoType, other->GetClass(), unit->GetPlayer()->GetPlayerNumber(),
                                              other->GetPlayer()->GetPlayerNumber());
                if (share > 0.0f) {
                    float damage = share * attack - other->mUpgrade->GetArmor(weapon);
                    float factor = FUN_0061e500(unit, other);
                    SCALE_DAMAGE(damage, factor);
                    if (other->mPlayer == unit->mPlayer)
                        damage = unitClass->mField_35c * damage;
                    S32 points = URound(damage);
                    if (points < 1)
                        points = 1;
                    S32 hitPoints = other->mHitPoints;
                    other->FUN_006172bc(unit, points, unit->GetPlayer()->GetPlayerNumber(), 1);
                    if (other->mHitPoints <= 0)
                        unit->mUnknown332++;
                    if (unitClass->mClassType != kClassLandCitizen && hitPoints != 0 && other->mHitPoints == 0
                        && other->mClass->mClassType == kClassLand && other->mResource == 2) {
                        S32 amount = UMCeil(other->mResourceAmount * 0.25f);
                        if (other->mResourceAmount != amount)
                            other->mResourceAmount = amount;
                    }
                }
            }
        }
    }
}

void EEUnitClass::FUN_0061de61(EEComplexUnit *unit, EEUnit *target)
{
    EEComplexUnit *other = NULL;
    EEGraphicEffect *value = NULL;

    SPEND(24, kNoItems.size());
    if (target != NULL)
        other = target->mComplexUnit;
    if (unit->mClass->mIndex == 367 && other != NULL && other->FUN_005ec289(3, value)) {
        if (value != NULL)
            EEWorld::DAT_00918300.mEffects->FUN_004fae07(other, value, 0, 0, 0, 0);
        return;
    }

    EEUnitClass *unitClass = unit->mUnknown1c0 != NULL ? unit->mUnknown1c0 : this;
    EEUnitClassUpgrade *upgrade = unit->GetPlayer()->GetUpgrade(unitClass->GetIndex());
    float attack = upgrade->GetAttack();

    if (upgrade->GetAreaEffect() != 0.0f)
        FUN_0061dae6(unit, upgrade->GetAreaEffect(), attack, unitClass->mAmmoType, unitClass->mField_bc, target);
    if (target == NULL)
        return;

    S32 hitPoints = target->mHitPoints;
    KEPT share;
    if (attack > 0.0f)
        share = GetDamageFactor(unitClass->mField_bc, unitClass->mAmmoType, target->GetClass(),
                                unit->GetPlayer()->GetPlayerNumber(), target->GetPlayer()->GetPlayerNumber());
    else
        share = 0.0f;
    if (share > 0.0f) {
        float damage = share * attack - target->mUpgrade->GetArmor(unitClass->mField_bc);
        float factor = FUN_0061e500(unit, target->mComplexUnit);
        SCALE_DAMAGE(damage, factor);
        S32 points = URound(damage);
        if (points < 1)
            points = 1;
        if (target->mPlayer == unit->mPlayer || unit->GetPlayer()->mIsEnemy[target->GetPlayer()->GetPlayerNumber()] == 0) {
            if (unit->mUnknown200 != NULL)
                points = UMCeil(points * 0.1f);
            else
                points = 0;
        }
        target->FUN_006172bc(unit, points, unit->GetPlayer()->GetPlayerNumber(), 1);
        if (target->mHitPoints <= 0)
            unit->mUnknown332++;
        if (points > 0 && unitClass->mClassType != kClassLandCitizen && other != NULL && hitPoints != 0
            && other->mHitPoints == 0 && other->mClass->mClassType == kClassLand && other->mResource == 2) {
            S32 amount = URound(other->mResourceAmount * 0.25f);
            if (other->mResourceAmount != amount)
                other->mResourceAmount = amount;
        }
    }
}

void EEUnitClass::FUN_0061e11c(EEComplexUnit *unit)
{
    EEUnit *target;
    GE3DPoint location;
    EEUnit *between = NULL;
    EEGraphicObject *graphic = unit->FUN_006178fb();
    ModelPoints_00570597 *mounts = graphic->mWeaponMounts[unit->mAnimation];
    S32 x = 0;
    S32 y = 0;
    U32 mountCount = mounts != NULL ? mounts->mPoints.size() : 0;
    U32 next = 0;

    if (unit->mReloadTime == 0 && unit->mUpgrade->mReloadTime != 0)
        unit->mReloadTime = unit->mUpgrade->mReloadTime;
    if (unit->mUpgrade->mField_219 && unit->mUnknown342)
        unit->SetReloadTime(URound(unit->mReloadTime * 1.5f));
    FUN_00633413(unit, target, location, NULL);
    if (mField_dc == NULL) {
        if (unit->mUpgrade->GetRange() <= 1.0f)
            FUN_0061de61(unit, target);
        else if (target != NULL && !unit->mUpgrade->mField_219 && FUN_00637f5a(unit, target, &between, &x, &y)) {
            if (between != NULL) {
                target = between;
                if (between->mPlayer == unit->mPlayer
                    || unit->GetPlayer()->mIsEnemy[between->GetPlayer()->GetPlayerNumber()] == 0) {
                    EEGraphicEffect *effect = between->mClass->mField_26c;
                    if (effect != NULL)
                        EEWorld::DAT_00918300.mEffects->FUN_004fae07(between, effect, 0, 0, 0, 0);
                } else
                    FUN_0061de61(unit, between);
            } else
                EEWorld::DAT_00918300.GetEffects()->FUN_004fb842(
                    GE3DPoint(x + 0.5f, y + 0.5f, EEWorld::DAT_00918300.GetMap()->GetTile(x, y)->GetHeight()),
                    EEGraphicEffect::FUN_00404c83(15), 0);
        } else
            FUN_0061de61(unit, target);
    } else if (graphic->FUN_0040dd91() == 0)
        FUN_0062028b(unit, target, location);
    else
        FUN_00623a53(unit, target, location);

    if (mountCount != 0) {
        if (mField_254 != NULL)
            EEWorld::DAT_00918300.mEffects->FUN_004fae07(unit, mField_254, 0, 0, 0, 0);
        if (mField_29c != NULL) {
            if (target != NULL)
                EEWorld::DAT_00918300.mEffects->FUN_004fb4df(unit, target, mField_29c, NULL);
            else
                EEWorld::DAT_00918300.mEffects->FUN_004fb6d4(unit, location, mField_29c, NULL, 0);
        }
    }
    if (mField_218) {
        U32 ammunition = unit->mAmmunition;
        if (ammunition > 1)
            unit->SetAmmunition(--ammunition);
        else {
            unit->SetAmmunition(0);
            unit->SetFlightTime(0);
        }
    }
    if (mountCount != 0)
        next = (unit->mUnknown2e8 + 1) % mountCount;
    if (unit->mUnknown2e8 != next)
        unit->mUnknown2e8 = next;
}

#ifdef PORT
bool EEUnitClass::HoldsPlanes() const
{
    if (!IsConquest())
        return mIndex == kUnitAirport || mIndex == 126 || mIndex == 127;
    return mField_344 != 0
        && (mClassType == kClassBuilding || mClassType == kClassNavalBuilding || mClassType == kClassSpaceCarrier);
}
#endif

bool EEUnitClass::FUN_0061e3e7(EEUnitClass *unitClass)
{
    return mField_1e9 && unitClass->mClassType == kClassHelicopterTransport
#ifdef PORT
        || mField_1ea && unitClass->mClassType == kClassSpaceTransport
#endif
        || mField_1e8 && unitClass->mClassType == kClassLandTransport
        || mField_1ea && unitClass->mClassType == kClassNavalTransport
        || mField_2e3 && unitClass->mClassType == kClassFortress
        || mField_380 && unitClass->mField_224 == 15
        || mField_37f && unitClass->mIndex == 66;
}

// Whether the class is one of those that a calamity is for.
#define IN_CALAMITY_SET(number)                                                                             \
    EECalamityClass *calamity = EECalamityManager::Instance()->FUN_004a8fb7(number);                    \
    if (calamity != NULL) {                                                                                 \
        EEUnitSet *set = DAT_00917570.FUN_0040dd73(calamity->FUN_004a8a2c());                               \
        result = set != NULL && set->FUN_0052bfa4(mIndex);                                                  \
    }

bool EEUnitClass::FUN_0061e45d(U32 flag)
{
    bool result = false;

    switch (flag) {
    case 1: {
        IN_CALAMITY_SET(7);
        break;
    }
    case 2: {
        IN_CALAMITY_SET(8);
        break;
    }
    case 4: {
        IN_CALAMITY_SET(10);
        break;
    }
    case 8: {
        IN_CALAMITY_SET(17);
        break;
    }
    case 16: {
        IN_CALAMITY_SET(19);
        break;
    }
    }
    return result;
}

KEPT EEUnitClass::FUN_0061e500(EEComplexUnit *unit, EEComplexUnit *target)
{
    S32 classType = mClassType;
    S32 targetType = target->mClass->mClassType;
    bool isDirect;
    bool isOnLand;
    bool isTargetOnLand;

    if (classType == kClassProjectile || classType == kClassBomb || classType == kClassMissile || classType == kClassTorpedo) {
        classType = unit->mUnknown1c0->mClassType;
        isDirect = false;
    } else
        isDirect = true;
    isOnLand = classType == kClassLand || classType == kClassLandCitizen;
    isTargetOnLand = targetType == kClassLand || targetType == kClassBuilding || targetType == kClassLandCitizen
        || targetType == kClassLandPriest || targetType == kClassBuilding19 || targetType == kClassLand15
        || targetType == kClassLandMilitaryHero || targetType == kClassLandTransport || targetType == kClassFortress
        || targetType == kClassMiningBuilding || targetType == kClassGate;
#ifdef PORT
    isTargetOnLand = isTargetOnLand || targetType == kClassPriestTower;
#endif
    if (isOnLand && isTargetOnLand && target != NULL) {
        KEPT height = isDirect ? unit->mModel.GetLocation().GetZ() : unit->mCruiseAltitude;
        height -= target->mModel.GetLocation().GetZ();
        if (height >= DAT_00917bb0.GetField_0(53) * kHeightUnit)
            return unit->GetPlayer()->GetUnknowna3c() + DAT_00917bb0.GetField_0(55);
        if (height <= -(DAT_00917bb0.GetField_0(54) * kHeightUnit))
            return DAT_00917bb0.GetField_0(56);
    }
    return 1;
}

void EEUnitClass::FUN_0061e60c(EEUnit *, Passable_0061e60c &passable)
{
    EEUnitSet *set = DAT_00917570.GetSet(98);

    SPEND(22, kNoItems.size());
    memset(passable.mIsPassable, false, sizeof passable.mIsPassable);
    if (!(mTerrain & kUnitInAir)) {
        passable.mIsPassable[1] = mCanEnter[0];
        passable.mIsPassable[8] = mCanEnter[10];
        passable.mIsPassable[9] = mCanEnter[10];
        passable.mIsPassable[7] = mCanEnter[10];
        passable.mIsPassable[3] = mCanEnter[9];
        passable.mIsPassable[2] = mCanEnter[1];
        if (mCanEnter[1]) {
            passable.mIsPassable[10] = mField_7c != 1 && mField_7c != 2;
            passable.mIsPassable[8] = mCanEnter[10] && mField_7c != 1 && mField_7c != 2;
            passable.mIsPassable[11] = mField_7c != 2;
            passable.mIsPassable[9] = mCanEnter[10] && mField_7c != 2;
        }
        if (mField_3ac)
            passable.mIsPassable[4] = true;
        if (set->FUN_0052bfa4(mIndex))
            passable.mIsPassable[14] = true;
    } else
        memset(passable.mIsPassable, true, sizeof passable.mIsPassable);
#ifdef PORT
    passable.mIsPassable[kPathAreaSpace] = mCanEnter[kTerrainSpace];
#endif
}

void EEUnitClass::FUN_0061e737(EEUnit *unit, EESoundObject *sound, float *volume, float *pan, float *pitch)
{
    GE3DPoint location;
    EEComplexUnit *complexUnit = unit->mComplexUnit;

    if (complexUnit != NULL) {
        location.SetX(complexUnit->GetX());
        location.SetY(complexUnit->GetY());
        location.SetZ(complexUnit->mModel.GetLocation().GetZ());
    } else {
        location.SetX(unit->mTileX);
        location.SetY(unit->mTileY);
        location.SetZ(unit->mTile->GetHeight());
    }
    FUN_0062ecd1(sound != NULL ? sound->mField_7c : 1.0f, location, volume, pan, pitch, 4.0f);
}

EEUnit *EEUnitClass::FUN_0061e7ba(EEPlayer *player, U32 x, U32 y, EEMap *map, float yaw)
{
    GETransformation location;
    EEUnit *unit;
    GE3DPoint point(x + 0.5f, y + 0.5f, 0.0f);
    GE3DPoint ground;
    float pitch = 0.0f;
    float roll = 0.0f;
    float z = 0.0f;

    if (mIsComplex == 0 && mIndex != kUnitPathPoint) {
        unit = EEUnit::FUN_00616776(this, x, y, player);
        if (map != NULL)
            FUN_006211d7(unit);
    } else {
        location.SetPosition(point);
        if (map != NULL) {
            map->FUN_004c0201(point, ground);
            FUN_00608392(ground);
            location.SetPosition(ground);
            if (mClassType != kClassBuilding && mClassType != kClassMiningBuilding && mClassType != kClassGate
                && mClassType != kClassFortress) {
                location.SetOrientationYPR(yaw, 0.0f, 0.0f);
                if (mField_1c8)
                    pitch = map->FUN_0051216a(location);
                if (mField_1c9)
                    roll = map->FUN_00512257(location);
                location.SetOrientationYPR(yaw, pitch, roll);
            }
        }
        U32 queues = FUN_00620eed();
        if (map != NULL) {
            z = location.GetZ();
            FUN_0061d80b(map->mTerrainMesh, x, y, z);
            location.SetZ(z);
        }
        unit = EEComplexUnit::FUN_005ea105(this, location, player, queues);
        if (map != NULL)
            FUN_0062113b((EEComplexUnit *)unit);
    }
    player->AddWaiting(unit);
    mUnitCount++;
    unit->FUN_004fcad3();
    return unit;
}

EEUnit *EEUnitClass::FUN_0061e99b(EEPlayer *player, float x, float y, EEMap *map, float yaw)
{
    GETransformation location;
    EEUnit *unit;
    GE3DPoint point(x, y, 0.0f);
    GE3DPoint ground;
    float pitch = 0.0f;
    float roll = 0.0f;
    float z = 0.0f;
    U32 tileX = UMFloorUnsigned(x);
    U32 tileY = UMFloorUnsigned(y);

    if (mIsComplex == 0 && mIndex != kUnitPathPoint) {
        unit = EEUnit::FUN_00616776(this, tileX, tileY, player);
        if (map != NULL)
            FUN_006211d7(unit);
    } else {
        location.SetPosition(point);
        if (map != NULL) {
            map->FUN_004c0201(point, ground);
            FUN_00608392(ground);
            location.SetPosition(ground);
            if (mClassType != kClassBuilding && mClassType != kClassMiningBuilding && mClassType != kClassGate
                && mClassType != kClassFortress) {
                location.SetOrientationYPR(yaw, 0.0f, 0.0f);
                if (mField_1c8)
                    pitch = map->FUN_0051216a(location);
                if (mField_1c9)
                    roll = map->FUN_00512257(location);
                location.SetOrientationYPR(yaw, pitch, roll);
            }
        }
        U32 queues = FUN_00620eed();
        if (map != NULL) {
            z = location.GetZ();
            FUN_0061d80b(map->mTerrainMesh, tileX, tileY, z);
            location.SetZ(z);
        }
        unit = EEComplexUnit::FUN_005ea105(this, location, player, queues);
        if (map != NULL)
            FUN_0062113b((EEComplexUnit *)unit);
    }
    player->AddWaiting(unit);
    mUnitCount++;
    unit->FUN_004fcad3();
    return unit;
}

EEUnit *EEUnitClass::FUN_0061eb9d(const GETransformation &transformation, U32 playerNumber, bool isPreloading, EEUnit *after)
{
    GETransformation location = transformation;
    float z = 0.0f;
    EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(playerNumber);
    EEComplexUnit *complexUnit = NULL;
    EEUnit *unit;
    S32 y;
    S32 x;

    if (!Slot54() && !DAT_0091986c)
        player->FUN_0055cd08(mIndex);
    if (mIsComplex == 1 || mIndex == kUnitPathPoint) {
        U32 queues = FUN_00620eed();
        x = UMFloor(location.GetX());
        y = UMFloor(location.GetY());
        z = location.GetZ();
        FUN_0061d80b(EEWorld::DAT_00918300.GetMap()->mTerrainMesh, x, y, z);
        location.SetZ(z);
        complexUnit = EEComplexUnit::FUN_005ea105(this, location, player, queues);
        FUN_0062113b(complexUnit);
        unit = complexUnit;
        complexUnit->FUN_005248d4();
    } else {
        x = UMFloor(location.GetX());
        y = UMFloor(location.GetY());
        unit = EEUnit::FUN_00616776(this, x, y, player);
        FUN_006211d7(unit);
    }
    if (!isPreloading)
        player->FUN_0055cd84(mIndex);
    unit->FUN_00616bf5(isPreloading);
    player->AddWaiting(unit);
    EEWorld::DAT_00918300.FUN_0053b8e7(unit, after);
    if (mIndex == kUnitAirport)
        FUN_0061f0de(complexUnit, player, isPreloading);
    if (mField_274 != NULL)
        EEWorld::DAT_00918300.mEffects->FUN_004fae07(unit, mField_274, 0, 1, 0, 0);
    mUnitCount++;
    unit->FUN_004fcad3();
    return unit;
}

EEUnit *EEUnitClass::FUN_0061ed60(S32 x, S32 y, U32 playerNumber, bool isPreloading, EEUnit *after)
{
    GETransformation location;
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    GE3DPoint point(x, y, 0.0f);
    EEComplexUnit *complexUnit = NULL;
    GE3DPoint ground;
    float pitch = 0.0f;
    float roll = 0.0f;
    float z = 0.0f;
    EEPlayer *player;
    EEUnit *unit;

    if (x != kOffTheMap && y != kOffTheMap) {
        point.SetX(point.GetX() + 0.5f);
        point.SetY(point.GetY() + 0.5f);
    }
    player = EEWorld::DAT_00918300.GetPlayer(playerNumber);
    if (!Slot54() && !DAT_0091986c)
        player->FUN_0055cd08(mIndex);
    if (mIsComplex == 0 && mIndex != kUnitPathPoint) {
        unit = EEUnit::FUN_00616776(this, x, y, player);
        FUN_006211d7(unit);
    } else {
        EEWorld::DAT_00918300.GetMap()->FUN_004c0201(point, ground);
        location.SetPosition(ground);
        if (mClassType != kClassBuilding && mClassType != kClassMiningBuilding && mClassType != kClassGate
            && mClassType != kClassFortress) {
            location.SetOrientationYPR(kPi, 0.0f, 0.0f);
            if (mField_1c8)
                pitch = map->FUN_0051216a(location);
            if (mField_1c9)
                roll = map->FUN_00512257(location);
            location.SetOrientationYPR(kPi, pitch, roll);
        }
        U32 queues = FUN_00620eed();
        z = location.GetZ();
        FUN_0061d80b(EEWorld::DAT_00918300.GetMap()->mTerrainMesh, x, y, z);
        location.SetZ(z);
        complexUnit = EEComplexUnit::FUN_005ea105(this, location, player, queues);
        FUN_0062113b(complexUnit);
        complexUnit->FUN_005248d4();
        unit = complexUnit;
        complexUnit->mUnknown188.Set(kPi, pitch, roll);
    }
    if (!isPreloading)
        player->FUN_0055cd84(mIndex);
    unit->FUN_00616bf5(isPreloading);
    player->AddWaiting(unit);
    EEWorld::DAT_00918300.FUN_0053b8e7(unit, after);
    if (mIndex == kUnitAirport)
        FUN_0061f0de(complexUnit, player, isPreloading);
    if (mField_274 != NULL)
        EEWorld::DAT_00918300.mEffects->FUN_004fae07(unit, mField_274, 0, 0, 0, 0);
    mUnitCount++;
    unit->FUN_004fcad3();
    return unit;
}

void EEUnitClass::FUN_0061efd9(EEUnit *granary, EEPlayer *player)
{
    EEUnitClass *farm = DAT_009418a0[kUnitFarm];
    S32 x = granary->mTileX;
    S32 y = granary->mTileY;
    S32 size = farm->mField_194;
    U32 number = player->GetPlayerNumber();
    S32 offset = 0;

    if (!player->FUN_0055574d(farm->mTech, 32, 1, 0, 3, 0))
        return;
    switch (size) {
    case 1:
        offset = 1;
        break;
    case 2:
        offset = 2;
        break;
    case 3:
        offset = 3;
        break;
    case 4:
        offset = 4;
        break;
    case 5:
        offset = 10;
        break;
    }
    S32 firstX = x - offset;
    S32 farmY = y + offset;
    for (S32 i = 0; i < 3; i++) {
        S32 farmX = firstX;
        for (S32 j = 0; j < 3; j++) {
            if ((farmX != x || farmY != y) && FUN_0062e940(player, kUnitFarm, farmX, farmY, size, size, false)) {
                EEUnit *unit = farm->FUN_0061ed60(farmX, farmY, number, false, NULL);
                unit->FUN_00616f30(1);
                unit->FUN_00616f9d(farmX, farmY, true);
            }
            farmX += size;
        }
        farmY -= size;
    }
}

void EEUnitClass::FUN_0061f0de(EEComplexUnit *unit, EEPlayer *player, bool isPreloading)
{
    EEUnitClass *part = DAT_009418a0[kUnitAirportPart];
    EEComplexUnit *first;
    EEComplexUnit *second;
    U32 direction = unit->mUnknown26c;
    EEComplexUnit *third;
    S32 y = unit->mTileY;
    S32 x = unit->mTileX;
    S32 size = mField_194;
    U32 number = player->GetPlayerNumber();

    switch (direction) {
    case 0:
        FUN_0061f3b6(unit);
        y += size;
        first = part->FUN_0061ed60(x, y, number, isPreloading, unit)->GetComplexUnit();
        y += size;
        second = part->FUN_0061ed60(x, y, number, isPreloading, first)->GetComplexUnit();
        third = part->FUN_0061ed60(x, y + size, number, isPreloading, second)->GetComplexUnit();
        break;
    case 1:
        FUN_0061f4a4(unit);
        y -= size;
        first = part->FUN_0061ed60(x, y, number, isPreloading, unit)->GetComplexUnit();
        y -= size;
        second = part->FUN_0061ed60(x, y, number, isPreloading, first)->GetComplexUnit();
        third = part->FUN_0061ed60(x, y - size, number, isPreloading, second)->GetComplexUnit();
        break;
    case 2:
        FUN_0061f2c1(unit);
        x += size;
        first = part->FUN_0061ed60(x, y, number, isPreloading, unit)->GetComplexUnit();
        x += size;
        second = part->FUN_0061ed60(x, y, number, isPreloading, first)->GetComplexUnit();
        third = part->FUN_0061ed60(x + size, y, number, isPreloading, second)->GetComplexUnit();
        break;
    default:
        FUN_0061f59a(unit);
        x -= size;
        first = part->FUN_0061ed60(x, y, number, isPreloading, unit)->GetComplexUnit();
        x -= size;
        second = part->FUN_0061ed60(x, y, number, isPreloading, first)->GetComplexUnit();
        third = part->FUN_0061ed60(x - size, y, number, isPreloading, second)->GetComplexUnit();
        break;
    }
    third->FUN_005f0533(second);
    second->FUN_005f0533(first);
    first->FUN_005f0533(unit);
    first->SetUnknown26c(direction);
    second->SetUnknown26c(direction);
    third->SetUnknown26c(direction);
    DAT_009128cb = false;
}

void EEUnitClass::FUN_0061f2c1(EEComplexUnit *unit)
{
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    S32 size = unit->mClass->mField_194;
    S32 length = size * 4;
    S32 y = unit->mTileY;
    S32 x = unit->mTileX;
    S32 i;
    S32 j;

    if (map == NULL)
        return;
    RTSTile *tile = map->GetTile(x, y);
    if (tile != NULL) {
        float height = tile->GetHeight();
        for (j = y; j <= y + size; j++) {
            for (i = x; i <= length + x; i++)
                map->mTerrainMesh.SetZ(i, j, height);
        }
        for (j = y; j < y + size; j++) {
            for (i = x; i < x + length; i++)
                map->GetTile(i, j)->mHeight = height;
        }
    }
}

void EEUnitClass::FUN_0061f3b6(EEComplexUnit *unit)
{
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    S32 size = unit->mClass->mField_194;
    S32 y = unit->mTileY;
    S32 length = size * 4;
    S32 theX = unit->mTileX;
    S32 x = theX;
    S32 i;
    S32 j;

    if (map == NULL)
        return;
    RTSTile *tile = map->GetTile(x, y);
    if (tile != NULL) {
        float height = tile->GetHeight();
        for (j = y; j <= y + length; j++) {
            for (i = x; i <= x + size; i++)
                map->mTerrainMesh.SetZ(i, j, height);
        }
        for (j = y; j < length + y; j++) {
            for (i = x; i < x + size; i++)
                map->GetTile(i, j)->mHeight = height;
        }
    }
}

void EEUnitClass::FUN_0061f4a4(EEComplexUnit *unit)
{
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    S32 size = unit->mClass->mField_194;
    S32 x = unit->mTileX;
    S32 y = unit->mTileY;
    S32 i;
    S32 j;

    if (map == NULL)
        return;
    RTSTile *tile = map->GetTile(x, y);
    if (tile != NULL) {
        float height = tile->GetHeight();
        S32 first = y - size * 3;
        S32 last = y + 1;
        for (j = first; j <= last; j++) {
            for (i = x; i <= x + size; i++)
                map->mTerrainMesh.SetZ(i, j, height);
        }
        for (j = first; j < last; j++) {
            for (i = x; i < x + size; i++)
                map->GetTile(i, j)->mHeight = height;
        }
    }
}

void EEUnitClass::FUN_0061f59a(EEComplexUnit *unit)
{
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    S32 size = unit->mClass->mField_194;
    S32 x = unit->mTileX;
    S32 y = unit->mTileY;
    S32 i;
    S32 j;

    if (map == NULL)
        return;
    RTSTile *tile = map->GetTile(x, y);
    if (tile != NULL) {
        float height = tile->GetHeight();
        S32 first = x - size * 3;
        S32 last = y + size;
        for (j = y; j <= last; j++) {
            for (i = first; i <= x + 1; i++)
                map->mTerrainMesh.SetZ(i, j, height);
        }
        for (j = y; j < last; j++) {
            for (i = first; i < x + 1; i++)
                map->GetTile(i, j)->mHeight = height;
        }
    }
}

void EEUnitClass::FUN_0061f68f()
{
    for (U32 i = 0; i < kUnitClassCount; i++)
        FUN_006225b1(i);
}

// Whether a projectile is in another unit's model: the unit into hit then. One that
// is being built is as high as it's done, a tenth at least (our name).
#define HIT_UNIT(unit)                                                                                        \
    if (unit->mUnknown340) {                                                                                  \
        if (projectile->mModel.Intersects(&unit->mModel, way, hasWay, detail, 1.0f, 1.0f, 1.0f))              \
            hit = unit;                                                                                       \
    } else {                                                                                                  \
        float height = (KEPT)unit->mHitPoints / unit->mUpgrade->GetHitPoints();                              \
        if (height != 0.0f) {                                                                                 \
            if (height < 0.1f)                                                                                \
                height = 0.1f;                                                                                \
            if (projectile->mModel.Intersects(&unit->mModel, way, hasWay, detail, 1.0f, 1.0f, height))        \
                hit = unit;                                                                                   \
        }                                                                                                     \
    }

EEComplexUnit *EEUnitClass::FUN_0061f6a4(EEComplexUnit *projectile)
{
    EEComplexUnit *hit = NULL;
    GE3DPoint location;
    GE3DLine way;
    GEVector direction;
    bool hasWay;
    U32 detail;
    EEUGAttackUnit *goal = dynamic_cast<EEUGAttackUnit *>(projectile->mCurrentGoal);

    location.SetX(projectile->mModel.GetLocation().GetX());
    location.SetY(projectile->mModel.GetLocation().GetY());
    location.SetZ(projectile->mModel.GetLocation().GetZ());
    location.ComputeVectorTo(projectile->mUnknown118, direction);
    if (direction.GetMagnitudeSquared() > projectile->mModel.GetScale() * projectile->mModel.GetScale()) {
        hasWay = true;
        way.Define(location, direction);
    } else
        hasWay = false;

    if (goal != NULL && goal->mTargetUnit != NULL) {
        EEComplexUnit *target = goal->mTargetUnit->mComplexUnit;
        if (target != NULL && target->mModel.GetModel() != NULL) {
            KEPT distance = projectile->mModel.GetLocation().DistanceSquaredTo(target->mModel.GetLocation());
            if (distance <= (projectile->mUpgrade->GetField_e8() + target->mUpgrade->GetField_e8())
                    * (projectile->mUpgrade->GetField_e8() + target->mUpgrade->GetField_e8())) {
                detail = target->mUpgrade->mField_e8 >= 1.5f ? 2 : 1;
                HIT_UNIT(target)
            }
        }
    }

    if (hit == NULL) {
        RTSRegionTable<EEComplexUnit *> *regions = EEWorld::DAT_00918300.GetMap()->mUnitRegions;
        U32 x = projectile->mTileX / regions->mTilesPerRegion;
        U32 y = projectile->mTileY / regions->mTilesPerRegion;
        RTSRegion<EEComplexUnit *> *units = regions->GetUnits(x, y);
        if (units != NULL) {
            U32 count = units->mUnits.size();
            for (U32 i = 0; i < count; i++) {
                if (hit != NULL)
                    break;
                EEComplexUnit *unit = units->mUnits[i];
                if (!EEUUGetIsUnitClassTargetable(unit->mClass) || unit == projectile->mUnknown1e0
                    || unit->mModel.GetModel() == NULL)
                    continue;
                detail = 1;
                if (unit->mUpgrade->mField_e8 >= 1.5f)
                    detail = 2;
                if (unit->mClass->mIsInSet9) {
                    if (!unit->FUN_006167c7(projectile)) {
                        EEComplexUnit *targetPart;
                        if (goal != NULL && goal->mTargetUnit->mComplexUnit != NULL)
                            targetPart = goal->mTargetUnit->mComplexUnit->GetFirstPart();
                        else
                            targetPart = NULL;
                        if (targetPart == unit->GetFirstPart() || !projectile->mUnknown1e0->mUpgrade->mField_219
                            || !projectile->mUnknown1e0->mUnknown342) {
                            HIT_UNIT(unit)
                        }
                    }
                } else if (unit->mPlayer != projectile->mPlayer
                           && projectile->GetPlayer()->mIsEnemy[unit->GetPlayer()->GetPlayerNumber()] != 0
                           && unit->mHitPoints > 0 && !unit->mClass->mIsProjectile
                           && (projectile->mClass->mClassType == kClassBomb
                               || unit->mClass->mClassType != kClassBuilding && unit->mClass->mClassType != kClassBuilding19
                                   && unit->mClass->mClassType != kClassMiningBuilding
                                   && unit->mClass->mClassType != kClassFortress)
                           && unit->mClass->mIndex != 315) {
                    HIT_UNIT(unit)
                }
            }
        }
    }
    if (hit != NULL && goal != NULL && projectile->mUnknown1e0 != NULL && hit != goal->mTargetUnit
        && DAT_00917570.FUN_004a7618(hit->mClass->mIndex, 42) && projectile->mUnknown1e0->mUnknown342 != true)
        projectile->mUnknown1e0->mUnknown342 = true;
    return hit;
}

bool EEUnitClass::FUN_0061fc51(EEComplexUnit *unit, EEUnit *target, bool isAnywhere)
{
    GE3DPoint location;
    EEComplexUnit *complexUnit = target->mComplexUnit;

    if (complexUnit != NULL) {
        location.SetX(complexUnit->GetX());
        location.SetY(complexUnit->GetY());
    } else {
        location.SetXY(target->GetTileX() + 0.5f, target->GetTileY() + 0.5f);
    }
    return FUN_0061fcaf(unit, location, isAnywhere);
}

// a cosine, which rounding can take out of its range (our name)
inline KEPT ToCosine(float cosine)
{
    if (cosine > 1.0f)
        return 1.0f;
    if (cosine < -1.0f)
        return -1.0f;
    return cosine;
}

bool EEUnitClass::FUN_0061fcaf(EEComplexUnit *unit, const GE3DPoint &target, bool isAnywhere)
{
    GETransformation transformation(unit->mModel.GetLocation());
    GE3DPoint location(transformation.GetX(), transformation.GetY(), 0.0f);
    GE3DPoint to(target);
    GEVector ahead(0.0f, 1.0f, 0.0f);
    GEVector turned;
    GEVector facing;
    GEVector way;

    if (unit->FUN_006178fb()->FUN_0040dd91() > 0)
        return FUN_0061fee0(unit, to, isAnywhere);
    if (to.GetX() == location.GetX() && location.GetY() == to.GetY() || mField_b4 == kTwoPi)
        return true;

    GETransformation turn;
    way.SetX(to.GetX() - location.GetX());
    way.SetY(to.GetY() - location.GetY());
    way.Normalize();
    turn.SetOrientationYPR(mField_b0, 0.0f, 0.0f);
    turn.Apply(ahead, turned);
    transformation.Apply(turned, facing);
    facing.SetZ(0.0f);
    facing.Normalize();
    KEPT angle = UMAbs(UMArcCos(ToCosine(facing.DotProduct(way))));
    if (!mField_b8) {
        if (isAnywhere) {
            if (angle <= mField_b4 * 0.5f)
                return true;
        } else if (angle <= kAimed)
            return true;
    } else {
        float back = UMAbs(angle - kPi);
        if (isAnywhere) {
            if (angle <= mField_b4 * 0.5f || back <= mField_b4 * 0.5f)
                return true;
        } else if (angle <= kAimed || back <= kAimed)
            return true;
    }
    return false;
}

bool EEUnitClass::FUN_0061fee0(EEComplexUnit *unit, const GE3DPoint &target, bool isAnywhere)
{
    GE3DPoint point;
    GE3DPoint location;
    GEVector ahead(0.0f, 1.0f, 0.0f);
    GEVector turned;
    GEVector mounted;
    GEVector facing;
    GEVector way;
    GETransformation turn;
    EEUnitClassUpgrade *upgrade = unit->mUpgrade;
    EEGraphicObject *graphic = unit->FUN_006178fb();
    U32 count = graphic->GetTurretCount();
    bool result = true;

    for (U32 i = 0; i < count && result; i++) {
        point = graphic->GetTurret(i)->mPoint;
        point.SetX(point.GetX() * upgrade->GetField_e8());
        point.SetY(point.GetY() * upgrade->GetField_e8());
        point.SetZ(point.GetZ() * upgrade->GetField_e8());
        unit->mModel.GetLocation().Apply(point, location);
        way.SetX(target.GetX() - location.GetX());
        way.SetY(target.GetY() - location.GetY());
        way.SetZ(0.0f);
        way.Normalize();
        graphic->FUN_0062636d(i);
        turn.SetOrientationYPR(unit->mUnknown204[i], 0.0f, 0.0f);
        turn.Apply(ahead, turned);
        graphic->FUN_0062637f(i).Apply(turned, mounted);
        unit->mModel.GetLocation().Apply(mounted, facing);
        facing.SetZ(0.0f);
        facing.Normalize();
        KEPT angle = UMAbs(UMArcCos(ToCosine(facing.DotProduct(way))));
        if (isAnywhere)
            result = angle <= mField_b4 * 0.5f;
        else
            result = angle <= kAimed;
    }
    return result;
}

void EEUnitClass::FUN_00620122(EEUnit *unit)
{
    float volume;
    float pan;
    float pitch;
    EEUnitClass *remains = mField_328;

    if (remains != NULL && unit->mTile != NULL)
        remains->FUN_0061ed60(unit->mTileX, unit->mTileY, EEWorld::DAT_00918300.GetPlayer(0)->GetPlayerNumber(), false,
                              NULL);
    if (mField_24c != NULL)
        EEWorld::DAT_00918300.mEffects->FUN_004fae07(unit, mField_24c, 0, 0, 0, 0);
    EESoundObject *sound = unit->mUpgrade->mField_164;
    if (sound != NULL) {
        FUN_0061e737(unit, sound, &volume, &pan, &pitch);
        gSoundManager->Play(sound->GetSound(), volume, pan, pitch, sound->IsLooping(), NULL);
    }
    EEComplexUnit *complexUnit = (EEComplexUnit *)unit;
    complexUnit->SetPhysicsAction(2);
    if (!complexUnit->mClass->mIsInSet9)
        complexUnit->FUN_005efd6d(4, -1, false);
    if (complexUnit->mUnknown335)
        complexUnit->mUnknown335 = false;
    complexUnit->FUN_005e9770();
}

void EEUnitClass::FUN_00620207(EEComplexUnit *unit)
{
    GE2DPoint location;

    if (unit->GetPlayer()->mComputerPlayer != NULL && FUN_00630466(unit, location)) {
        unit->FUN_005e9770();
        unit->FUN_005f05bd(new EEUGLocation(location, false, true, false, 0.0f, false, 0), false, 0);
        unit->FUN_005efcf0(kStatePrepareToMove);
        unit->mClass->FUN_0061ad41(unit);
    }
}

void EEUnitClass::FUN_0062028b(EEComplexUnit *unit, EEUnit *target, const GE3DPoint &location)
{
    GE3DPoint mount;
    GE3DPoint start;
    GEVector ahead(0.0f, 1.0f, 0.0f);
    GEVector facing;
    GEVector way;
    GETransformation transformation(unit->mModel.GetLocation());
    EEUnitClassUpgrade *upgrade = unit->mUpgrade;
    ModelPoints_00570597 *mounts = unit->FUN_006178fb()->mWeaponMounts[unit->mAnimation];
    S32 x;
    S32 y;

    if (mounts != NULL && mounts->GetCount() != 0) {
        U32 frame = unit->mModel.GetFrame();
        mounts->GetPoint(unit->mUnknown2e8)->FUN_004d4d8e(frame, mount);
    } else
        mount.SetXYZ(0.0f, 0.0f, 0.5f);
    mount.SetX(mount.GetX() * upgrade->GetField_e8());
    mount.SetY(mount.GetY() * upgrade->GetField_e8());
    mount.SetZ(mount.GetZ() * upgrade->GetField_e8());
    transformation.Apply(mount, start);
    transformation.SetPosition(start);
    if (mClassType == kClassBuilding) {
        way.SetX(location.GetX() - transformation.GetX());
        way.SetY(location.GetY() - transformation.GetY());
        way.SetZ(0.0f);
        way.Normalize();
        float yaw = UMArcTan2(-way.GetX(), way.GetY());
        transformation.SetOrientationYPR(yaw, 0.0f, 0.0f);
    } else if (mField_dc->mClassType != kClassBomb) {
        way.SetX(location.GetX() - transformation.GetX());
        way.SetY(location.GetY() - transformation.GetY());
        way.SetZ(0.0f);
        way.Normalize();
        KEPT yaw = (float)UMArcTan2(-way.GetX(), way.GetY());
        transformation.Apply(ahead, facing);
        yaw -= UMArcTan2(-facing.GetX(), facing.GetY());
        if (yaw < -kPi)
            yaw += kTwoPi;
        else if (yaw > kPi)
            yaw -= kTwoPi;
        transformation.Revolve(yaw, 0.0f, 0.0f);
    }

    x = UMFloor(transformation.GetX());
    y = UMFloor(transformation.GetY());
    if (EEWorld::DAT_00918300.GetMap()->FUN_004039ac(x, y) == NULL) {
        start.SetX(transformation.GetX());
        start.SetY(transformation.GetY());
        start.SetZ(transformation.GetZ());
        EEWorld::DAT_00918300.GetMap()->FUN_005185ca(start, x, y);
    }
    EEUnit *projectile = mField_dc->FUN_0061ed60(x, y, unit->GetPlayer()->GetPlayerNumber(), false, unit);
    projectile->GetComplexUnit()->mModel.SetLocation(transformation);
    if (mField_27c != NULL)
        EEWorld::DAT_00918300.mEffects->FUN_004fae07(projectile, mField_27c, 0, 0, 0, 0);
    projectile->GetComplexUnit()->SetUnknown1c0(this);
    projectile->GetComplexUnit()->FUN_005f351d(unit);
    EEUnitGoal *goal;
    if (target != NULL)
        goal = new EEUGAttackUnit(projectile->GetComplexUnit(), target, false);
    else
        goal = new EEUGAttackGround(location, false);
    projectile->GetComplexUnit()->FUN_005f05bd(goal, false, 0);
    projectile->GetComplexUnit()->FUN_0054a55b(unit->mVelocity);
    projectile->GetComplexUnit()->SetCruiseAltitude(unit->mModel.GetLocation().GetZ());
    mField_dc->FUN_00606109(projectile->GetComplexUnit(), location);
    if (unit->mClass->mClassType == 366)
        unit->FUN_005efcf0(kStateIdle);
}

void EEUnitClass::FUN_00620687(EEComplexUnit *unit)
{
    EEUnitGoal *goal = unit->mCurrentGoal;
    GE2DPoint to;
    EEComplexUnit *attacker = FUN_0062fe01(unit);

    if (attacker != NULL) {
        S32 distance;
        S32 direction;
        S32 tries;

        if (unit->GetPlayer()->GetPlayerNumber() != 0) {
            distance = URound(unit->mUpgrade->mLineOfSight * 1.5f);
            direction = FUN_0045049e(unit, attacker);
            direction = FUN_00632ffc(direction, 1);
        } else {
            distance = gPhysicsThread->FUN_005531c2(1, 2);
            direction = FUN_0045049e(unit, attacker);
            direction = FUN_00632ffc(direction, 0);
        }
        tries = 0;
        do {
            GE3DPoint here(unit->mModel.GetLocation().GetPosition());
            FUN_00632f73(GE2DPoint(here.GetX(), here.GetY()), to, direction, distance);
            direction = (direction + 1) % 8;
            tries++;
            if (tries > 7)
                break;
            if (FUN_0062c7c8(U2DPoint<S32>(UMFloor(to.GetX()), UMFloor(to.GetY())), unit))
                break;
        } while (true);
        if (tries <= 7) {
            S32 y = UMFloor(to.GetY());         // not used
            S32 x = UMFloor(to.GetX());
            EEUnitGoal *flight = new EEUGLocation(to, true, true, false, 0.0f, false, 0);
            if (goal != NULL && goal->mKind == kGoalExplore)
                unit->FUN_005f05bd(flight, true, 0);
            else
                unit->FUN_005f05bd(flight, false, 0);
            unit->FUN_005efcf0(kStatePrepareToMove);
            FUN_0061ad41(unit);
            return;
        }
    }
    unit->FUN_005efcf0(kStateIdle);
    unit->mClass->FUN_0061ad41(unit);
}

void EEUnitClass::FUN_00620830(EEComplexUnit *unit)
{
    GE3DPoint location;
    GETransformation ripple;
    ModelPoints_00570597 *points = unit->FUN_006178fb()->FUN_004d291f(unit->GetAnimation(), 34);

    if (points != NULL && points->mPoints.size() != 0
        && FUN_00631b64(unit, EEWorld::DAT_00918300.GetOwnPlayer(), true)) {
        GETransformation transformation(false);
        transformation = unit->mModel.GetLocation();
        points->FUN_004daa16(transformation, unit->mModel.GetScale());
        for (U32 i = 0; i < points->mPoints.size(); i++) {
            points->GetPoint(i)->FUN_004d4ec4(unit->mModel.GetFrame(), transformation, location);
            RTSTile *tile = EEWorld::DAT_00918300.GetMap()->GetTile(UMFloor(location.GetX()), UMFloor(location.GetY()));
            if (tile != NULL && tile->GetHeight() < 0.0f && location.GetZ() < 0.0f) {
                ripple.SetOrientationYPR(UMArcTan2(transformation.GetElement(1, 0), transformation.GetElement(0, 0)), 0.0f,
                                         0.0f);
                ripple.SetPosition(location);
                EEWorld::DAT_00918300.mEffects->FUN_004fbb11(ripple, mField_25c, NULL);
            }
        }
    }
}

void EEUnitClass::FUN_00620a1c(EEUnit *unit, std::vector<U2DPoint<S32> > *tiles, bool isPastWalls, bool isAdding)
{
    if (!isAdding && tiles->size() > 0)
        tiles->clear();
    FUN_00630de5(isPastWalls, unit->mTileX, unit->mTileY, mField_194, *tiles, isAdding);
}

bool EEUnitClass::FUN_00620a68(EEComplexUnit *unit, PASSED distance, EEComplexUnit *&found)
{
    std::vector<EEComplexUnit *> units;
    bool result = false;
    GE3DPoint location;

    distance = distance == 0.0f ? unit->mUpgrade->mLineOfSight : (KEPT)distance;
    unit->FUN_00616b0c(location);
    found = NULL;
    if ((U32)FUN_00635f39(location, distance, units) > 0) {
        for (S32 i = units.size() - 1; i >= 0; i--) {
            EEUnit *other = units[i];
            if (FUN_00630e07(unit, other) && unit->FUN_005ecad0(other)) {
                found = static_cast<EEComplexUnit *>(other);
                result = true;
                break;
            }
        }
    }
    return result;
}

EEAIContinent *EEUnitClass::FUN_00620b3a(EEUnit *unit, EEUnit *other)
{
    std::vector<U2DPoint<S32> > tiles;
    EEAIContinent *result = NULL;
    bool isFound = false;
    EEAIContinent *continent = NULL;

    if (other != NULL)
        continent = DAT_00917bc8.FUN_0042c49a(other);
    FUN_00620a1c(unit, &tiles, true, false);
    if (tiles.size() > 0) {
        for (S32 i = tiles.size() - 1; i >= 0 && !isFound; i--) {
            result = DAT_00917bc8.FUN_0041c537(tiles[i].GetX(), tiles[i].GetY());
            RTSTile *tile = EEWorld::DAT_00918300.GetMap()->FUN_0040dd00(tiles[i]);
            isFound = result != NULL && tile != NULL && result->mKind == 1 && tile->mTerrainType != 9
                && (continent == NULL || result == continent);
        }
    }
    return result;                  // the last one, if none is right
}

// Whether something is in a unit's way on a tile that isn't there, or that
// another doesn't let it on to.
void EEUnitClass::FUN_00620c31(EEComplexUnit *unit)
{
    bool isXBlocked = false;
    bool isYBlocked = false;
    GE3DPoint location;
    EEUnit *other = NULL;
    bool isBlocked = false;
    RTSTileUnit *link;
    RTSTile *tile;

    if ((mTerrain & kUnitOnLand) && unit->FUN_005eddf2(location) == 0) {
        tile = EEWorld::DAT_00918300.GetMap()->FUN_004039ac(UMFloor(location.GetX()), UMFloor(location.GetY()));
        if (tile != NULL) {
            for (link = tile->mFirstUnit; link != NULL && !isBlocked; link = link->mNext) {
                other = (EEUnit *)link->mUnit;
                if (other != NULL && !other->FUN_006167c7(unit))
                    isBlocked = true;
            }
        }
        if (!isBlocked && UMAbs(UMFloor(unit->GetX()) - UMFloor(location.GetX())) == 1
            && UMAbs(UMFloor(unit->GetY()) - UMFloor(location.GetY())) == 1) {
            tile = EEWorld::DAT_00918300.GetMap()->GetTile(UMFloor(unit->GetX()), UMFloor(location.GetY()));
            if (tile != NULL) {
                for (link = tile->mFirstUnit; link != NULL && !isXBlocked; link = link->mNext) {
                    other = (EEUnit *)link->mUnit;
                    if (other != NULL && !other->FUN_006167c7(unit))
                        isXBlocked = true;
                }
            } else
                isXBlocked = true;
            if (isXBlocked) {
                tile = EEWorld::DAT_00918300.GetMap()->GetTile(UMFloor(location.GetX()), UMFloor(unit->GetY()));
                if (tile != NULL) {
                    for (link = tile->mFirstUnit; link != NULL && !isYBlocked; link = link->mNext) {
                        other = (EEUnit *)link->mUnit;
                        if (other != NULL && !other->FUN_006167c7(unit))
                            isYBlocked = true;
                    }
                } else
                    isYBlocked = true;
            }
            isBlocked = isXBlocked && isYBlocked;
        }
        if (isBlocked) {
            unit->FUN_005eff37(other);
            unit->SetCollisionState(2);
        }
    }
    unit->FUN_005edcf4();
}

U32 EEUnitClass::FUN_00620eed()
{
#ifdef PORT
    if (IsConquest()) {                 // aoc:00634ea2: seaplanes start from naval yards, and there are space carriers
        if (mIndex == kUnitAirport)
            return 5;
        if (mIndex == kNavalYard)
            return 3;
        if (((mClassType == kClassNavalBuilding || mClassType == kClassSpaceCarrier) && mField_344 != 0)
            || mClassType == kClassBuilding || mClassType == kClassAirplane || mClassType == kClassSpaceFighter)
            return 2;
        return 1;
    }
#endif
    if (mIndex == kUnitAirport)
        return 4;
    if (mIndex == 126 || mIndex == 127 || mClassType == kClassBuilding || mClassType == kClassAirplane)
        return 2;
    return 1;
}

void EEUnitClass::FUN_00620f1e(S32 set, std::vector<EEUnitClass *> &classes)
{
    classes.clear();
    for (U32 i = 0; i < kUnitClassCount; i++) {
        EEUnitClass *unitClass = DAT_009418a0[i];
        if (unitClass != NULL && DAT_00917570.FUN_004a7618(unitClass->GetIndex(), set) == true)
            classes.push_back(unitClass);
    }
}

bool EEUnitClass::FUN_00620f6b(U32 unitClass)
{
    bool result = false;

    switch (mIndex) {
    case 34:
    case 54:
    case 63:
    case 64:
    case 68:
    case 69:
    case 586:
        switch (unitClass) {
        case 34:
        case 54:
        case 63:
        case 64:
        case 68:
        case 69:
        case 586:
            result = true;
            break;
        }
        break;
    case 35:
    case 41:
        if (unitClass == 35 || unitClass == 41)
            result = true;
        break;
    case 36:
    case 65:
        if (unitClass == 36 || unitClass == 65)
            result = true;
        break;
    }
    return result;
}

bool EEUnitClass::FUN_00620ff4(S32 unitClass) const
{
    bool result = false;

    if ((mIndex == 35 || mIndex == 41) && (unitClass == 35 || unitClass == 41))
        result = true;
    return result;
}

void EEUnitClass::FUN_00621019(EEComplexUnit *unit)
{
    U32 effectID = 0;
    EEUGHealUnit *goal = (EEUGHealUnit *)unit->mCurrentGoal;

    unit->FUN_005e9770();
    if (goal == NULL || !goal->FUN_00612c2f(unit, goal->FUN_004a9a9e()))
        return;
    unit->FUN_005efd6d(3, -1, false);

    EEGraphicEffect *effect = unit->mClass->mField_264;
    if (effect == NULL)
        return;
    switch ((U32)effect->mField_6c) {
    case 20:
    case 22:
    case 33:
    case 38:
    case 64:
        if (EEWorld::DAT_00918300.GetEffects()->FUN_004fb4df(unit, goal->FUN_004a9a9e(), effect, &effectID) != 0)
            return;
        break;
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 13:
    case 14:
    case 15:
    case 16:
    case 18:
    case 30:
    case 35:
    case 36:
    case 39:
    case 40:
    case 41:
    case 43:
    case 44:
    case 58:
    case 59:
        if (EEWorld::DAT_00918300.GetEffects()->FUN_004fae07(goal->FUN_004a9a9e(), effect, &effectID, 0, 0, 0) != 0)
            return;
        break;
    }
    if (unit->mUnknown2c0 != effectID)
        unit->mUnknown2c0 = effectID;
}

void EEUnitClass::FUN_0062113b(EEComplexUnit *unit)
{
    unit->SetUnknown22c(mField_398);
    unit->FUN_00616f30(unit->mUpgrade->mHitPoints);
    unit->SetUnknown29c(unit->mUpgrade->mHitPoints);
    unit->FUN_0054a55b(0.0f);
    unit->SetAmmunition(mAmmunition);
    unit->SetBehavior(mBehavior);
    unit->FUN_005efcf0(kStateIdle);
    FUN_0061ad41(unit);
}

void EEUnitClass::FUN_006211d7(EEUnit *unit)
{
    unit->FUN_00616f30(unit->mUpgrade->mHitPoints);
}

void EEUnitClass::FUN_006211ec(EEUnit *unit)
{
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    U2DPoint<S32> region;
    RTSRegionTable<EEComplexUnit *> *regions = map->mUnitRegions;

    if (unit->mLink != NULL && !unit->FUN_0046efcf()) {
        region = regions->GetRegion(unit->mTileX, unit->mTileY);
        EEComplexUnit *complexUnit = unit->mComplexUnit;
        RTSRegion<EEComplexUnit *> *units = regions->FUN_00414c3e(region);
        if (units != NULL)
            units->mUnits.push_back(complexUnit);
    }
}

void EEUnitClass::FUN_00621259(EEUnit *unit)
{
    RTSTile *tile = unit->mTile;

    if (tile != NULL)
        tile->mFirstUnit = tile->FUN_00516bc1(unit, tile->mFirstUnit);
}

extern const float kNear;           // (our name) 0.01

void EEUnitClass::FUN_00621277(EEComplexUnit *unit, const GE3DPoint &from, const GE3DPoint &to, bool isForced)
{
    GE3DPoint start(from.GetX(), from.GetY(), 0.0f);
    GE3DPoint end(to.GetX(), to.GetY(), 0.0f);
    GEVector way;
    std::vector<GE3DPoint> points;
    // half of the circle it turns in is as long
    float step = (float)(unit->FUN_0046123f() * 2.0f) / unit->FUN_0054a4e7();
    float height = unit->mClass->mField_1d4;

    way.SetX(end.GetX() - start.GetX());
    way.SetY(end.GetY() - start.GetY());
    way.SetZ(0.0f);
    if (way.GetMagnitudeSquared() > (float)(kNear * kNear)) {
        from.InterpolateTo(to, step, points);
        U32 count = points.size();
        for (U32 i = 1; i < count; i++)
            FUN_0061d72c(unit, points[i].GetX(), points[i].GetY(), height, isForced);
    } else
        FUN_0061d72c(unit, to.GetX(), to.GetY(), to.GetZ(), isForced);
}

bool EEUnitClass::FUN_006213d8(EEComplexUnit *unit, float distance)
{
    GE3DPoint location;
    bool result = false;

    if (unit->mCollisionState == 8) {
        result = true;
    } else {
        U32 count = unit->mWaypoints.size();
        unit->FUN_005ec69d(location);
        location.SetZ(0.0f);
        // the last waypoint of the last order has to be reached better
        if (count > 1
            || unit->mCurrentGoal != NULL
                && (unit->FUN_005f3473(0).size() > 1 && unit->mCurrentGoal->mKind == 1
                    || unit->mCurrentGoal->mKind == 10)) {
            if (distance > mInnerCollisionSphere)
                result = false;
            else if (unit->GetTileX() == UMFloor(location.GetX()) && unit->GetTileY() == UMFloor(location.GetY()))
                result = true;
            else if (distance < 0.05f)
                result = true;
            else
                result = false;
        } else if (count == 1) {
            if (distance < 0.05f)
                result = true;
            else
                result = false;
        }
    }
    return result;
}

void EEUnitClass::FUN_006214cb()
{
    U32 i;

    for (i = 0; i < 2; i++) {
        if (mField_154[i] != NULL)
            mField_154[i]->FUN_004d49a6();
    }
    for (i = 0; i < 2; i++) {
        if (mField_15c[i] != NULL)
            mField_15c[i]->FUN_004d49a6();
    }
    if (mField_164 != NULL)
        mField_164->FUN_004d49a6();
    if (mField_150 != NULL)
        mField_150->FUN_004d49a6();
    if (mGraphic != NULL)
        mGraphic->FUN_004d29bc();
    if (mButton != NULL)
        mButton->FUN_004cfdcd();
}

void EEUnitClass::FUN_00621544(EEPlayer *player)
{
    EETechTree *techTree = player->mTechTree;
    S32 i;

    if (techTree != NULL) {
        for (i = 0; i < (S32)mBuildTechCount; i++) {
            EETechTreeNode *technology = techTree->FUN_004019a1(mBuildTechs[i]);
            if (technology != NULL) {
                if (player->Slot74() == true)
                    technology->mButton->FUN_004cfdcd();
                if (technology->mData->mKind == 5)
                    EECalamityManager::Instance()->FUN_004a90a8(player, technology->mData->mField_cc);
            }
        }
    }
    for (i = 0; i < 9; i++) {
        if ((U32)mField_16c[i] >= 2 && (U32)mField_16c[i] < 50 && player->Slot74() == true)
            EEButtonObject::FUN_005bb037(mField_16c[i])->FUN_004cfdcd();
    }
}

void EEUnitClass::FUN_00621605(EEPlayer *player)
{
    if (mIndex == kUnitAirport) {
        player->FUN_00558cb6(kUnitAirportPart, 0x7f);
        EEGraphicEffect::FUN_00404c83(212)->FUN_004d15a2(false);
        EEGraphicEffect::FUN_00404c83(213)->FUN_004d15a2(false);
        EEGraphicEffect::FUN_00404c83(214)->FUN_004d15a2(false);
    }
    if (mIndex == 698 || mIndex == 52)
        player->FUN_00558cb6(kUnitFarm, 0x7f);
    if (mField_dc != NULL)
        player->FUN_00558cb6(mField_dc->mIndex, 0x7f);
    if (mField_324 != NULL)
        player->FUN_00558cb6(mField_324->mIndex, 0x7f);
    if (mField_328 != NULL)
        player->FUN_00558cb6(mField_328->mIndex, 0x7f);
    if (mField_384 != NULL)
        player->FUN_00558cb6(mField_384->mIndex, 0x7f);
    if (mField_274 != NULL)
        mField_274->FUN_004d15a2(false);
    if (mField_24c != NULL)
        mField_24c->FUN_004d15a2(false);
    if (mField_250 != NULL)
        mField_250->FUN_004d15a2(false);
    if (mField_264 != NULL)
        mField_264->FUN_004d15a2(false);
    if (mField_268 != NULL)
        mField_268->FUN_004d15a2(false);
    if (mField_258 != NULL)
        mField_258->FUN_004d15a2(false);
    if (mField_254 != NULL)
        mField_254->FUN_004d15a2(false);
    if (mField_25c != NULL)
        mField_25c->FUN_004d15a2(false);
    if (mField_260 != NULL)
        mField_260->FUN_004d15a2(false);
    if (mField_26c != NULL)
        mField_26c->FUN_004d15a2(false);
    if (mField_270 != NULL)
        mField_270->FUN_004d15a2(false);
    if (mField_278 != NULL)
        mField_278->FUN_004d15a2(false);
    if (mField_27c != NULL)
        mField_27c->FUN_004d15a2(false);
    if (mField_280 != NULL)
        mField_280->FUN_004d15a2(false);
    if (mField_284 != NULL)
        mField_284->FUN_004d15a2(false);
    if (mField_288 != NULL)
        mField_288->FUN_004d15a2(false);
    if (mField_28c != NULL)
        mField_28c->FUN_004d15a2(false);
    if (mField_290 != NULL)
        mField_290->FUN_004d15a2(false);
    if (mField_294 != NULL)
        mField_294->FUN_004d15a2(false);
    if (mField_298 != NULL)
        mField_298->FUN_004d15a2(false);
    if (mField_29c != NULL)
        mField_29c->FUN_004d15a2(false);
    if (mField_2a0 != NULL)
        mField_2a0->FUN_004d15a2(false);
    if (mField_2a4 != NULL)
        mField_2a4->FUN_004d15a2(false);
    if (mField_2ac != NULL)
        mField_2ac->FUN_004d15a2(false);
    if (mField_2a8 != NULL)
        mField_2a8->FUN_004d15a2(false);
    if (mField_2b0 != NULL)
        mField_2b0->FUN_004d15a2(false);
    mUnknown627 = true;
}

void EEUnitClass::FUN_0062188d()
{
    FSFileSpec *theDbFile = NULL;
    S32 theResult;
    EEUnitClass *unitClass;
    U32 counts[kClassTypeRoom];
    U32 count;
    U32 total;
    U32 i;

    theResult = DAT_0091978c->FindFile(DAT_008d18a8, theDbFile);
    VERIFY_AT(4730, theResult == keseOK);
    VERIFY_AT(4731, theDbFile != NULL);
    theResult = DAT_009182e8.FUN_004d0825(*theDbFile);
    VERIFY_AT(4733, theResult == keseOK);
    delete theDbFile;
    for (i = 0; i < kUnitClassCount; i++)
        DAT_009418a0[i] = NULL;
    for (i = 0; i < kClassTypeCount; i++)
        counts[i] = 0;
    count = DAT_009182e8.FUN_004d080b();
    for (i = 0; i < count; i++) {
        EEDbObject *object = DAT_009182e8.FUN_004d07e0(i);
        DbObjectRow &row = object->mRow;
        if (!row.inGame || row.index == -1)
            continue;
        switch (row.classType) {
        case kClassAmbient:
            unitClass = new EEUCAmbient(row);
            break;
        case kClassResource:
            unitClass = new EEUCResource(row);
            break;
        case kClassBuilding:
        case kClassBuilding19:
            unitClass = new EEUCBuilding(row, EEPhysicsModel::Get(kPhysicsModelBuilding));
            break;
        case kClassAirplane:
            unitClass = new EEUCAirplane(row, EEPhysicsModel::Get(kPhysicsModelAirplane));
            break;
        case kClassNaval:
            unitClass = new EEUCNaval(row);
            break;
        case kClassLandCitizen:
            unitClass = new EEUCLandCitizen(row);
            break;
        case kClassNavalCitizen:
            unitClass = new EEUCNavalCitizen(row);
            break;
        case kClassHelicopter:
            unitClass = new EEUCHelicopter(row);
            break;
        case kClassProjectile:
            unitClass = new EEUCProjectile(row);
            break;
        case kClassBomb:
            unitClass = new EEUCBomb(row);
            break;
        case kClassMissile:
            unitClass = new EEUCMissile(row);
            break;
        case kClassLandPriest:
            unitClass = new EEUCLandPriest(row);
            break;
        case kClassNavalPriest:
            unitClass = new EEUCNavalPriest(row);
            break;
        case kClassNavalBuilding:
            unitClass = new EEUCNavalBuilding(row);
            break;
        case kClassTorpedo:
            unitClass = new EEUCTorpedo(row);
            break;
        case kClassSubmergedNaval:
            unitClass = new EEUCSubmergedNaval(row, EEPhysicsModel::Get(kPhysicsModelSubmergedNaval));
            break;
        case kClassLandTransport:
            unitClass = new EEUCLandTransport(row);
            break;
        case kClassHelicopterTransport:
            unitClass = new EEUCHelicopterTransport(row);
            break;
        case kClassNavalTransport:
            unitClass = new EEUCNavalTransport(row);
            break;
        case kClassFortress:
            unitClass = new EEUCFortress(row);
            break;
        case kClassLandMilitaryHero:
            unitClass = new EEUCLandMilitaryHero(row);
            break;
        case kClassMiningBuilding:
            unitClass = new EEUCMiningBuilding(row);
            break;
        case kClassGate:
            unitClass = new EEUCGate(row);
            break;
        case kClassHelicopterPriest:
            unitClass = new EEUCHelicopterPriest(row);
            break;
        case kClassSeaAnimal:
            unitClass = new EEUCSeaAnimal(row);
            break;
        case kClassAirAnimal:
            unitClass = new EEUCAirAnimal(row);
            break;
        case kClassLand:
        case kClassLand8:
        case kClassLand15:
            unitClass = new EEUCLand(row);
            break;
#ifdef PORT
        case kClassPriestTower:
            unitClass = new EEUCBuildingPriest(row);
            break;
        case kClassCapitalShip:
            unitClass = new EEUCSpaceship(row);
            break;
        case kClassSpaceCarrier:
            unitClass = new EEUCSpaceBuilding(row);
            break;
        case kClassSpaceTransport:
            unitClass = new EEUCSpaceTransport(row);
            break;
        case kClassSpaceFighter:
            unitClass = new EEUCPlanetSpaceship(row);
            break;
#endif
        default:
            unitClass = NULL;
            goto add;
        }
        counts[row.classType]++;
    add:
        FUN_0062251a(unitClass);
        if (unitClass != NULL)
            unitClass->Dereference();
    }
    for (i = 0; i < count; i++) {
        unitClass = DAT_009418a0[i];
        if (unitClass == NULL)
            continue;
        DbObjectRow &row = DAT_009182e8.FUN_004d07e0(i)->mRow;
        if (row.field_dc > 0) {
            unitClass->mField_dc = DAT_009418a0[row.field_dc];
            unitClass->mField_dc->Reference();
        }
        if (row.field_324 > 0) {
            unitClass->mField_324 = DAT_009418a0[row.field_324];
            unitClass->mField_324->Reference();
        }
        if (row.field_328 > 0) {
            unitClass->mField_328 = DAT_009418a0[row.field_328];
            unitClass->mField_328->Reference();
        }
        if (row.field_384 > 0) {
            unitClass->mField_384 = DAT_009418a0[row.field_384];
            unitClass->mField_384->Reference();
        }
        unitClass->mIsInSet9 = DAT_00917570.FUN_004a7618(unitClass->mIndex, 0x9);
        unitClass->mIsInSet38 = DAT_00917570.FUN_004a7618(unitClass->mIndex, 0x38);
        unitClass->mIsInSet6e = DAT_00917570.FUN_004a7618(unitClass->mIndex, 0x6e);
        unitClass->mIsInSet71 = DAT_00917570.FUN_004a7618(unitClass->mIndex, 0x71);
        unitClass->mIsInSet81 = DAT_00917570.FUN_004a7618(unitClass->mIndex, 0x81);
        unitClass->mIsInSet8a = DAT_00917570.FUN_004a7618(unitClass->mIndex, 0x8a);
        unitClass->mIsInSet86 = DAT_00917570.FUN_004a7618(unitClass->mIndex, 0x86);
    }
    total = 0;
    for (i = 0; i < kClassTypeCount; i++)
        total += counts[i];
    DAT_009182e8.FUN_004d08f0();
    std::sort(DAT_00941890.begin(), DAT_00941890.end(), UnitClassLess());
}

EEUnitAction *EEUnitClass::FUN_00622017(U32 state)
{
    EEUnitAction *action = NULL;
    EEUnitActionMap::iterator i;

    if (mActions != NULL) {
        i = mActions->find(state);
        if (i != mActions->end())
            action = i->second;
    }
    return action;
}

void EEUnitClass::FUN_00622050(EEComplexUnit *unit)
{
    float step = unit->mUpgrade->GetTurretMaxAngularVelocity() * gPhysicsThread->GetUnknown8c();
    U32 count = unit->FUN_006178fb()->FUN_0040dd91();

    if (unit->mHitPoints > 0) {
        for (U32 i = 0; i < count; i++) {
            KEPT angle = unit->mUnknown204[i];
            if (angle > 0.0f) {
                angle -= step;
                if (angle < 0.0f)
                    angle = 0.0f;
            } else if (angle < 0.0f) {
                angle += step;
                if (angle > 0.0f)
                    angle = 0.0f;
            }
            unit->SetTurretAngle(i, angle);
        }
    }
}

void EEUnitClass::FUN_006220e8(EEComplexUnit *unit)
{
    GETransformation transformation;
    GE3DPoint location;

    if (unit->mCurrentGoal == NULL) {
        unit->SetPhysicsAction(0);
        unit->FUN_005e9770();
        location.SetXY(unit->GetTileX() + 0.5f, unit->GetTileY() + 0.5f);
        location.SetZ(unit->mClass->mField_a8 == true ? unit->mCruiseAltitude : unit->mTile->GetHeight());
        unit->FUN_005f05bd(new EEUGLocation(location, false, true, false, 0.0f, false, 0), false, 0);
    } else {
        GE3DPoint to(unit->GetTileX() + 0.5f, unit->GetTileY() + 0.5f, unit->mModel.GetLocation().GetZ());
        S32 x;
        S32 y;

        unit->mModel.GetLocation().GetPosition(location);
        KEPT wayX = to.GetX() - location.GetX();
        KEPT wayY = to.GetY() - location.GetY();
        float yaw = UMArcTan2(-wayX, wayY);
        transformation.SetPosition(to);
        transformation.SetOrientationYPR(yaw, 0.0f, 0.0f);
        unit->mUnknown188.Set(yaw, 0.0f, 0.0f);
        to.SetXYZ(0.0f, 1.0f - At(DAT_00917bb0.mRows, 78).field_0, 0.0f);
        transformation.Apply(to, location);
        transformation.SetPosition(location);
        FUN_0063854f(transformation, unit, x, y);
    }
}

void EEUnitClass::FUN_006222a8(EEComplexUnit *unit)
{
    EEAIGPModifierEnemyAvoidance *modifier = NULL;
    GE3DPoint to;
    EEUnitGoal *goal = unit->mCurrentGoal;

    unit->FUN_005e9770();
#ifdef PORT
    // Straight to the real goal, past the graph's places on the way to it. Not in formation, whose places those are, nor
    // for those that avoid enemies, as the graph does that
    std::vector<GE3DPoint> whole;
    EEUnitGoal *last = unit->mUnknown1ec != NULL ? unit->mUnknown1ec : goal;
    bool isInFormation = unit->mActiveGroup != NULL && unit->mActiveGroup->mFormation != NULL;
    if (IsFixed(kFixWaysAreFoundAtOnce) && unit->mUpgrade->GetSpeed() > 0.0f && !isInFormation && !unit->GetPlayer()->FUN_0043fee3(unit)) {
        last->FUN_006283f8(unit, to);
        if (DAT_00917d00.FindWayAtOnce(unit, unit->GetTilePoint(), U2DPoint<S32>(UMFloor(to.GetX()), UMFloor(to.GetY())), whole)) {
            unit->DropAutoWaypoints();
            goal = unit->mCurrentGoal;
        }
    }
    if (whole.empty())                              // where a goal is can depend on when it's asked
#endif
    goal->FUN_006283f8(unit, to);
#ifdef PORT
    if (mTerrain & (kUnitOnWater | kUnitInSpace))
        unit->FUN_005ea17a(true);
#else
    if (mTerrain & kUnitOnWater)
        unit->FUN_005ea17a(true);
#endif
    if (unit->mUpgrade->GetSpeed() > 0.0f) {
        GE3DPoint location;
        GEVector ahead(0.0f, 1.0f, 0.0f);
        GEVector facing;

        const GETransformation &at = unit->mModel.GetLocation();
        if (at.GetX() == to.GetX() && at.GetY() == to.GetY() && at.GetZ() == to.GetZ())
            DAT_00917d00.FUN_004a35aa(unit, true);
        else {
            location.SetXYZ(at.GetX(), at.GetY(), 0.0f);
            if (unit->mUnknown214 == -10000.0f) {
                unit->mModel.GetLocation().Apply(ahead, facing);
                float yaw = UMArcTan2(-facing.GetX(), facing.GetY());
                if (unit->mUnknown118 != location)
                    unit->mUnknown118 = location;
                unit->SetUnknown214(yaw);
            }

            S32 none = -1;
            bool isAlone;
            EEUGLocation *move = goal->mKind == kGoalLocation ? (EEUGLocation *)goal : NULL;
            S32 priority = none;
            if (move != NULL) {
                isAlone = !move->mIsAutoWaypoint && !goal->mUnknown1d;
                if (move->mGroupPathState == 1) {
                    priority = 15;
                    move->mGroupPathState = 2;
                }
            } else
                isAlone = !goal->mUnknown1d;
            if (unit->GetPlayer()->FUN_0043fee3(unit))
                modifier = new EEAIGPModifierEnemyAvoidance(unit->GetPlayer()->GetPlayerNumber());
            goal->mUnknown18++;
#ifdef PORT
            if (!whole.empty())
                DAT_00917d00.TakeWay(unit, U2DPoint<S32>(UMFloor(to.GetX()), UMFloor(to.GetY())), whole);
            else
#endif
            DAT_00917d00.FUN_004a1aff(unit, U2DPoint<S32>(unit->mTileX, unit->mTileY),
                                      U2DPoint<S32>(UMFloor(to.GetX()), UMFloor(to.GetY())), 0, priority, isAlone,
                                      modifier);
            if (modifier != NULL)
                modifier->Dereference();
        }
    }
    if (unit->mWaypoints.size() == 0)
        unit->SetPhysicsAction(4);
}

void EEUnitClass::FUN_00622501()
{
    if (--mUnitCount == 0)
        mUnknown5a8 = TMGetTime();
}

void EEUnitClass::FUN_0062251a(EEUnitClass *unitClass)
{
    if (unitClass != NULL) {
        unitClass->Reference();
        DAT_009418a0[unitClass->mIndex] = unitClass;
        DAT_00941890.push_back(unitClass->mIndex);
    }
}

void EEUnitClass::FUN_00622544(EEUnit *unit)
{
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    U2DPoint<S32> region;
    RTSRegionTable<EEComplexUnit *> *regions = map->mUnitRegions;

    if (unit->mLink != NULL && !unit->FUN_0046efcf()) {
        region = regions->GetRegion(unit->mTileX, unit->mTileY);
        EEComplexUnit *complexUnit = unit->mComplexUnit;
        RTSRegion<EEComplexUnit *> *units = regions->FUN_00414c3e(region);
        if (units != NULL)
            units->FUN_00625c84(complexUnit);
    }
}

void EEUnitClass::FUN_006225b1(U32 index)
{
    if (DAT_009418a0[index] != NULL)
        DAT_009418a0[index]->Dereference();
    DAT_009418a0[index] = NULL;
}

void EEUnitClass::FUN_006225d3(EEUnit *unit)
{
    if (unit->mTile != NULL)
        unit->mTile->FUN_00519fc1(unit);
}

inline S32 Distance(S32 distance)
{
    return distance < 0 ? -distance : distance;
}

// whether the unit can go there from its tile, past both corners
#define CAN_CROSS(unit, tile)                                                                                  \
    (Distance(tile.GetX() - unit->mTileX) == 1 && Distance(tile.GetY() - unit->mTileY) == 1                         \
     && FUN_00637c09(tile.GetX(), unit->mTileY, 0.0f, &other, true)                                            \
     && FUN_00637c09(unit->mTileX, tile.GetY(), 0.0f, &other, true))

#define COUNT_UNITS(count, tile)                                                                               \
    for (RTSTileUnit *there = EEWorld::DAT_00918300.GetMap()->FUN_004039ac(tile.GetX(), tile.GetY())->mFirstUnit;  \
         there != NULL; there = there->mNext)                                                                  \
        count++;

void EEUnitClass::FUN_006225e7(EEComplexUnit *unit)
{
    const S32 kFree = 0x7fffffff;

    std::vector<GE3DPoint> path;
    std::vector<U2DPoint<S32> > way;
    std::vector<U2DPoint<S32> > taken;
    GE3DPoint to;
    EEUnitGoal *goal = unit->mCurrentGoal;
    EEUGAttackUnit *attack = (EEUGAttackUnit *)unit->mUnknown1ec;
    bool isDone = false;
    GE3DPoint from;
    U2DPoint<S32> tile;
    U2DPoint<S32> side;
    EEUnit *other;
    U32 i;

    unit->FUN_00616b0c(from);
    if (goal != NULL) {
        goal->FUN_0060aaf0(to);
        tile.SetXY(UMFloor(to.GetX()), UMFloor(to.GetY()));
        if (unit->mClass->mField_3b0 && unit->mVelocity > 0.0f && attack != NULL && attack->mKind == kGoalAttackUnit) {
            KEPT reach = unit->mClass->mInnerCollisionSphere * 2.0f + 5.0f;
            bool isFirst = false;
            if (to.GetX() > 0.1f && (float)(reach * reach) > from.DistanceToSquared(to)) {
                isFirst = (U32)attack->mUnknown3c < 1;
                unit->FUN_005e9770();
            }
            if (isFirst) {
                EEComplexUnit *target = attack->mTargetUnit->mComplexUnit;
                if (target->mClass->mIsInSet9 || !goal->mUnknown1c) {
                    unit->FUN_005e8651(target);
                    if (FUN_00630013(EEFOFindNewTargetInMeleeRange(unit, target), attack, unit,
                                     U2DPoint<S32>(unit->mTileX, unit->mTileY), 1,
                                     target != NULL ? target->mClass->mIsInSet9 : false, true)) {
                        attack->mUnknown3c = 0;
                        return;
                    }
                }

                GEVector across;
                S32 left = 0;
                S32 right = 0;

                unit->mCollisionResolutionCount = 0.0f;
                unit->FUN_005eff37(NULL);
                unit->FUN_00616b0c(from);
                float radius = unit->mClass->mInnerCollisionSphere;
                across.SetX(-(to.GetY() - from.GetY()));
                across.SetY(to.GetX() - from.GetX());
                across.SetZ(0.0f);
                across.Normalize();
                across.Scale(radius * 2.0f, across);
                // how much is in its way to the one side, and then to the other
                from.SetY(from.GetY() + across.GetY());
                from.SetX(from.GetX() + across.GetX());
                side.SetXY(UMFloor(from.GetX()), UMFloor(from.GetY()));
                if (FUN_0062c7c8(side, unit)) {
                    if (CAN_CROSS(unit, side))
                        left = kFree;
                    else
                        COUNT_UNITS(left, side)
                }
                to.SetY(to.GetY() + across.GetY());
                to.SetX(to.GetX() + across.GetX());
                tile.SetXY(UMFloor(to.GetX()), UMFloor(to.GetY()));
                if (FUN_0062c7c8(tile, unit)) {
                    if (CAN_CROSS(unit, tile))
                        left = kFree;
                    else
                        COUNT_UNITS(left, tile)
                }
                from.SetY(from.GetY() - across.GetY() * 2.0f);
                from.SetX(from.GetX() - across.GetX() * 2.0f);
                side.SetXY(UMFloor(from.GetX()), UMFloor(from.GetY()));
                if (FUN_0062c7c8(side, unit)) {
                    if (CAN_CROSS(unit, side)) {
                        right = kFree;
                        goto counted;
                    }
                    COUNT_UNITS(right, side)
                }
                to.SetY(to.GetY() - across.GetY() * 2.0f);
                to.SetX(to.GetX() - across.GetX() * 2.0f);
                tile.SetXY(UMFloor(to.GetX()), UMFloor(to.GetY()));
                if (FUN_0062c7c8(tile, unit)) {
                    if (CAN_CROSS(unit, tile))
                        right = kFree;
                    else
                        COUNT_UNITS(right, tile)
                }
            counted:
                if (right < left && right != kFree)
                    unit->FUN_005e8bac(from, false);
                else if (left != kFree) {
                    from.SetY(from.GetY() + across.GetY() * 2.0f);
                    from.SetX(from.GetX() + across.GetX() * 2.0f);
                    unit->FUN_005e8bac(from, false);
                    to.SetY(to.GetY() + across.GetY() * 2.0f);
                    to.SetX(to.GetX() + across.GetX() * 2.0f);
                } else {
                    attack->mUnknown3c = 1;
                    FUN_006225e7(unit);
                    return;
                }
                unit->FUN_005e8bac(to, false);
                goal->mUnknown18 += 8;
                attack->mUnknown3c++;
                return;
            }
        }
    }

    if (attack != NULL && attack->mKind == kGoalAttackUnit)
        attack->mUnknown3c = 0;
    if (unit->mWaypoints.size() != 0 && (!(unit->mClass->mTerrain & kUnitOnWater) || (S32)unit->mWaypoints.size() >= 3))
        to = unit->mWaypoints[0].mLocation;
    else if (goal != NULL)
        goal->FUN_006283f8(unit, to);
    else
        unit->FUN_00616b0c(to);
    tile.SetXY(UMFloor(to.GetX()), UMFloor(to.GetY()));
    if (tile.GetX() == unit->mTileX && tile.GetY() == unit->mTileY) {
        unit->SetUnknown33f(true);
        unit->mCollisionResolutionCount = 0.0f;
        unit->FUN_005eff37(NULL);
        unit->SetCollisionState(8);
        return;
    }

    unit->mUnknown194.clear();
    S32 last;
    S32 count = unit->mWaypoints.size();
    if (!(mTerrain & 5)) {
        if (count > 7)
            last = 7;
        else
            last = count - 1;
    } else {
        last = count - 1;
        for (S32 j = 0; j < (S32)unit->mWaypoints.size(); j++) {
            if (unit->FUN_0060a86b(unit->mWaypoints[j].mLocation) >= 36.0f) {
                last = j;
                break;
            }
        }
    }
    other = unit->mUnknown20c;
    if (other != NULL) {
        if (other->mClass->mInnerCollisionSphere >= 2.0f) {
            FUN_0063305a(other, taken, 0.0f);
            for (i = 0; i < taken.size(); i++)
                unit->mUnknown194.push_back(At(taken, i));
        } else
            unit->mUnknown194.push_back(U2DPoint<S32>(other->mTileX, other->mTileY));
    }
    unit->mCollisionResolutionCount = 0.0f;
    unit->FUN_005eff37(NULL);
    S32 fromX = UMFloorUnsigned(from.GetX());
    S32 fromY = UMFloorUnsigned(from.GetY());
    S32 toX = UMFloorUnsigned(to.GetX());
    S32 toY = UMFloorUnsigned(to.GetY());
    FUN_0063379d(fromX, fromY, toX, toY, way, false, true);
    if (abs(fromX - toX) == 1 && abs(fromY - toY) == 1) {
        way.push_back(U2DPoint<S32>(fromX, toY));
        way.push_back(U2DPoint<S32>(toX, fromY));
    }
    if ((S32)unit->mWaypoints.size() > 1)
        way.push_back(U2DPoint<S32>(UMFloor(unit->mWaypoints[0].mLocation.GetX()),
                                    UMFloor(unit->mWaypoints[0].mLocation.GetY())));
    if (last >= 0)
        to = unit->mWaypoints[last].mLocation;
    else
        unit->FUN_00616b0c(to);
    tile.SetXY(UMFloor(to.GetX()), UMFloor(to.GetY()));
    for (i = 0; i < way.size(); i++) {
        if (At(way, i).GetX() != tile.GetX() || At(way, i).GetY() != tile.GetY())
            unit->mUnknown194.push_back(At(way, i));
    }
    DAT_00917d00.FUN_004a1e11(unit, EEWorld::DAT_00918300.GetMap(), (unit->mClass->mTerrain & kUnitOnWater ? 1 : 0) + 1,
                              U2DPoint<S32>(unit->mTileX, unit->mTileY), tile, path, 50, true, isDone);
    if (path.size() > 1) {
        if (UMFloor(path.back().GetX()) == tile.GetX() && UMFloor(path.back().GetY()) == tile.GetY()) {
            path.pop_back();
            path.push_back(to);
            EEPathManager::FUN_004a2034(path, unit->mWaypoints, NULL);
            unit->FUN_005e9770();
            i = UMFloor(path[0].GetX()) == unit->mTileX && UMFloor(path[0].GetY()) == unit->mTileY ? 1 : 0;
            for (; i < path.size() - 1; i++)
                unit->FUN_005e8bac(path[i], false);
            unit->SetUnknown33f(false);
            unit->SetCollisionState(1);
            return;
        }
        if ((S32)unit->mWaypoints.size() > 1
            && UMFloor(unit->mWaypoints[unit->mWaypoints.size() - 2].mLocation.GetX()) == tile.GetX()
            && UMFloor(unit->mWaypoints[unit->mWaypoints.size() - 2].mLocation.GetY()) == tile.GetY()) {
            EEPathManager::FUN_004a2034(path, unit->mWaypoints, NULL);
            unit->FUN_005e9770();
            for (i = 0; i < path.size(); i++)
                unit->FUN_005e8bac(path[i], false);
            unit->SetUnknown33f(false);
            unit->SetCollisionState(1);
            return;
        }
    }
    // the second time there is no way it gives up
    if (unit->mCollisionState == 2) {
        unit->FUN_005eff37(NULL);
        unit->mCollisionResolutionCount = 0.0f;
        unit->FUN_0054a55b(0.0f);
        unit->SetPhysicsAction(6);
        EEUGGather *gather = dynamic_cast<EEUGGather *>(goal);
        if (gather != NULL && gather->mResourceTarget != NULL && gather->mResourceTarget->mResource == 3)
            unit->FUN_005efcf0(4006);
        else
            unit->FUN_005efcf0(5000);
        unit->mClass->FUN_0061ad41(unit);
        unit->SetCollisionState(0);
    } else
        unit->mCollisionState = 2;
}

EEFOFindNewTargetInMeleeRange::EEFOFindNewTargetInMeleeRange(EEComplexUnit *unit, EEUnit *target)
    : mUnit(unit), mTarget(target)
{
    mDistance = FUN_00633541(unit, target);
}

bool EEFOFindNewTargetInMeleeRange::FUN_00623410(EEComplexUnit *unit)
{
    return unit->mHitPoints > 0 && FUN_00633541(mUnit, unit) < mDistance;
}

bool EEFOFindNewTargetInMeleeRange::FUN_00623410(EEUnit *unit)
{
    return unit->mHitPoints > 0 && FUN_00633541(mUnit, unit) < mDistance;
}

void EEUnitClass::FUN_00623450(EEComplexUnit *unit)
{
    GE3DPoint location;
    std::vector<EEComplexUnit *> units;
    U2DPoint<S32> tile;
    EEUnitGoal *goal;
    EEComplexUnit *attacker = unit->mUnknown1dc;

    SPEND(18, units.size());

    if (FUN_00631b64(attacker, unit->GetPlayer(), true) || unit->mUpgrade->GetSpeed() == 0.0f)
        goal = new EEUGAttackUnit(unit, attacker, false);
    else
        goal = new EEUGLocation(attacker->GetX(), attacker->GetY(), 0.0f, false, false, false, 0.0f, false, 0);
    unit->FUN_005f05bd(goal, true, 0);
    // the others of its player there help it
    if (unit->GetPlayer()->GetPlayerNumber() != 0
        && (unit->mClass->mClassType != kClassLandCitizen && unit->mClass->mClassType != kClassNavalCitizen
            || attacker->GetPlayer()->GetPlayerNumber() != 0)) {
        unit->mModel.GetLocation().GetPosition(location);
        FUN_00635f39(location, 5.0f, units);
        for (S32 i = units.size() - 1; i >= 0; i--) {
            EEComplexUnit *other = At(units, i);
            if (other->mHitPoints > 0 && other->GetPlayer() == unit->GetPlayer() && other->mBehavior->mField_6e
                && other->mBehavior->FUN_004d6b5b(other) && !other->mClass->mIsProjectile
                && other->mClass->mClassType != kClassLandCitizen && other->FUN_004c02a3(attacker->mClass)
                && !other->FUN_005ec9bb(attacker, true)
                && (other->mCurrentGoal == NULL
                    || !other->mCurrentGoal->mUnknown1c && other->mCurrentGoal->mKind == kGoalAttackUnit
                        && ((EEUGAttackUnit *)other->mCurrentGoal)->mTargetUnit->mClass->Slot54()
                        && ((EEUGAttackUnit *)other->mCurrentGoal)->mTargetUnit->mUpgrade->mAttack == 0.0f)) {
                if (FUN_0062d696(other, attacker, tile)) {
                    EEUnitGoal *copy = goal->FUN_0060a9cf();
                    if (other->GetClass()->FUN_00622017(copy->FUN_004c2099()) != NULL) {
                        other->FUN_005f05bd(copy, true, 0);
                        other->FUN_005efcf0(copy->FUN_004c2099());
                        other->mClass->FUN_0061ad41(other);
                    }
                } else
                    other->FUN_005e8651(attacker);
            }
        }
        units.clear();
    }
    unit->FUN_005e7c44();
}

void EEUnitClass::FUN_0062371e(EEComplexUnit *unit)
{
    EEUnitGoal *goal = unit->mCurrentGoal;
    GE2DPoint to;
    EEComplexUnit *attacker = unit->mUnknown1dc;

    if (attacker == NULL)
        attacker = FUN_0062fe01(unit);
    if (attacker != NULL) {
        S32 distance;
        S32 direction;
        S32 tries;

        if (unit->GetPlayer()->GetPlayerNumber() != 0) {
            distance = URound(unit->mUpgrade->mLineOfSight * 1.5f);
            direction = FUN_0045049e(unit, attacker);
            direction = FUN_00632ffc(direction, 1);
        } else {
            distance = gPhysicsThread->FUN_005531c2(1, 2);
            direction = FUN_0045049e(unit, attacker);
            direction = FUN_00632ffc(direction, 0);
        }
        tries = 0;
        do {
            GE3DPoint here(unit->mModel.GetLocation().GetPosition());
            FUN_00632f73(GE2DPoint(here.GetX(), here.GetY()), to, direction, distance);
            direction = (direction + 1) % 8;
            tries++;
            if (tries > 7)
                break;
            if (FUN_0062c7c8(U2DPoint<S32>(UMFloor(to.GetX()), UMFloor(to.GetY())), unit))
                break;
        } while (true);
        if (tries <= 7) {
            S32 y = UMFloor(to.GetY());         // not used
            S32 x = UMFloor(to.GetX());
            EEUnitGoal *flight = new EEUGLocation(to, true, true, false, 0.0f, false, 0);
            if (goal != NULL && goal->mKind == kGoalExplore)
                unit->FUN_005f05bd(flight, true, 0);
            else
                unit->FUN_005f05bd(flight, false, 0);
            unit->FUN_005efcf0(kStatePrepareToMove);
            FUN_0061ad41(unit);
        } else {
            unit->FUN_005efcf0(kStateIdle);
            unit->mClass->FUN_0061ad41(unit);
        }
    } else
        FUN_00620687(unit);
    unit->FUN_005e7c44();
}

void EEUnitClass::FUN_006238f3(EEComplexUnit *unit)
{
    EEUnitClass *left = mField_384;
    GETransformation transformation(false);
    S32 x;
    S32 y;

    if (left != NULL) {
        if (unit->mUnknown1d8 == NULL) {
            transformation = unit->mModel.GetLocation();
            x = unit->mTileX;
            y = unit->mTileY;
        } else {
            transformation = unit->mUnknown1d8->mModel.GetLocation();
            x = unit->mUnknown1d8->mTileX;
            y = unit->mUnknown1d8->mTileY;
        }
        if (transformation.GetZ() <= 0.0f)
            transformation.SetZ(0.3f);
        EEUnit *made = left->FUN_0061ed60(x, y, unit->GetPlayer()->GetPlayerNumber(), false, NULL);
        EEComplexUnit *bomb = made->GetComplexUnit();
        EEUGAttackGround *goal = new EEUGAttackGround(transformation.GetPosition(), false);
        bomb->FUN_0054a55b(0.0f);
        bomb->SetUnknown1c0(made->mClass);
        bomb->FUN_005f351d(bomb);
        bomb->FUN_006009e7(transformation.GetPosition());
        bomb->FUN_005f05bd(goal, false, 0);
        bomb->FUN_005efcf0(10003);
        bomb->mClass->FUN_0061ad41(bomb);
        if (bomb->mClass->mField_254 != NULL)
            EEWorld::DAT_00918300.mEffects->FUN_004fb842(transformation.GetPosition(), bomb->mClass->mField_254, NULL);
    }
}

void EEUnitClass::FUN_00623a53(EEComplexUnit *unit, EEUnit *target, const GE3DPoint &location)
{
    GE3DPoint mount;
    GE3DPoint start;
    GETransformation transformation(unit->mModel.GetLocation());
    GETransformation turn;
    EEUnitClassUpgrade *upgrade = unit->mUpgrade;
    EEGraphicObject *graphic = unit->FUN_006178fb();
    ModelPoints_00570597 *mounts = graphic->mWeaponMounts[unit->mAnimation];
    U32 weapon = unit->mUnknown2e8;
    U32 turret = 0;

    if (graphic->FUN_004d2979(mounts->GetPoint(weapon)->mModel, turret) == keseOK) {
        turn.SetOrientationYPR(unit->mUnknown204[turret], 0.0f, 0.0f);
        U32 frame = unit->mModel.GetFrame();
        mounts->GetPoint(weapon)->FUN_004d4e19(frame, turn, mount);
        mount.SetX(mount.GetX() * upgrade->GetField_e8());
        mount.SetY(mount.GetY() * upgrade->GetField_e8());
        mount.SetZ(mount.GetZ() * upgrade->GetField_e8());
        transformation.Apply(mount, start);
        GETransformation direction(false);
        mounts->GetPoint(weapon)->FUN_004d4ff2(unit->mModel.GetFrame(), transformation, turn, direction);
        direction.SetPosition(start);
        EEUnit *projectile = mField_dc->FUN_0061eb9d(direction, unit->GetPlayer()->GetPlayerNumber(), false, unit);
        if (mField_27c != NULL)
            EEWorld::DAT_00918300.mEffects->FUN_004fae07(projectile, mField_27c, 0, 0, 0, 0);
        projectile->GetComplexUnit()->SetUnknown1c0(this);
        projectile->GetComplexUnit()->FUN_005f351d(unit);
        EEUnitGoal *goal;
        if (target != NULL)
            goal = new EEUGAttackUnit(projectile->GetComplexUnit(), target, false);
        else
            goal = new EEUGAttackGround(location, false);
        projectile->GetComplexUnit()->FUN_005f05bd(goal, false, 0);
        projectile->GetComplexUnit()->FUN_0054a55b(unit->mVelocity);
        projectile->GetComplexUnit()->SetCruiseAltitude(unit->mModel.GetLocation().GetZ());
        mField_dc->FUN_00606109(projectile->GetComplexUnit(), location);
    } else
        FUN_0062028b(unit, target, location);
}

void EEUnitClass::FUN_00623cc5()
{
    U32 i;

    for (i = 0; i < 2; i++) {
        if (mField_154[i] != NULL)
            mField_154[i]->FUN_004d4aee();
    }
    for (i = 0; i < 2; i++) {
        if (mField_15c[i] != NULL)
            mField_15c[i]->FUN_004d4aee();
    }
    if (mField_164 != NULL)
        mField_164->FUN_004d4aee();
    if (mField_150 != NULL)
        mField_150->FUN_004d4aee();
    if (mGraphic != NULL)
        mGraphic->FUN_004d343b();
    if (mButton != NULL)
        mButton->FUN_004d031c();
}

void EEUnitClass::FUN_00623d3e(EEPlayer *player)
{
    EETechTree *techTree = player->mTechTree;
    S32 i;

    if (techTree != NULL) {
        for (i = 0; i < (S32)mBuildTechCount; i++) {
            EETechTreeNode *technology = techTree->FUN_004019a1(mBuildTechs[i]);
            if (technology != NULL && player->Slot74() == true)
                technology->mButton->FUN_004d031c();
#ifdef PORT
            if (technology == NULL)
                continue;
#endif
            if (technology->mData->mKind == 5)
                EECalamityManager::Instance()->FUN_004a91da(player, technology->mData->mField_cc);
        }
    }
    for (i = 0; i < 9; i++) {
        if ((U32)mField_16c[i] >= 2 && (U32)mField_16c[i] < 50 && player->Slot74() == true)
            EEButtonObject::FUN_005bb037(mField_16c[i])->FUN_004d031c();
    }
}

void EEUnitClass::FUN_00623dff(EEPlayer *player)
{
    if (mIndex == kUnitAirport) {
        player->FUN_0055c0a2(kUnitAirportPart);
        EEGraphicEffect::FUN_00404c83(212)->FUN_004d164b();
        EEGraphicEffect::FUN_00404c83(213)->FUN_004d164b();
        EEGraphicEffect::FUN_00404c83(214)->FUN_004d164b();
    }
    if (mIndex == 698 || mIndex == 52)
        player->FUN_0055c0a2(kUnitFarm);
    if (mField_dc != NULL)
        player->FUN_0055c0a2(mField_dc->mIndex);
    if (mField_324 != NULL)
        player->FUN_0055c0a2(mField_324->mIndex);
    if (mField_328 != NULL)
        player->FUN_0055c0a2(mField_328->mIndex);
    if (mField_384 != NULL)
        player->FUN_0055c0a2(mField_384->mIndex);
    if (mField_274 != NULL)
        mField_274->FUN_004d164b();
    if (mField_24c != NULL)
        mField_24c->FUN_004d164b();
    if (mField_250 != NULL)
        mField_250->FUN_004d164b();
    if (mField_264 != NULL)
        mField_264->FUN_004d164b();
    if (mField_268 != NULL)
        mField_268->FUN_004d164b();
    if (mField_258 != NULL)
        mField_258->FUN_004d164b();
    if (mField_254 != NULL)
        mField_254->FUN_004d164b();
    if (mField_25c != NULL)
        mField_25c->FUN_004d164b();
    if (mField_260 != NULL)
        mField_260->FUN_004d164b();
    if (mField_26c != NULL)
        mField_26c->FUN_004d164b();
    if (mField_270 != NULL)
        mField_270->FUN_004d164b();
    if (mField_278 != NULL)
        mField_278->FUN_004d164b();
    if (mField_27c != NULL)
        mField_27c->FUN_004d164b();
    if (mField_280 != NULL)
        mField_280->FUN_004d164b();
    if (mField_284 != NULL)
        mField_284->FUN_004d164b();
    if (mField_288 != NULL)
        mField_288->FUN_004d164b();
    if (mField_28c != NULL)
        mField_28c->FUN_004d164b();
    if (mField_290 != NULL)
        mField_290->FUN_004d164b();
    if (mField_294 != NULL)
        mField_294->FUN_004d164b();
    if (mField_298 != NULL)
        mField_298->FUN_004d164b();
    if (mField_29c != NULL)
        mField_29c->FUN_004d164b();
    if (mField_2a0 != NULL)
        mField_2a0->FUN_004d164b();
    if (mField_2a4 != NULL)
        mField_2a4->FUN_004d164b();
    if (mField_2ac != NULL)
        mField_2ac->FUN_004d164b();
    if (mField_2a8 != NULL)
        mField_2a8->FUN_004d164b();
    if (mField_2b0 != NULL)
        mField_2b0->FUN_004d164b();
    mUnknown627 = false;
}

void EEUnitClass::FUN_0062405b(EEComplexUnit *unit, S32 passed, U32 frame)
{
    U32 animation = unit->mUpgrade->mField_219 && unit->mUnknown342 ? 8 : 0;
    U32 shot = unit->FUN_006178fb()->mField_90[animation];
    U32 now = unit->mModel.GetFrame();

    if (unit->mAnimation == animation && passed != 0 && !unit->mUnknown337
        && (frame < shot && (now >= shot || now <= frame) || frame > shot && now <= frame && now >= shot))
        FUN_0061e11c(unit);
}

void EEUnitClass::FUN_006240d8(EEComplexUnit *unit)
{
    std::vector<EEComplexUnit *> units;
    GE3DPoint location;
    EEPlayer *player = unit->GetPlayer();
    S32 value = 0;
    S32 radius;
    bool wasHidden = unit->IsHidden();
    bool isHidden = true;
    bool wasHiddenFromOwn;

    if (unit->mHitPoints > 0) {
        unit->FUN_00616b0c(location);
        wasHiddenFromOwn = FUN_00631a70(unit, EEWorld::DAT_00918300.GetOwnPlayer());
        unit->SetUnknown33a(true);
        if (unit->FUN_005ec271(8)) {
            radius = value;
            unit->mUnknownf8.FUN_00664ea1(3, radius, value, unit);
            radius = value > mField_330 ? value : mField_330;
        } else
            radius = mField_330;
        if ((S32)FUN_00635f39(location, radius + 0.5f, units) > 0) {
            std::vector<EEComplexUnit *>::iterator i = units.begin();
            std::vector<EEComplexUnit *>::iterator end = units.end();
            for (; i != end; ++i) {
                EEUnit *other = *i;
                if (other != unit && other->mHitPoints > 0) {
                    EEPlayer *otherPlayer = other->GetPlayer();
                    if (otherPlayer->GetPlayerNumber() != 0 && !other->mClass->mIsProjectile && otherPlayer != player
                        && player->mIsEnemy[otherPlayer->GetPlayerNumber()] != 0) {
                        unit->SetUnknown33a(false);
                        isHidden = false;
                        break;
                    }
                }
            }
        }
        bool isHiddenFromOwn = FUN_00631a70(unit, EEWorld::DAT_00918300.GetOwnPlayer());
        if (wasHidden != isHidden) {
            if (wasHidden && wasHiddenFromOwn && !isHiddenFromOwn)
                DAT_009428a8->FUN_00515d68(unit, kOffTheMap, kOffTheMap, unit->mTileX, unit->mTileY);
            else if (isHidden && !wasHiddenFromOwn && isHiddenFromOwn)
                DAT_009428a8->FUN_00515d68(unit, unit->mTileX, unit->mTileY, kOffTheMap, kOffTheMap);
        }
    }
}

void EEUnitClass::FUN_0062428c(EEComplexUnit *unit)
{
    GE3DPoint point;
    GE3DPoint mount;
    GE2DPoint to;
    GE3DPoint goalLocation;
    GETransformation transformation(unit->mModel.GetLocation());
    GETransformation turn;
    EEUnitClassUpgrade *upgrade = unit->mUpgrade;
    GEVector way;
    GEVector ahead(0.0f, 1.0f, 0.0f);
    GEVector turned;
    GEVector mounted;
    GEVector facing;
    EEGraphicObject *graphic = unit->FUN_006178fb();
    float step = upgrade->GetTurretMaxAngularVelocity() * gPhysicsThread->GetUnknown8c();
    U32 count = graphic->GetTurretCount();
    EEUnitGoal *goal = unit->mCurrentGoal;

    if (goal == NULL
        || goal->mKind != kGoalAttackUnit && goal->mKind != kGoalAttackGround && goal->mKind != kGoalCastCalamity
            && goal->mKind != kGoalHealUnit) {
        FUN_00622050(unit);
        return;
    }
    if (goal->mKind == kGoalAttackUnit) {
        EEUnit *target = ((EEUGAttackUnit *)goal)->mTargetUnit;
        if (target->mComplexUnit != NULL)
            to.SetXY(target->mComplexUnit->GetX(), target->mComplexUnit->GetY());
        else
            to.SetXY(target->mTileX, target->mTileY);
    } else if (goal->mKind == kGoalHealUnit || goal->mKind == kGoalAttackGround || goal->mKind == kGoalCastCalamity) {
        goal->FUN_0060aaf0(goalLocation);
        to = goalLocation.Get2DPoint();
    }
    for (U32 i = 0; i < count; i++) {
        point = graphic->GetTurret(i)->mPoint;
        point.SetX(point.GetX() * upgrade->GetField_e8());
        point.SetY(point.GetY() * upgrade->GetField_e8());
        point.SetZ(point.GetZ() * upgrade->GetField_e8());
        transformation.Apply(point, mount);
        way.SetX(to.GetX() - mount.GetX());
        way.SetY(to.GetY() - mount.GetY());
        way.SetZ(0.0f);
        way.Normalize();
        float wanted = UMArcTan2(-way.GetX(), way.GetY());
        KEPT angle = unit->mUnknown204[i];
        Turret_004d3cca *turret = At(graphic->mTurrets, i);        // not used
        turn.SetOrientationYPR(angle, 0.0f, 0.0f);
        turn.Apply(ahead, turned);
        At(graphic->mTurrets, i)->mTransformation.Apply(turned, mounted);
        transformation.Apply(mounted, facing);
        facing.SetZ(0.0f);
        facing.Normalize();
        KEPT difference = wanted - UMArcTan2(-facing.GetX(), facing.GetY());
        if (difference < -kPi)
            difference += kTwoPi;
        else if (difference > kPi)
            difference -= kTwoPi;
        if (difference > 0.0f) {
            if (difference > step)
                angle += step;
            else
                angle += difference;
        } else if (difference < 0.0f) {
            if (-difference > step)
                angle -= step;
            else
                angle -= -difference;
        }
        if (angle < -kPi)
            angle += kTwoPi;
        else if (angle > kPi)
            angle -= kTwoPi;
        unit->SetTurretAngle(i, angle);
    }
}

S32 EEUnitClass::FUN_0062462b(EEComplexUnit *unit)
{
    EESoundObject *sound = NULL;
    S32 passed = 0;
    float volume;
    float pan;
    float pitch;

    if (unit->mUnknown337) {
        // between two rounds of the animation
        U32 time = gPhysicsThread->mTickMilliseconds + unit->mUnknown2fc;
        U32 animation = unit->mAnimation;
        if (time < (U32)unit->FUN_006178fb()->mField_8c[animation]) {
            unit->SetUnknown2fc(time);
            goto done;
        }
        EEGraphicObject *graphic = unit->FUN_006178fb();
        animation = unit->mAnimation;
        if (graphic->mField_88[animation]) {
            if (animation == 7 || !unit->mUpgrade->mField_219 && animation == 8) {
                if (gPhysicsThread->FUN_004446a5() >= 0.5f && !unit->mUpgrade->mField_219)
                    unit->FUN_005efd6d(8, -1, false);
                else
                    unit->FUN_005efd6d(7, -1, false);
                if (!mIsInSet6e || graphic->FUN_004d291f(animation, 22) == NULL)
                    goto done;
                // its breath shows at night, and where it's cold
                float time = EEWorld::DAT_00918300.mTimeOfDay;
                if (time < 0.45f && time > 0.075f && (unit->mTile == NULL || unit->mTile->mTerrainType != 5)
                    && !EEWorld::DAT_00918300.mEnvironment->FUN_005240c9(U2DPoint<S32>(unit->mTileX, unit->mTileY), false,
                                                                         true))
                    goto done;
                if (!FUN_0051f96f(unit))
                    goto done;
                EEWorld::DAT_00918300.GetEffects()->FUN_004fb4df(unit, unit, EEGraphicEffect::FUN_00404c83(86), 0);
            } else {
                U32 frame = graphic->mFirstFrames[animation];
                unit->SetUnknown337(false);
                unit->FUN_005e7c72(frame);
                unit->SetUnknown2fc(0);
                if (frame == graphic->mField_90[animation])
                    sound = graphic->mSounds[animation];
                else if (frame == graphic->mField_94[animation])
                    sound = graphic->mOtherSounds[animation];
                else
                    goto done;
            }
        } else {
            SESMInstanceNode *node = unit->mUnknown258;
            if (node == NULL)
                goto done;
            gSoundManager->Stop(node, !gSoundManager->GetIsLooping(node));
            unit->FUN_005f34c1();
        }
    } else {
        EEGraphicObject *graphic = unit->FUN_006178fb();
        U32 animation = unit->mAnimation;
        float share = 0.0f;
        U32 count = graphic->mFrameCounts[animation];
        U32 time = gPhysicsThread->mTickMilliseconds + unit->mUnknown2fc;
        bool isRepeated = graphic->mField_88[animation];
        U32 first = graphic->mFirstFrames[animation];
        U32 last = graphic->mLastFrames[animation];
        U32 shown = unit->mModel.GetFrame();
        U32 frame = shown;
        U32 frameTime;
        U32 left;

        if (!graphic->mField_a0[animation])
            frameTime = graphic->mField_84[animation];
        else {
            // the faster it moves, the faster the animation
            KEPT speed = unit->mVelocity / mSpeed;
            if (speed < 0.5f)
                speed = 0.5f;
            float turn = unit->mAngularVelocity.GetYaw();
            if (turn < 0.0f)
                turn = -turn;
            turn /= mMaxAngularVelocity;
            if (speed < 0.5f)
                speed = 0.5f;
            if (turn < 0.5f)
                turn = 0.5f;
            if (speed > turn)
                frameTime = URound((U32)graphic->mField_84[animation] / speed);
            else
                frameTime = URound((U32)graphic->mField_84[animation] / turn);
        }
        if (time < frameTime) {
            unit->SetUnknown2fc(time);
            left = time;
        } else {
            if (frameTime > 0) {
                passed = time / frameTime;
                left = time - frameTime * passed;
            } else {
                left = 0;
                passed = 1;
            }
            if (isRepeated) {
                frame = (shown - first + passed) % count + first;
                if (frame > shown || graphic->mField_8c[animation] == 0) {
                    unit->FUN_005e7c72(frame);
                    unit->SetUnknown2fc(left);
                    if (frame == graphic->mField_90[animation])
                        sound = graphic->mSounds[animation];
                    else if (frame == graphic->mField_94[animation])
                        sound = graphic->mOtherSounds[animation];
                } else {
                    unit->SetUnknown337(true);
                    unit->FUN_005e7c72(first);
                    unit->SetUnknown2fc(0);
                    SESMInstanceNode *node = unit->mUnknown258;
                    if (node != NULL) {
                        gSoundManager->Stop(node, !gSoundManager->GetIsLooping(node));
                        unit->FUN_005f34c1();
                    }
                }
            } else if (!unit->FUN_005f3487()) {
                U32 next = shown - first + passed;
                frame = first + next;
                if (next < count) {
                    unit->FUN_005e7c72(frame);
                    unit->SetUnknown2fc(left);
                    if (frame == graphic->mField_90[animation])
                        sound = graphic->mSounds[animation];
                    else if (frame == graphic->mField_94[animation])
                        sound = graphic->mOtherSounds[animation];
                } else {
                    unit->SetUnknown337(true);
                    unit->FUN_005e7c72(last);
                    unit->SetUnknown2fc(0);
                    frame = last;
                    SESMInstanceNode *node = unit->mUnknown258;
                    if (node != NULL) {
                        gSoundManager->Stop(node, !gSoundManager->GetIsLooping(node));
                        unit->FUN_005f34c1();
                    }
                }
            }
        }
        if (frameTime != 0)
            share = (KEPT)left / (KEPT)frameTime;

        // the frame it goes over into
        U32 next;
        if (first == last)
            next = first;
        else if (frame == last)
            next = isRepeated ? first : frame;
        else
            next = frame + 1;
        if (count > 4 && graphic->mField_78[animation]) {
            // here each second frame counts
            bool isEven = !(count & 1);
            if (frame == last)
                next = isRepeated ? first : frame;
            else if (frame + 1 == last)
                next = isEven && isRepeated ? first : frame + 1;
            else
                next = frame + 2;
            if (frame != last || isEven)
                share *= 0.5f;
            if (((frame - first) & 1) == 1)
                share += 0.5f;
        }
        unit->SetUnknown23c(share);
        unit->SetUnknown308(next);
    }

    if (sound != NULL) {
        SESMInstanceNode *node = unit->mUnknown258;

        if (sound->GetSound() == gSoundManager->GetSampleID(node)) {
            FUN_0061e737(unit, sound, &volume, &pan, &pitch);
            if (gSoundManager->GetIsLooping(node)) {
                gSoundManager->SetSoundParameters(node, volume, pan, pitch);
                goto done;
            }
            node = gSoundManager->PlayAndReturnReferencedNode(sound->GetSound(), volume, pan, pitch, sound->IsLooping(),
                                                              (char *)(const char *)mName);
        } else {
            if (node != NULL) {
                gSoundManager->Stop(node, !gSoundManager->GetIsLooping(node));
                unit->FUN_005f34c1();
            }
            FUN_0061e737(unit, sound, &volume, &pan, &pitch);
            node = gSoundManager->PlayAndReturnReferencedNode(sound->GetSound(), volume, pan, pitch, sound->IsLooping(),
                                                              (char *)(const char *)mName);
        }
        unit->FUN_005f3542(node);
        if (node != NULL)
            node->Dereference();
    }

done:
    return passed;
}

void EEUnitClass::FUN_00624ced(EEComplexUnit *unit)
{
    if (unit->mUnknown280 > 0) {
        S32 left = unit->mUnknown280 - gPhysicsThread->mTickMilliseconds;
        if (left < 0)
            left = 0;
        unit->SetUnknown280(left);
    } else {
        EEWorld::DAT_00918300.mEffects->FUN_004fae07(unit, mField_258, 0, 0, 0, 0);
        unit->SetUnknown280(mField_258->mField_84);
    }
}

void EEUnitClass::FUN_00624d47(EEComplexUnit *unit)
{
    if (unit->mTile != NULL && (unit->mTile->mTerrainType == 1 || unit->mTile->mTerrainType == 10)) {
        S32 time = unit->mUnknown2b4;
        float velocity = unit->mVelocity;
        // the faster, the more often
        KEPT share = unit->FUN_00626391() * velocity;
        U32 span = mField_25c->mField_88 - mField_25c->mField_84;
        if (time < (U32)mField_25c->mField_88 - span * share)
            unit->SetUnknown2b4(time + gPhysicsThread->mTickMilliseconds);
        else {
            FUN_00620830(unit);
            unit->SetUnknown2b4(0);
        }
    }
}

void EEUnitClass::FUN_00624df8(EEComplexUnit *unit)
{
    if (unit->mUnknown27c > 0 && unit->mHitPoints > 0 && !EEWorld::DAT_00918300.mUnknownba0) {
        GETransformation place;
        GETransformation turned;
        GEOrientation orientation;
        GE3DPoint location;
        GE3DPoint to;
        std::vector<U2DPoint<S32> > way;
        std::deque<EEUnitGoal *>::iterator i;
        EEComplexUnit *made = NULL;
        U32 queue = 1;
        bool isInside = false;
        bool hasGoal = false;
        S32 time = gPhysicsThread->mTickMilliseconds;
        if (time == 0)
            time = 1;
        S32 left = unit->mUnknown27c - time;
        EEPlayer *player = unit->GetPlayer();
        if (player->mUnknownb41 && left >= 0)
            left = -1;
        if (left <= 0) {
            left = 0;
            EETechTreeNode *technology = player->mTechTree->FUN_004019a1(unit->mUnknown25c);
            if (technology->mData->mMakesObject) {
                EEUnitClass *unitClass = DAT_009418a0[technology->mData->mObject];
                if (!unitClass->Slot54()) {
                    S32 most = player->FUN_004a0230(technology->mData->mObject) + player->FUN_00556ebc(0);
                    S32 count = player->FUN_00556e11(true, false) + unitClass->FUN_00605692();
                    if (count > most)
                        left = 5000;
                    else {
                        if (!IsPlaneClass(unitClass->mClassType)) {
                            if (unitClass->mFamily == 16 && unit->mClass->mIndex != 65)
                                queue = 2;
                            else
                                queue = 1;
                            S32 distance = 1;
                            if (!player->Slot74())
                                distance = 5;
                            // it comes out on the side it has to go to
                            if (unit->FUN_005e154f(queue) != NULL) {
                                if (mIndex != kUnitAirport) {
                                    unit->FUN_005e154f(queue)->FUN_0060aaf0(to);
                                    hasGoal = true;
                                } else {
                                    EEUnitGoal *goal = unit->FUN_005e154f(queue);
                                    if (goal->mKind != kGoalAttackUnit) {
                                        goal->FUN_0060aaf0(to);     // the original's: hasGoal stays false
#ifdef PORT
                                        hasGoal = true;
#endif
                                    } else {
                                        EEUGAttackUnit *attack = dynamic_cast<EEUGAttackUnit *>(goal);
                                        if (attack->mTargetUnit != NULL) {
                                            attack->mTargetUnit->FUN_00616b0c(to);
                                            hasGoal = true;
                                        } else
                                            hasGoal = false;
                                    }
                                }
                            }
                            bool isFound;
#ifdef PORT
                            if (unitClass->mTerrain & kUnitInSpace)
                                isFound = FUN_0062d91e(to, unitClass, unit, hasGoal, place);
                            else
#endif
                            if (!(unitClass->mTerrain & kUnitOnWater))
                                isFound = FUN_0062e1cf(to, unitClass, unit->mTileX, unit->mTileY, mField_194, distance,
                                                       !player->Slot74(), hasGoal, false, place, unit);
                            else
                                isFound = FUN_0062d91e(to, unitClass, unit, hasGoal, place);
                            if (isFound) {
                                made = unitClass->FUN_0061eb9d(place, player->GetPlayerNumber(), false, unit)
                                           ->mComplexUnit;
                                if (unitClass->mTerrain & kUnitOnWater) {
                                    turned = made->mModel.GetLocation();
                                    place.ConvertToOrientation(orientation);
                                    turned.SetOrientationYPR(orientation.GetYaw(), 0.0f, 0.0f);
                                    made->FUN_005f043b(turned, true);
                                }
                                if (unitClass->FUN_006264ed()) {
                                    turned = made->mModel.GetLocation();
                                    place.ConvertToOrientation(orientation);
                                    turned.SetOrientationYPR(orientation.GetYaw(), 0.0f, 0.0f);
                                    made->FUN_005f043b(turned, true);
                                }
                            } else
                                left = 5000;
                        } else {
                            EEAirTrafficControl *control = player->GetAirTrafficControl(unitClass->GetField_344());
#ifdef PORT
                            if (control->mUnknown1c + unitClass->mField_1ac <= control->mUnknown18
                                && (!IsConquest() || unitClass->mField_1ac <= control->CountPlaces(unit))) {
#else
                            if (control->mUnknown1c + unitClass->mField_1ac <= control->mUnknown18) {
#endif
                                place.SetX(DAT_0082c730);
                                place.SetY(DAT_0082c730);
                                made = unitClass->FUN_0061eb9d(place, player->GetPlayerNumber(), false, unit)
                                           ->mComplexUnit;
                                unit->FUN_005e8715(made, true);
                                isInside = true;
                            } else
                                left = 1000;
                        }
                        if (made != NULL) {
                            if (!isInside && unit->FUN_005e154f(queue) != NULL) {
                                // the building's orders for what it makes
                                made->FUN_005e9664(0);
                                std::deque<EEUnitGoal *> &goals = unit->FUN_005f3473(queue);
                                for (i = goals.begin(); i != goals.end(); ++i) {
                                    EEUnitGoal *goal;
                                    if ((*i)->FUN_004c209f(made)) {
                                        if ((*i)->mKind == kGoalBuildRepair) {
                                            made->FUN_005e8b19(
                                                (EEComplexUnit *)dynamic_cast<EEUGBuildRepair *>(*i)->mTargetUnit);
                                            continue;
                                        }
                                        if ((*i)->mKind == kGoalLoadGarrison) {
                                            EEUGLoadGarrison *garrison = dynamic_cast<EEUGLoadGarrison *>(*i);
                                            if (made->mClass->mField_381) {
                                                goal = garrison->FUN_0060a9cf();
                                                if (goal->Slot24())
                                                    goal->FUN_00614060(made);
                                                if (garrison->mContainer->mUnknown1ec != NULL)
                                                    dynamic_cast<EEUGLoadGarrison *>(garrison->mContainer->mUnknown1ec)
                                                        ->FUN_0061321d(made);
                                            } else {
                                                if (garrison->mContainer == NULL)
                                                    continue;
                                                garrison->mContainer->FUN_00616b0c(location);
                                                goal = new EEUGLocation(location, false, true, false, 0.0f, false, 0);
                                            }
                                        } else {
                                            goal = (*i)->FUN_0060a9cf();
                                            if (goal->Slot24())
                                                goal->FUN_00614060(made);
                                        }
                                    } else {
                                        (*i)->FUN_0060aaf0(location);
                                        goal = new EEUGLocation(location, false, true, false, 0.0f, false, 0);
                                    }
                                    if (goal != NULL) {
                                        if (goal->mKind == kGoalLocation) {
                                            goal->FUN_0060aaf0(location);
                                            FUN_0063379d(made->mTileX, made->mTileY, UMFloor(location.GetX()),
                                                         UMFloor(location.GetY()), way, true, true);
                                            for (S32 j = way.size() - 1; j >= 0; j--) {
                                                if (FUN_0062c7c8(At(way, j), unit)) {
                                                    const U2DPoint<S32> &tile = At(way, j);
                                                    S32 distance = URound(made->mClass->mOuterCollisionSphere * 10.0f);
                                                    if (FUN_0062e201(unit->mModel.GetLocation().GetPosition(), made, NULL,
                                                                     tile.GetX(), tile.GetY(), 1, distance, true, true,
                                                                     true, false, turned, NULL))
                                                        ((EEUGLocation *)goal)->mLocation = turned.GetPosition();
                                                    break;
                                                }
                                            }
                                        }
                                        if (goal->mKind == kGoalAttackUnit
                                            && (made->mClass->mClassType == kClassLandCitizen
                                                || made->mClass->mClassType == kClassNavalCitizen)) {
                                            EEUGAttackUnit *attack = dynamic_cast<EEUGAttackUnit *>(goal);
                                            EEUnit *target = attack->mTargetUnit;
                                            if (made->FUN_00616255(target, target->mTileX, target->mTileY, false, true)) {
                                                EEUGGather *gather = new EEUGGather(attack->mTargetUnit, NULL, true);
                                                delete goal;
                                                goal = gather;
                                                made->SetBehavior(EEComplexUnit::FUN_005e7c01(5));
                                            }
                                        }
                                        made->FUN_004412d4(goal, 0);
                                    }
                                }
                                if (made->mCurrentGoal != NULL) {
                                    made->FUN_005efcf0(made->mCurrentGoal->FUN_004c2099());
                                    made->mClass->FUN_0061ad41(made);
                                }
                            }
                            if (player == EEWorld::DAT_00918300.GetOwnPlayer()) {
                                EESoundObject *sound = made->mUpgrade->mField_150;
                                if (sound != NULL)
                                    gSoundManager->Play(sound->GetSound(), sound->mField_7c, 0.0f, 1.0f, false, NULL);
                            }
                            unit->FUN_005f077c(100000);
                        }
                    }
                }
            } else {
                player->mTechTree->FUN_005bc4b6(unit->mUnknown25c);
                unit->FUN_005f077c(100000);
            }
        }
        unit->SetUnknown27c(left);
    }

    unit->FUN_005fe930();
#ifdef PORT
    if (HoldsPlanes() && mClassType != kClassBuilding)
        FUN_00625842(unit);
#else
    if (mIndex == 126 || mIndex == 127)
        FUN_00625842(unit);
#endif
    FUN_00606844(unit);
    if (unit->GetState() == 6002) {
        S32 left = unit->mRottingAwayTime - gPhysicsThread->mTickMilliseconds;
        if (left < 0)
            left = 0;
        unit->SetRottingAwayTime(left);
        for (EEComplexUnit *other = unit->mUnknown1d0; other != NULL; other = other->mUnknown1d0)
            other->SetRottingAwayTime(left);
    }
    unit->FUN_006055bb();
    FUN_00625a31(unit);
}

void EEUnitClass::FUN_006256fb(EEComplexUnit *unit)
{
    U32 frame = unit->mModel.GetFrame();

    unit->SetUnknown29c(unit->mHitPoints);
    if (mPhysicsModel != NULL && unit->mTileX != kOffTheMap)
        mPhysicsModel->FUN_00549f82(unit);
    FUN_00606844(unit);
    unit->FUN_005fe95c();
    unit->FUN_005fe985();
    S32 passed = FUN_0062462b(unit);
    FUN_00625904(unit);
    switch (unit->GetState()) {
    case 2001:
    case 2002:
    case 2021:
        FUN_0062405b(unit, passed, frame);
        break;
    case 6001: {
        S32 time = unit->mRottingAwayTime + gPhysicsThread->mTickMilliseconds;
        if (time > 4000) {
            S32 amount = unit->mResourceAmount - time / 4000;
            if (amount < 0)
                amount = 0;
            unit->SetResourceAmount(amount);
            time %= 4000;
        }
        unit->SetRottingAwayTime(time);
        break;
    }
    case 6002: {
        S32 left = unit->mRottingAwayTime - gPhysicsThread->mTickMilliseconds;
        if (left < 0)
            left = 0;
        unit->SetRottingAwayTime(left);
        break;
    }
    }
    FUN_006048ab(unit);
}

#ifdef PORT
void EEUnitClass::FadeInSpace(EEComplexUnit *unit)
{
    float z = unit->mModel.GetLocation().GetZ();
    if (unit->GetState() != kStateFadingOutInSpace || z >= 0.0f)
        return;
    float shown = 1.0f + z / kSpaceDepth;
    for (EEComplexUnit *part = unit; part != NULL; part = part->mUnknown1d0)
        part->SetUnknown218(shown > 0.0f ? shown : 0.0f);
}
#endif

void EEUnitClass::FUN_00625842(EEComplexUnit *unit)
{
    if (unit->mUnknown339) {
        FUN_006240d8(unit);
        KEPT shown = unit->mUnknown218;
        if (!unit->IsHidden()) {
            if (shown < kMostShown)
                shown += gPhysicsThread->GetTickTime() * DAT_009424a8 * DAT_009424ac;
            if (shown > kMostShown)
                shown = kMostShown;
        } else {
            if (shown > kLeastShown)
                shown -= gPhysicsThread->GetTickTime() * DAT_009424a8 * DAT_009424ac;
            if (shown < kLeastShown)
                shown = kLeastShown;
        }
        unit->SetUnknown218(shown);
    }
}

void EEUnitClass::FUN_00625904(EEComplexUnit *unit)
{
    SESMInstanceNode *node = unit->mUnknown258;
    float volume;
    float pan;
    float pitch;

    if (node != NULL && gSoundManager->GetInstanceID(node) != -1) {
        U32 tick = gPhysicsThread->mUnknownb4;
        // each third tick while it's in sight, else each 21st
        if (unit->GetUnitID() % 3 == tick % 3
            && (unit->GetUnitID() % 21 == tick % 21 || unit->IsVisible(DAT_00919470, DAT_00918ea8.mValues.mUnknown5b5))) {
            U32 sample = gSoundManager->GetSampleID(node);
            EESoundObject *sound = unit->FUN_006178fb()->GetSound(unit->mAnimation);
            if (sound == NULL || sample != sound->GetSound()) {
                sound = unit->FUN_006178fb()->GetOtherSound(unit->mAnimation);
                if (sound == NULL || sample != sound->GetSound())
                    sound = NULL;
            }
            if (sound != NULL) {
                FUN_0061e737(unit, sound, &volume, &pan, &pitch);
                gSoundManager->SetSoundParameters(node, volume, pan, pitch);
            }
        }
    }
}

// shows the unit anew if the player here has selected it
#define UPDATE_SELECTED(unit)                                                                                 \
    if (unit->GetPlayer() == EEWorld::DAT_00918300.GetOwnPlayer()                                             \
        && unit->GetPlayer()->mSelection->FUN_005f6507(unit))                                                 \
        gUIManager->mUnknown12c->mGroups[kGroupMain]->Slot10();

void EEUnitClass::FUN_00625a31(EEComplexUnit *unit)
{
    EEUnitClassUpgrade *upgrade = unit->mUpgrade;

    if (upgrade->mHealingPoints != 0 && unit->FUN_0042e347() != 0 && !EEWorld::DAT_00918300.mUnknownba0) {
        S32 left = unit->mUnknown290 - gPhysicsThread->mTickMilliseconds;
        bool isHealing = false;
        if (left <= 0) {
            if (unit->mHitPoints > 0) {
                U32 count = unit->FUN_0042e347();
                for (U32 i = 0; i < count; i++) {
                    EEComplexUnit *passenger = unit->GetPassenger(i);
                    S32 hitPoints = passenger->mHitPoints + upgrade->mHealingPoints;
                    if (hitPoints > passenger->mUpgrade->mHitPoints)
                        hitPoints = passenger->mUpgrade->mHitPoints;
                    if (passenger->mHitPoints > 0) {
                        passenger->FUN_00616f30(hitPoints);
                        isHealing = true;
                    }
                }
            }
            left = 1000;
            if (isHealing) {
                UPDATE_SELECTED(unit)
            }
        }
        unit->SetUnknown290(left);
    }
}

void EEUnitClass::FUN_00625b47(EEComplexUnit *unit)
{
    EEUnitClassUpgrade *upgrade = unit->mUpgrade;

    if (!EEWorld::DAT_00918300.mUnknownba0) {
        S32 left = unit->mUnknown290 - gPhysicsThread->mTickMilliseconds;
        if (left <= 0) {
            S32 hitPoints = unit->mHitPoints + mField_1e4;
            if (hitPoints > upgrade->mHitPoints)
                hitPoints = upgrade->mHitPoints;
            if (unit->mHitPoints > 0 && hitPoints > 0) {
                unit->FUN_00616f30(hitPoints);
                UPDATE_SELECTED(unit)
            }
            left = 1000;
        }
        unit->SetUnknown290(left);
    }
}

const float kNear = 0.01f;

KEPT EEUnitClass::FUN_00605655(EEComplexUnit *unit, GE3DPoint &point)
{
    return point.GetZ();
}

bool EEUnitClass::FUN_00605664()
{
    return !mIsInSet8a;
}

S32 EEUnitClass::FUN_00605692()
{
    return mField_1ac;
}

// What only some kinds of units do
void EEUnitClass::FUN_00608392(GE3DPoint &)
{
}

void EEUnitClass::FUN_0060839e(GE3DPoint &, U32 *, U32 *)
{
}

void EEUnitClass::FUN_006070b8(EEUnit *, std::vector<GE3DPoint> *, bool)
{
}

bool EEUnitClass::Slot10()
{
    return false;
}

void EEUnitClass::Slot14(EEUnit *, EEUnit *)
{
}

void EEUnitClass::FUN_00601e22(EEUnit *, EEUnit *)
{
}

void EEUnitClass::Slot1c(EEUnit *, EEUnit *)
{
}

void EEUnitClass::FUN_00601fc5(EEUnit *, EEUnit *)
{
}

bool EEUnitClass::Slot48()
{
    return false;
}

bool EEUnitClass::Slot4c(EEUnit *)
{
    return false;
}

void EEUnitClass::Slot50(EEUnit *)
{
}

bool EEUnitClass::Slot54()
{
    return false;
}

bool EEUnitClass::FUN_00602d37(EEUnit *)
{
    return false;
}

bool EEUnitClass::FUN_006264ed()
{
    return false;
}

bool EEUnitClass::FUN_0062646d()
{
    return true;
}

bool EEUnitClass::FUN_00626487(EEUnit *)
{
    return true;
}

S32 EEUnitClass::FUN_006264c1()
{
    return 0;
}

void EEUnitClass::FUN_006058a0(EEUnit *)
{
}

bool EEUnitClass::FUN_00606109(EEComplexUnit *, const GE3DPoint &)
{
    return false;
}

void EEUnitClass::FUN_00604e69(EEComplexUnit *)
{
}

void EEUnitClass::FUN_00606844(EEComplexUnit *)
{
}

void EEUnitClass::FUN_006048ab(EEComplexUnit *)
{
}

// 194 is a prototype of a robot, which can't be right
bool EEUnitClass::FUN_00404aee()
{
    return mIndex == 194 || (Slot54() && mIndex != kFarm && mIndex != kDock && mIndex != kNavalYard && mField_198 > 0 && mField_198 < 7);
}

U2DPoint<S32> EEUnit::FUN_00409823() const
{
    return U2DPoint<S32>(mTileX, mTileY);
}
