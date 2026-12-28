#include "EEE3DGoal.h"

#include "../lle/FSFile.h"
#include "../lle/GERasterizer.h"
#include "../lle/GEText.h"
#include "../lle/UIForm.h"
#include "../lle/UWideString.h"
#include "Class_0052aa81.h"
#include "EEPhysics.h"
#include "EEROUnits.h"
#include "EEUIFMainGame.h"
#include "EEUIFScenarioEditor.h"
#include "EEUIManager.h"
#include "EmpireEarth.h"

UString EEE3DGoal::DAT_008d2440("EEE3DGoal-Data");

EEE3DGoal::EEE3DGoal(EEUnit *unit, EEGraphicEffect *effect, const GE3DPoint *location)
    : EEE3DIcon(unit, effect, location, kEffectGoal)
{
    mTime = 0;
}

EEE3DGoal::EEE3DGoal() : EEE3DIcon(kEffectGoal)
{
    mTime = 0;
}

S32 EEE3DGoal::FUN_004f8d38(U32 major, U32 minor, FSFile *file)
{
    S32 result = EEE3DIcon::FUN_004f8d38(major, minor, file);

    if (result == keseOK)
        result = file->Read(mTime);
    return result;
}

S32 EEE3DGoal::Slot0c()
{
    GE3DPoint location;
    GE2DPoint place;
    GERectangle view;
    GEText text = gFontTahoma10;
    UWideString time;
    GEViewport &viewport = DAT_00919794->GetViewport(DAT_00918ea8.mValues.mScreenID);

    if (mTime > 0) {
        U32 seconds;
        U32 minutes;

        gPhysicsThread->FUN_00546433(minutes, seconds, mTime);
        view = viewport.GetViewRectangle();
        text.SetIsTransparent(true);
        text.SetFgColor(GEColor(0.0f, 0.0f, 0.0f));
        text.SetAlignment(kTextCentered);
        sprintf(time, "%d:%.2d", minutes, seconds);
        text.SetText(time);
        location = mLocation;
        const float &z = location.GetZ();
        location.SetZ(1.2f + z);
        EEROUnits::FUN_0050dd81(location, place);
        text.SetLocation(place);
        if (!DAT_0091986c)
            gUIManager->mUnknown12c->DrawClippedText(view, &text, NULL);
        else
            gUIManager->mUnknown130->DrawClippedText(view, &text, NULL);
        place.SetX(place.GetX() - 1.0f);
        place.SetY(place.GetY() - 1.0f);
        text.SetLocation(place);
        text.SetFgColor(GEColor(1.0f, 1.0f, 1.0f));
        if (!DAT_0091986c)
            gUIManager->mUnknown12c->DrawClippedText(view, &text, NULL);
        else
            gUIManager->mUnknown130->DrawClippedText(view, &text, NULL);
    }
    return keseOK;
}

S32 EEE3DGoal::FUN_004f97bc(U32 major, U32 minor, FSFile *file)
{
    S32 result = EEE3DIcon::FUN_004f97bc(minor, major, file);

    if (result == keseOK)
        result = file->Write(mTime);
    return result;
}
