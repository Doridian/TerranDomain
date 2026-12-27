#include "EEUIFSEMap.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FileSystem.h"
#include "../lle/FSFileSpec.h"
#include "../lle/FSPath.h"
#include "../lle/GEBitmap.h"
#include "../lle/GEColor.h"
#include "../lle/GEFont.h"
#include "../lle/GEText.h"
#include "../lle/TMTimer.h"
#include "../lle/UIComboBox.h"
#include "../lle/UIEditBox.h"
#include "../lle/UIForm.h"
#include "../lle/UIManager.h"
#include "../lle/UITextLabel.h"
#include "../lle/URandom.h"
#include "../lle/UResourceFile.h"
#include "../lle/UWideString.h"
#include "EESEACreateBlankMap.h"
#include "EESEACreateRandomMap.h"
#include "EETerrainTable.h"
#include "EEUIFileComboBox.h"
#include "EEUserInterface.h"
#include "EmpireEarth.h"
#include "RandomMapFiles.h"

#include <stdio.h>
#include <stdlib.h>

#define EE_FILE "C:\\sssi development\\Empire Earth\\Scenario Editor\\EEUIFSEMap.cpp"
#define TEXT_COLOR GEColor(254.0f / 255.0f, 247.0f / 255.0f, 32.0f / 255.0f)

// The compiler inlines so much in a function, and no more: the original has something that is gone
// but counts (docs/GAMECODE.md)
#define SPEND5(items) (items).size(), (items).size(), (items).size(), (items).size(), (items).size()

const U32 kMapSizeCount = 25;

static const S32 kMapSizes[kMapSizeCount] = {
    15, 25, 50, 60, 70, 75, 80, 90, 100, 125, 130, 135, 140, 145, 150, 155, 160, 165, 175, 200, 225, 250, 300, 350, 400
};

void UIBMap::ButtonUp()
{
    UIButton::ButtonUp();
    mPage->FUN_00593a23();
}

void UIRBMap::Check()
{
    UIRadioButton::Check();
    FUN_00591811();
    switch (mID) {
    case kMapEmpty:
        mForm->GetControlById(kMapTerrainLabel)->SetDisplayMode(kDisplayShown);
        mForm->GetControlById(kMapTerrain)->SetDisplayMode(kDisplayShown);
        mForm->GetControlById(kMapWidth)->SetDisplayMode(kDisplayShown);
        mForm->GetControlById(kMapHeight)->SetDisplayMode(kDisplayShown);
        mForm->GetControlById(kMapWidthLabel)->SetDisplayMode(kDisplayShown);
        mForm->GetControlById(kMapHeightLabel)->SetDisplayMode(kDisplayShown);
        mForm->GetControlById(kMapElevationMap)->SetDisplayMode(kDisplayShown);
        mForm->GetControlById(kMapElevationMapLabel)->SetDisplayMode(kDisplayShown);
        {
            UIForm *form = mForm;
            form->GetControlById(kMapElevationMap)->GetTriggerEvent(kTriggerSelectionChanged)
                ->ProcessEvent(NULL, form->GetControlById(kMapElevationMap));
        }
        break;
    case kMapSeeded:
        mForm->GetControlById(kMapStyleLabel)->SetDisplayMode(kDisplayShown);
        mForm->GetControlById(kMapStyle)->SetDisplayMode(kDisplayShown);
        mForm->GetControlById(kMapSeed)->SetDisplayMode(kDisplayShown);
        mForm->GetControlById(kMapRandomSize)->SetDisplayMode(kDisplayShown);
        mForm->GetControlById(kMapRandomSizeLabel)->SetDisplayMode(kDisplayShown);
        break;
    case kMapRandom:
        mForm->GetControlById(kMapStyleLabel)->SetDisplayMode(kDisplayShown);
        mForm->GetControlById(kMapStyle)->SetDisplayMode(kDisplayShown);
        mForm->GetControlById(kMapSeedLabel)->SetDisplayMode(kDisplayShown);
        mForm->GetControlById(kMapRandomSize)->SetDisplayMode(kDisplayShown);
        mForm->GetControlById(kMapRandomSizeLabel)->SetDisplayMode(kDisplayShown);
        break;
    }
}

void UIRBMap::FUN_00591811()
{
    mForm->GetControlById(kMapTerrainLabel)->SetDisplayMode(kDisplayHidden);
    mForm->GetControlById(kMapTerrain)->SetDisplayMode(kDisplayHidden);
    mForm->GetControlById(kMapStyleLabel)->SetDisplayMode(kDisplayHidden);
    mForm->GetControlById(kMapStyle)->SetDisplayMode(kDisplayHidden);
    mForm->GetControlById(kMapSeedLabel)->SetDisplayMode(kDisplayHidden);
    mForm->GetControlById(kMapSeed)->SetDisplayMode(kDisplayHidden);
    mForm->GetControlById(kMapWidth)->SetDisplayMode(kDisplayHidden);
    mForm->GetControlById(kMapHeight)->SetDisplayMode(kDisplayHidden);
    mForm->GetControlById(kMapWidthLabel)->SetDisplayMode(kDisplayHidden);
    mForm->GetControlById(kMapHeightLabel)->SetDisplayMode(kDisplayHidden);
    mForm->GetControlById(kMapRandomSize)->SetDisplayMode(kDisplayHidden);
    mForm->GetControlById(kMapRandomSizeLabel)->SetDisplayMode(kDisplayHidden);
    mForm->GetControlById(kMapElevationMap)->SetDisplayMode(kDisplayHidden);
    mForm->GetControlById(kMapElevationMapLabel)->SetDisplayMode(kDisplayHidden);
    mForm->GetControlById(kMapWaterCutoffLabel)->SetDisplayMode(kDisplayHidden);
    mForm->GetControlById(kMapWaterDepthLabel)->SetDisplayMode(kDisplayHidden);
    mForm->GetControlById(kMapLandCutoffLabel)->SetDisplayMode(kDisplayHidden);
    mForm->GetControlById(kMapLandHeightLabel)->SetDisplayMode(kDisplayHidden);
    mForm->GetControlById(kMapLandCutoff)->SetDisplayMode(kDisplayHidden);
    mForm->GetControlById(kMapLandHeight)->SetDisplayMode(kDisplayHidden);
    mForm->GetControlById(kMapWaterDepth)->SetDisplayMode(kDisplayHidden);
    mForm->GetControlById(kMapWaterCutoff)->SetDisplayMode(kDisplayHidden);
}

S32 EEUIFSEEMapType::ProcessEvent(UIForm *, UIEntity *entity)
{
    if (((UIComboBox *)entity)->GetSelection() > 0)
        mPage->FUN_00593b92(true);
    else
        mPage->FUN_00593b92(false);
    return 0;
}

EEUIFSEMap::EEUIFSEMap(U32 &index, UIForm *form, GEFont *font)
{
    UWideString text;
    GE2DPoint location;
    GEText measuredText(font);
    FSFileSpec directory;
    std::vector<UWideString> lines;
    GEText *label;
    U32 i;
    char size[256];
    U32 width;
    U32 height;
    U32 count;
    float right;
    float left;

    for (i = 0; i < EETerrainTable::GetCount(); i++) {
        EETerrainTable *terrain = EETerrainTable::FUN_004d5d21(i);
        if (terrain != NULL && terrain->mField_86)
            mTerrains.push_back(EETerrainTable::FUN_004d5d21(i));
    }

    gResource->GetString(0x4e2d, text);
    location = GE2DPoint(130.0f, 448.0f);
    mUnknown20 = new UITextLabel(text, font, kMapWidthLabel, GERectangle(location, 75.0f, font->GetHeight()), form,
                                 kLabelSingleLine, index, 0);
    label = mUnknown20->GetGEText();
    label->SetIsTransparent(true);
    label->SetFgColor(TEXT_COLOR);
    form->AddControl(mUnknown20, 1);
    mUnknown20->SetBgOpacity(0.4f);
    mUnknown20->SetAlignment(1);
    index++;

    gResource->GetString(0x4e21, text);
    location = GE2DPoint(mUnknown20->GetWidth() + 135.0f, 448.0f);
    mUnknown24 = new UITextLabel(text, font, kMapHeightLabel, GERectangle(location, 75.0f, font->GetHeight()), form,
                                 kLabelSingleLine, index, 0);
    mUnknown24->SetBgOpacity(0.4f);
    mUnknown24->SetAlignment(1);
    label = mUnknown24->GetGEText();
    label->SetIsTransparent(true);
    label->SetFgColor(TEXT_COLOR);
    form->AddControl(mUnknown24, 1);
    index++;

    lines.resize(kMapSizeCount);
    for (i = 0; i < kMapSizeCount; i++) {
        sprintf(size, "%d", kMapSizes[i]);
        lines[i] = size;
    }
    location.SetX(mUnknown20->GetRectangle().GetLeft());
    location.SetY(mUnknown20->GetRectangle().GetBottom() + 5.0f);
    mUnknown34 = new UIComboBox(kMapWidth, 1, lines, font, GERectangle(location, 75.0f, 20.0f), 300, form, index,
                                255, 0);
    mUnknown34->SetTextBoxBgOpacity(0.4f);
    index++;
    location.SetX(mUnknown24->GetRectangle().GetLeft());
    location.SetY(mUnknown24->GetRectangle().GetBottom() + 5.0f);
    mUnknown38 = new UIComboBox(kMapHeight, 1, lines, font, GERectangle(location, 75.0f, 20.0f), 300, form, index,
                                255, 0);
    mUnknown38->SetListBoxAlwaysDirty(true);
    mUnknown38->SetTextBoxBgOpacity(0.4f);
    label = mUnknown34->GetGEText();
    label->SetIsTransparent(true);
    label->SetFgColor(TEXT_COLOR);
    mUnknown34->SetListBoxSelectedBgColor(GEColor(0.0f, 0.0f, 1.0f));
    mUnknown34->SetListBoxAlwaysDirty(true);
    label = mUnknown38->GetGEText();
    label->SetIsTransparent(true);
    label->SetFgColor(TEXT_COLOR);
    mUnknown38->SetListBoxSelectedBgColor(GEColor(0.0f, 0.0f, 1.0f));
    form->AddControl(mUnknown34, 1);
    form->AddControl(mUnknown38, 1);
    index++;

    gResource->GetString(0x4e28, text);
    location.SetX(mUnknown34->GetRectangle().GetLeft());
    location.SetY(mUnknown34->GetTextLabel()->GetRectangle().GetBottom() + 5.0f);
    width = (U32)(mUnknown38->GetRectangle().GetRight() - mUnknown34->GetRectangle().GetLeft());
    mUnknown18 = new UITextLabel(text, font, kMapTerrainLabel, GERectangle(location, width, font->GetHeight()), form,
                                 kLabelSingleLine, index, 0);
    label = mUnknown18->GetGEText();
    label->SetIsTransparent(true);
    label->SetFgColor(TEXT_COLOR);
    mUnknown18->SetAlignment(1);
    mUnknown18->SetBgOpacity(0.4f);
    form->AddControl(mUnknown18, 1);
    index++;

    gResource->GetString(0x4e22, text);
    measuredText.SetText(text);
    location.SetX(mUnknown20->GetRectangle().GetLeft());
    location.SetY(mUnknown34->GetTextLabel()->GetRectangle().GetBottom() + 5.0f);
    mUnknown28 = new UITextLabel(text, font, kMapStyleLabel, GERectangle(location, width, font->GetHeight()), form,
                                 kLabelSingleLine, index, 0);
    mUnknown28->SetBgOpacity(0.4f);
    mUnknown28->SetAlignment(1);
    label = mUnknown28->GetGEText();
    label->SetIsTransparent(true);
    label->SetFgColor(TEXT_COLOR);
    form->AddControl(mUnknown28, 1);
    index++;

    count = FUN_0066d5bc();
    lines.resize(count);
    for (i = 0; i < count; i++)
        lines[i] = FUN_0066d5d7(i);
    location.SetX(mUnknown20->GetRectangle().GetLeft());
    location.SetY(mUnknown28->GetRectangle().GetBottom() + 5.0f);
    mMapStyle = new UIComboBox(kMapStyle, 1, lines, font, GERectangle(location, mUnknown24->GetRectangle().GetRight()
        - mUnknown20->GetRectangle().GetLeft(), 20.0f), 300, form, index, 255, 0);
    if (mMapStyle == NULL)
        ESVerify(EE_FILE, 503, "this->mMapStyle");
    mMapStyle->SetListBoxAlwaysDirty(true);
    mMapStyle->SetTextBoxBgOpacity(0.4f);
    label = mMapStyle->GetGEText();
    label->SetIsTransparent(true);
    label->SetFgColor(TEXT_COLOR);
    mMapStyle->SetListBoxSelectedBgColor(GEColor(0.0f, 0.0f, 1.0f));
    form->AddControl(mMapStyle, 1);
    index++;

    count = mTerrains.size();
    lines.resize(count);
    for (i = 0; i < count; i++) {
        gResource->GetString(mTerrains[i]->GetNameString(), text);
        lines[i] = text;
    }
    location.SetY(mUnknown18->GetRectangle().GetBottom() + 5.0f);
    location.SetX(mUnknown18->GetRectangle().GetLeft());
    mDefaultTerrain = new UIComboBox(kMapTerrain, 1, lines, font, GERectangle(location,
        mUnknown24->GetRectangle().GetRight() - mUnknown20->GetRectangle().GetLeft(), 20.0f), 300, form, index, 255, 0);
    if (mDefaultTerrain == NULL)
        ESVerify(EE_FILE, 553, "this->mDefaultTerrain");
    mDefaultTerrain->SetListBoxAlwaysDirty(true);
    mDefaultTerrain->SetTextBoxBgOpacity(0.4f);
    label = mDefaultTerrain->GetGEText();
    label->SetIsTransparent(true);
    label->SetFgColor(TEXT_COLOR);
    mDefaultTerrain->SetListBoxSelectedBgColor(GEColor(0.0f, 0.0f, 1.0f));
    form->AddControl(mDefaultTerrain, 1);
    index++;

    location = GE2DPoint(0.0f, 0.0f);
    mUnknown40 = new UIEditBox(kMapSeed, font, 6, true, GERectangle(location, 50.0f, font->GetHeight() + 4.0f), form,
                               index, 2, false, false);
    label = mUnknown40->GetGEText();
    label->SetIsTransparent(true);
    label->SetFgColor(GEColor(1.0f, 1.0f, 1.0f));
    mUnknown40->SetBgOpacity(1.0f);
    mUnknown40->SetText(UWideString("HE0"));
    form->AddControl(mUnknown40, 1);
    index++;

    location = GE2DPoint(0.0f, 0.0f);
    text = UWideString("0");
    mUnknown44 = new UITextLabel(text, font, kMapSeedLabel, GERectangle(location, 50.0f, font->GetHeight() + 4.0f),
                                 form, kLabelSingleLine, index, 2);
    mUnknown44->SetBgOpacity(0.4f);
    label = mUnknown44->GetGEText();
    label->SetIsTransparent(true);
    label->SetFgColor(GEColor(1.0f, 1.0f, 1.0f));
    form->AddControl(mUnknown44, 1);
    index++;

    height = (U32)form->GetManager()->GetRadioOn()->GetHeight();
    if (height < font->GetHeight())
        height = font->GetHeight();
    gResource->GetString(0x4e25, text);
    location = GE2DPoint(25.0f, 448.0f);
    mMap[0] = new UIRBMap(kMapEmpty, text, font, location, height, form, index, true);
    if (mMap[0] == NULL)
        ESVerify(EE_FILE, 640, "this->mMap[0]");
    mMap[0]->GetTextLabel()->SetBgOpacity(0.4f);
    label = mMap[0]->GetTextLabel()->GetGEText();
    label->SetIsTransparent(true);
    label->SetFgColor(TEXT_COLOR);
    form->AddControl(mMap[0], 1);
    index++;

    gResource->GetString(0x4e26, text);
    location.SetY(mMap[0]->GetRectangle().GetBottom() + 1.0f);
    mMap[1] = new UIRBMap(kMapRandom, text, font, location, height, form, index, false);
    if (mMap[1] == NULL)
        ESVerify(EE_FILE, 663, "this->mMap[1]");
    mMap[1]->GetTextLabel()->SetBgOpacity(0.4f);
    label = mMap[1]->GetTextLabel()->GetGEText();
    label->SetIsTransparent(true);
    label->SetFgColor(TEXT_COLOR);
    form->AddControl(mMap[1], 1);
    index++;

    gResource->GetString(0x4e27, text);
    location.SetY(mMap[1]->GetRectangle().GetBottom() + 1.0f);
    mMap[2] = new UIRBMap(kMapSeeded, text, font, location, height, form, index, false);
    if (mMap[2] == NULL)
        ESVerify(EE_FILE, 686, "this->mMap[2]");
    mMap[2]->GetTextLabel()->SetBgOpacity(0.4f);
    label = mMap[2]->GetTextLabel()->GetGEText();
    label->SetIsTransparent(true);
    label->SetFgColor(TEXT_COLOR);
    form->AddControl(mMap[2], 1);
    index++;

    S32 fontHeight = font->GetHeight();
    mCreateMap = new UIBMap(kMapCreate, location, (U32)(fontHeight + 10.0f), form, index, this);
    if (mCreateMap == NULL)
        ESVerify(EE_FILE, 708, "this->mCreateMap");
    mCreateMap->SetBgOpacity(1.0f);
    form->AddControl(mCreateMap, 1);
    index++;

    location.SetX(mMap[2]->GetTextLabel()->GetRectangle().GetLeft());
    location.SetY(mMap[2]->GetRectangle().GetBottom() + 5.0f);
    mUnknown40->SetLocation(location);
    mUnknown44->SetLocation(location);
    location.SetX(mMap[0]->GetRectangle().GetLeft());
    location.SetY(mUnknown40->GetRectangle().GetBottom() + 5.0f);
    mCreateMap->SetLocation(location);
    gResource->GetString(0x4e2c, text);
    measuredText.SetText(text);
    mCreateMap->SetText(text, font);
    label = mCreateMap->GetGEText();
    label->SetIsTransparent(true);
    label->SetFgColor(GEColor(1.0f, 1.0f, 1.0f));

    gResource->GetString(0x7795, text);
    location.SetX(mUnknown20->GetRectangle().GetLeft());
    location.SetY(mUnknown20->GetRectangle().GetTop());
    right = mUnknown24->GetRectangle().GetRight();
    left = mUnknown20->GetRectangle().GetLeft();
    mRandomMapSizeLabel = new UITextLabel(text, font, kMapRandomSizeLabel, GERectangle(location, (U32)(right - left),
        font->GetHeight()), form, kLabelSingleLine, index, 0);
    if (mRandomMapSizeLabel == NULL)
        ESVerify(EE_FILE, 761, "this->mRandomMapSizeLabel");
    label = mRandomMapSizeLabel->GetGEText();
    label->SetIsTransparent(true);
    label->SetFgColor(TEXT_COLOR);
    mRandomMapSizeLabel->SetAlignment(1);
    mRandomMapSizeLabel->SetBgOpacity(0.4f);
    form->AddControl(mRandomMapSizeLabel, 1);
    index++;

    lines.resize(6);
    for (i = 0; i < 6; i++)
        gResource->GetString(0x7404 + i, lines[i]);
    location.SetX(mUnknown34->GetRectangle().GetLeft());
    location.SetY(mUnknown34->GetRectangle().GetTop());
    right = mUnknown24->GetRectangle().GetRight();
    left = mUnknown20->GetRectangle().GetLeft();
    mRandomMapSize = new UIComboBox(kMapRandomSize, 1, lines, font, GERectangle(location, (U32)(right - left), 20.0f),
                                    300, form, index, 255, 0);
    if (mRandomMapSize == NULL)
        ESVerify(EE_FILE, 782, "this->mRandomMapSize");
    mRandomMapSize->SetListBoxAlwaysDirty(true);
    mRandomMapSize->SetTextBoxBgOpacity(0.4f);
    label = mRandomMapSize->GetGEText();
    label->SetIsTransparent(true);
    label->SetFgColor(TEXT_COLOR);
    mRandomMapSize->SetListBoxSelectedBgColor(GEColor(0.0f, 0.0f, 1.0f));
    form->AddControl(mRandomMapSize, 1);
    index++;

    directory.SetVolume(gStartupVolume);
    directory.SetDirectory(gStartupDirectory + "data\\" + "Scenarios\\" + "Elevation Maps\\");
    FSPath *path = new FSPath;
    path->AddDirectory(directory, true);
    gResource->GetString(0x7712, text);
    location.SetX(mUnknown24->GetRectangle().GetRight() + 15.0f);
    location.SetY(mUnknown24->GetRectangle().GetTop());
    mElevationFileLabel = new UITextLabel(text, font, kMapElevationMapLabel, GERectangle(location, 200.0f,
        font->GetHeight()), form, kLabelSingleLine, index, 0);
    if (mElevationFileLabel == NULL)
        ESVerify(EE_FILE, 808, "this->mElevationFileLabel");
    label = mElevationFileLabel->GetGEText();
    label->SetIsTransparent(true);
    label->SetFgColor(TEXT_COLOR);
    mElevationFileLabel->SetAlignment(1);
    mElevationFileLabel->SetBgOpacity(0.4f);
    form->AddControl(mElevationFileLabel, 1);
    index++;
    location.SetY(mElevationFileLabel->GetRectangle().GetBottom() + 5.0f);
    mUnknown48 = new EEUIFileComboBox(path, UString("*") + ".dat", kMapElevationMap, 1, std::vector<UWideString>(),
                                      font, location, 200, 400, form, index, 0, 2, 0);
    label = mUnknown48->GetGEText();
    label->SetFgColor(TEXT_COLOR);
    label->SetIsTransparent(true);
    mUnknown48->SetListBoxSelectedBgColor(GEColor(0.0f, 0.0f, 1.0f));
    mUnknown48->SetTextBoxBgOpacity(0.4f);
    EEUIFSEEMapType *event = new EEUIFSEEMapType(this);
    mUnknown48->SetTriggerEvent(kTriggerSelectionChanged, event);
    event->Dereference();
    mUnknown48->SetStringTableID(0x2afe);
    form->AddControl(mUnknown48, 1);
    index++;
    path->Dereference();

    gResource->GetString(0x7714, text);
    location.SetX(mElevationFileLabel->GetRectangle().GetLeft());
    location.SetY(mElevationFileLabel->GetRectangle().GetBottom() + 30.0f);
    mWaterDepthLabel = new UITextLabel(text, font, kMapWaterDepthLabel, GERectangle(location, 150.0f, 15.0f), form,
                                       kLabelSingleLine, index, 0);
    if (mWaterDepthLabel == NULL)
        ESVerify(EE_FILE, 863, "this->mWaterDepthLabel");
    label = mWaterDepthLabel->GetGEText();
    label->SetIsTransparent(true);
    label->SetFgColor(TEXT_COLOR);
    mWaterDepthLabel->SetAlignment(1);
    mWaterDepthLabel->SetBgOpacity(0.4f);
    form->AddControl(mWaterDepthLabel, 1);
    index++;
    location.SetX(mWaterDepthLabel->GetRectangle().GetRight() + 1.0f);
    mUnknown60 = new UIEditBox(kMapWaterDepth, font, 6, true, GERectangle(location, 49.0f, 15.0f), form, index, 2,
                               false, false);
    label = mUnknown60->GetGEText();
    label->SetIsTransparent(true);
    label->SetFgColor(GEColor(1.0f, 1.0f, 1.0f));
    mUnknown60->SetBgOpacity(1.0f);
    mUnknown60->SetText(UWideString("0"));
    mUnknown60->SetStringTableID(0x2b02);
    form->AddControl(mUnknown60, 1);
    index++;

    gResource->GetString(0x7713, text);
    location.SetX(mElevationFileLabel->GetRectangle().GetLeft());
    location.SetY(mElevationFileLabel->GetRectangle().GetBottom() + 45.0f);
    mWaterCutoffLabel = new UITextLabel(text, font, kMapWaterCutoffLabel, GERectangle(location, 150.0f, 15.0f), form,
                                        kLabelSingleLine, index, 0);
    if (mWaterCutoffLabel == NULL)
        ESVerify(EE_FILE, 907, "this->mWaterCutoffLabel");
    label = mWaterCutoffLabel->GetGEText();
    label->SetIsTransparent(true);
    label->SetFgColor(TEXT_COLOR);
    mWaterCutoffLabel->SetAlignment(1);
    mWaterCutoffLabel->SetBgOpacity(0.4f);
    form->AddControl(mWaterCutoffLabel, 1);
    index++;
    location.SetX(mWaterCutoffLabel->GetRectangle().GetRight() + 1.0f);
    mUnknown64 = new UIEditBox(kMapWaterCutoff, font, 6, true, GERectangle(location, 49.0f, 15.0f), form, index, 2,
                               false, false);
    label = mUnknown64->GetGEText();
    label->SetIsTransparent(true);
    label->SetFgColor(GEColor(1.0f, 1.0f, 1.0f));
    mUnknown64->SetBgOpacity(1.0f);
    mUnknown64->SetText(UWideString("0"));
    mUnknown64->SetStringTableID(0x2aff);
    form->AddControl(mUnknown64, 1);
    index++;

    gResource->GetString(0x7715, text);
    location.SetX(mElevationFileLabel->GetRectangle().GetLeft());
    location.SetY(mElevationFileLabel->GetRectangle().GetBottom() + 60.0f);
    mLandHeightLabel = new UITextLabel(text, font, kMapLandHeightLabel, GERectangle(location, 150.0f, 15.0f), form,
                                       kLabelSingleLine, index, 0);
    if (mLandHeightLabel == NULL)
        ESVerify(EE_FILE, 951, "this->mLandHeightLabel");
    label = mLandHeightLabel->GetGEText();
    label->SetIsTransparent(true);
    label->SetFgColor(TEXT_COLOR);
    mLandHeightLabel->SetAlignment(1);
    mLandHeightLabel->SetBgOpacity(0.4f);
    form->AddControl(mLandHeightLabel, 1);
    index++;
    location.SetX(mLandHeightLabel->GetRectangle().GetRight() + 1.0f);
    mUnknown68 = new UIEditBox(kMapLandHeight, font, 6, true, GERectangle(location, 49.0f, 15.0f), form, index, 2,
                               false, false);
    label = mUnknown68->GetGEText();
    label->SetIsTransparent(true);
    label->SetFgColor(GEColor(1.0f, 1.0f, 1.0f));
    mUnknown68->SetBgOpacity(1.0f);
    mUnknown68->SetText(UWideString("0"));
    mUnknown68->SetStringTableID(0x2b00);
    form->AddControl(mUnknown68, 1);
    index++;

    gResource->GetString(0x7716, text);
    location.SetX(mElevationFileLabel->GetRectangle().GetLeft());
    location.SetY(mElevationFileLabel->GetRectangle().GetBottom() + 75.0f);
    mLandCutoffLabel = new UITextLabel(text, font, kMapLandCutoffLabel, GERectangle(location, 150.0f, 15.0f), form,
                                       kLabelSingleLine, index, 0);
    if (mLandCutoffLabel == NULL)
        ESVerify(EE_FILE, 995, "this->mLandCutoffLabel");
    label = mLandCutoffLabel->GetGEText();
    label->SetIsTransparent(true);
    label->SetFgColor(TEXT_COLOR);
    mLandCutoffLabel->SetAlignment(1);
    mLandCutoffLabel->SetBgOpacity(0.4f);
    form->AddControl(mLandCutoffLabel, 1);
    index++;
    location.SetX(mLandCutoffLabel->GetRectangle().GetRight() + 1.0f);
    mUnknown6c = new UIEditBox(kMapLandCutoff, font, 6, true, GERectangle(location, 49.0f, 15.0f), form, index, 2,
                               false, false);
    label = mUnknown6c->GetGEText();
    label->SetIsTransparent(true);
    label->SetFgColor(GEColor(1.0f, 1.0f, 1.0f));
    mUnknown6c->SetBgOpacity(1.0f);
    mUnknown6c->SetText(UWideString("0"));
    mUnknown6c->SetStringTableID(0x2b01);
    form->AddControl(mUnknown6c, 1);
    index++;

    mMapStyle->SetDisplayMode(kDisplayHidden);
    mUnknown28->SetDisplayMode(kDisplayHidden);
    mUnknown44->SetDisplayMode(kDisplayHidden);
    mUnknown40->SetDisplayMode(kDisplayHidden);
    mRandomMapSize->SetDisplayMode(kDisplayHidden);
    mRandomMapSizeLabel->SetDisplayMode(kDisplayHidden);
    FUN_00593b92(false);
}

EEUIFSEMap::~EEUIFSEMap()
{
    delete mUnknown20;
    delete mUnknown24;
    delete mUnknown34;
    delete mUnknown38;
    delete mUnknown18;
    delete mUnknown28;
    delete mMap[0];
    delete mMap[1];
    delete mMap[2];
    delete mUnknown44;
    delete mUnknown40;
    delete mCreateMap;
    delete mDefaultTerrain;
    delete mMapStyle;
    delete mRandomMapSize;
    delete mRandomMapSizeLabel;
    delete mElevationFileLabel;
    delete mUnknown68;
    delete mLandHeightLabel;
    delete mUnknown64;
    delete mWaterCutoffLabel;
    delete mUnknown6c;
    delete mLandCutoffLabel;
    delete mUnknown60;
    delete mWaterDepthLabel;
    delete mUnknown48;
}

void EEUIFSEMap::FUN_00593a23()
{
    URandomIntegers random;

    SPEND5(mTerrains), SPEND5(mTerrains);
    if (mMap[0]->GetIsChecked()) {
        U32 width = atoi(mUnknown34->GetTextLabel()->GetText(0));
        U32 height = atoi(mUnknown38->GetTextLabel()->GetText(0));
        U32 selection;
        mDefaultTerrain->GetListBox()->GetCurrentSelection(selection);
        U32 terrain = mTerrains[selection]->mIndex;
        EESEACreateBlankMap *action = new EESEACreateBlankMap(width, height, terrain);
        action->Dereference();
        random.SetSeed(TMGetTime());
        gUserInterfaceThread->mSeed = random.Generate(0, 1000000);
    } else {
        U32 mapSize = mRandomMapSize->GetSelection();
        if (mMap[1]->GetIsChecked()) {
            random.SetSeed(TMGetTime());
            S32 seed = random.Generate(0, 1000000);
            gUserInterfaceThread->mSeed = seed;
            mUnknown44->SetText(seed);
        } else
            gUserInterfaceThread->mSeed = atoi(mUnknown40->GetText(0));
        U32 style = mMapStyle->GetSelection();
        EESEACreateRandomMap *action = new EESEACreateRandomMap(mapSize, style);
        action->Dereference();
    }
}

void EEUIFSEMap::FUN_00593b92(bool hasElevationMap)
{
    if (mMap[0]->GetIsChecked() == true) {
        mUnknown64->SetDisplayMode(hasElevationMap == true ? kDisplayShown : kDisplayHidden);
        mWaterCutoffLabel->SetDisplayMode(hasElevationMap == true ? kDisplayShown : kDisplayHidden);
        mUnknown60->SetDisplayMode(hasElevationMap == true ? kDisplayShown : kDisplayHidden);
        mWaterDepthLabel->SetDisplayMode(hasElevationMap == true ? kDisplayShown : kDisplayHidden);
        mUnknown6c->SetDisplayMode(hasElevationMap == true ? kDisplayShown : kDisplayHidden);
        mLandCutoffLabel->SetDisplayMode(hasElevationMap == true ? kDisplayShown : kDisplayHidden);
        mUnknown68->SetDisplayMode(hasElevationMap == true ? kDisplayShown : kDisplayHidden);
        mLandHeightLabel->SetDisplayMode(hasElevationMap == true ? kDisplayShown : kDisplayHidden);
        mUnknown38->SetDisplayMode(hasElevationMap == true ? kDisplayHidden : kDisplayShown);
        mUnknown24->SetDisplayMode(hasElevationMap == true ? kDisplayHidden : kDisplayShown);
    } else {
        mUnknown64->SetDisplayMode(kDisplayHidden);
        mWaterCutoffLabel->SetDisplayMode(kDisplayHidden);
        mUnknown60->SetDisplayMode(kDisplayHidden);
        mWaterDepthLabel->SetDisplayMode(kDisplayHidden);
        mUnknown6c->SetDisplayMode(kDisplayHidden);
        mLandCutoffLabel->SetDisplayMode(kDisplayHidden);
        mUnknown68->SetDisplayMode(kDisplayHidden);
        mLandHeightLabel->SetDisplayMode(kDisplayHidden);
        mUnknown38->SetDisplayMode(kDisplayHidden);
        mUnknown24->SetDisplayMode(kDisplayHidden);
    }
}

void EEUIFSEMap::FUN_0058bf37()
{
    if (mUnknown48 != NULL)
        mUnknown48->FUN_0064c023();
}
