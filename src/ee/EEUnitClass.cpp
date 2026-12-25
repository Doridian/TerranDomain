#include "EEUnitClass.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FSFileSpec.h"
#include "../lle/FSPath.h"
#include "../lle/TMTimer.h"
#include "../lle/UMath.h"
#include "../lle/UResourceFile.h"
#include "../lle/UWideString.h"
#include "DbFileNames.h"
#include "EEAnimal.h"
#include "EEButtonObject.h"
#include "EEDatabase.h"
#include "EEGraphicEffect.h"
#include "EEGraphicObject.h"
#include "EEPhysicsModel.h"
#include "EESoundObject.h"
#include "EETechTree.h"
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
#include "EEUnitSet.h"
#include "EmpireEarth.h"

#include <algorithm>
#include <string.h>

#define VERIFY_AT(line, condition) \
    ES_VERIFY_AT("C:\\sssi development\\Empire Earth\\Units\\EEUnitClass.cpp", line, condition)

const float kMostLineOfSight = 32.0f;
#define RADIANS_PER_DEGREE 0.017453292f
const S32 kNoAnimal = 1000;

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

EEUnitClass *EEUnitClass::DAT_009418a0[kUnitClassCount];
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
    mConversionPercent = row.conversionPercent / 100.0f;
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

void EEUnitClass::FUN_0062188d()
{
    FSFileSpec *theDbFile = NULL;
    S32 theResult;
    EEUnitClass *unitClass;
    U32 counts[kClassTypeCount];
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

EEUnitAction *EEUnitClass::FUN_00622017(S32 state)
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
