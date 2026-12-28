#include "EESEUnitControls.h"

#include "../lle/GETexture.h"
#include "../lle/GETextureCoordinate.h"
#include "../lle/GETransformation.h"
#include "../lle/ISEntity.h"
#include "../lle/ISKeyboard.h"
#include "../lle/InputSystem.h"
#include "../lle/TSLocks.h"
#include "../lle/UIManager.h"
#include "../lle/UResourceFile.h"
#include "EEComplexUnit.h"
#include "EEGhostUnit.h"
#include "EESEADeleteUnit.h"
#include "EESEUnit.h"
#include "EEUIFScenarioEditor.h"
#include "EEUnit.h"
#include "EEUnitClass.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

// The compiler inlines so much in a function, and no more: the original has something that is gone
// but counts (docs/GAMECODE.md)
#define SPEND4(items) (items).size(), (items).size(), (items).size(), (items).size()
#define SPEND16(items) SPEND4(items), SPEND4(items), SPEND4(items), SPEND4(items)

EEUIFSELBUnitList::EEUIFSELBUnitList(U32 id, UNCHANGED std::vector<UWideString> &lines, GEFont *font, bool autoSelect,
                                     const GE2DPoint &location, U32 width, U32 height, UIForm *form, U32 index,
                                     U32 borderThickness)
    : UILBString(id, lines, font, autoSelect, GERectangle(location, width, height), form, index, borderThickness)
{
    mSorting = kSortByName;
    mIsBefore = FUN_00589b8e;
}

void EEUIFSELBUnitList::ButtonUp()
{
    ((EEUIFScenarioEditor *)mForm)->FUN_00405a81()->FUN_0058c025(mForm->GetMouseLocation());
    FireTriggerEvent(kTriggerLineUp);
}

void EEUIFSELBUnitList::FUN_005899bc(U32 unitClass)
{
    UWideString name;
    UWideString line;
    U32 count = mClasses.size();
    U32 i;

    SPEND4(mClasses);
    for (i = 0; i < count; i++)
        if (mIsBefore(unitClass, mClasses[i]))
            break;
    if (mSorting == kSortByName)
        gResource->GetString(EEUnitClass::DAT_009418a0[unitClass]->GetNameString(), line);
    else {
        if (mSorting == kSortByFamily)
            sprintf(line, "%d: ", EEUnitClass::DAT_009418a0[unitClass]->GetFamily());
        else
            sprintf(line, "%d: ", EEUnitClass::DAT_009418a0[unitClass]->GetEpoch() + 1);
        gResource->GetString(EEUnitClass::DAT_009418a0[unitClass]->GetNameString(), name);
        line += name;
    }
    InsertLine(line, i, UILBNoSort<UWideString>());
    mClasses.insert(mClasses.begin() + i, unitClass);
}

void EEUIFSELBUnitList::FUN_00589b13(U32 sorting)
{
    if (mSorting != sorting) {
        switch (sorting) {
        case kSortByEpoch:
            mIsBefore = FUN_00589b52;
            break;
        case kSortByFamily:
            mIsBefore = FUN_00589c0f;
            break;
        default:
            mIsBefore = FUN_00589b8e;
            break;
        }
        mSorting = sorting;
    }
}

bool FUN_00589b52(U32 first, U32 second)
{
    S32 firstEpoch = EEUnitClass::DAT_009418a0[first]->GetEpoch();
    S32 secondEpoch = EEUnitClass::DAT_009418a0[second]->GetEpoch();

    if (firstEpoch > secondEpoch)
        return false;
    if (firstEpoch < secondEpoch)
        return true;
    return FUN_00589b8e(first, second);
}

bool FUN_00589b8e(U32 first, U32 second)
{
    UWideString firstName;
    UWideString secondName;

    gResource->GetString(EEUnitClass::DAT_009418a0[first]->GetNameString(), firstName);
    gResource->GetString(EEUnitClass::DAT_009418a0[second]->GetNameString(), secondName);
    return firstName < secondName ? true : false;
}

bool FUN_00589c0f(U32 first, U32 second)
{
    U32 firstFamily = EEUnitClass::DAT_009418a0[first]->GetFamily();
    U32 secondFamily = EEUnitClass::DAT_009418a0[second]->GetFamily();

    if (firstFamily > secondFamily)
        return false;
    if (firstFamily < secondFamily)
        return true;
    return FUN_00589b8e(first, second);
}

S32 EEUIFSELBUnitList::UpdateKeyboard()
{
    S32 result = UILBString::UpdateKeyboard();

    if (sEnterKey->GetValue() != 0)
        ((EEUIFScenarioEditor *)mForm)->FUN_00405a81()->FUN_0058c025(mForm->GetMouseLocation());
    return result;
}

EEUIFSELBCargoList::EEUIFSELBCargoList(U32 id, UNCHANGED std::vector<UWideString> &lines, GEFont *font, bool autoSelect,
                                       const GE2DPoint &location, U32 width, U32 height, UIForm *form, U32 index,
                                       U32 borderThickness)
    : UILBString(id, lines, font, autoSelect, GERectangle(location, width, height), form, index, borderThickness)
{
}

void EEUIFSELBCargoList::FUN_00589d3e(EEUnit *unit)
{
    UWideString name;
    U32 i;
    std::vector<EEUnit *>::iterator at;

    gResource->GetString(unit->mClass->GetNameString(), name);
    i = 0;
    if (GetLineCount() > 0) {
        at = mUnits.begin();
        while (at != mUnits.end()) {
            if (name < mLines[i])
                break;
            ++at;
            i++;
        }
        mUnits.insert(at, unit);
        InsertLine(name, i, UILBNoSort<UWideString>());
    } else {
        mUnits.insert(mUnits.begin(), unit);
        InsertLine(name, i, UILBNoSort<UWideString>());
    }
}

void EEUIFSELBCargoList::FUN_00589e29()
{
    U32 selected;

    if (GetLineCount() > 0 && GetCurrentSelection(selected) == 0) {
        (new EESEADeleteUnit(GetUnit(selected)->GetUnitID()))->Dereference();
    }
}

EEUIFSEBUnitType::EEUIFSEBUnitType(U32 id, GEBitmap *normal, GEBitmap *focused, GEBitmap *pressed,
                                   const GE2DPoint &location, U32 width, U32 height, UIForm *form, U32 index,
                                   U32 borderThickness, bool isChecked)
    : UIRadioButton(id, UWideString(""), gFontArial10, GERectangle(location, width, height), form, index,
                    borderThickness, true, isChecked, false)
{
    SetUpCheckedBitmap(pressed);
    SetDownCheckedBitmap(pressed);
    SetDownUncheckedBitmap(pressed);
    SetUpUncheckedBitmap(normal);
    SetFocusedBitmap(focused);
    SetBitmapDrawOffset(GE2DPoint(0.0f, 0.0f));
}

void EEUIFSEBUnitType::Check()
{
    switch (mID) {
    case kUnitTypeFirst:
        EESEUnit::DAT_00919e68 = 0;
        break;
    case kUnitTypeFirst + 1:
        EESEUnit::DAT_00919e68 = 1;
        break;
    case kUnitTypeFirst + 2:
        EESEUnit::DAT_00919e68 = 2;
        break;
    case kUnitTypeFirst + 3:
        EESEUnit::DAT_00919e68 = 3;
        break;
    case kUnitTypeFirst + 4:
        EESEUnit::DAT_00919e68 = 4;
        break;
    case kUnitTypeFirst + 5:
        EESEUnit::DAT_00919e68 = 5;
        break;
    }
    UIRadioButton::Check();
}

EEUIFSEBRotation::EEUIFSEBRotation(U32 id, GEBitmap *normal, GEBitmap *focused, GEBitmap *pressed,
                                   const GE2DPoint &location, U32 width, U32 height, UIForm *form, U32 index,
                                   U32 borderThickness)
    : UIButton(id, normal, focused, pressed, GERectangle(location, width, height), form, index, borderThickness)
{
    GETexture *texture = ((EEUIFScenarioEditor *)form)->mButtonTexture;
    float size = texture->GetWidth();
    U32 i;

    mDirection = 0;
    mTurn = 0;
    for (i = 0; i < 4; i++)
        mBitmaps[i] = new GEBitmap;
    for (i = 0; i < 2; i++) {
        mBitmaps[i * 2]->SetTexture(texture, form->GetManager()->GetScreen());
        mBitmaps[i * 2 + 1]->SetTexture(texture, form->GetManager()->GetScreen());
        if (i & 1) {
            mBitmaps[i * 2]->SetTextureCoordinates(
                GETextureCoordinate(100.0f / size, 0.0f / size), GETextureCoordinate(150.0f / size, 0.0f / size),
                GETextureCoordinate(100.0f / size, 50.0f / size), GETextureCoordinate(150.0f / size, 50.0f / size));
            mBitmaps[i * 2 + 1]->SetTextureCoordinates(
                GETextureCoordinate(150.0f / size, 0.0f / size), GETextureCoordinate(200.0f / size, 0.0f / size),
                GETextureCoordinate(150.0f / size, 50.0f / size), GETextureCoordinate(200.0f / size, 50.0f / size));
        } else {
            mBitmaps[i * 2]->SetTextureCoordinates(
                GETextureCoordinate(0.0f / size, 0.0f / size), GETextureCoordinate(50.0f / size, 0.0f / size),
                GETextureCoordinate(0.0f / size, 50.0f / size), GETextureCoordinate(50.0f / size, 50.0f / size));
            mBitmaps[i * 2 + 1]->SetTextureCoordinates(
                GETextureCoordinate(50.0f / size, 0.0f / size), GETextureCoordinate(100.0f / size, 0.0f / size),
                GETextureCoordinate(50.0f / size, 50.0f / size), GETextureCoordinate(100.0f / size, 50.0f / size));
        }
        mBitmaps[i * 2]->SetScale(50.0f / size);
        mBitmaps[i * 2 + 1]->SetScale(50.0f / size);
    }
    FUN_0058a406();
    mIsAlwaysDirty = true;
}

S32 EEUIFSEBRotation::MouseRButtonUp()
{
    return UIButton::MouseLButtonUp();
}

EEUIFSEBRotation::~EEUIFSEBRotation()
{
    mBitmaps[0]->Dereference();
    mBitmaps[1]->Dereference();
    mBitmaps[2]->Dereference();
    mBitmaps[3]->Dereference();
}

void EEUIFSEBRotation::ButtonUp()
{
    mDirection += mTurn;
    if (mDirection > kDirectionCount - 1)
        mDirection = 0;
    else if (mDirection < 0)
        mDirection = kDirectionCount - 1;

    float angle = (U32)(mDirection >> 1) * 1.57079637f;
    for (U32 i = 0; i < 4; i++)
        mBitmaps[i]->SetRotation(angle);
    if (EEWorld::DAT_00918300.FUN_004dd727() > 0)
        FUN_0058a434();
    else
        FUN_0058a5b5();
    FUN_0058a406();
    mTurn = 0;
    UIButton::ButtonUp();
}

S32 EEUIFSEBRotation::MouseLButtonDown()
{
    mTurn = 1;
    return UIButton::MouseLButtonDown();
}

S32 EEUIFSEBRotation::MouseRButtonDown()
{
    mTurn = -1;
    return UIButton::MouseLButtonDown();
}

float EEUIFSEBRotation::FUN_0058a3a7() const
{
    float angle = 0.0f;

    switch (mDirection) {
    case 0:
        angle = 0.785398185f;
        break;
    case 2:
        angle = -0.785398185f;
        break;
    case 3:
        angle = -1.57079637f;
        break;
    case 4:
        angle = -2.3561945f;
        break;
    case 5:
        angle = 3.14159274f;
        break;
    case 6:
        angle = 2.3561945f;
        break;
    case 7:
        angle = 1.57079637f;
        break;
    }
    return angle;
}

void EEUIFSEBRotation::FUN_0058a406()
{
    U32 first = (mDirection & 1) * 2;

    SetNormalBitmap(mBitmaps[first]);
    SetPressedBitmap(mBitmaps[first + 1]);
}

void EEUIFSEBRotation::FUN_0058a434()
{
    GETransformation location;
    float angle = FUN_0058a3a7();

    EEWorld::DAT_00918300.mUnknownb18->Enter();
    U32 count = EEWorld::DAT_00918300.FUN_004dd727();
    SPEND16(EEWorld::DAT_00918300.mUnknown9c0);
    for (U32 i = 0; i < count; i++) {
        EEGhostUnit *ghost = EEWorld::DAT_00918300.GetGhost(i);
        if (EEUnitClass::DAT_009418a0[ghost->GetClass()->mIndex]->GetAngularAcceleration() > 0.0f) {
            location = ghost->mLocation;
            location.SetOrientationYPR(angle, 0.0f, 0.0f);
            ghost->mLocation = location;
        }
    }
    EEWorld::DAT_00918300.mUnknownb18->Leave();
}

S32 EEUIFSEBRotation::UpdateKeyboard()
{
    ISEntity *key;
    S32 result;

    gISKeyboard->GetEntity(0x33, key);          // the comma
    if (key->JustPressed()) {
        mTurn = -1;
        ButtonDown();
        CaptureKeyboard();
    } else if (key->JustUnpressed()) {
        ButtonUp();
        ReleaseCapturedKeyboard();
    }
    result = gISKeyboard->GetEntity(0x34, key); // the full stop
    if (key->JustPressed()) {
        mTurn = 1;
        ButtonDown();
        CaptureKeyboard();
    } else if (key->JustUnpressed()) {
        ButtonUp();
        ReleaseCapturedKeyboard();
    }
    return result;
}

void EEUIFSEBRotation::FUN_0058a5b5()
{
    GETransformation location;
    float angle = FUN_0058a3a7();
    EEUIFScenarioEditor *editor = (EEUIFScenarioEditor *)mForm;
    U32 count = editor->FUN_005604a1();

    for (U32 i = 0; i < count; i++) {
        EEUnit *unit = editor->GetSelected(i);
        EEComplexUnit *complexUnit = unit->GetComplexUnit();
        if (complexUnit != NULL && unit->mClass->GetAngularAcceleration() > 0.0f) {
            location = complexUnit->mModel.GetLocation();
            location.SetOrientationYPR(angle, 0.0f, 0.0f);
            complexUnit->FUN_005f043b(location, true);
        }
    }
}

void EEUIFSEBRemoveCargo::ButtonUp()
{
    ((EEUIFSELBCargoList *)mForm->GetControlById(kUnitCargoList))->FUN_00589e29();
    UIButton::ButtonUp();
}

EEUIFSEBRemoveCargo::EEUIFSEBRemoveCargo(U32 id, GEBitmap *normal, GEBitmap *focused, GEBitmap *pressed,
                                         const GE2DPoint &location, U32 width, U32 height, UIForm *form, U32 index,
                                         U32 borderThickness)
    : UIButton(id, normal, focused, pressed, GERectangle(location, width, height), form, index, borderThickness)
{
}
