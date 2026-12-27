#include "EEPlayerStatistics.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FSFile.h"
#include "../lle/UShutdown.h"
#include "EEUIManager.h"
#include "EEUnit.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "EEPhysics.h"

const UString EEPlayerStatistics::DAT_00919d30("EEPlayerStatistics-");

EEPlayerStatisticValue &EEPlayerStatisticValue::operator=(const EEPlayerStatisticValue &other)
{
    mTime = other.mTime;
    mValue = other.mValue;
    return *this;
}

EEPlayerStatistic &EEPlayerStatistic::operator=(const EEPlayerStatistic &other)
{
    FUN_0055e3da();
    mHighest = other.mHighest;
    mIsWhole = other.mIsWhole;
    mValues.resize(other.mValues.size());
    for (U32 i = 0; i < other.mValues.size(); i++)
        mValues[i] = other.mValues[i];
    return *this;
}

EEPlayerStatistics &EEPlayerStatistics::operator=(const EEPlayerStatistics &other)
{
    FUN_0055dde0();
    mName = other.mName;
    mUnknown300 = other.mUnknown300;
    for (U32 i = 0; i < kStatisticCount; i++)
        mStatistics[i] = other.mStatistics[i];
    return *this;
}

EEPlayerStatistics::EEPlayerStatistics()
{
    FUN_0055dde0();
}

EEPlayerStatistics::~EEPlayerStatistics()
{
}

void EEPlayerStatistics::FUN_0055db8e(U32 kind, U32 count)
{
    EEPlayerStatisticValue last;

    last = mStatistics[kind].mValues.back();
    if (last.mValue >= count)
        FUN_0055dc0d(kind, last.mValue - count);
}

void EEPlayerStatistics::FUN_0055dbcf(U32 kind, U32 count)
{
    EEPlayerStatisticValue last;

    last = mStatistics[kind].mValues.back();
    FUN_0055dc0d(kind, last.mValue + count);
}

void EEPlayerStatistics::FUN_0055dc0d(U32 kind, U32 value)
{
    EEPlayerStatisticValue now;

    if (!UShutdownInProgress()) {
        bool isCounted;

        if (gUIManager->mUnknown13c && !EEWorld::DAT_00918300.mUnknownb97 && kind != 12 && kind != kStatisticMilitary
            && kind != kStatisticCitizens && kind != kStatisticWonders && kind != 19 && kind != kStatisticHeroes)
            isCounted = false;
        else
            isCounted = true;
        if (!EEWorld::DAT_00918300.mUnknownb98 && isCounted) {
            if (!mStatistics[kind].mIsWhole)
                mStatistics[kind].mValues.pop_back();
            now.mValue = value;
            now.mTime = gPhysicsThread->mTime;
            if (value > mStatistics[kind].mHighest)
                mStatistics[kind].mHighest = value;
            mStatistics[kind].mValues.push_back(now);
        }
    }
}

U32 EEPlayerStatistics::FUN_0055dcc5(U32 kind)
{
    return mStatistics[kind].mHighest;
}

U32 EEPlayerStatistics::FUN_0055dcd3(U32 kind)
{
    U32 value = 0;

    if (mStatistics[kind].mValues.size() > 0)
        value = mStatistics[kind].mValues.back().mValue;
    return value;
}

U32 EEPlayerStatistics::FUN_0055dd02(U32 kind)
{
    U32 rises = 0;
    U32 count = mStatistics[kind].mValues.size();

    for (U32 i = 0; i < count; i++)
        if (i < count - 1 && mStatistics[kind].mValues[i].mValue < mStatistics[kind].mValues[i + 1].mValue)
            rises++;
    return rises;
}

U32 EEPlayerStatistics::FUN_0055dd66(EEUnit *unit)
{
    U32 kind = 0;
    EEUnitClass *unitClass = unit->mClass;
    S32 classType = unitClass->mClassType;

    if (classType != kClassResource && classType != kClassAmbient && unitClass->mFamily != 17
        && unitClass->mIndex != 223) {
        if (unit->mClass->GetIsCitizen())
            kind = kStatisticCitizens;
        else if (unitClass->mFamily == 8)
            kind = kStatisticHeroes;
        else if (classType != kClassProjectile && classType != kClassMissile && classType != kClassBomb
                 && classType != kClassTorpedo
                 && unit->mUpgrade->mSpeed > 0.0f)
            kind = kStatisticMilitary;
    }
    return kind;
}

void EEPlayerStatistics::FUN_0055dde0()
{
    mName = "";
    mUnknown300 = 0;
    for (U32 i = 0; i < kStatisticCount; i++)
        mStatistics[i].FUN_0055e3da();
    mStatistics[kStatisticMilitary].mIsWhole = true;
    mStatistics[kStatisticCitizens].mIsWhole = true;
    mStatistics[kStatisticHeroes].mIsWhole = true;
    mStatistics[kStatisticWonders].mIsWhole = true;
    mStatistics[12].mIsWhole = true;
}

S32 EEPlayerStatistics::FUN_0055de34(U32 major, U32 minor, FSFile &file)
{
    U32 count = 0;
    U32 size = 0;
    bool isWhole;
    S32 result;

    result = mName.Load(file);
    if (result == keseOK) {
        result = file.Read(mUnknown300);
        if (result == keseOK)
            result = file.Read(count);
    }
    for (U32 i = 0; i < count && result == keseOK; i++) {
        result = file.Read(mStatistics[i].mHighest);
        if (result == keseOK) {
            result = file.Read(isWhole);
            if (result == keseOK) {
                result = file.Read(size);
                if (result == keseOK)
                    mStatistics[i].mValues.resize(size);
            }
        }
        for (U32 j = 0; j < size && result == keseOK; j++) {
            result = file.Read(mStatistics[i].mValues[j].mValue);
            if (result == keseOK)
                result = file.Read(mStatistics[i].mValues[j].mTime);
        }
    }
    return result;
}

S32 EEPlayerStatistics::FUN_0055df33(U32 major, U32 minor, FSFile &file)
{
    S32 result;

    result = mName.Save(file);
    if (result == keseOK) {
        result = file.Write(mUnknown300);
        if (result == keseOK) {
            U32 count = kStatisticCount;

            result = file.Write(count);
        }
    }
    for (U32 i = 0; i < kStatisticCount && result == keseOK; i++) {
        result = file.Write(mStatistics[i].mHighest);
        if (result == keseOK) {
            result = file.Write(mStatistics[i].mIsWhole);
            if (result == keseOK) {
                U32 size = mStatistics[i].mValues.size();

                result = file.Write(size);
            }
        }
        for (U32 j = 0; j < mStatistics[i].mValues.size() && result == keseOK; j++) {
            result = file.Write(mStatistics[i].mValues[j].mValue);
            if (result == keseOK)
                result = file.Write(mStatistics[i].mValues[j].mTime);
        }
    }
    return result;
}

void EEPlayerStatistics::FUN_0055e022()
{
    EEPlayerStatistic kept;
    EEPlayerStatisticValue value;
    EEPlayerStatisticValue next;

    for (U32 i = 0; i < kStatisticCount; i++) {
        if (i == 12 && mStatistics[12].mValues.size() > 1) {
            kept.FUN_0055e3da();
            kept.mIsWhole = mStatistics[12].mIsWhole;
            for (U32 j = 0; j < mStatistics[12].mValues.size(); j++) {
                bool isKept = false;

                value = mStatistics[12].mValues[j];
                if (j == mStatistics[12].mValues.size() - 1) {
                    if (kept.mValues.back().mValue != value.mValue)
                        isKept = true;
                } else {
                    next = mStatistics[12].mValues[j + 1];
                    if (value.mValue != 0 && next.mValue != value.mValue)
                        isKept = true;
                }
                if (isKept) {
                    if (kept.mValues.size() > 1 && kept.mValues.back().mTime == value.mTime
                        && kept.mValues.back().mTime == 0)
                        kept.mValues.pop_back();
                    kept.mValues.push_back(value);
                    if (value.mValue > kept.mHighest)
                        kept.mHighest = value.mValue;
                }
            }
            mStatistics[12] = kept;
        }
    }
}

void Class_00532ba5::FUN_0055e1a4()
{
    mUnknown318 = GEColor(1.0f, 1.0f, 1.0f);
    mUnknown361 = false;
    mUnknown362 = false;
    mUnknown304 = "";
    mUnknown364 = "";
    mUnknown360 = -1;
    mUnknown324 = 0;
    mUnknown34c = 0;
    mUnknown350 = 0;
    mUnknown354 = 0;
    mUnknown358 = 0;
    mUnknown35c = 0;
    mUnknown32c = 0;
    mUnknown328 = 0;
    for (U32 i = 0; i < 7; i++)
        mUnknown330[i] = 0;
    mStatistics.FUN_0055dde0();
}

void Class_00532be4::FUN_0055e261()
{
    mUnknown24 = 0;
    mUnknown28 = 0;
    mUnknown30 = 0;
    mUnknown2c = 0;
    mUnknown35 = false;
    mUnknown34 = false;
    mUnknown36 = false;
    mUnknown37 = false;
    mUnknown10.Clear();
    mUnknown0.clear();
}

Class_00532be4::~Class_00532be4()
{
}
