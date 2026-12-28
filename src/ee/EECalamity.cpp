#include "EECalamity.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FSFile.h"
#include "../lle/SESMInstanceNode.h"
#include "../lle/SESoundManager.h"
#include "../lle/UFloat.h"
#include "../lle/UString.h"
#include "EECalamityManager.h"
#include "EEComplexUnit.h"
#include "EEPlayer.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

// What a text file would call them; nothing shows them
UString EECalamity::DAT_008cf8c0("EffectGenerationStringID");
UString EECalamity::DAT_008cf8a8("TargetUnitStringID");
UString EECalamity::DAT_008cf898("ClassEnumStringID");
UString EECalamity::DAT_008cf888("EpicenterFactorStringID");
UString EECalamity::DAT_008cf878("FloatPlaceHolder1StringID");
UString EECalamity::DAT_008cf868("FloatPlaceHolder2StringID");
UString EECalamity::DAT_008cf858("HeightStringID");
UString EECalamity::DAT_008cf848("IntPlaceHolder1StringID");
UString EECalamity::DAT_008cf838("IntPlaceHolder2StringID");
UString EECalamity::DAT_008cf820("TimeAliveStringID");
UString EECalamity::DAT_008cf810("OriginatingUnitIDStringID");
UString EECalamity::DAT_008cf800("PlayerNumberStringID");
UString EECalamity::DAT_008cf7f0("DiscreteUpdateTimeStringID");
UString EECalamity::DAT_008cf7e0("TimeElapsedSinceLastUpdateStringID");
UString EECalamity::DAT_008cf7d0("BoolPlaceHolder1StringID");
UString EECalamity::DAT_008cf7c0("BoolPlaceHolder2StringID");
UString EECalamity::DAT_008cf7b0("InitializedStringID");
UString EECalamity::DAT_008cf798("HasTargetLocationStringID");
UString EECalamity::DAT_008cf788("HasTargetUnitStringID");
UString EECalamity::DAT_008cf778("TilePlaceHolder1StringID");
UString EECalamity::DAT_008cf768("EffectHandleStringID");

#define OOS "OUT OF SYNCH DUMP:  "

EECalamity::EECalamity(EECalamityClass *calamityClass, EEComplexUnit *originatingUnit)
    : mEffectGeneration(6)
{
    mTargetUnit = NULL;
    mOriginatingUnit = NULL;
    mSound = NULL;
    mSound2 = NULL;
    FUN_004a7d2d();
    mClass = calamityClass;
    FUN_004a850f(originatingUnit);
    mClass->Slot28(originatingUnit != NULL ? originatingUnit->GetPlayer() : EEWorld::DAT_00918300.GetPlayer(0), true);
}

EECalamity::EECalamity()
    : mEffectGeneration(6)
{
    mTargetUnit = NULL;
    mOriginatingUnit = NULL;
    mSound = NULL;
    mSound2 = NULL;
    FUN_004a7d2d();
}

EECalamity::~EECalamity()
{
    FUN_004a8759();
    FUN_004d9f94();
    if (mOriginatingUnitID == -1 || mOriginatingUnit != NULL)
        mClass->Slot34(mOriginatingUnit != NULL ? mOriginatingUnit->GetPlayer() : EEWorld::DAT_00918300.GetPlayer(0));
    FUN_004a7d2d();
}

void EECalamity::FUN_004a7d2d()
{
    S32 i;
    mEpicenterFactor = 1.0f;
    mClass = NULL;
    mHasTargetLocation = false;
    mHasTargetUnit = false;
    if (mTargetUnit != NULL) {
        mTargetUnit->FUN_004fcad3();
        mTargetUnit = NULL;
    }
    if (mOriginatingUnit != NULL) {
        mOriginatingUnit->FUN_004fcad3();
        mOriginatingUnit = NULL;
    }
    for (i = 0; i < 6; i++)
        *(mEffectGeneration.begin() + i) = 0;
    FUN_004a8735();
    FUN_004d95e3();
    mTimeAlive = 0.0f;
    mOriginatingUnitID = -1;
    mTargetUnitID = -1;
    mDiscreteUpdateTime = 0.0f;
    mInitialized = false;
    mTimeElapsedSinceLastUpdate = 0.0f;
    mEffectHandle = 0;
    mIntPlaceHolder1 = 0;
    mIntPlaceHolder2 = 0;
    mHeight = 0.0f;
    mBoolPlaceHolder1 = false;
    mBoolPlaceHolder2 = false;
    mPlayerNumber = 0;
    mFloatPlaceHolder1 = 0.0f;
    mFloatPlaceHolder2 = 0.0f;
}

void EECalamity::FUN_004a7dd3(FILE *file)
{
    fprintf(file, "\n" OOS "Calamity Class is %d\n", mClass->mClassEnum);
    fprintf(file, OOS "Calamity Target Location X: %6.6f\n", mTargetLocation.GetX());
    fprintf(file, OOS "Calamity Target Location Y: %6.6f\n", mTargetLocation.GetY());
    fprintf(file, OOS "Calamity Target Location Z: %6.6f\n", mTargetLocation.GetZ());
    fprintf(file, OOS "Calamity Tile Int PlaceHolder1 X: %d\n", mTilePlaceHolder1.GetX());
    fprintf(file, OOS "Calamity Tile Int PlaceHolder1 Y: %d\n", mTilePlaceHolder1.GetY());
    fprintf(file, OOS "Calamity Integer PlaceHolder1 %d\n", mIntPlaceHolder1);
    fprintf(file, OOS "Calamity Integer PlaceHolder2 %d\n", mIntPlaceHolder2);
    fprintf(file, OOS "Calamity Target Unit ID #%08x\n", mTargetUnitID);
    fprintf(file, OOS "Calamity Caster Unit ID #%08x\n", mOriginatingUnitID);
    fprintf(file, OOS "Calamity Player Number %d\n", mPlayerNumber);
    fprintf(file, OOS "Calamity Bool PlaceHolder 1 has a value of %d\n", mBoolPlaceHolder1 == true);
    fprintf(file, OOS "Calamity Bool PlaceHolder 2 has a value of %d\n", mBoolPlaceHolder2 == true);
    fprintf(file, OOS "Calamity Bool Initialized has a value of %d\n", mInitialized == true);
    fprintf(file, OOS "Calamity Bool HasTargetLocation has a value of %d\n", mHasTargetLocation == true);
    fprintf(file, OOS "Calamity Bool HasTargetUnit has a value of %d\n", mHasTargetUnit == true);
    fprintf(file, OOS "Calamity Bool PlaceHolder 1 has a value of %d\n", mBoolPlaceHolder1 == true);
    fprintf(file, OOS "Calamity Bool PlaceHolder 1 has a value of %d\n", mBoolPlaceHolder1 == true);
    fprintf(file, OOS "Calamity Float PlaceHolder 1 is %6.6f\n", mFloatPlaceHolder1);
    fprintf(file, OOS "Calamity Float PlaceHolder 2 is %6.6f\n", mFloatPlaceHolder2);
    fprintf(file, OOS "Calamity Height is %6.6f\n", mHeight);
    fprintf(file, OOS "Calamity Discrete Update Time is %6.6f\n", mDiscreteUpdateTime);
    fprintf(file, OOS "Calamity Time Elapsed Since Last Update is %6.6f\n", mTimeElapsedSinceLastUpdate);
}

U32 EECalamity::FUN_004a7f6b()
{
    float part = mTargetLocation.GetX();
    U32 sum = *(U32 *)&part;
    part = mTargetLocation.GetY();
    sum += *(U32 *)&part;
    part = mTargetLocation.GetZ();
    sum += *(U32 *)&part + mTilePlaceHolder1.GetX() + mTilePlaceHolder1.GetY() + mIntPlaceHolder1 + mIntPlaceHolder2
        + mTargetUnitID + mOriginatingUnitID + mPlayerNumber + (mBoolPlaceHolder1 == true)
        + (mBoolPlaceHolder2 == true) + (mInitialized == true) + (mHasTargetLocation == true)
        + (mHasTargetUnit == true);
    part = mFloatPlaceHolder1;
    sum += *(U32 *)&part;
    part = mFloatPlaceHolder2;
    sum += *(U32 *)&part;
    part = mHeight;
    sum += *(U32 *)&part;
    part = mDiscreteUpdateTime;
    sum += *(U32 *)&part;
    part = mTimeElapsedSinceLastUpdate;
    sum += *(U32 *)&part;
    return sum;
}

U32 EECalamity::FUN_004a8017()
{
    U32 result = 0;

    if (mDiscreteUpdateTime != 0.0f) {
        result = URound(mTimeElapsedSinceLastUpdate / mDiscreteUpdateTime);
        mTimeElapsedSinceLastUpdate = mTimeElapsedSinceLastUpdate - result * mDiscreteUpdateTime;
    }
    return result;
}

bool EECalamity::FUN_004a8058(EEComplexUnit *&unit)
{
    bool result = false;
    if (mTargetUnit != NULL) {
        unit = mTargetUnit;
        result = true;
    } else
        unit = NULL;
    return result;
}

// Loads a list of numbers, as FUN_0047bc46 of EEPlayer.cpp
static S32 FUN_004a85fb(FSFile &file, std::vector<S32> &items, UString name)
{
    UString sizeName = name + "-Size";
    UString elementName = name + "-Element";
    U32 count = 0;
    S32 result = file.Read(count);

    for (U32 i = 0; i < count; i++) {
        S32 item;

        result = file.Read(item);
        items.insert(items.end(), item);
    }
    return result;
}

// and saves it
static S32 FUN_004a8699(FSFile &file, std::vector<S32> &items, UString name)
{
    UString sizeName = name + "-Size";
    UString elementName = name + "-Element";
    U32 count = items.size();
    std::vector<S32>::iterator at;
    S32 result = file.Write(count);

    for (at = items.begin(); at != items.end() && result == keseOK; ++at)
        result = file.Write(*at);
    return result;
}

S32 EECalamity::Load(U32 major, U32 minor, FSFile *file)
{
    S32 result = mUnknown4.Load(*file);
    if (result == keseOK)
        result = mTargetLocation.Load(*file);
    if (result == keseOK)
        result = mUnknown20.Load(*file);
    if (result == keseOK)
        result = FUN_004a85fb(*file, mEffectGeneration, DAT_008cf8c0);
    if (result == keseOK)
        result = file->Read(mTargetUnitID);
    if (result == keseOK) {
        S32 index;
        result = file->Read(index);
        mClass = EECalamityManager::Instance()->FUN_004a900e(index);
    }
    if (result == keseOK)
        result = file->Read(mEpicenterFactor);
    if (result == keseOK)
        result = file->Read(mFloatPlaceHolder1);
    if (result == keseOK)
        result = file->Read(mFloatPlaceHolder2);
    if (result == keseOK)
        result = file->Read(mHeight);
    if (result == keseOK)
        result = file->Read(mIntPlaceHolder1);
    if (result == keseOK)
        result = file->Read(mIntPlaceHolder2);
    if (result == keseOK)
        result = file->Read(mTimeAlive);
    if (result == keseOK)
        result = file->Read(mOriginatingUnitID);
    if (result == keseOK)
        result = file->Read(mPlayerNumber);
    if (result == keseOK)
        result = file->Read(mDiscreteUpdateTime);
    if (result == keseOK)
        result = file->Read(mTimeElapsedSinceLastUpdate);
    if (result == keseOK) {
        S32 value;
        result = file->Read(value);
        mTilePlaceHolder1.SetX(value);
    }
    if (result == keseOK) {
        S32 value;
        result = file->Read(value);
        mTilePlaceHolder1.SetY(value);
    }
    if (result == keseOK)
        result = file->Read(mEffectHandle);
    if (result == keseOK)
        result = file->Read(mBoolPlaceHolder1);
    if (result == keseOK)
        result = file->Read(mBoolPlaceHolder2);
    if (result == keseOK)
        result = file->Read(mInitialized);
    if (result == keseOK)
        result = file->Read(mHasTargetLocation);
    if (result == keseOK)
        result = file->Read(mHasTargetUnit);
    return result;
}

// (our name)
static inline U32 IDOf(EEComplexUnit *unit)
{
    if (unit != NULL)
        return unit->mUnitID;
    return -1;
}

S32 EECalamity::Save(U32 major, U32 minor, FSFile *file)
{
    U32 id = -1;
    S32 result = mUnknown4.Save(*file);
    if (result == keseOK)
        result = mTargetLocation.Save(*file);
    if (result == keseOK)
        result = mUnknown20.Save(*file);
    if (result == keseOK)
        result = FUN_004a8699(*file, mEffectGeneration, DAT_008cf8c0);
    if (result == keseOK) {
        id = IDOf(mTargetUnit);
        result = file->Write(id);
    }
    if (result == keseOK) {
        U32 classIndex = mClass->mIndex;
        result = file->Write(classIndex);
    }
    if (result == keseOK)
        result = file->Write(mEpicenterFactor);
    if (result == keseOK)
        result = file->Write(mFloatPlaceHolder1);
    if (result == keseOK)
        result = file->Write(mFloatPlaceHolder2);
    if (result == keseOK)
        result = file->Write(mHeight);
    if (result == keseOK)
        result = file->Write(mIntPlaceHolder1);
    if (result == keseOK)
        result = file->Write(mIntPlaceHolder2);
    if (result == keseOK)
        result = file->Write(mTimeAlive);
    if (result == keseOK) {
        id = IDOf(mOriginatingUnit);
        result = file->Write(id);
    }
    if (result == keseOK)
        result = file->Write(mPlayerNumber);
    if (result == keseOK)
        result = file->Write(mDiscreteUpdateTime);
    if (result == keseOK)
        result = file->Write(mTimeElapsedSinceLastUpdate);
    if (result == keseOK) {
        S32 tile = mTilePlaceHolder1.GetX();
        result = file->Write(tile);
    }
    if (result == keseOK) {
        S32 tile = mTilePlaceHolder1.GetY();
        result = file->Write(tile);
    }
    if (result == keseOK)
        result = file->Write(mEffectHandle);
    if (result == keseOK)
        result = file->Write(mBoolPlaceHolder1);
    if (result == keseOK)
        result = file->Write(mBoolPlaceHolder2);
    if (result == keseOK)
        result = file->Write(mInitialized);
    if (result == keseOK)
        result = file->Write(mHasTargetLocation);
    if (result == keseOK)
        result = file->Write(mHasTargetUnit);
    return result;
}

void EECalamity::FUN_004a84ff()
{
    if (mClass != NULL)
        mClass->Slot2c(this);
}

void EECalamity::FUN_004a850f(EEComplexUnit *unit)
{
    if (mOriginatingUnit != NULL) {
        mOriginatingUnit->FUN_004fcad3();
        mOriginatingUnitID = -1;
    }
    mOriginatingUnit = unit;
    if (unit != NULL) {
        unit->Reference();
        mOriginatingUnitID = mOriginatingUnit->mUnitID;
    }
}

void EECalamity::FUN_004a8543(SESMInstanceNode *sound)
{
    FUN_004a8759();
    mSound = sound;
    if (sound != NULL)
        sound->Reference();
}

void EECalamity::FUN_004a855d(SESMInstanceNode *sound)
{
    FUN_004d9f94();
    mSound2 = sound;
    if (sound != NULL)
        sound->Reference();
}

void EECalamity::FUN_004a8577(EEComplexUnit *unit)
{
    if (mTargetUnit != NULL) {
        mTargetUnit->FUN_004fcad3();
        mTargetUnitID = -1;
    }
    mTargetUnit = unit;
    if (unit != NULL) {
        unit->Reference();
        mTargetUnitID = mTargetUnit->mUnitID;
    }
    if (mTargetUnit != NULL)
        mHasTargetUnit = true;
    else
        mHasTargetUnit = false;
}

void EECalamity::FUN_004a8735()
{
    if (mSound != NULL)
        mSound->Dereference();
    mSound = NULL;
}

void EECalamity::FUN_004a8759()
{
    if (mSound != NULL) {
        gSoundManager->Stop(mSound, false);
        FUN_004a8735();
    }
}

void EECalamity::FUN_004d95e3()
{
    if (mSound2 != NULL)
        mSound2->Dereference();
    mSound2 = NULL;
}

void EECalamity::FUN_004d9f94()
{
    if (mSound2 != NULL) {
        gSoundManager->Stop(mSound2, false);
        FUN_004d95e3();
    }
}
