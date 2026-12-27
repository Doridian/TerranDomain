#include "EEUIFSETerrain.h"

#include "../lle/ErrorSystem.h"
#include "../lle/GEBitmap.h"
#include "../lle/GEFont.h"
#include "../lle/GELine.h"
#include "../lle/GERasterizer.h"
#include "../lle/GERhombus.h"
#include "../lle/GESurface.h"
#include "../lle/GETexture.h"
#include "../lle/UIBitmap.h"
#include "../lle/UIForm.h"
#include "../lle/UIListBox.inl"
#include "../lle/UIManager.h"
#include "../lle/UITextLabel.h"
#include "../lle/UResourceFile.h"
#include "Class_005900bb.h"
#include "EEButtonObject.h"
#include "EEMouse.h"
#include "EESEAPaintMoutains.h"
#include "EESEAPaintTerrain.h"
#include "EESELoadThread.h"
#include "EETerrainColorTable.h"
#include "EETerrainTable.h"
#include "EETerrainTypeTable.h"
#include "EEUIFScenarioEditor.h"
#include "EEUnitClass.h"
#include "EEUserInterface.h"
#include "EmpireEarth.h"
#include "UnitFunctions.h"

#include <algorithm>
#include <mbstring.h>

#define EE_FILE "C:\\sssi development\\Empire Earth\\Scenario Editor\\EEUIFSETerrain.cpp"
// The compiler inlines so much in a function, and no more: the original has something that is gone
// but counts (docs/GAMECODE.md)
#define SPEND4(items) (items).size(), (items).size(), (items).size(), (items).size()

#define TEXT_COLOR GEColor(254.0f / 255.0f, 247.0f / 255.0f, 32.0f / 255.0f)

const float kPictureSize = 16.0f;               // of a line's ground (our name)

// by the ground's name in the player's language (our name)
class EETerrainNameLess {
public:
    bool operator()(EETerrainTable *left, EETerrainTable *right) const
    {
        UWideString leftName;
        UWideString rightName;

        gResource->GetString(left->GetNameString(), leftName);
        gResource->GetString(right->GetNameString(), rightName);
        return _mbsicmp((const unsigned char *)(const char *)leftName,
                        (const unsigned char *)(const char *)rightName) < 0;
    }
};

S32 EESEUITerrainColorLB::DrawPolygons()
{
    GERectangle visible;
    GERectangle rectangle;
    GERhombus rhombus;

    for (U32 i = 0; i < mCopiedLines.size(); i++) {
        rectangle.SetTop(mCopiedTextRectangle.GetTop() + mLineHeight * i);
        rectangle.SetBottom(rectangle.GetTop() + mLineHeight - 1.0f);
        U32 width = (U32)(mCopiedTextRectangle.GetWidth() / mCopiedLines[i].size());
        for (U32 j = 0; j < mCopiedLines[i].size(); j++) {
            rectangle.SetLeft(mCopiedTextRectangle.GetLeft() + width * j);
            rectangle.SetRight(rectangle.GetLeft() + width - 1.0f);
            if (rectangle.And(mCopiedTextRectangle, visible) != true)
                break;
            visible.SetRight(visible.GetRight() + 1.0f);
            visible.SetBottom(visible.GetBottom() + 1.0f);
            rhombus.SetRectangle(visible);
            rhombus.SetColor(mCopiedLines[i][j]);
            GetRasterizer()->Draw(&rhombus, GetScreenIndex());
        }
    }
    return UIListBox<std::vector<GEColor> >::DrawPolygons();
}

S32 EESEUITerrainTypeLB::CopyData()
{
    S32 result;
    U32 i;

    for (i = 0; i < mCopiedLines.size(); i++) {
        if (mCopiedLines[i].mTexture != NULL) {
            mCopiedLines[i].mTexture->Dereference();
            mCopiedLines[i].mTexture = NULL;
        }
    }
    result = UIListBox<EESEUITTData>::CopyData();
    *mCopiedText = *mText;
    if (mCopiedHasSelection == true) {
        mCopiedHasFocus = false;
        mHasSelectionFrame = true;
        mCopiedFocusedRectColor = mFocusedRectColor;
    } else
        mHasSelectionFrame = false;
    for (i = 0; i < mCopiedLines.size(); i++) {
        if (mCopiedLines[i].mTexture != NULL)
            mCopiedLines[i].mTexture->Reference();
    }
    return result;
}

S32 EESEUITerrainTypeLB::DrawPolygons()
{
    GELine line(GE2DPoint(), GE2DPoint(), mCopiedFocusedRectColor, mCopiedFocusedRectColor, 1.0f);
    GERectangle whole;
    GERectangle rectangle;
    S32 result = UIListBox<EESEUITTData>::DrawPolygons();
    U32 i;
    U32 screen;

    SPEND4(mLines), mLines.size(), mLines.size();
    for (i = 0; i < mCopiedLines.size(); i++) {
        GETexture *texture = mCopiedLines[i].mTexture;
        if (texture != NULL) {
            mBitmap->SetTexture(texture, GetScreenIndex());
            U32 height = texture->GetSurface()->GetHeight();
            U32 width = texture->GetSurface()->GetWidth();
            whole = GERectangle(0.0f, 0.0f, width, height);
            rectangle.SetLeft(mCopiedTextRectangle.GetLeft());
            rectangle.SetTop(mCopiedTextRectangle.GetTop() + mLineHeight * i);
            rectangle.SetRight(rectangle.GetLeft() + kPictureSize - 1.0f);
            rectangle.SetBottom(rectangle.GetTop() + kPictureSize - 1.0f);
            if (rectangle.And(mCopiedTextRectangle)) {
                mBitmap->ComputeStretchedCoordsAndScale(rectangle, rectangle, whole, GetScreenIndex());
                mBitmap->SetLocation(rectangle.GetTopLeft());
                result = GetRasterizer()->Draw(mBitmap, GetScreenIndex());
            }
        }
    }
    if (mHasSelectionFrame == true) {
        rectangle = mCopiedSelectedBackground->GetRectangle();
        if (rectangle.And(mCopiedTextRectangle) == true) {
            line.SetStartPoint(rectangle.GetTopLeft());
            line.SetEndPoint(rectangle.GetTopRight());
            screen = GetScreenIndex();
            GetRasterizer()->Draw(&line, 1, screen);
            line.SetEndPoint(rectangle.GetBottomLeft());
            screen = GetScreenIndex();
            GetRasterizer()->Draw(&line, 1, screen);
            line.SetStartPoint(rectangle.GetBottomRight());
            screen = GetScreenIndex();
            GetRasterizer()->Draw(&line, 1, screen);
            line.SetEndPoint(rectangle.GetTopRight());
            screen = GetScreenIndex();
            result = GetRasterizer()->Draw(&line, 1, screen);
        }
    }
    return result;
}

void EESEUITerrainTypeLB::FUN_0059b04f(GETexture *texture, U32 index)
{
    if (mLines[index].mTexture != NULL)
        mLines[index].mTexture->Dereference();
    mLines[index].mTexture = texture;
    if (texture != NULL)
        mLines[index].mTexture->Reference();
}

S32 EESEUITerrainTypeLB::DrawText()
{
    GERectangle rectangle;
    U32 i = 0;
    U32 lineHeight = mLineHeight;
    S32 result;

    DrawScrollBarText();
    mDrawCount--;
    result = keseOK;
    rectangle = mCopiedTextRectangle;
    rectangle.SetRight(rectangle.GetRight() + 1.0f);
    rectangle.SetLeft(rectangle.GetLeft() + kPictureSize);
    for (; i < mListDrawCount; i++) {
        float top = mCopiedTextRectangle.GetTop() + (S32)(lineHeight * i);
        rectangle.SetTop(top);
        rectangle.SetBottom(top + lineHeight);
        mCopiedText->SetLocation(rectangle.GetTopLeft());
        mCopiedText->SetText(mCopiedLines[i].mText);
        result = mForm->DrawClippedText(rectangle, mCopiedText, this);
    }
    return result;
}

void EEUIFSETRBPaintType::Check()
{
    UIRadioButton::Check();
    switch (mID) {
    case kTerrainPaint:
        mForm->GetControlById(kTerrainTypeLabel)->SetDisplayMode(kDisplayShown);
        mForm->GetControlById(kTerrainTypes)->SetDisplayMode(kDisplayShown);
        mForm->GetControlById(kTerrainColorLabel)->SetDisplayMode(kDisplayShown);
        mForm->GetControlById(kTerrainColorList)->SetDisplayMode(kDisplayShown);
        mForm->GetControlById(kTerrainPreview)->SetDisplayMode(kDisplayShown);
        break;
    case kTerrainBulldozer:
        mForm->GetControlById(kTerrainTypeLabel)->SetDisplayMode(kDisplayHidden);
        mForm->GetControlById(kTerrainTypes)->SetDisplayMode(kDisplayHidden);
        mForm->GetControlById(kTerrainColorLabel)->SetDisplayMode(kDisplayHidden);
        mForm->GetControlById(kTerrainColorList)->SetDisplayMode(kDisplayHidden);
        mForm->GetControlById(kTerrainPreview)->SetDisplayMode(kDisplayHidden);
        break;
    }
}

EESEAPaint *EEUIFSETerrainPaint::FUN_0059428d()
{
    U32 terrain;
    U32 colors;

    SPEND4(mPage->GetTerrains()), SPEND4(mPage->GetTerrains()), mPage->GetTerrains().size(),
        mPage->GetTerrains().size();
    if (((UIRadioButton *)mForm->GetControlById(kTerrainPaint))->GetIsChecked()) {
        EESEUITerrainTypeLB *types = (EESEUITerrainTypeLB *)mForm->GetControlById(kTerrainTypes);
        EESEUITerrainColorLB *colorTypes = (EESEUITerrainColorLB *)mForm->GetControlById(kTerrainColorList);
        if (types->GetCurrentSelection(terrain) == keseOK) {
            if (colorTypes->GetCurrentSelection(colors) != keseOK)
                colors = mPage->GetTerrains()[terrain]->mField_88;
            mIsBetween = true;
            return new EESEAPaintTerrain(mPage->GetTerrains()[terrain]->mIndex, mPage->GetColorSets()[colors]->mIndex);
        }
    } else {
        mIsBetween = false;
        return new EESEAPaintMoutains;
    }
    return NULL;
}

S32 EEUIETerrainColorChange::ProcessEvent(UIForm *form, UIEntity *entity)
{
    UIBitmap *preview = (UIBitmap *)form->GetControlById(kTerrainPreview);
    EESEUITerrainColorLB *colors = (EESEUITerrainColorLB *)entity;
    U32 index;

    if (colors->GetCurrentSelection(index) == keseOK && colors->GetData(index).size() > 0) {
        GEBitmap *bitmap = preview->GetBitmap();
        U32 step = colors->GetData(index).size() > 2 ? (colors->GetData(index).size() - 2) / 3 : 0;
        bitmap->SetColorPerVertex(colors->GetData(index)[0], colors->GetData(index)[step],
                                  colors->GetData(index)[colors->GetData(index).size() - step - 1],
                                  colors->GetData(index)[colors->GetData(index).size() - 1]);
        preview->SetDirty(true);
    }
    return keseOK;
}

S32 EEUIETerrainTypeChange::ProcessEvent(UIForm *form, UIEntity *entity)
{
    GERectangle whole;
    UIControl *colors = form->GetControlById(kTerrainColorList);
    UIBitmap *preview = (UIBitmap *)form->GetControlById(kTerrainPreview);
    EESEUITerrainTypeLB *types = (EESEUITerrainTypeLB *)entity;
    U32 index;

    if (types->GetCurrentSelection(index) == keseOK) {
        GEBitmap *bitmap = preview->GetBitmap();
        SPEND4(types->GetDataArray()), SPEND4(types->GetDataArray()), SPEND4(types->GetDataArray());
        if (types->GetDataArray()[index].mTexture != NULL) {
            bitmap->SetTexture(types->GetDataArray()[index].mTexture, types->GetScreenIndex());
            U32 height = types->GetDataArray()[index].mTexture->GetSurface()->GetHeight();
            U32 width = types->GetDataArray()[index].mTexture->GetSurface()->GetWidth();
            whole = GERectangle(0.0f, 0.0f, width, height);
            bitmap->ComputeStretchedCoordsAndScale(preview->GetRectangle(), preview->GetRectangle(), whole,
                                                   types->GetScreenIndex());
            ((EESEUITerrainColorLB *)colors)->ChangeSelectionIndex(types->GetDataArray()[index].mColors, false, true);
            colors->FireTriggerEvent(kTriggerSelectionChanged);
            preview->SetDirty(true);
        }
        mPage->FUN_0059c894(index);
    }
    return keseOK;
}

EEUIFSETerrain::EEUIFSETerrain(EEAScroll *scroll, Class_005900bb *brush, U32 &index, UIForm *form, GEFont *font)
{
    std::vector<EESEUITTData> types;
    std::vector<std::vector<GEColor> > colors;
    std::vector<UWideString> lines;
    UWideString text;
    GE2DPoint location;
    GEText *label;
    U32 i;

    for (i = 0; i < EETerrainTypeTable::FUN_00513c0a(); i++) {
        if (EETerrainTypeTable::FUN_00513be7(i) != NULL && EETerrainTypeTable::FUN_00513be7(i)->mField_7c)
            mColorSets.push_back(EETerrainTypeTable::FUN_00513be7(i));
    }
    for (i = 0; i < EETerrainTable::GetCount(); i++) {
        if (EETerrainTable::FUN_004d5d21(i) != NULL && EETerrainTable::FUN_004d5d21(i)->mField_86)
            mTerrains.push_back(EETerrainTable::FUN_004d5d21(i));
    }
    std::sort(mTerrains.begin(), mTerrains.end(), EETerrainNameLess());
    mLoadedTerrain = 0;

    location = GE2DPoint(115.0f, 453.0f);
    gResource->GetString(0x501c, text);
    mPaint = new EEUIFSETRBPaintType(kTerrainPaint, text, location, font, form, index, true);
    mPaint->GetTextLabel()->SetBgOpacity(0.4f);
    index++;
    label = mPaint->GetTextLabel()->GetGEText();
    label->SetIsTransparent(true);
    label->SetFgColor(TEXT_COLOR);

    location.SetX(115.0f);
    location.SetY(mPaint->GetRectangle().GetBottom() + 5.0f);
    gResource->GetString(0x501e, text);
    mBulldozer = new EEUIFSETRBPaintType(kTerrainBulldozer, text, location, font, form, index, false);
    mBulldozer->GetTextLabel()->SetBgOpacity(0.4f);
    index++;
    label = mBulldozer->GetTextLabel()->GetGEText();
    label->SetIsTransparent(true);
    label->SetFgColor(TEXT_COLOR);
    form->AddControl(mBulldozer, 3);

    location = GE2DPoint(250.0f, 453.0f);
    gResource->GetString(0x501f, text);
    mTypeLabel = new UITextLabel(text, font, kTerrainTypeLabel, GERectangle(location, 200.0f, font->GetHeight()), form,
                                 kLabelSingleLine, index, 0);
    mTypeLabel->SetBgOpacity(0.4f);
    index++;
    mTypeLabel->SetAlignment(1);
    label = mTypeLabel->GetGEText();
    label->SetIsTransparent(true);
    label->SetFgColor(TEXT_COLOR);
    form->AddControl(mTypeLabel, 3);

    location.SetX(455.0f);
    gResource->GetString(0x503e, text);
    mColorLabel = new UITextLabel(text, font, kTerrainColorLabel, GERectangle(location, 120.0f, font->GetHeight()),
                                  form, kLabelSingleLine, index, 0);
    mColorLabel->SetBgOpacity(0.4f);
    index++;
    mColorLabel->SetAlignment(1);
    label = mColorLabel->GetGEText();
    label->SetIsTransparent(true);
    label->SetFgColor(TEXT_COLOR);
    form->AddControl(mColorLabel, 3);

    types.resize(mTerrains.size());
    for (i = 0; i < mTerrains.size(); i++) {
        gResource->GetString(mTerrains[i]->GetNameString(), text);
        types[i].mText = text;
        types[i].mTexture = NULL;
        if (EETerrainTypeTable::FUN_00513be7(mTerrains[i]->mField_88) != NULL) {
            for (S32 j = 0; j < (S32)mColorSets.size(); j++) {
                if (mColorSets[j] == EETerrainTypeTable::FUN_00513be7(mTerrains[i]->mField_88)) {
                    types[i].mColors = j;
                    break;
                }
            }
        }
    }
    location.SetX(mTypeLabel->GetRectangle().GetLeft());
    location.SetY(mTypeLabel->GetRectangle().GetBottom() + 5.0f);
    mTerrainType = new EESEUITerrainTypeLB(kTerrainTypes, gFontArial12, types,
                                           GERectangle(location, mTypeLabel->GetWidth(), 85.0f), form, index, 2);
    if (mTerrainType == NULL)
        ESVerify(EE_FILE, 851, "this->mTerrainType");
    {
        EEUIETerrainTypeChange *event = new EEUIETerrainTypeChange(this);
        mTerrainType->SetTriggerEvent(kTriggerSelectionChanged, event);
        event->Dereference();
    }
    index++;
    label = mTerrainType->GetGEText();
    label->SetIsTransparent(true);
    label->SetFgColor(TEXT_COLOR);
    mTerrainType->GetSelectedBackground()->SetOpacity(0.0f);
    mTerrainType->SetBgOpacity(0.4f);
    form->AddControl(mTerrainType, 3);

    location.SetX(mColorLabel->GetRectangle().GetLeft());
    location.SetY(mColorLabel->GetRectangle().GetBottom() + 5.0f);
    colors.resize(mColorSets.size());
    for (i = 0; i < mColorSets.size(); i++) {
        for (S32 color = mColorSets[i]->mField_6c; color <= mColorSets[i]->mField_70; color++)
            colors[i].push_back(EETerrainColorTable::FUN_00513bc4(color)->GetColor());
    }
    mTerrainColorType = new EESEUITerrainColorLB(kTerrainColorList, colors,
                                                 GERectangle(location, mColorLabel->GetWidth(), 85.0f), form, index, 2);
    if (mTerrainColorType == NULL)
        ESVerify(EE_FILE, 897, "this->mTerrainColorType");
    {
        EEUIETerrainColorChange *event = new EEUIETerrainColorChange;
        mTerrainColorType->SetTriggerEvent(kTriggerSelectionChanged, event);
        event->Dereference();
    }
    mTerrainColorType->ChangeSelectionIndex(mTerrainType->GetData(0).mColors, false, true);
    index++;
    mTerrainColorType->GetSelectedBackground()->SetOpacity(0.0f);
    mTerrainColorType->SetBgOpacity(0.4f);
    form->AddControl(mTerrainColorType, 3);

    location = GE2DPoint(0.0f, 0.0f);
    mWorld = new EEUIFSETerrainPaint(scroll, brush, kTerrainWorld, location, 800, 438, form, index, this);
    index++;
    form->AddControl(mWorld, 3);
    form->AddControl(mPaint, 3);

    location.SetX(mTerrainColorType->GetRectangle().GetRight() + 10.0f);
    location.SetY(mTerrainColorType->GetRectangle().GetHeight() * 0.5f + mTerrainColorType->GetRectangle().GetTop()
                  - 32.0f);
    {
        GEBitmap *bitmap = new GEBitmap;
        mPreview = new UIBitmap(kTerrainPreview, bitmap, GERectangle(location, 64.0f, 64.0f), form, index);
        bitmap->Dereference();
    }
    index++;
    form->AddControl(mPreview, 3);
    EETerrainTable::FUN_004d59af();
}

EESEUITerrainTypeLB::EESEUITerrainTypeLB(U32 id, GEFont *font, std::vector<EESEUITTData> &lines,
                                         const GERectangle &rectangle, UIForm *form, U32 index, U32 borderThickness)
    : UIListBox<EESEUITTData>(id, lines, 16, false, rectangle, form, index, borderThickness)
{
    mBitmap = new GEBitmap;
    mText = new GEText(font);
    mCopiedText = new GEText(font);
    mHasSelectionFrame = false;
}

S32 EESEUITerrainColorLB::CopyData()
{
    S32 result = UIListBox<std::vector<GEColor> >::CopyData();
    mCopiedHasFocus = true;
    return result;
}

EESEUITerrainTypeLB::~EESEUITerrainTypeLB()
{
    for (U32 i = 0; i < mCopiedLines.size(); i++) {
        if (mCopiedLines[i].mTexture != NULL)
            mCopiedLines[i].mTexture->Dereference();
    }
    mBitmap->Dereference();
    delete mText;
    delete mCopiedText;
}

EEUIFSETRBPaintType::EEUIFSETRBPaintType(U32 id, const UWideString &text, const GE2DPoint &location, GEFont *font,
                                         UIForm *form, U32 index, bool isChecked)
    : UIRadioButton(id, text, font,
                    GERectangle(location, 125.0f, font->GetHeight() < form->GetManager()->GetRadioOn()->GetHeight()
                        ? form->GetManager()->GetRadioOn()->GetHeight() : font->GetHeight()),
                    form, index, 0, false, isChecked, false)
{
}

EEUIFSETerrain::~EEUIFSETerrain()
{
    delete mPaint;
    delete mBulldozer;
    delete mTerrainType;
    delete mTypeLabel;
    delete mWorld;
    delete mTerrainColorType;
    delete mColorLabel;
    delete mPreview;
    EETerrainTable::FUN_004d5b81();
}

void EEUIFSETerrain::FUN_0058bd25()
{
    U32 i;

    EESEUITerrainTypeLB *types = (EESEUITerrainTypeLB *)mTerrainType->GetForm()->GetControlById(kTerrainTypes);
    if (types->GetCurrentSelection(i) == keseOK && i < mTerrains.size())
        ((EEUIFScenarioEditor *)mTerrainType->GetForm())->GetUnknown200()->FUN_0056316a(mTerrains[i]->mIndex);
    for (i = 0; i < mTerrains.size(); i++)
        mTerrainType->FUN_0059b04f(NULL, i);
}

void EEUIFSETerrain::FUN_0058b9f4()
{
    UIForm *form = mTerrainType->GetForm();

    if (form == form->GetManager()->GetCurrentForm())
        FUN_0058c4f1(gMouse->mPosition);
}

void EEUIFSETerrain::FUN_0058bf37()
{
    GERectangle whole;
    U32 i;

    for (i = 0; i < mTerrains.size(); i++) {
        if (mTerrains[i]->GetObjectCount() != 0 && mTerrains[i]->mField_cb) {
            if (mTerrains[i]->GetObjectCount() > 0
                && EEUnitClass::DAT_009418a0[mTerrains[i]->GetObjectAt(0)] != NULL)
                mTerrainType->FUN_0059b04f(
                    EEUnitClass::DAT_009418a0[mTerrains[i]->GetObjectAt(0)]->mButton->GetTexture(), i);
        } else
            mTerrainType->FUN_0059b04f(mTerrains[i]->mListTexture, i);
    }
    if (mTerrainType->GetCurrentSelection(i) == keseOK) {
        GEBitmap *bitmap = mPreview->GetBitmap();
    SPEND4(mTerrainType->GetDataArray()), SPEND4(mTerrainType->GetDataArray()),
        mTerrainType->GetDataArray().size(), mTerrainType->GetDataArray().size();
        if (mTerrainType->GetData(i).mTexture != NULL) {
            bitmap->SetTexture(mTerrainType->GetData(i).mTexture, mTerrainType->GetScreenIndex());
            U32 height = mTerrainType->GetDataArray()[i].mTexture->GetSurface()->GetHeight();
            U32 width = mTerrainType->GetDataArray()[i].mTexture->GetSurface()->GetWidth();
            whole = GERectangle(0.0f, 0.0f, width, height);
            bitmap->ComputeStretchedCoordsAndScale(mPreview->GetRectangle(), mPreview->GetRectangle(), whole,
                                                   mTerrainType->GetScreenIndex());
            mTerrainColorType->FireTriggerEvent(kTriggerSelectionChanged);
        }
    }
    EESEUITerrainTypeLB *types = (EESEUITerrainTypeLB *)mTerrainType->GetForm()->GetControlById(kTerrainTypes);
    if (types->GetCurrentSelection(i) == keseOK && i < mTerrains.size()) {
        ((EEUIFScenarioEditor *)mTerrainType->GetForm())->GetUnknown200()->FUN_005630e9(mTerrains[i]->mIndex);
        mLoadedTerrain = i;
    } else
        mLoadedTerrain = -1;
}

void EEUIFSETerrain::FUN_0059c894(U32 terrain)
{
    EEUIFScenarioEditor *editor = (EEUIFScenarioEditor *)mColorLabel->GetForm();

    if (mLoadedTerrain < mTerrains.size())
        editor->GetUnknown200()->FUN_0056316a(mTerrains[mLoadedTerrain]->mIndex);
    if (terrain < mTerrains.size()) {
        mLoadedTerrain = terrain;
        editor->GetUnknown200()->FUN_005630e9(mTerrains[terrain]->mIndex);
    } else
        mLoadedTerrain = -1;
}

void EEUIFSETerrain::FUN_0058c4f1(const GE2DPoint &mouse)
{
    RTSTile *tile;
    GE3DPoint location;
    EEUIFScenarioEditor *editor = (EEUIFScenarioEditor *)mTypeLabel->GetForm();

    if (DAT_00919470.GetViewRectangle().Contains(mouse)) {
        FUN_0066326e(mouse, tile, location, false);
        editor->GetBrush()->mIsShown = true;
        editor->GetBrush()->FUN_0059051e(location.GetX(), location.GetY(), !mBulldozer->GetIsChecked());
    } else
        editor->GetBrush()->mIsShown = false;
}
