#include "EEPPlayerEventList.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FSFile.h"
#include "../lle/SESMInstanceNode.h"
#include "../lle/SESoundManager.h"
#include "../lle/UResourceFile.h"
#include "../lle/UWideString.h"
#include "EEMiniMap.h"
#include "EEPlayer.h"
#include "EESoundObject.h"
#include "EEUserInterface.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "RTSUnit.h"

EEPPlayerEventList::EEPPlayerEventList()
{
    mUnknown18 = 0.0f;
    mUnknown20 = NULL;
    mUnknown24 = NULL;
    mUnknown28 = NULL;
    mUnknown2c = NULL;
    mUnknown30 = NULL;
    mUnknown34 = NULL;
    mUnknown38 = 0;
    mEvents.clear();
    FUN_0055f0ce();
}

EEPPlayerEventList::~EEPPlayerEventList()
{
    for (S32 i = mEvents.size() - 1; i >= 0; i--)
        delete mEvents[i];
    mEvents.clear();
    FUN_0055f4b6();
    FUN_0055f58d();
}

EEPPlayerEvent *EEPPlayerEventList::FUN_0055ed51(const U2DPoint<S32> &where, const U2DPoint<S32> &from, S32 kind,
                                                 EEPlayer *player, float time, S32 value)
{
    EEPPlayerEvent *event = new EEPPlayerEvent(where, from, kind, time, value);

    event->FUN_0055e9de(player);
    mEvents.push_front(event);
    return event;
}

void EEPPlayerEventList::FUN_0055eda6(const U2DPoint<S32> &where, S32 kind, EEPlayer *player, S32 value, bool isNew)
{
    U2DPoint<S32> nowhere;

    nowhere.SetXY(kOffTheMap, kOffTheMap);
    FUN_0055edd2(where, nowhere, kind, player, value, isNew);
}

void EEPPlayerEventList::FUN_0055edd2(const U2DPoint<S32> &where, const U2DPoint<S32> &from, S32 kind,
                                      EEPlayer *player, S32 value, bool isNew)
{
    std::deque<EEPPlayerEvent *>::iterator at;
    U32 i = 0;
    bool wasOld = false;
    bool isKnown = isNew;

    while (!isKnown && i < mEvents.size()) {
        isKnown = mEvents[i]->mKind == kind && mEvents[i]->GetWhere().DistanceToSquared(where) <= 110;
        if (!isKnown)
            i++;
    }

    KEPT time = EEPPlayerEvent::FUN_0055e9c5(kind);
    EEPPlayerEvent *event = FUN_0055ed51(where, from, kind, player, time, value);

    if (isKnown) {
        if (!isNew) {
            at = mEvents.begin() + i + 1;       // the new one is before it

            EEPPlayerEvent *known = *at;

            if (known->mTime <= 0.0f) {
                wasOld = true;
                FUN_0055f2eb(at, player, false);
            }
            if (mUnknown1c == known)
                mUnknown1c = event;
        }
    }
    if (!isKnown || isNew || wasOld) {
        mUnknown38 = 0;
        mUnknown1c = event;
        FUN_0055f495(player);
        FUN_0055f14c(player, event);
    } else
        mUnknown38 = 0;
}

void EEPPlayerEventList::FUN_0055ef00(EEPlayer *player)
{
    bool isOld = true;

    while (mEvents.size() > 15 && isOld) {
        EEPPlayerEvent *event = mEvents.back();

        if (event->mTime <= 0.0f) {
            isOld = true;
            if (mUnknown1c == event)
                mUnknown1c = NULL;
            FUN_0055f2eb(mEvents.end() - 1, player, false);
        } else
            isOld = false;
    }
}

void EEPPlayerEventList::FUN_0055ef60(EEPlayer *player)
{
    while (mEvents.size() > 0) {
        EEPPlayerEvent *event = mEvents.back();

        if (mUnknown1c == event)
            mUnknown1c = NULL;
        FUN_0055f2eb(mEvents.end() - 1, player, true);
    }
    mUnknown1c = NULL;
}

void EEPPlayerEventList::FUN_0055efae(EEPlayer *player)
{
    if (player != NULL)
        for (std::deque<EEPPlayerEvent *>::iterator i = mEvents.begin(); i != mEvents.end(); ++i)
            (*i)->FUN_0055ea8b(player);
}

EEPPlayerEvent *EEPPlayerEventList::FUN_0055eff2()
{
    EEPPlayerEvent *event;

    if (mUnknown38 >= 15 || mUnknown38 >= mEvents.size())
        mUnknown38 = 0;
    if (mEvents.size() == 0)
        event = NULL;
    else {
        event = mUnknown1c;
        if (event == NULL)
            event = mEvents[mUnknown38];
    }
    if (event == mUnknown1c)
        mUnknown1c = NULL;
    mUnknown38++;
    return event;
}

S32 EEPPlayerEventList::FUN_0055f047(U32 major, U32 minor, FSFile &file)
{
    U2DPoint<S32> nowhere;
    U32 count;

    nowhere.SetXY(kOffTheMap, kOffTheMap);

    S32 result = file.Read(count);

    if (result == keseOK)
        for (U32 i = 0; i < count; i++) {
            EEPPlayerEvent *event = new EEPPlayerEvent(nowhere, nowhere, 0, 0.0f, -1);

#ifdef PORT
            result = event->FUN_0055e9ee(major, minor, file);
            if (result != keseOK) {
                delete event;
                break;
            }
#else
            event->FUN_0055e9ee(major, minor, file);
#endif
            mEvents.push_back(event);
        }
    return result;
}

void EEPPlayerEventList::FUN_0055f0ce()
{
    mUnknown30 = EESoundObject::FUN_00405a58(397);
    if (mUnknown30 != NULL)
        mUnknown30->FUN_004d49a6();
    mUnknown24 = EESoundObject::FUN_00405a58(134);
    if (mUnknown24 != NULL)
        mUnknown24->FUN_004d49a6();
    mUnknown2c = EESoundObject::FUN_00405a58(8);
    if (mUnknown2c != NULL)
        mUnknown2c->FUN_004d49a6();
    mUnknown28 = EESoundObject::FUN_00405a58(2000);
    if (mUnknown28 != NULL)
        mUnknown28->FUN_004d49a6();
    mUnknown34 = EESoundObject::FUN_00405a58(2000);
    if (mUnknown34 != NULL)
        mUnknown34->FUN_004d49a6();
}

void EEPPlayerEventList::FUN_0055f14c(EEPlayer *player, EEPPlayerEvent *event)
{
    bool isPlaying = false;

    if (player == EEWorld::DAT_00918300.GetOwnPlayer()) {
        if (mUnknown20 != NULL)
            isPlaying = gSoundManager->GetIsPlaying(mUnknown20);
        switch (event->mKind) {
        case 1:
            if (!isPlaying) {
                FUN_0055f5b1(gSoundManager->PlayAndReturnReferencedNode(mUnknown30->GetSound(), 1.0f, 0.0f, 1.0f, false,
                                                                        NULL));
                if (mUnknown20 != NULL)
                    mUnknown20->Dereference();
            }
            FUN_0055f255(event);
            break;
        case 2:
            if (!isPlaying) {
                FUN_0055f5b1(gSoundManager->PlayAndReturnReferencedNode(mUnknown24->GetSound(), 1.0f, 0.0f, 1.0f, false,
                                                                        NULL));
                if (mUnknown20 != NULL)
                    mUnknown20->Dereference();
            }
            FUN_0055f2a2(event);
            break;
        case 3:
            if (!isPlaying) {
                FUN_0055f5b1(gSoundManager->PlayAndReturnReferencedNode(mUnknown2c->GetSound(), 1.0f, 0.0f, 1.0f, false,
                                                                        NULL));
                if (mUnknown20 != NULL)
                    mUnknown20->Dereference();
            }
            FUN_0055f255(event);
            break;
        }
    }
}

void EEPPlayerEventList::FUN_0055f255(EEPPlayerEvent *event)
{
    U2DPoint<S32> where = event->mWhere;
    KEPT time = 10000.0f;

    DAT_009428a8->ShowEvent((KEPT)where.GetX(), (KEPT)where.GetY());
    if (event->mKind == 3)
        time = 20000.0f;
    mUnknown18 = time;
}

void EEPPlayerEventList::FUN_0055f2a2(EEPPlayerEvent *event)
{
    UWideString text;

    if (event->mValue != -1) {
        gResource->GetString(event->mValue, text);
        gUserInterfaceThread->FUN_00661f79(text, 0);
    }
}

void EEPPlayerEventList::FUN_0055f2eb(std::deque<EEPPlayerEvent *>::iterator where, EEPlayer *player, bool hides)
{
    EEPPlayerEvent *event = *where;

    if (hides && event->mIsSeen)
        event->FUN_0055e904(player);
    mEvents.erase(where);
    delete event;
}

void EEPPlayerEventList::FUN_0055f342(EEPlayer *player)
{
    if (player != NULL)
        for (std::deque<EEPPlayerEvent *>::iterator i = mEvents.begin(); i != mEvents.end(); ++i)
            if ((*i)->mIsSeen)
                (*i)->FUN_0055e904(player);
}

S32 EEPPlayerEventList::FUN_0055f396(EEPlayer *player, U32 major, U32 minor)
{
    S32 result = keseOK;

    for (U32 i = 0; i < mEvents.size() && result == keseOK; i++) {
        result = mEvents[i]->FUN_00628e89(major, minor);
        if (mEvents[i]->mIsSeen)
            mEvents[i]->FUN_0055e9de(player);
    }
    return result;
}

S32 EEPPlayerEventList::FUN_0055f42e(U32 major, U32 minor, FSFile &file)
{
    S32 result = file.Write((U32)mEvents.size());

    if (result == keseOK)
        for (U32 i = 0; i < mEvents.size() && result == keseOK; i++)
            result = mEvents[i]->FUN_0055eb4f(major, minor, file);
    return result;
}

void EEPPlayerEventList::FUN_0055f495(EEPlayer *player)
{
    if (EEWorld::DAT_00918300.GetOwnPlayer() == player)
        DAT_009428a8->mUnknown12185 = false;
}

void EEPPlayerEventList::FUN_0055f4b6()
{
    if (mUnknown30 != NULL)
        mUnknown30->FUN_004d4aee();
    if (mUnknown24 != NULL)
        mUnknown24->FUN_004d4aee();
    if (mUnknown2c != NULL)
        mUnknown2c->FUN_004d4aee();
    if (mUnknown28 != NULL)
        mUnknown28->FUN_004d4aee();
    if (mUnknown34 != NULL)
        mUnknown34->FUN_004d4aee();
}

void EEPPlayerEventList::FUN_0055f4f7(EEPlayer *player, float time)
{
    mUnknown18 -= time;
    if (mUnknown18 <= 0.0f)
        FUN_0055f495(player);
    if (mEvents.size() > 0)
        for (S32 i = 0; i < (S32)mEvents.size(); i++)
            mEvents[i]->FUN_0055ec02(player, time);
    FUN_0055ef00(player);
}

void EEPPlayerEventList::FUN_0055f58d()
{
    if (mUnknown20 != NULL)
        mUnknown20->Dereference();
    mUnknown20 = NULL;
}

void EEPPlayerEventList::FUN_0055f5b1(SESMInstanceNode *sound)
{
    FUN_0055f58d();
    mUnknown20 = sound;
    if (mUnknown20 != NULL)
        mUnknown20->Reference();
}
