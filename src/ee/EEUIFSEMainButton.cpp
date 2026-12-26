#include "EEUIFSEMainButton.h"

#include "EEUIFScenarioEditor.h"
#include "EEUserInterface.h"
#include "EmpireEarth.h"

EEUIFSEMainButton::~EEUIFSEMainButton()
{
    mUncheckedBitmap->Dereference();
    mPressedBitmap->Dereference();
}

void EEUIFSEMainButton::Check()
{
    UIRadioButton::Check();
    if (gUserInterfaceThread != NULL)
        gUserInterfaceThread->FUN_00661b9e(mEntityGroup, mPage);
    else
        mEditor->FUN_0058f1e4(mEntityGroup, mPage);
    SetPressedBitmap(mPressedBitmap);
    SetNormalBitmap(mPressedBitmap);
}

void EEUIFSEMainButton::FUN_0059162b()
{
    UIRadioButton::Check();
    mEditor->FUN_0058f1e4(mEntityGroup, mPage);
    SetPressedBitmap(mPressedBitmap);
    SetNormalBitmap(mPressedBitmap);
}

void EEUIFSEMainButton::UnCheck()
{
    UIRadioButton::UnCheck();
    SetPressedBitmap(mPressedBitmap);
    SetNormalBitmap(mUncheckedBitmap);
}
