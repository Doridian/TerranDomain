// UIBackgroundTable: the database's backgrounds, from which UIManager makes
// those of the forms (lle's exports).
#ifndef LLE_UIBACKGROUNDTABLE_H
#define LLE_UIBACKGROUNDTABLE_H

#include "GEColor.h"
#include "GERectangle.h"
#include "UILayoutUtility.h"
#include "UString.h"

#include <vector>

class FSFileSpec;

// the names are ours
enum {
    kBackgroundBitmap = 0,
    kBackgroundTiled = 1,
    kBackgroundFull = 2,
    kBackgroundLRTiled = 3,
    kBackgroundTBTiled = 4,
    kBackgroundStretchedTiled = 5               // the others are the game's
};

class LLE_API UIBackgroundTable {
public:
    UIBackgroundTable();
    virtual ~UIBackgroundTable() {}

    static S32 Create(FSFileSpec &file);        // all of the database's
    static void DeleteAll();
    static U32 GetArraySize() { return sUIBackgroundArray.size(); }
    static UIBackgroundTable *GetUIBackgroundTable(U32 index) { return sUIBackgroundArray[index]; }

    bool GetAttribute1() const { return mAttribute1; }
    bool GetAttribute2() const { return mAttribute2; }
    bool GetAttribute3() const { return mAttribute3; }
    U32 GetBackgroundID() const { return mBackgroundID; }
    U32 GetBackgroundType() const { return mBackgroundType; }
    const GEColor &GetColor() const { return mColor; }
    U32 GetDrawPriority() const { return mDrawPriority; }
    U32 GetFormID() const { return mFormID; }
    bool GetHasAlpha() const { return mHasAlpha; }
    S32 GetID() const { return mID; }
    const UILayoutUtility &GetLayout() const { return mLayout; }
    S32 GetNumCols() const { return mNumCols; }
    S32 GetNumRows() const { return mNumRows; }
    float GetOpacity() const { return mOpacity; }
    const UString &GetTextureFile() const { return mTextureFile; }
    const GERectangle &GetTextureRect() const { return mTextureRect; }
    float GetTileHeightPercent() const { return mTileHeightPercent; }
    float GetTileWidthPercent() const { return mTileWidthPercent; }
    bool GetVisible() const { return mVisible; }

private:
    UILayoutUtility mLayout;
    GERectangle mTextureRect;
    GEColor mColor;
    UString mTextureFile;
    float mTileWidthPercent;
    float mTileHeightPercent;
    float mOpacity;
    S32 mID;
    U32 mBackgroundID;
    U32 mFormID;
    U32 mBackgroundType;
    S32 mNumCols;
    S32 mNumRows;
    U32 mDrawPriority;
    bool mVisible;
    bool mHasAlpha;
    bool mAttribute1;                           // the game's, for its own types
    bool mAttribute2;
    bool mAttribute3;

    static std::vector<UIBackgroundTable *> sUIBackgroundArray;     // 0 for records without a name
};

ASSERT_SIZE(UIBackgroundTable, 0x80);

#endif
