#include "EECPCombatStrategy.h"

#include "EECPIntelligence.h"
#include "EEComputerPlayer.h"

EECPCombatStrategy::EECPCombatStrategy()
    : mAirShare(0.0f), mNavalShare(0.0f), mLandShare(0.0f), mUnknown20(0), mUnknown24(0), mSize(0), mLeft(0),
      mAirCount(0), mNavalCount(0), mLandCount(0), mKind(kStrategyAttack), mUsesFavorites(true)
{
#ifdef PORT
    mSpaceShare = 0.0f;
    mSpaceCount = 0;
#endif
}

EECPCombatStrategy::EECPCombatStrategy(const EECPCombatStrategy &other)
    : mRequirements(other.mRequirements), mAirShare(other.mAirShare), mNavalShare(other.mNavalShare),
      mLandShare(other.mLandShare), mUnknown20(other.mUnknown20), mUnknown24(other.mUnknown24), mSize(other.mSize),
      mLeft(other.mLeft), mAirCount(other.mAirCount), mNavalCount(other.mNavalCount), mLandCount(other.mLandCount),
      mKind(other.mKind), mUsesFavorites(other.mUsesFavorites)
{
#ifdef PORT
    mSpaceShare = other.mSpaceShare;
    mSpaceCount = other.mSpaceCount;
#endif
}

EECPCombatStrategy::~EECPCombatStrategy()
{
}

void EECPCombatStrategy::FUN_00473ca7()
{
    mRequirements.clear();
    mAirShare = 0.0f;
    mNavalShare = 0.0f;
    mSize = 0;
    mKind = kStrategyAttack;
    mLandShare = 0.0f;
    mUsesFavorites = true;
    mUnknown24 = 0;
    mUnknown20 = 0;
    mAirCount = 0;
    mNavalCount = 0;
    mLandCount = 0;
    mLeft = 0;
#ifdef PORT
    mSpaceShare = 0.0f;
    mSpaceCount = 0;
#endif
}

void EECPCombatStrategy::FUN_00473ce2(EECPIntelligencePlayerFile *own, EECPIntelligencePlayerFile *enemy)
{
    float air = 0.0f;
    float naval = 0.0f;
    float land = 0.0f;
    float all = 0.0f;
    S32 population = own->mPlayer->FUN_00556ebc(0);
    S32 left = mSize;
    S32 wanted;
    S32 missing;
    KEPT part;

    // the original's bug: a share is meant to become less the more of these it
    // has, but the two are divided as whole numbers, and it's always 1
    if (mAirShare > 0.0f) {
        wanted = (S32)(population * mAirShare);
        if (wanted > 0) {
            missing = wanted > own->mAircraftCount ? wanted - own->mAircraftCount : wanted;
            part = missing != wanted ? 1.0f - missing / wanted : 1.0f;
            if (part > 0.0f) {
                air = part * mAirShare;
                all = air;
            }
        }
    }
    if (mNavalShare > 0.0f) {
        wanted = (S32)(population * mNavalShare);
        if (wanted > 0) {
            missing = wanted > own->mShipCount ? wanted - own->mShipCount : wanted;
            part = missing != wanted ? 1.0f - missing / wanted : 1.0f;
            if (part > 0.0f) {
                naval = part * mNavalShare;
                all += naval;
            }
        }
    }
    if (mLandShare > 0.0f) {
        wanted = (S32)(population * mLandShare);
        if (wanted > 0) {
            missing = wanted > own->mLandCount ? wanted - own->mLandCount : wanted;
            part = missing != wanted ? 1.0f - missing / wanted : 1.0f;
            if (part > 0.0f) {
                land = part * mLandShare;
                all += land;
            }
        }
    }
#ifdef PORT
    float space = 0.0f;

    if (mSpaceShare > 0.0f) {                       // aoc:004771be
        wanted = (S32)(population * mSpaceShare);
        if (wanted > 0) {
            missing = wanted > own->mSpaceCount ? wanted - own->mSpaceCount : wanted;
            part = missing != wanted ? 1.0f - missing / wanted : 1.0f;
            if (part > 0.0f) {
                space = part * mSpaceShare;
                all += space;
            }
        }
    }
#endif
    if (all > 0.0f) {
        mAirCount = (S32)(air / all * mSize);
        mNavalCount = (S32)(naval / all * mSize);
        mLandCount = (S32)(land / all * mSize);
        left -= mAirCount + mNavalCount + mLandCount;
#ifdef PORT
        mSpaceCount = (S32)(space / all * mSize);
        left -= mSpaceCount;
#endif
    }
    if (left > 0)
        mLandCount += left;
}

EECPCombatStrategy *EECPCombatStrategy::FUN_00473e71() const
{
    EECPCombatStrategy *copy = new EECPCombatStrategy;

    copy->mRequirements = mRequirements;
    copy->mSize = mSize;
    copy->mKind = mKind;
    copy->mUsesFavorites = mUsesFavorites;
    copy->mAirShare = mAirShare;
    copy->mNavalShare = mNavalShare;
    copy->mLandShare = mLandShare;
    copy->mAirCount = mAirCount;
    copy->mNavalCount = mNavalCount;
    copy->mLandCount = mLandCount;
    copy->mLeft = mLeft;
    copy->mUnknown24 = mUnknown24;
    copy->mUnknown20 = mUnknown20;
#ifdef PORT
    copy->mSpaceShare = mSpaceShare;
    copy->mSpaceCount = mSpaceCount;
#endif
    return copy;
}
