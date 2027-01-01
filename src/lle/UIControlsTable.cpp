#include "UIControlsTable.h"

#include <string.h>

#include "ErrorSystem.h"
#include "FileSystem.h"
#include "GEFontBitmap.h"
#include "GEMovie.h"
#include "GERasterizer.h"
#include "GETextureManager.h"
#include "GEWindow.h"
#include "UIBitmap.h"
#include "UIBlinkingButton.h"
#include "UICheckBox.h"
#include "UIDualButton.h"
#include "UIFileComboBox.h"
#include "UIFontTable.h"
#include "UIForm.h"
#include "UILBString.h"
#include "UILineGraph.h"
#include "UIManager.h"
#include "UIMovie.h"
#include "UIRadioButton.h"
#include "UIScalableButton.h"
#include "UIScrollBar.h"
#include "UIStatusBar.h"
#include "UITLScrolling.h"
#include "UMath.h"
#include "UResourceFile.h"
#include "../common/Spend.h"
#ifdef PORT
#include "../common/Look.h"

// The box of a check box or radio button grows with the text beside it, too
#define SCALES_BOX (mScalesFont || LookGetTextSize(20) != 20)
#else
#define SCALES_BOX mScalesFont
#endif

std::vector<UIControlsTable *> UIControlsTable::sUIControlsArray;

UIControlsTable::UIControlsTable() : mNormalFileName(50), mPressedFileName(50), mFocusedFileName(50)
{
    mBackgroundOpacity = 0.0f;
    mTextBoxOpacity = 0.0f;
    mScrollBarBgOpacity = 0.0f;
    mFieldAt100 = 0;
    mID = 0;
    mFormID = 0;
    mGroup = 0;
    mControlType = 0;
    mFormIndex = 0;
    mBorderThickness = 0;
    mStringTableBegin = 0;
    mStringTableEnd = 0;
    mFont = 0;
    mTextAlignment = 0;
    mMaxChars = 0;
    mStartCurrentSelection = 0;
    mStartRange = 0;
    mEndRange = 0;
    mCurrentRange = 0;
    mIsVisible = false;
    mStartChecked = false;
    mListBoxAlwaysDirty = false;
    mSortListBox = false;
    mFocusedHasAlpha = false;
    mPressedHasAlpha = false;
    mNormalHasAlpha = false;
    mFontTableIndex = 0;
    mBlinkTime = 0;
}

UIControlsTable::UIControlsTable(const UIDbControl &data)
{
    mBackgroundOpacity = data.mBackgroundOpacity;
    mTextBoxOpacity = data.mTextBoxOpacity;
    mScrollBarBgOpacity = data.mScrollBarBgOpacity;
    mFieldAt100 = data.mFieldAt288;
    mID = data.mID;
    mFormID = data.mFormID;
    mGroup = data.mGroup;
    mControlType = data.mControlType;
    mFormIndex = data.mFormIndex;
    mBorderThickness = data.mBorderThickness;
    mLayout.SetTop(data.mTopType, data.mTop);
    mLayout.SetBottom(data.mBottomType, data.mBottom);
    mLayout.SetLeft(data.mLeftType, data.mLeft);
    mLayout.SetRight(data.mRightType, data.mRight);
    mStringTableBegin = data.mStringTableBegin;
    mStringTableEnd = data.mStringTableEnd;
    mFont = 0;
    mTextAlignment = data.mTextAlignment;
    mMaxChars = data.mMaxChars;
    mStartCurrentSelection = data.mStartCurrentSelection;
    mStartRange = data.mStartRange;
    mEndRange = data.mEndRange;
    mCurrentRange = data.mCurrentRange;
    mIsVisible = data.mIsVisible;
    mStartChecked = data.mStartChecked;
    mListBoxAlwaysDirty = data.mListBoxAlwaysDirty;
    mSortListBox = data.mSortListBox;
    mFocusedHasAlpha = data.mFocusedHasAlpha;
    mPressedHasAlpha = data.mPressedHasAlpha;
    mNormalHasAlpha = data.mNormalHasAlpha;
    mAlwaysDirty = data.mAlwaysDirty;
    mFitRectToText = data.mFitRectToText;
    mScalesFont = data.mScalesFont;
    mFontTableIndex = data.mFontTableIndex;
    mPageSize = data.mPageSize;
    mBlinkTime = data.mBlinkTime;
    mFieldAt156 = data.mFieldAt35a;
    if (data.mStringTableID > 0)
        mStringTableID = data.mStringTableID;
    else
        mStringTableID = 0;
    mNormalFileName.Copy(data.mNormalFileName, 0, strlen(data.mNormalFileName), 0, true);
    mPressedFileName.Copy(data.mPressedFileName, 0, strlen(data.mPressedFileName), 0, true);
    mFocusedFileName.Copy(data.mFocusedFileName, 0, strlen(data.mFocusedFileName), 0, true);
    mButtonDownSound.Copy(data.mButtonDownSound, 0, strlen(data.mButtonDownSound), 0, true);
    mButtonUpSound.Copy(data.mButtonUpSound, 0, strlen(data.mButtonUpSound), 0, true);
    CalculateColor(mBackground, data.mBackgroundRed, data.mBackgroundGreen, data.mBackgroundBlue);
    CalculateColor(mTextForeground, data.mTextForegroundRed, data.mTextForegroundGreen, data.mTextForegroundBlue);
    CalculateColor(mSelectedListBox, data.mSelectedListBoxRed, data.mSelectedListBoxGreen,
                   data.mSelectedListBoxBlue);
    CalculateColor(mFocusedLineColor, data.mFocusedLineRed, data.mFocusedLineGreen, data.mFocusedLineBlue);
    mNormalTextureRect = GERectangle(data.mNormalLeft, data.mNormalTop, data.mNormalRight, data.mNormalBottom);
    mFocusedTextureRect = GERectangle(data.mFocusedLeft, data.mFocusedTop, data.mFocusedRight, data.mFocusedBottom);
    mPressedTextureRect = GERectangle(data.mPressedLeft, data.mPressedTop, data.mPressedRight, data.mPressedBottom);
}

UIControlsTable::~UIControlsTable()
{
    if (mFont != 0)
        mFont->Dereference();
}

S32 UIControlsTable::Create(FSFileSpec &file, UIManager *manager)
{
    U32 count = 0;
    U32 read = 0;
    S32 result;

    file.Open(kfsaRead);
    result = file.Read(count);
    if (result == keseOK) {
        sUIControlsArray.resize(count, 0);
        for (U32 i = 0; i < count; i++) {
            UIControlsTable *control = 0;
            UIDbControl data;
            result = file.Read((unsigned char *)&data, sizeof(data), read);
            if (data.mID >= 0) {
                UICDatabase entry;
                control = new UIControlsTable(data);
                entry.mTableIndex = i;
                entry.mControl = 0;
                manager->GetFormByID(control->mFormID)->AddDatabaseControl(entry);
            }
            sUIControlsArray[i] = control;
        }
    }
    file.Close();
    return result;
}

#ifdef PORT
U32 UIControlsTable::AddCopy(UIForm *form, U32 index, U32 above, U32 steps)
{
    UIControlsTable *copy = new UIControlsTable(*form->GetDatabaseControl(index));
    float down = (copy->mLayout.GetTopOffset() - form->GetDatabaseControl(above)->mLayout.GetTopOffset()) * steps;

    copy->mLayout.SetTop(copy->mLayout.GetTopOffsetType(), copy->mLayout.GetTopOffset() + down);
    if (copy->mLayout.GetBottomOffsetType() != kLayoutFromOpposite)
        copy->mLayout.SetBottom(copy->mLayout.GetBottomOffsetType(), copy->mLayout.GetBottomOffset() + down);
    copy->mID = sUIControlsArray.size();
    copy->mFormIndex = form->AddControlPlace();
    copy->mStringTableID = 0;
    copy->mEvents.clear();

    UICDatabase entry;
    entry.mTableIndex = sUIControlsArray.size();
    entry.mControl = 0;
    sUIControlsArray.push_back(copy);
    form->AddDatabaseControl(entry);
    return copy->mFormIndex;
}

U32 UIControlsTable::AddCopyAt(UIForm *form, U32 index, float left, float top, float width, float height)
{
    U32 copy = AddCopy(form, index, index, 0);
    UILayoutUtility &layout = form->GetDatabaseControl(copy)->mLayout;

    layout.SetLeft(kLayoutProportional, left);
    layout.SetTop(kLayoutProportional, top);
    layout.SetRight(kLayoutProportional, left + width);
    layout.SetBottom(kLayoutProportional, top + height);
    return copy;
}
#endif

UIControl *UIControlsTable::CreateBitmap(UIManager *manager, const GERectangle &rectangle)
{
    UIForm *form = manager->GetFormByID(mFormID);
    GEBitmap *bitmap = 0;
    UIBitmap *control;

    if (mNormalFileName.GetLength() > 0)
        bitmap = CreateNormalBitmap(manager, rectangle);
    control = new UIBitmap(mID, bitmap, rectangle, form, mFormIndex);
    if (bitmap != 0)
        bitmap->Dereference();
    return control;
}

GEBitmap *UIControlsTable::CreateBitmap(UIManager *manager, const GERectangle &rectangle, const UString &fileName,
                                        bool hasAlpha, const GERectangle &textureRectangle) const
{
    GEBitmap *bitmap = 0;
    GETextureDescription description;
    GETexture *texture;

    description.mIs3DRenderable = false;
    description.mIsTransparencyEnabled = false;
    description.mPixelDepth = 16;
    description.mMipLevelsToDrop = 0;
    description.mVolatility = 1;
    description.mFrameFormat = kFramesAsTextures;
    description.mHasAlpha = true;
    description.mCreateMIPMaps = true;
    SPEND(10, mEvents.size());
    GETextureManager *textures = manager->GetRasterizer()->GetTextureManager(manager->GetScreen());
    description.mHasAlpha = hasAlpha;
    description.mPixelDepth = manager->GetUITextureBitDepth();
    texture = textures->LoadTexture(fileName, description);
    if (texture != 0) {
        texture->SetStageAlphaMode(2, -1);
        texture->SetStageColorMode(2, -1);
        texture->SetStageMinFilterMode(1, -1);
        texture->SetStageMagFilterMode(1, -1);
        texture->SetStageMipFilterMode(1, -1);
        texture->SetStageMipMapBias(-0.75f, -1);
        texture->SetStageTextureAddressingMode(0, -1);
        bitmap = new GEBitmap;
        bitmap->SetTexture(texture, manager->GetScreen());
        bitmap->ComputeStretchedCoordsAndScale(rectangle, rectangle, textureRectangle, manager->GetScreen());
    }
    return bitmap;
}

UIControl *UIControlsTable::CreateButton(UIManager *manager, const GERectangle &rectangle)
{
    UWideString text;
    UIForm *form = manager->GetFormByID(mFormID);
    GEBitmap *normal;
    GEBitmap *pressed;
    GEBitmap *focused;
    UIButton *button;

    if (mNormalFileName.GetLength() > 0)
        normal = CreateNormalBitmap(manager, rectangle);
    else
        normal = 0;
    if (mPressedFileName.GetLength() > 0)
        pressed = CreatePressedBitmap(manager, rectangle);
    else
        pressed = 0;
    if (mFocusedFileName.GetLength() > 0)
        focused = CreateFocusedBitmap(manager, rectangle);
    else
        focused = 0;
    switch (mControlType) {
    case kDbButton:
        button = new UIButton(mID, normal, focused, pressed, rectangle, form, mFormIndex, mBorderThickness);
        break;
    case kDbBlinkingButton:
        button = new UIBlinkingButton(mID, normal, focused, pressed, rectangle, form, mFormIndex, mBorderThickness,
                                      mBlinkTime);
        break;
    case kDbScalableButton:
        button = new UIScalableButton(mID, normal, focused, pressed, mNormalTextureRect, mFocusedTextureRect,
                                      mPressedTextureRect, rectangle, rectangle, form, mFormIndex);
        break;
    case kDbDualButton:
        button = new UIDualButton(mID, normal, focused, pressed, rectangle, form, mFormIndex, mBorderThickness);
        break;
    default:
        button = 0;
        break;
    }
    if (normal != 0)
        normal->Dereference();
    if (pressed != 0)
        pressed->Dereference();
    if (focused != 0)
        focused->Dereference();
    if (mStringTableBegin > 0) {
        manager->GetStringTable()->GetString(mStringTableBegin, text);
        button->SetText(text, mFont);
        button->SetFocusedTextColor(mFocusedLineColor);
        SetupGEText(button->GetGEText());
    } else if (mFont != 0) {
        button->SetText(text, mFont);
        button->SetFocusedTextColor(mFocusedLineColor);
        SetupGEText(button->GetGEText());
    }
    if (mButtonDownSound.GetLength() > 0)
        button->SetButtonDownSound(mButtonDownSound);
    if (mButtonUpSound.GetLength() > 0)
#ifdef PORT
        button->SetButtonUpSound(mButtonUpSound);
#else
        button->SetButtonUpSound(mButtonDownSound);
#endif
    return button;
}

UIControl *UIControlsTable::CreateCheckBox(UIManager *manager, const GERectangle &rectangle)
{
    UWideString text;
    UIForm *form = manager->GetFormByID(mFormID);
    UICheckBox *checkBox;

    if (mStringTableBegin > 0)
        manager->GetStringTable()->GetString(mStringTableBegin, text);
    else
        text = "";
    checkBox = new UICheckBox(mID, text, mFont, rectangle, form, mFormIndex, mBorderThickness, SCALES_BOX);
    SetupGEText(checkBox->GetTextLabel()->GetGEText());
    if (mStartChecked)
        checkBox->SetChecked(true);
    if (mButtonDownSound.GetLength() > 0)
        checkBox->SetButtonDownSound(mButtonDownSound);
    if (mButtonUpSound.GetLength() > 0)
#ifdef PORT
        checkBox->SetButtonUpSound(mButtonUpSound);
#else
        checkBox->SetButtonUpSound(mButtonDownSound);
#endif
    return checkBox;
}

UIControl *UIControlsTable::CreateComboBox(UIManager *manager, const GERectangle &rectangle)
{
    GERectangle textBox;
    std::vector<UWideString> strings;
    UIForm *form = manager->GetFormByID(mFormID);
    UIComboBox *comboBox;
    U32 maxListHeight;
    KEPT height;
    KEPT textBoxHeight;

    SetupStringArray(manager, strings);
    textBox.SetTopLeft(rectangle.GetTopLeft());
    textBox.SetRight(rectangle.GetRight());
    if (mScalesFont)
        textBox.SetBottom(mFont->GetHeight() + GetBorderThickness() * 2.0f + rectangle.GetTop());
    else
#ifdef PORT
        textBox.SetBottom(rectangle.GetTop() + LookGetTextSize(20));
#else
        textBox.SetBottom(rectangle.GetTop() + 20.0f);
#endif
    height = rectangle.GetHeight();
    textBoxHeight = textBox.GetHeight();
    if (height > textBoxHeight)
        maxListHeight = UMFloor(height - textBoxHeight);
    else
        maxListHeight = 1;
    switch (mControlType) {
    case kDbComboBoxEditable:
        comboBox = new UIComboBox(mID, kComboBoxEditBox, strings, mFont, textBox, maxListHeight, form, mFormIndex,
                                  mMaxChars, mBorderThickness);
        break;
    case kDbComboBox:
        comboBox = new UIComboBox(mID, kComboBoxLabel, strings, mFont, textBox, maxListHeight, form, mFormIndex,
                                  mMaxChars, mBorderThickness);
        break;
    default:
        comboBox = 0;
        break;
    }
    SetupGEText(comboBox->GetGEText());
    comboBox->SetListBoxFocusedRectColor(mFocusedLineColor);
    comboBox->SetListBoxSelectedBgColor(mSelectedListBox);
    if (mStartCurrentSelection > 0)
        comboBox->SetCurrentSelection(mStartCurrentSelection);
    comboBox->SetTextBoxBgOpacity(mTextBoxOpacity);
    comboBox->SetTextBoxBgColor(mBackground);
    comboBox->SetListBoxAlwaysDirty(mListBoxAlwaysDirty);
    return comboBox;
}

UIControl *UIControlsTable::CreateFileComboBox(UIManager *manager, const GERectangle &rectangle)
{
    UIFileComboBox *comboBox = 0;
    std::vector<UWideString> strings;
    GERectangle textBox;               // CreateComboBox has a use for one
    UIForm *form = manager->GetFormByID(mFormID);

    SetupStringArray(manager, strings);
    comboBox = new UIFileComboBox(mID, kComboBoxLabel, strings, mFont, rectangle.GetTopLeft(),
                                  rectangle.GetWidth() + 1.0f, UMFloor(rectangle.GetHeight()) + 1, form, mFormIndex,
                                  mMaxChars, mBorderThickness);
    SetupGEText(comboBox->GetGEText());
    comboBox->SetListBoxFocusedRectColor(mFocusedLineColor);
    comboBox->SetListBoxSelectedBgColor(mSelectedListBox);
    if (mStartCurrentSelection > 0)
        comboBox->SetCurrentSelection(mStartCurrentSelection);
    comboBox->SetTextBoxBgOpacity(mTextBoxOpacity);
    comboBox->SetTextBoxBgColor(mBackground);
    comboBox->SetListBoxAlwaysDirty(mListBoxAlwaysDirty);
    return comboBox;
}

UIControl *UIControlsTable::CreateControl(UIManager *manager)
{
    GERectangle rectangle;
    GERectangle fontRectangle;
    GERectangle screen;
    GEWindow *window = manager->GetRasterizer()->GetWindow(manager->GetScreen());
    UIForm *form = manager->GetFormByID(mFormID);
    UIControl *control = 0;
    KEPT last = form->GetUseExclusiveCoords() ? 0.0f : 1.0f;

    screen.SetLeft(0.0f);
    screen.SetTop(0.0f);
    screen.SetRight(window->GetWidth() - last);
    screen.SetBottom(window->GetHeight() - last);
#ifdef PORT
    mLayout.CalculateRectangle(screen, rectangle, form->GetUseExclusiveCoords(), form->mIsAtSides, false);
#else
    mLayout.CalculateRectangle(screen, rectangle, form->GetUseExclusiveCoords());
#endif
    fontRectangle = rectangle;
    if (form->GetUseExclusiveCoords()) {
        fontRectangle.SetRight(fontRectangle.GetRight() + 1.0f);
        fontRectangle.SetBottom(fontRectangle.GetBottom() + 1.0f);
    }
    SetupFont(manager, fontRectangle, false);
    switch (mControlType) {
    case kDbBitmap:
        control = CreateBitmap(manager, rectangle);
        break;
    case kDbButton:
    case kDbBlinkingButton:
    case kDbScalableButton:
    case kDbDualButton:
        control = CreateButton(manager, rectangle);
        break;
    case kDbCheckBox:
        control = CreateCheckBox(manager, rectangle);
        break;
    case kDbComboBox:
    case kDbComboBoxEditable:
        control = CreateComboBox(manager, rectangle);
        break;
    case kDbLineGraph:
        control = CreateGraph(manager, rectangle);
        break;
    case kDbEditBoxNumber:
    case kDbEditBoxNumber2:
    case kDbEditBox:
    case kDbEditBox2:
        control = CreateEditBox(manager, rectangle);
        break;
    case kDbListBox:
    case kDbListBox2:
        control = CreateListBox(manager, rectangle);
        break;
    case kDbRadioButton:
    case kDbRadioButton2:
        control = CreateRadioButton(manager, rectangle);
        break;
    case kDbStatusBar:
        control = CreateStatusBar(manager, rectangle);
        break;
    case kDbScrollBarHorizontal:
    case kDbScrollBarVertical:
        control = CreateScrollBar(manager, rectangle);
        break;
    case kDbTextLabel:
    case kDbTextLabel2:
    case kDbNumberLabel:
    case kDbNumberLabel2:
    case kDbHelpLabel:
    case kDbHelpLabelMultiLine:
        control = CreateTextLabel(manager, rectangle);
        break;
    case kDbSliderHorizontal:
    case kDbSliderVertical:
        control = CreateSlider(manager, rectangle);
        break;
    case kDbFileListBox:
        control = CreateFileListBox(manager, rectangle);
        break;
    case kDbFileComboBox:
        control = CreateFileComboBox(manager, rectangle);
        break;
    case kDbScrollingLabel:
        control = CreateScrollingTextLabel(manager, rectangle);
        break;
    case kDbMovie:
        control = CreateMovie(manager, rectangle);
        break;
    default:
        if (mControlType >= kDbUserDefined)
            control = manager->CreateUserDefinedControl(*this);
        break;
    }
    if (control != 0) {
        control->SetBgColor(mBackground);
        control->SetBgOpacity(mBackgroundOpacity);
        control->SetAlwaysDirty(mAlwaysDirty);
    }
    if (mFont != 0) {
        mFont->Dereference();
        mFont = 0;
    }
    return control;
}

void UIControlsTable::CreateControlEvent(UIForm *form)
{
    UIControl *control = form->GetControl(mFormIndex);
    UIManager *manager = form->GetManager();

    for (U32 i = 0; i < mEvents.size(); i++) {
        UIEvent *event = manager->CreateControlEvent(form, mEvents[i].mEventID);
        if (event != 0) {
            control->SetTriggerEvent(mEvents[i].mTrigger, event);
            event->Dereference();
        }
    }
}

UIControl *UIControlsTable::CreateEditBox(UIManager *manager, const GERectangle &rectangle)
{
    UWideString text;
    UIForm *form = manager->GetFormByID(mFormID);
    UIEditBox *editBox;

    switch (mControlType) {
    case kDbEditBoxNumber:
        editBox = new UIEditBox(mID, mFont, mMaxChars, true, rectangle, form, mFormIndex, mBorderThickness, true,
                                mStartChecked);
        break;
    case kDbEditBoxNumber2:
        editBox = new UIEditBox(mID, mFont, mMaxChars, true, rectangle, form, mFormIndex, mBorderThickness, false,
                                mStartChecked);
        break;
    case kDbEditBox:
        editBox = new UIEditBox(mID, mFont, mMaxChars, false, rectangle, form, mFormIndex, mBorderThickness, true,
                                mStartChecked);
        break;
    case kDbEditBox2:
        editBox = new UIEditBox(mID, mFont, mMaxChars, false, rectangle, form, mFormIndex, mBorderThickness, false,
                                mStartChecked);
        break;
    default:
        editBox = 0;
        break;
    }
    SetupGEText(editBox->GetGEText());
    if (mControlType != kDbEditBoxNumber && mControlType != kDbEditBoxNumber2) {
        if (mStringTableBegin > 0) {
            manager->GetStringTable()->GetString(mStringTableBegin, text);
            editBox->SetText(text);
        }
    } else {
        editBox->SetText((U32)mStringTableBegin);
    }
    editBox->SetSelectedBgColor(mSelectedListBox);
    return editBox;
}

UIControl *UIControlsTable::CreateFileListBox(UIManager *manager, const GERectangle &rectangle)
{
    std::vector<UWideString> strings;
    UIForm *form = manager->GetFormByID(mFormID);
    UString extension;
    UIFileListBox *listBox = new UIFileListBox(mID, mFont, false, rectangle, form, mFormIndex, mBorderThickness);

    SetupGEText(listBox->GetGEText());
    listBox->SetFocusedRectColor(mFocusedLineColor);
    listBox->GetSelectedBackground()->SetColor(mSelectedListBox);
    listBox->SetScrollBarBgOpacity(mScrollBarBgOpacity);
    SetupStringArray(manager, strings);
    for (U32 i = 0; i < strings.size(); i++) {
        extension = strings[i];
        listBox->AddValidExtension(extension);
    }
    if (mStartCurrentSelection > 0)
        listBox->ChangeSelectionIndex(mStartCurrentSelection, false, false);
    return listBox;
}

UIControl *UIControlsTable::CreateGraph(UIManager *manager, const GERectangle &rectangle)
{
    UIForm *form = manager->GetFormByID(mFormID);
    UIGraph *graph;

    switch (mControlType) {
    case kDbLineGraph:
        graph = new UILineGraph(mID, rectangle, form, mFormIndex, mBorderThickness);
        break;
    default:
        graph = 0;
        break;
    }
    graph->SetFont(mFont);
    graph->SetFontColor(mTextForeground);
    return graph;
}

UIControl *UIControlsTable::CreateListBox(UIManager *manager, const GERectangle &rectangle)
{
    UIForm *form = manager->GetFormByID(mFormID);
    std::vector<UWideString> strings;
    UILBString *listBox;

    SetupStringArray(manager, strings);
    switch (mControlType) {
    case kDbListBox:
        listBox = new UILBString(mID, strings, mFont, false, rectangle, form, mFormIndex, mBorderThickness);
        break;
    case kDbListBox2:
        listBox = new UILBString(mID, strings, mFont, true, rectangle, form, mFormIndex, mBorderThickness);
        break;
    default:
        listBox = 0;
        break;
    }
    SetupGEText(listBox->GetGEText());
    listBox->SetFocusedRectColor(mFocusedLineColor);
    listBox->GetSelectedBackground()->SetColor(mSelectedListBox);
    listBox->SetScrollBarBgOpacity(mScrollBarBgOpacity);
    if (mStartCurrentSelection > 0)
        listBox->ChangeSelectionIndex(mStartCurrentSelection, false, false);
    return listBox;
}

UIControl *UIControlsTable::CreateMovie(UIManager *manager, GERectangle rectangle) const
{
    FSFileSpec file;
    UString name;
    UIForm *form = manager->GetFormByID(mFormID);
    bool flag = mFieldAt156;
    GEMovie *movie;
    UIMovie *control;

    file.SetVolume(gStartupVolume);
    file.SetDirectory(gStartupDirectory);
    name = GetNormalFileName();
    file.SetFile(name);
    movie = manager->GetRasterizer()->CreateMovie(file, manager->GetScreen(), rectangle, flag);
    control = new UIMovie(mID, movie, rectangle, form, mFormIndex);
    if (movie != 0)
        movie->Dereference();
    return control;
}

UIControl *UIControlsTable::CreateRadioButton(UIManager *manager, const GERectangle &rectangle)
{
    UWideString text;
    UIForm *form = manager->GetFormByID(mFormID);
    UIRadioButton *button;
    GEBitmap *bitmap;

    if (mStringTableBegin > 0)
        manager->GetStringTable()->GetString(mStringTableBegin, text);
    else
        text = "";
    switch (mControlType) {
    case kDbRadioButton:
        button = new UIRadioButton(mID, text, mFont, rectangle, form, mFormIndex, mBorderThickness, false,
                                   mStartChecked, SCALES_BOX);
        break;
    case kDbRadioButton2:
        button = new UIRadioButton(mID, text, mFont, rectangle, form, mFormIndex, mBorderThickness, true,
                                   mStartChecked, SCALES_BOX);
        break;
    default:
        button = 0;
        break;
    }
    if (text.GetLength() > 0)
        SetupGEText(button->GetTextLabel()->GetGEText());
    if (mButtonDownSound.GetLength() > 0)
        button->SetButtonDownSound(mButtonDownSound);
    if (mButtonUpSound.GetLength() > 0)
#ifdef PORT
        button->SetButtonUpSound(mButtonUpSound);
#else
        button->SetButtonUpSound(mButtonDownSound);
#endif
    if (mNormalFileName.GetLength() > 0) {
        bitmap = CreateNormalBitmap(manager, rectangle);
        button->SetUpUncheckedBitmap(bitmap);
        bitmap->Dereference();
    }
    if (mPressedFileName.GetLength() > 0) {
        bitmap = CreatePressedBitmap(manager, rectangle);
        button->SetDownUncheckedBitmap(bitmap);
        button->SetDownCheckedBitmap(bitmap);
        button->SetUpCheckedBitmap(bitmap);
        bitmap->Dereference();
    }
    return button;
}

UIControl *UIControlsTable::CreateScrollBar(UIManager *manager, const GERectangle &rectangle)
{
    UIForm *form = manager->GetFormByID(mFormID);
    UIScrollBar *scrollBar;

    switch (mControlType) {
    case kDbScrollBarHorizontal:
        scrollBar = new UIScrollBar(mID, rectangle.GetTopLeft(), rectangle.GetWidth() + 1.0f, kSliderHorizontal, form,
                                    mFormIndex, mBorderThickness);
        break;
    case kDbScrollBarVertical:
        scrollBar = new UIScrollBar(mID, rectangle.GetTopLeft(), rectangle.GetHeight() + 1.0f, kSliderVertical, form,
                                    mFormIndex, mBorderThickness);
        break;
    default:
        scrollBar = 0;
        break;
    }
    scrollBar->SetRange(mStartRange, mEndRange);
    scrollBar->SetCurrentRangeValue(mCurrentRange);
    return scrollBar;
}

UIControl *UIControlsTable::CreateScrollingTextLabel(UIManager *manager, const GERectangle &rectangle)
{
    UWideString text;
    UIForm *form = manager->GetFormByID(mFormID);
    UITLScrolling *label;

    if (mControlType != kDbNumberLabel && mControlType != kDbNumberLabel2 && mStringTableBegin > 0)
        manager->GetStringTable()->GetString(mStringTableBegin, text);
    else
        text = "";
    label = new UITLScrolling(text, mFont, mID, rectangle, form, mFormIndex, mBorderThickness);
    SetupGEText(label->GetGEText());
    return label;
}

UIControl *UIControlsTable::CreateSlider(UIManager *manager, const GERectangle &rectangle)
{
    UIForm *form = manager->GetFormByID(mFormID);
    UISlider *slider;
    S32 range;

    switch (mControlType) {
    case kDbSliderHorizontal:
        slider = new UISlider(mID, rectangle, kSliderHorizontal, form, mFormIndex, mBorderThickness);
        break;
    case kDbSliderVertical:
        slider = new UISlider(mID, rectangle, kSliderVertical, form, mFormIndex, mBorderThickness);
        break;
    default:
        slider = 0;
        break;
    }
    range = mEndRange - mStartRange;
    slider->SetRange(mStartRange, mEndRange);
    slider->SetCurrentRangeValue(mCurrentRange);
    if (mPageSize >= range)
        slider->SetPageSize(range - 1);
    else
        slider->SetPageSize(mPageSize);
    return slider;
}

UIControl *UIControlsTable::CreateStatusBar(UIManager *manager, const GERectangle &rectangle)
{
    UWideString text;
    UIForm *form = manager->GetFormByID(mFormID);
    UIStatusBar *statusBar = new UIStatusBar(mID, rectangle, form, mFormIndex, mBorderThickness);

    statusBar->SetRange(mStartRange, mEndRange);
    statusBar->SetCurrentRangeValue(mCurrentRange);
    statusBar->SetStatusBarColor(mTextForeground);
    statusBar->SetStatusBarOpacity(mTextBoxOpacity);
    if (mStringTableBegin > 0) {
        manager->GetStringTable()->GetString(mStringTableBegin, text);
        statusBar->SetText(text, mFont);
        statusBar->SetFocusedTextColor(mFocusedLineColor);
        SetupGEText(statusBar->GetGEText());
    }
    return statusBar;
}

UIControl *UIControlsTable::CreateTextLabel(UIManager *manager, const GERectangle &rectangle)
{
    UWideString text;
    UIForm *form = manager->GetFormByID(mFormID);
    UITextLabel *label;

    if (mControlType != kDbNumberLabel && mControlType != kDbNumberLabel2 && mStringTableBegin > 0)
        manager->GetStringTable()->GetString(mStringTableBegin, text);
    else
        text = "";
    switch (mControlType) {
    case kDbTextLabel:
    case kDbNumberLabel:
    case kDbHelpLabel:
        label = new UITextLabel(text, mFont, mID, rectangle, form, kLabelSingleLine, mFormIndex, mBorderThickness);
        break;
    case kDbTextLabel2:
    case kDbNumberLabel2:
    case kDbHelpLabelMultiLine:
        label = new UITextLabel(text, mFont, mID, rectangle, form, kLabelMultiLine, mFormIndex, mBorderThickness);
        break;
    default:
        label = 0;
        break;
    }
    SetupGEText(label->GetGEText());
    if (mControlType != kDbTextLabel && mControlType != kDbTextLabel2)
        label->SetText(mStringTableBegin);
    label->SetAlignment(mTextAlignment);
    label->SetScrollBarBgOpacity(mScrollBarBgOpacity);
    label->SetFitRectToText(mFitRectToText);
    return label;
}

void UIControlsTable::DeleteAll()
{
    for (U32 i = 0; i < sUIControlsArray.size(); i++)
        delete sUIControlsArray[i];
    sUIControlsArray.resize(0, 0);
}

void UIControlsTable::RelayoutControl(UIControl *control, UIManager *manager)
{
    GERectangle screen;
    GERectangle rectangle;
    UIForm *form = manager->GetFormByID(mFormID);
    GEWindow *window = manager->GetRasterizer()->GetWindow(manager->GetScreen());
    KEPT last = form->GetUseExclusiveCoords() ? 0.0f : 1.0f;

    if (control != 0) {
        screen.SetLeft(0.0f);
        screen.SetTop(0.0f);
        screen.SetRight(window->GetWidth() - last);
        screen.SetBottom(window->GetHeight() - last);
#ifdef PORT
        mLayout.CalculateRectangle(screen, rectangle, form->GetUseExclusiveCoords(), form->mIsAtSides, false);
#else
        mLayout.CalculateRectangle(screen, rectangle, form->GetUseExclusiveCoords());
#endif
#ifdef PORT
        if (mControlType == kDbComboBox || mControlType == kDbComboBoxEditable) {
            SetupFont(manager, rectangle, false);
            GERectangle textBox(rectangle);
            textBox.SetBottom(rectangle.GetTop() + (mScalesFont ? mFont->GetHeight() + GetBorderThickness() * 2
                                                                : LookGetTextSize(20)));
            float list = rectangle.GetHeight() - textBox.GetHeight();
            ((UIComboBox *)control)->FollowSize(textBox, list > 0.0f ? UMFloor(list) : 1, mFont);
            mFont->Dereference();
            mFont = 0;
            return;
        }
#endif
#ifdef PORT
        float x = (rectangle.GetWidth() + 1.0f) / (control->GetRectangle().GetWidth() + 1.0f);
        float y = (rectangle.GetHeight() + 1.0f) / (control->GetRectangle().GetHeight() + 1.0f);
#endif
        control->SetRectangle(rectangle);
#ifdef PORT
        switch (mControlType) {
        case kDbTextLabel:
        case kDbNumberLabel:
        case kDbHelpLabel:
        case kDbTextLabel2:
        case kDbNumberLabel2:
        case kDbHelpLabelMultiLine:
            ((UITextLabel *)control)->SetWholeRectangle(rectangle);     // what it fits its text into
            break;
        }
#endif
        SetupFont(manager, rectangle, false);
        control->ChangeFont(mFont);
#ifdef PORT
        control->StretchPictures(x, y);
#endif
        if (mFont != 0) {
            mFont->Dereference();
            mFont = 0;
        }
    }
}

void UIControlsTable::SetupFont(UIManager *manager, const GERectangle &rectangle, bool useDesignedSize)
{
    UIForm *form = manager->GetFormByID(mFormID);

    if (mFont != 0)
        mFont->Dereference();
    if (mFontTableIndex > 0) {
        if (mScalesFont == true) {
            U32 height;
            if (!useDesignedSize) {
                switch (mControlType) {
                case kDbComboBox:
                case kDbComboBoxEditable:
                case kDbEditBoxNumber:
                case kDbEditBox:
                case kDbListBox:
                case kDbListBox2:
                case kDbTextLabel2:
                case kDbNumberLabel2:
                case kDbFileListBox:
                case kDbHelpLabelMultiLine:
                case kDbScrollingLabel:
                    useDesignedSize = true;
                    break;
                }
            }
            if (useDesignedSize) {
                GEWindow *window = manager->GetRasterizer()->GetWindow(manager->GetScreen());
                GEFont *font = UIFontTable::GetFont(mFontTableIndex);
                form = manager->GetFormByID(mFormID);
                height = UMFloor((KEPT)font->GetHeight() * window->GetHeight() / form->GetDesignedHeight());
                font->Dereference();
            } else {
                height = UMFloor(rectangle.GetHeight() - mBorderThickness * 2);
            }
            mFont = UIFontTable::CreateClosestFont(mFontTableIndex, height);
        } else {
#ifdef PORT
            mFont = UIFontTable::GetScaledFont(mFontTableIndex);
#else
            mFont = UIFontTable::GetFont(mFontTableIndex);
#endif
        }
    } else {
        mFont = 0;
    }
    if (!form->GetUseGDIForText() && mFont != 0 && !mFont->GetHasFontBitmap())
        new GEFontBitmap(manager->GetRasterizer(), mFont, manager->GetScreen());
}

void UIControlsTable::SetupGEText(GEText *text) const
{
    text->SetIsTransparent(true);
    text->SetFgColor(mTextForeground);
}

void UIControlsTable::SetupStringArray(UIManager *manager, std::vector<UWideString> &strings) const
{
    strings.clear();
    if (mStringTableBegin > 0 && mStringTableEnd >= mStringTableBegin) {
        strings.resize(mStringTableEnd - mStringTableBegin + 1);
        for (S32 i = mStringTableBegin; i <= mStringTableEnd; i++)
            manager->GetStringTable()->GetString(i, strings[i - mStringTableBegin]);
    }
}
