// UIControlsTable: a control of the UI's database, to make a UIControl from
// each time its form opens (lle's exports).
#ifndef LLE_UICONTROLSTABLE_H
#define LLE_UICONTROLSTABLE_H

#include "GEColor.h"
#include "GERectangle.h"
#include "UIEvent.h"
#include "UILayoutUtility.h"
#include "UString.h"

#include <vector>

class FSFileSpec;
class GEBitmap;
class GEFont;
class GEText;
class UIControl;
class UIForm;
class UIManager;
class UWideString;

// what GetControlType gives, the database's numbers; the names are ours. From
// kDbUserDefined on, UIManager::CreateUserDefinedControl makes them.
enum {
    kDbBitmap = 0,
    kDbButton = 1,
    kDbCheckBox = 2,
    kDbComboBoxEditable = 3,
    kDbComboBox = 4,
    kDbEditBoxNumber = 5,           // the constructor's two flags in four ways
    kDbEditBoxNumber2 = 6,
    kDbEditBox = 7,
    kDbEditBox2 = 8,
    kDbListBox = 9,
    kDbListBox2 = 10,
    kDbRadioButton = 11,
    kDbRadioButton2 = 12,
    kDbStatusBar = 13,
    kDbScrollBarHorizontal = 14,
    kDbTextLabel = 15,
    kDbTextLabel2 = 16,
    kDbSliderHorizontal = 17,
    kDbSliderVertical = 18,
    kDbScrollBarVertical = 19,
    kDbNumberLabel = 20,            // the string's number is the text
    kDbNumberLabel2 = 21,
    kDbFileListBox = 22,
    kDbHelpLabel = 24,              // the form's, for the help texts
    kDbHelpLabelMultiLine = 25,
    kDbScrollingLabel = 26,
    kDbBlinkingButton = 27,
    kDbScalableButton = 28,
    kDbMovie = 29,
    kDbLineGraph = 30,
    kDbDualButton = 31,
    kDbFileComboBox = 32,
    kDbUserDefined = 1000
};

// A record of the table. The fields' names are ours; the two sizes the database
// was made for are UIForm's.
struct UIDbControl {
    char mName[100];                // for those who edit it
    char mNormalFileName[100];
    char mPressedFileName[100];
    char mFocusedFileName[100];
    char mButtonDownSound[100];
    char mButtonUpSound[100];
    float mBackgroundOpacity;
    float mTextBoxOpacity;
    float mScrollBarBgOpacity;
    U32 mFieldAt264[5];
    float mLeft;                    // UILayoutUtility's
    float mRight;
    float mBottom;
    float mTop;
    U32 mFieldAt288;
    S32 mID;
    S32 mFormID;
    U32 mGroup;
    U32 mControlType;
    S32 mFormIndex;
    U32 mBorderThickness;
    U32 mLeftType;
    U32 mRightType;
    U32 mTopType;
    U32 mBottomType;
    U32 mBackgroundRed;             // to 255
    U32 mBackgroundGreen;
    U32 mBackgroundBlue;
    S32 mStringTableBegin;
    S32 mStringTableEnd;
    U32 mFontTableIndex;
    U32 mTextForegroundRed;
    U32 mTextForegroundGreen;
    U32 mTextForegroundBlue;
    U32 mTextAlignment;
    S32 mNormalLeft;                // in the texture's pixels
    S32 mNormalRight;
    S32 mNormalTop;
    S32 mNormalBottom;
    S32 mPressedLeft;
    S32 mPressedRight;
    S32 mPressedTop;
    S32 mPressedBottom;
    S32 mFocusedLeft;
    S32 mFocusedRight;
    S32 mFocusedTop;
    S32 mFocusedBottom;
    S32 mMaxChars;
    U32 mSelectedListBoxRed;
    U32 mSelectedListBoxGreen;
    U32 mSelectedListBoxBlue;
    S32 mStartCurrentSelection;
    U32 mFocusedLineRed;
    U32 mFocusedLineGreen;
    U32 mFocusedLineBlue;
    S32 mStartRange;
    S32 mEndRange;
    S32 mCurrentRange;
    S32 mPageSize;
    S32 mStringTableID;
    U32 mBlinkTime;
    U32 mFieldAt344[3];
    bool mIsVisible;
    bool mStartChecked;
    bool mListBoxAlwaysDirty;
    bool mSortListBox;
    bool mFocusedHasAlpha;
    bool mPressedHasAlpha;
    bool mNormalHasAlpha;
    bool mAlwaysDirty;
    bool mFitRectToText;
    bool mScalesFont;
    bool mFieldAt35a;
};

ASSERT_SIZE(UIDbControl, 0x35c);

class LLE_API UIControlsTable {
public:
    UIControlsTable();
    UIControlsTable(const UIDbControl &data);
    virtual ~UIControlsTable();

    static S32 Create(FSFileSpec &file, UIManager *manager);    // all of the database's
    static void DeleteAll();
    static UIControlsTable *GetUIControlsTable(U32 index) { return sUIControlsArray[index]; }

#ifdef PORT
    // Another one like a form's control, as far below it as it is below a second one, times `steps`, before the form opens.
    // Gives its index in the form
    static U32 AddCopy(UIForm *form, U32 index, U32 above, U32 steps);
    // the same, at a place of its own, in parts of the window
    static U32 AddCopyAt(UIForm *form, U32 index, float left, float top, float width, float height);
#endif

    void AddEvent(const UIEventData &event) { mEvents.push_back(event); }
    UIControl *CreateControl(UIManager *manager);
    void CreateControlEvent(UIForm *form);                  // its events, for the control in the form
    // the picture as large as the rectangle; 0 if there is none
    GEBitmap *CreateBitmap(UIManager *manager, const GERectangle &rectangle, const UString &fileName, bool hasAlpha,
                           const GERectangle &textureRectangle) const;
    GEBitmap *CreateFocusedBitmap(UIManager *manager, const GERectangle &rectangle) const
    {
        return CreateBitmap(manager, rectangle, mFocusedFileName, mFocusedHasAlpha, mFocusedTextureRect);
    }
    GEBitmap *CreateNormalBitmap(UIManager *manager, const GERectangle &rectangle) const
    {
        return CreateBitmap(manager, rectangle, mNormalFileName, mNormalHasAlpha, mNormalTextureRect);
    }
    GEBitmap *CreatePressedBitmap(UIManager *manager, const GERectangle &rectangle) const
    {
        return CreateBitmap(manager, rectangle, mPressedFileName, mPressedHasAlpha, mPressedTextureRect);
    }
    UIControl *CreateMovie(UIManager *manager, GERectangle rectangle) const;
    void RelayoutControl(UIControl *control, UIManager *manager);
    void SetupFont(UIManager *manager, const GERectangle &rectangle, bool useDesignedSize);
    void SetupGEText(GEText *text) const;
    void SetupStringArray(UIManager *manager, std::vector<UWideString> &strings) const;

    bool GetAlwaysDirty() const { return mAlwaysDirty; }
    GEColor GetBackground() const { return mBackground; }
    float GetBackgroundOpacity() const { return mBackgroundOpacity; }
    S32 GetBorderThickness() const { return mBorderThickness; }
    U32 GetControlType() const { return mControlType; }
    S32 GetCurrentRange() const { return mCurrentRange; }
    S32 GetEndRange() const { return mEndRange; }
    GEBitmap *GetFocused() const { return mFocused; }
    UString GetFocusedFileName() const { return mFocusedFileName; }
    bool GetFocusedHasAlpha() const { return mFocusedHasAlpha; }
    GEColor GetFocusedLineColor() const { return mFocusedLineColor; }
    const GERectangle &GetFocusedTextureRect() const { return mFocusedTextureRect; }
    GEFont *GetFont() const { return mFont; }
    U32 GetFontTableIndex() const { return mFontTableIndex; }
    S32 GetFormID() const { return mFormID; }
    S32 GetFormIndex() const { return mFormIndex; }
    U32 GetGroup() const { return mGroup; }
    S32 GetGroupID() const { return mGroup; }
    S32 GetID() const { return mID; }
    bool GetIsVisible() const { return mIsVisible; }
    const UILayoutUtility &GetLayout() const { return mLayout; }
    bool GetListBoxAlwaysDirty() const { return mListBoxAlwaysDirty; }
    S32 GetMaxChars() const { return mMaxChars; }
    GEBitmap *GetNormal() const { return mNormal; }
    UString GetNormalFileName() const { return mNormalFileName; }
    bool GetNormalHasAlpha() const { return mNormalHasAlpha; }
    const GERectangle &GetNormalTextureRect() const { return mNormalTextureRect; }
    GEBitmap *GetPressed() const { return mPressed; }
    UString GetPressedFileName() const { return mPressedFileName; }
    bool GetPressedHasAlpha() const { return mPressedHasAlpha; }
    const GERectangle &GetPressedTextureRect() const { return mPressedTextureRect; }
    float GetScrollBarBgOpacity() const { return mScrollBarBgOpacity; }
    GEColor GetSeletedListBox() const { return mSelectedListBox; }
    bool GetSortListBox() const { return mSortListBox; }
    bool GetStartChecked() const { return mStartChecked; }
    S32 GetStartCurrentSelection() const { return mStartCurrentSelection; }
    S32 GetStartRange() const { return mStartRange; }
    S32 GetStringTableBegin() const { return mStringTableBegin; }
    S32 GetStringTableEnd() const { return mStringTableEnd; }
    U32 GetStringTableID() const { return mStringTableID; }
    S32 GetTextAlignment() const { return mTextAlignment; }
    float GetTextBoxOpacity() const { return mTextBoxOpacity; }
    GEColor GetTextForeground() const { return mTextForeground; }

private:
    void CalculateColor(GEColor &color, U32 red, U32 green, U32 blue) const
    {
        color.SetRed((float)red * (float)(1.0f / 255.0f));
        color.SetGreen((float)green * (float)(1.0f / 255.0f));
        color.SetBlue((float)blue * (float)(1.0f / 255.0f));
    }
    UIControl *CreateBitmap(UIManager *manager, const GERectangle &rectangle);
    UIControl *CreateButton(UIManager *manager, const GERectangle &rectangle);
    UIControl *CreateCheckBox(UIManager *manager, const GERectangle &rectangle);
    UIControl *CreateComboBox(UIManager *manager, const GERectangle &rectangle);
    UIControl *CreateEditBox(UIManager *manager, const GERectangle &rectangle);
    UIControl *CreateFileComboBox(UIManager *manager, const GERectangle &rectangle);
    UIControl *CreateFileListBox(UIManager *manager, const GERectangle &rectangle);
    UIControl *CreateGraph(UIManager *manager, const GERectangle &rectangle);
    UIControl *CreateListBox(UIManager *manager, const GERectangle &rectangle);
    UIControl *CreateRadioButton(UIManager *manager, const GERectangle &rectangle);
    UIControl *CreateScrollBar(UIManager *manager, const GERectangle &rectangle);
    UIControl *CreateScrollingTextLabel(UIManager *manager, const GERectangle &rectangle);
    UIControl *CreateSlider(UIManager *manager, const GERectangle &rectangle);
    UIControl *CreateStatusBar(UIManager *manager, const GERectangle &rectangle);
    UIControl *CreateTextLabel(UIManager *manager, const GERectangle &rectangle);

    std::vector<UIEventData> mEvents;
    UILayoutUtility mLayout;
    GERectangle mNormalTextureRect;
    GERectangle mPressedTextureRect;
    GERectangle mFocusedTextureRect;
    GEColor mBackground;
    GEColor mTextForeground;
    GEColor mSelectedListBox;
    GEColor mFocusedLineColor;
    UString mNormalFileName;
    UString mPressedFileName;
    UString mFocusedFileName;
    UString mButtonDownSound;
    UString mButtonUpSound;
    GEBitmap *mNormal;                                      // these three are never set
    GEBitmap *mPressed;
    GEBitmap *mFocused;
    GEFont *mFont;                                          // while a control is made
    float mBackgroundOpacity;
    float mTextBoxOpacity;
    float mScrollBarBgOpacity;
    U32 mFieldAt100;
    S32 mID;
    S32 mFormID;
    U32 mGroup;
    U32 mControlType;
    S32 mFormIndex;                                         // the control's in its form
    U32 mBorderThickness;
    U32 mStringTableID;                                     // the help text's
    U32 mFontTableIndex;
    U32 mBlinkTime;
    S32 mStringTableBegin;                                  // the text, or a list's first
    S32 mStringTableEnd;                                    // a list's last
    U32 mTextAlignment;
    S32 mMaxChars;
    S32 mStartCurrentSelection;
    S32 mStartRange;                                        // a slider's or a status bar's
    S32 mEndRange;
    S32 mCurrentRange;
    S32 mPageSize;
    bool mIsVisible;
    bool mStartChecked;
    bool mListBoxAlwaysDirty;
    bool mSortListBox;
    bool mFocusedHasAlpha;
    bool mPressedHasAlpha;
    bool mNormalHasAlpha;
    bool mAlwaysDirty;
    bool mFitRectToText;
    bool mScalesFont;                                       // with the screen's height, or the control's
    bool mFieldAt156;                                       // CreateMovie's flag

    static std::vector<UIControlsTable *> sUIControlsArray; // 0 for records without an ID
};

ASSERT_SIZE(UIControlsTable, 0x158);

#endif
