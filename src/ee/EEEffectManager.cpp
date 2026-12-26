#include "EEEffectManager.h"

#include "../lle/FSFile.h"
#include "EEEffect.h"
#include "EEGraphicEffect.h"
#include "EEUnit.h"

UString EEEffectManager::DAT_008d26a8("EEEffectManager Data");
U32 EEEffectManager::DAT_008d26b8;

EEEffectManager::EEEffectManager()
{
    mEffects.clear();
    mEnding.clear();
    mFirst = NULL;
}

EEEffectManager::~EEEffectManager()
{
    FUN_004fbe75();
}

void EEEffectManager::FUN_004fadab(EEEffect *effect, bool isNew)
{
    U32 id;

    if (isNew) {
        id = ++DAT_008d26b8;
        effect->mID = id;
    } else {
        id = effect->mID;
    }
    effect->mNext = mFirst;
    effect->mPrevious = NULL;
    if (mFirst != NULL)
        mFirst->mPrevious = effect;
    mFirst = effect;
    effect->Reference();
    mEffects.insert(std::map<U32, EEEffect *>::value_type(id, effect));
}

S32 EEEffectManager::FUN_004fbdba()
{
    S32 result = keseOK;
    std::vector<U32>::iterator id = mEnding.begin();

    while (id != mEnding.end()) {
        result = 9;
        if (*id != DAT_0082c234) {
            result = 3;

            std::map<U32, EEEffect *>::iterator effect = mEffects.find(*id);

            if (effect != mEffects.end()) {
                (*effect).second->FUN_004fcad3();
                FUN_004fc7ce((*effect).second);
                mEffects.erase(effect);
                id = mEnding.erase(id);
                continue;
            }
        }
        id++;
    }
    return result;
}

EEEffect *EEEffectManager::FUN_004fbe3e(U32 id)
{
    EEEffect *result = NULL;

    if (id != DAT_0082c234) {
        std::map<U32, EEEffect *>::iterator effect = mEffects.find(id);

        if (effect != mEffects.end())
            result = (*effect).second;
    }
    return result;
}

void EEEffectManager::FUN_004fbe75()
{
    std::map<U32, EEEffect *>::iterator effect = mEffects.begin();

    while (effect != mEffects.end()) {
        (*effect).second->FUN_004fcad3();
        FUN_004fc7ce((*effect).second);
        effect = mEffects.erase(effect);
    }
}

S32 EEEffectManager::FUN_004fbeb2(U32 id)
{
    mEnding.push_back(id);
    return keseOK;
}

S32 EEEffectManager::RepairPointers(U32 major, U32 minor)
{
    std::map<U32, EEEffect *>::iterator effect;
    S32 result = keseOK;

    effect = mEffects.begin();
    while (effect != mEffects.end() && result == keseOK) {
        result = (*effect).second->FUN_004f9733();
        if (result == 7 || (U32)(*effect).second->mEffect->mField_e4 > DAT_0091941c) {
            (*effect).second->FUN_004fcad3();
            FUN_004fc7ce((*effect).second);
            effect = mEffects.erase(effect);
            result = keseOK;
        } else {
            effect++;
        }
    }
    if (result == keseOK)
        result = mGoals.FUN_00628e89(major, minor);
    return result;
}

void EEEffectManager::FUN_004fc7ce(EEEffect *effect)
{
    if (effect->mPrevious != NULL)
        effect->mPrevious->mNext = effect->mNext;
    if (effect->mNext != NULL)
        effect->mNext->mPrevious = effect->mPrevious;
    if (mFirst == effect)
        mFirst = effect->mNext;
    effect->FUN_004fcad3();
}

S32 EEEffectManager::Save(U32 major, U32 minor, FSFile *file)
{
    std::map<U32, EEEffect *>::iterator effect;
    U32 endingCount = 0;
    S32 count = 0;
    S32 result = file->Write(DAT_008d26b8);

    if (result == keseOK) {
        for (effect = mEffects.begin(); effect != mEffects.end(); effect++)
            if ((*effect).second->mIsSaved)
                count++;
        result = file->Write(count);
        if (result == keseOK) {
            for (effect = mEffects.begin(); effect != mEffects.end(); effect++) {
                if ((*effect).second->mIsSaved) {
                    U32 kind = (*effect).second->mKind;

                    result = file->Write(kind);
                    if (result == keseOK)
                        result = (*effect).second->FUN_004f97bc(major, minor, file);
                }
            }
            if (result == keseOK) {
                endingCount = mEnding.size();
                result = file->Write(endingCount);
                for (U32 i = 0; i < endingCount; i++) {
                    if (result != keseOK)
                        break;
                    result = file->Write(mEnding[i]);
                }
            }
        }
    }
    return result;
}

void EEEffectManager::FUN_004fc92e(EEUnit *unit, EEUnit *other)
{
    for (EEEffect *effect = mFirst; effect != NULL; effect = effect->mNext)
        effect->FUN_004f9a02(unit, other);
}

void EEEffectManager::FUN_004fc94e()
{
    mGoals.FUN_004fd6c5();
    FUN_004fbdba();

    EEEffect *effect = mFirst;

    while (effect != NULL) {
        EEEffect *next = effect->mNext;

        if (effect->Slot4c() == kEffectIsOver) {
            std::map<U32, EEEffect *>::iterator found = mEffects.find(effect->GetID());

            if (found != mEffects.end())
                mEffects.erase(found);
            FUN_004fc7ce(effect);
            effect->FUN_004fcad3();
        }
        effect = next;
    }
}

void EEEffectManager::FUN_004fc9c7(S32 left, S32 top, S32 right, S32 bottom)
{
    EEEffect *effect = mFirst;

    while (effect != NULL) {
        EEEffect *next = effect->mNext;

        effect->FUN_004d84ab(left, top, right, bottom);
        effect = next;
    }
}

const U32 EEEffectManager::DAT_0082c234 = 0;
