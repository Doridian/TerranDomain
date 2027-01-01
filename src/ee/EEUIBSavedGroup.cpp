// EEUIBSavedGroup: the ten buttons of the saved groups.
#include "EEUIBSavedGroup.h"

#include "../lle/GEBitmap.h"
#include "../lle/GERasterizer.h"
#include "../lle/GETexture.h"
#include "../lle/NESynchronousCommunications.h"
#include "../lle/SESoundManager.h"
#include "../lle/UIControlsTable.h"
#include "../lle/UIForm.h"
#include "Class_0052aa81.h"
#include "EEButtonObject.h"
#include "EEComplexUnit.h"
#include "EEMessages.h"
#include "EEPlayer.h"
#include "EESavedGroup.h"
#include "EESelectedGroup.h"
#include "EESoundObject.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

const U32 kSavedGroupButtons = 212;             // the first, for the group 0 (our names)
const U32 kSoundSaved = 0x207;
const U32 kSoundForgotten = 0x208;

static U32 DAT_0094258c;                        // the sound engine's numbers for these two
static U32 DAT_00942588;

EEUIBSavedGroup::EEUIBSavedGroup(const UIControlsTable &data, const GERectangle &rectangle, UIForm *form)
    : UIButton(data.GetID(), NULL, NULL, NULL, rectangle, form, data.GetFormIndex(), 0)
{
    mHasGroup = false;
    mCopiedHasGroup = false;
    mPicture = new GEBitmap;

    GEBitmap *normal = data.CreateNormalBitmap(form->GetManager(), rectangle);
    SetNormalBitmap(normal);
    normal->Dereference();

    GEBitmap *pressed = data.CreatePressedBitmap(form->GetManager(), rectangle);
    SetPressedBitmap(pressed);
    pressed->Dereference();

    EESoundObject *sound = EESoundObject::FUN_00405a58(kSoundSaved);
    if (sound != NULL) {
        sound->FUN_004d49a6();
        DAT_0094258c = sound->GetSound();
    }
    sound = EESoundObject::FUN_00405a58(kSoundForgotten);
    if (sound != NULL) {
        sound->FUN_004d49a6();
        DAT_00942588 = sound->GetSound();
    }
    mTexture = NULL;
}

EEUIBSavedGroup::~EEUIBSavedGroup()
{
    mPicture->Dereference();
    if (mTexture != NULL) {
        mTexture->Dereference();
        mTexture = NULL;
    }

    EESoundObject *sound = EESoundObject::FUN_00405a58(kSoundSaved);
    if (sound != NULL)
        sound->FUN_004d4aee();
    EESoundObject::FUN_00405a58(kSoundForgotten)->FUN_004d4aee();
}

S32 EEUIBSavedGroup::CopyData()
{
    mCopiedHasGroup = mHasGroup;
    if (mCopiedHasGroup)
        mPicture->SetTexture(mTexture, GetScreenIndex());
    return UIButton::CopyData();
}

S32 EEUIBSavedGroup::DrawPolygons()
{
    if (mCopiedHasGroup) {
        mPicture->SetLocation(mCopiedBitmapLocation);
        GetRasterizer()->Draw(mPicture, GetScreenIndex());
    }
    return UIButton::DrawPolygons();
}

S32 EEUIBSavedGroup::MouseLButtonDoublePressed()
{
    U32 number = GetIndex();

    if (EEWorld::DAT_00918300.GetOwnPlayer() != NULL) {
        if (mHasGroup == true)
            DAT_0091984c->ProcessLocalUserInput(new EEMSavedGroupSelect(number - kSavedGroupButtons, true), 0xff);
        PlaySound(DAT_0094258c);
    }
    ReleaseCapturedMouse();
    return 0;
}

S32 EEUIBSavedGroup::MouseLButtonUp()
{
    NEMessage *theMessage = NULL;
    NEMessage *message = theMessage;
    EEPlayer *player = EEWorld::DAT_00918300.GetOwnPlayer();
    const unsigned char &theGroup = GetIndex() - kSavedGroupButtons;
    unsigned char group = theGroup;

    if (player != NULL) {
        if (ShiftKeyPressed()) {
            message = new EEMSavedGroupAddSelection(group);
            if (!mHasGroup)
                FUN_0063fa2b(player->mPredictedSelection->FUN_004039d7());
        } else if (!mHasGroup) {
            message = new EEMSavedGroupCreate(group);
            FUN_0063fa2b(player->mPredictedSelection->FUN_004039d7());
        } else
            message = new EEMSavedGroupSelect(group, false);
        PlaySound(DAT_0094258c);
        DAT_0091984c->ProcessLocalUserInput(message, 0xff);
    }
    return UIButton::MouseLButtonUp();
}

S32 EEUIBSavedGroup::MouseRButtonUp()
{
    U32 number = GetIndex();

    if (mHasGroup == true) {
        mHasGroup = false;
        DAT_0091984c->ProcessLocalUserInput(new EEMSavedGroupClear(number - kSavedGroupButtons), 0xff);
    } else
        mHasGroup = false;
    UIButton::MouseLButtonUp();
    PlaySound(DAT_00942588);
    return 0;
}

void EEUIBSavedGroup::FUN_0063f9c6()
{
    EEPlayer *player = EEWorld::DAT_00918300.GetOwnPlayer();

    if (player != NULL) {
        EESavedGroup *group = player->mSavedGroups[GetIndex() - kSavedGroupButtons];

        if (group != NULL && group->FUN_0055d82a() > 0)
            FUN_0063fa2b(group->FUN_004039d7());
        else {
            FUN_0063fa2b(NULL);
            if (mHasGroup) {
                mHasGroup = false;
                SetDirty(true);
            }
        }
    }
}

void EEUIBSavedGroup::FUN_0063fa2b(EEComplexUnit *unit)
{
    if (mTexture != NULL) {
        mTexture->Dereference();
        mTexture = NULL;
    }
    if (unit != NULL) {
        EEButtonObject *button = unit->GetUpgrade()->mButton;

        button->FUN_004cff8b(mPicture, &mRectangle, DAT_00918ea8.mValues.mScreenID);
        if (!mHasGroup) {
            mHasGroup = true;
            mLeft = button->GetLeft();
            mTop = button->GetTop();
            mTexture = button->GetTexture();
            SetDirty(true);
        } else if (mTexture != button->GetTexture() || mLeft != button->GetLeft() || mTop != button->GetTop()) {
            mLeft = button->GetLeft();
            mTop = button->GetTop();
            mTexture = button->GetTexture();
            SetDirty(true);
        }
#ifdef PORT
        if (mTexture != NULL)
#endif
        mTexture->Reference();
    } else
        mHasGroup = false;
}

#ifdef PORT
void EEUIBSavedGroup::StretchPictures(float x, float y)
{
    UIButton::StretchPictures(x, y);
    mPicture->Stretch(x, y);
}
#endif
