// The events of the hot keys that select units (EEUIEHK*), of the ones for planes, and of the mouse's wheel. The
// original has them in "UI Events\", but the files' names aren't known.
#include "../lle/ISEntity.h"
#include "../lle/ISKeyboard.h"
#include "../lle/ISMouse.h"
#include "../lle/NESynchronousCommunications.h"
#include "../lle/InputSystem.h"
#include "../lle/SESoundManager.h"
#include "../lle/UIForm.h"
#include "Class_0052aa81.h"
#include "EEAPlayerEvent.h"
#include "EEComplexUnit.h"
#include "EEMap.h"
#include "EEMessages.h"
#include "EEMiniMap.h"
#include "EEPlayer.h"
#include "EERenderObject.h"
#include "EESelectedGroup.h"
#include "EESoundObject.h"
#include "EEUIBSavedGroup.h"
#include "EEUIEMainGameEvents.h"
#include "EEUnitAction.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEUnitGoal.h"
#include "UnitAIWords.h"
#include "UnitClassRows.h"
#include "EEUserInterface.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#ifdef PORT
#include "../common/Edition.h"
#include "../common/Look.h"
#endif

// Our names
const U32 kFirstSavedGroup = 212;               // the buttons of the groups
const U32 kStatisticHotKeys = 20;
const U32 kKeyShift = 0xe1;
const U32 kSoundNoPlane = 0x3c2;

// EEUIEHKUnitSelection: a unit that the key is for
struct HotKeyUnit {
    EEComplexUnit *mUnit;
    bool mIsSelected;
};

S32 EEUIEHKAddSelectionToGroup::ProcessEvent(UIForm *, UIEntity *)
{
    EEPlayer *player = EEWorld::DAT_00918300.GetOwnPlayer();

    player->FUN_0055bb9f(NULL, true);
    player->mStatistics.FUN_0055dbcf(kStatisticHotKeys, 1);
    DAT_0091984c->ProcessLocalUserInput(new EEMSavedGroupAddSelection(mGroup), 0xff);
    return 0;
}

S32 EEUIEHKCreateGroup::ProcessEvent(UIForm *form, UIEntity *)
{
    EEPlayer *player = EEWorld::DAT_00918300.GetOwnPlayer();

    player->FUN_0055bb9f(NULL, true);
    player->mStatistics.FUN_0055dbcf(kStatisticHotKeys, 1);
    DAT_0091984c->ProcessLocalUserInput(new EEMSavedGroupCreate(mGroup), 0xff);

    EEGroup *selected = player->mPredictedSelection;

    ((EEUIBSavedGroup *)form->GetControl(kFirstSavedGroup + mGroup))->FUN_0063fa2b(selected->FUN_004039d7());
    return 0;
}

S32 EEUIEHKPlayerEvent::ProcessEvent(UIForm *, UIEntity *)
{
    EEAction *action = new EEAPlayerEvent;

    gUserInterfaceThread->FUN_0066192f(action);
    action->Dereference();
    return 0;
}

EEUIEHKSelectGroup::EEUIEHKSelectGroup(U32 group, bool unknown10)
{
    mGroup = group;
    mUnknown10 = unknown10;
}

EEUIEHKSelectGroup::~EEUIEHKSelectGroup() {}

S32 EEUIEHKSelectGroup::ProcessEvent(UIForm *, UIEntity *)
{
    EEPlayer *player = EEWorld::DAT_00918300.GetOwnPlayer();

    player->FUN_0055bb9f(NULL, true);
    player->mStatistics.FUN_0055dbcf(kStatisticHotKeys, 1);
    DAT_0091984c->ProcessLocalUserInput(new EEMSavedGroupSelect(mGroup, mUnknown10), 0xff);
    return 0;
}

S32 EEUIEHKUnitSelection::ProcessEvent(UIForm *, UIEntity *)
{
    GE3DPoint location;
    std::vector<HotKeyUnit> units;
    EEPlayer *player = EEWorld::DAT_00918300.GetOwnPlayer();
    EEGroup *selected = player->mPredictedSelection;
    bool isTownCenter = false;
    EEComplexUnit *last = NULL;                 // of the selected ones
    EEComplexUnit *first = NULL;
    EEComplexUnit *firstOther = NULL;           // of those that aren't
    EEComplexUnit *next = NULL;
    HotKeyUnit entry;

    player->FUN_0055bb9f(NULL, true);
    if (mUnitClass == kTownCenter)
        isTownCenter = true;
    for (EEUnit *unit = (EEUnit *)player->mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext) {
        if (unit->mComplexUnit != NULL && unit->mHitPoints > 0 && unit->mTile != NULL) {
            U32 index = unit->mClass->mIndex;
            S32 state = unit->mComplexUnit->mAction != NULL ? unit->mComplexUnit->mAction->mState : 0;
            float speed = unit->mUpgrade->mSpeed;

            if (mUnknown10 && unit->mClass->GetIsCitizen()
                && (state == kStateIdle || state == kStateWaitForOpenPosition)) {
                entry.mUnit = unit->mComplexUnit;
                entry.mIsSelected = selected->FUN_005f6507(unit->GetComplexUnit());
                units.push_back(entry);
            }
            if (mUnknown11 && !unit->mClass->GetIsCitizen() && state == kStateIdle && speed > 0.0f) {
                entry.mUnit = unit->mComplexUnit;
                entry.mIsSelected = selected->FUN_005f6507(unit->GetComplexUnit());
                units.push_back(entry);
            }
            if (isTownCenter && (index == kCapitol || index == kTownCenter)) {
                entry.mUnit = unit->mComplexUnit;
                entry.mIsSelected = selected->FUN_005f6507(unit->GetComplexUnit());
                units.push_back(entry);
            }
            if (!mUnknown10 && !mUnknown11 && !isTownCenter && mUnitClass == index) {
                entry.mUnit = unit->mComplexUnit;
                entry.mIsSelected = selected->FUN_005f6507(unit->GetComplexUnit());
                units.push_back(entry);
            }
        }
    }
    if (units.size() > 0) {
        U32 i;

        player->mStatistics.FUN_0055dbcf(kStatisticHotKeys, 1);
        for (i = 0; i < units.size(); i++) {
            if (units[i].mIsSelected) {
                if (first == NULL || units[i].mUnit->mUnitID < first->mUnitID)
                    first = units[i].mUnit;
                if (last == NULL || units[i].mUnit->mUnitID > last->mUnitID)
                    last = units[i].mUnit;
            } else if (firstOther == NULL || units[i].mUnit->mUnitID < firstOther->mUnitID)
                firstOther = units[i].mUnit;
        }
        if (last != NULL) {
            for (i = 0; i < units.size(); i++) {
                if (units[i].mUnit->mUnitID > last->mUnitID
                    && (next == NULL || units[i].mUnit->mUnitID < next->mUnitID) && !units[i].mIsSelected)
                    next = units[i].mUnit;
            }
            if (next == NULL)
                next = firstOther != NULL ? firstOther : first;
        } else
            next = firstOther;

        ISEntity *shift;

        gISKeyboard->GetEntity(kKeyShift, shift);
        if (shift->GetValue() <= 0) {
            DAT_0091984c->ProcessLocalUserInput(new EEMSelectUnit(next->mUnitID), 0xff);
            next->GetLocation().GetPosition(location);
            EEWorld::DAT_00918300.GetCamera().FUN_0051ee1d();
            EEWorld::DAT_00918300.GetCamera().FUN_0051ec85(location, false, true);
            DAT_009428a8->FUN_00515611();
            DAT_009128cb = false;
        } else
            DAT_0091984c->ProcessLocalUserInput(new EEMAlwaysAddUnitToSelectedGroup(next->GetUnitID()), 0xff);
    }
    return 0;
}

// Whether a plane is of a kind of EEUIESelectClosestAircraft's, and has nothing to do
static bool FUN_005d9298(EEUnit *unit, U32 kind)
{
    EEComplexUnit *plane = unit != NULL ? unit->mComplexUnit : NULL;
    bool result = false;

#ifdef PORT
    if (IsConquest() && plane != NULL && plane->mTileX == -10000 && plane->mUnknown1d8 == NULL)
        return false;                           // it's nowhere
#endif
    if (plane != NULL && IsPlaneClass(plane->mClass->mClassType) && plane->mHitPoints > 0 && plane->mUnknown335
        && !plane->mUnknown33b && plane->mUnknown1cc == NULL
        && (plane->mCurrentGoal == NULL || plane->mCurrentGoal->mKind == kGoalLocation)) {
        S32 family = plane->mClass->mFamily;
        S32 ammoType = plane->mClass->mAmmoType;

        bool isOfKind = false;

        switch (kind) {
        case 0:
            isOfKind = family == 20 && ammoType == 31;
            break;
        case 1:
            isOfKind = family == 42 && ammoType == 31;
            break;
        case 2:
            isOfKind = family == 5 && ammoType == 12;
            break;
        case 3:
            isOfKind = family == 5 && (ammoType == 40 || ammoType == 30 || ammoType == 41);
            break;
#ifdef PORT
        case kAircraftSpaceFighter:
            isOfKind = plane->mClass->mIndex == kSpaceFighter;
            break;
        case kAircraftPlanetaryFighter:
            isOfKind = plane->mClass->mIndex == kPlanetaryFighter;
            break;
#endif
        }
        result = isOfKind
            && (plane->mUnknown1d8 == NULL || plane->mHitPoints == plane->mUpgrade->mHitPoints);
    }
    return result;
}

S32 EEUIESelectClosestAircraft::ProcessEvent(UIForm *, UIEntity *)
{
    GE2DPoint center(DAT_008d2768.GetXCenter(), DAT_008d2768.GetYCenter());
    EEPlayer *player = EEWorld::DAT_00918300.GetOwnPlayer();
    EEUnit *closest = NULL;
    GE3DPoint point;
    GE3DPoint location;
    float closestDistance = 0.0f;
    EEGroup *selected = player->mPredictedSelection;
    ISEntity *shift;

    gISKeyboard->GetEntity(kKeyShift, shift);

    bool isAlone = shift->GetValue() == 0;

    if (EEWorld::DAT_00918300.GetMap()->FUN_0051237d(center, point, true) == NULL) {
        S32 x;
        S32 y;

        EEWorld::DAT_00918300.GetMap()->FUN_00511f4d(center, x, y);
        point.SetX(x + 0.5f);
        point.SetY(y + 0.5f);
    }
    point.SetZ(0.0f);
    location.SetZ(0.0f);
    for (EEUnit *unit = (EEUnit *)player->mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext) {
        if (FUN_005d9298(unit, mKind) && (isAlone || !selected->FUN_005f6507(unit->GetComplexUnit()))) {
            if (unit->mComplexUnit->mUnknown1d8 == NULL) {
                location.SetX(unit->mComplexUnit->GetX());
                location.SetY(unit->mComplexUnit->GetY());
            } else {
                location.SetX(unit->mComplexUnit->mUnknown1d8->GetX());
                location.SetY(unit->mComplexUnit->mUnknown1d8->GetY());
            }

            KEPT distance = location.DistanceToSquared(point);

            if (closest == NULL || distance < closestDistance) {
                closestDistance = distance;
                closest = unit;
            }
        }
    }
    if (closest != NULL) {
        NEMessage *message;

        if (isAlone)
            message = new EEMSelectUnit(closest->mUnitID);
        else
            message = new EEMAlwaysAddUnitToSelectedGroup(closest->mUnitID);
        DAT_0091984c->ProcessLocalUserInput(message, 0xff);
    } else if (EESoundObject::FUN_00405a58(kSoundNoPlane) != NULL)
        gSoundManager->Play(EESoundObject::FUN_00405a58(kSoundNoPlane)->GetSound(), 1.0f, 0.0f, 1.0f, false, NULL);
    return 0;
}

S32 EEUIEWheelZoom::ProcessEvent(UIForm *, UIEntity *)
{
    float zoom = EEWorld::DAT_00918300.GetCamera().mZoom;

    if (DAT_00918ea8.mValues.mUnknown5a1) {
        ISEntity *wheel;

        gISMouse->GetEntity(2, wheel);
        if (wheel != NULL) {
            if (!EEWorld::DAT_00918300.mUnknownba0 && EEWorld::DAT_00918300.GetCamera().mMode == 3) {
                EEWorld::DAT_00918300.GetCamera().FUN_0051ee01(0);
                EEWorld::DAT_00918300.GetCamera().FUN_0051e790();
                EEWorld::DAT_00918300.GetCamera().FUN_0051ee1d();
            } else {
                zoom -= wheel->GetNormalizedValue() * 0.05f;
                if (zoom < 0.0f)
                    zoom = 0.0f;
#ifdef PORT
                else if (zoom > LookGetMostZoom())
                    zoom = LookGetMostZoom();
#else
                else if (zoom > 1.0f)
                    zoom = 1.0f;
#endif
                EEWorld::DAT_00918300.GetCamera().FUN_0051f2f3(zoom);
            }
        }
    }
    return 0;
}
