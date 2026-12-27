// EEUIFSETerrain: the scenario editor's page for painting the ground and for clearing units away
// (from RTTI). The names of the fields that the original checks are its own.
#ifndef EE_EEUIFSETERRAIN_H
#define EE_EEUIFSETERRAIN_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/GEColor.h"
#include "../lle/GERectangle.h"
#include "../lle/GEText.h"
#include "../lle/UIEvent.h"
#include "../lle/UIListBox.h"
#include "../lle/UIRadioButton.h"
#include "../lle/UWideString.h"
#include "EEUIFSEMainGroup.h"
#include "EEUIFSEPaint.h"

#include <vector>

class EETerrainTable;
class EETerrainTypeTable;
class EEUIFSETerrain;
class GEBitmap;
class GEFont;
class GETexture;
class UIBitmap;
class UIForm;
class UITextLabel;

// The page's controls (these are our names)
enum {
    kTerrainPaint = 0xc8,                       // the tool that paints ground
    kTerrainPreview = 0xc9,                     // the ground that is chosen, in its colours
    kTerrainBulldozer = 0xca,                   // the tool that clears units away
    kTerrainTypeLabel = 0xcb,
    kTerrainTypes = 0xcc,
    kTerrainWorld = 0xcd,
    kTerrainColorLabel = 0xce,
    kTerrainColorList = 0xcf
};

// A line of the list of grounds (the fields' names are ours)
struct EESEUITTData {
    EESEUITTData()
    {
        mColors = 0;
        mTexture = NULL;
    }

    UWideString mText;                          // 0
    GETexture *mTexture;                        // 14 or NULL
    U32 mColors;                                // 18 the line of the colours' list that goes with it
};

ASSERT_SIZE(EESEUITTData, 0x1c);

// The list of grounds, with a picture before each
class EESEUITerrainTypeLB : public UIListBox<EESEUITTData> {
public:
    EESEUITerrainTypeLB(U32 id, GEFont *font, std::vector<EESEUITTData> &lines, const GERectangle &rectangle,
                        UIForm *form, U32 index, U32 borderThickness);
    virtual ~EESEUITerrainTypeLB();

    virtual S32 CopyData();
    virtual S32 DrawPolygons();
    virtual S32 DrawText();

    void FUN_0059b04f(GETexture *texture, U32 index);
    GEText *GetGEText() const { return mText; }         // (our name)

private:
    GEText *mText;                              // 134 (these are our names)
    GEText *mCopiedText;                        // 138
    GEBitmap *mBitmap;                          // 13c
    bool mHasSelectionFrame;                    // 140 drawn here, for the pictures would cover the list's
};

ASSERT_SIZE(EESEUITerrainTypeLB, 0x144);

// The list of colours: each line has a ground's, side by side
class EESEUITerrainColorLB : public UIListBox<std::vector<GEColor> > {
public:
    EESEUITerrainColorLB(U32 id, std::vector<std::vector<GEColor> > &lines, const GERectangle &rectangle,
                         UIForm *form, U32 index, U32 borderThickness)
        : UIListBox<std::vector<GEColor> >(id, lines, 16, false, rectangle, form, index, borderThickness)
    {
    }
    virtual ~EESEUITerrainColorLB() {}

    virtual S32 CopyData();
    virtual S32 DrawPolygons();
};

ASSERT_SIZE(EESEUITerrainColorLB, 0x134);

class EEUIETerrainTypeChange : public UIEvent {
public:
    EEUIETerrainTypeChange(EEUIFSETerrain *page) { mPage = page; }
    virtual ~EEUIETerrainTypeChange() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);

private:
    EEUIFSETerrain *mPage;                      // c (our name)
};

ASSERT_SIZE(EEUIETerrainTypeChange, 0x10);

class EEUIETerrainColorChange : public UIEvent {
public:
    virtual ~EEUIETerrainColorChange() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIETerrainColorChange, 0xc);

// The button of one of the two tools
class EEUIFSETRBPaintType : public UIRadioButton {
public:
    EEUIFSETRBPaintType(U32 id, const UWideString &text, const GE2DPoint &location, GEFont *font, UIForm *form,
                        U32 index, bool isChecked);
    virtual ~EEUIFSETRBPaintType() {}

    virtual void Check();                       // the lists are there for the ground's only
};

ASSERT_SIZE(EEUIFSETRBPaintType, 0x114);

// The part of the screen with the world
class EEUIFSETerrainPaint : public EEUIFSEPaint {
public:
    EEUIFSETerrainPaint(EEAScroll *scroll, Class_005900bb *brush, U32 id, const GE2DPoint &location, U32 width,
                        U32 height, UIForm *form, U32 index, EEUIFSETerrain *page)
        : EEUIFSEPaint(scroll, brush, id, location, width, height, form, index), mPage(page)
    {
        mIsBetween = true;
    }
    virtual ~EEUIFSETerrainPaint() {}

protected:
    virtual EESEAPaint *FUN_0059428d();

private:
    EEUIFSETerrain *mPage;                      // bc (our name)
};

ASSERT_SIZE(EEUIFSETerrainPaint, 0xc0);

class EEUIFSETerrain : public EEUIFSEMainGroup {
public:
    EEUIFSETerrain(EEAScroll *scroll, Class_005900bb *brush, U32 &index, UIForm *form, GEFont *font);
    virtual ~EEUIFSETerrain();

    virtual void FUN_0058b9f4();
    virtual void FUN_0058bd25();
    virtual void FUN_0058bf37();
    virtual void FUN_0058c4f1(const GE2DPoint &mouse);

    void FUN_0059c894(U32 terrain);             // loads the one that is chosen now, and lets go of the other
    const std::vector<EETerrainTable *> &GetTerrains() const { return mTerrains; }      // these two (our names)
    const std::vector<EETerrainTypeTable *> &GetColorSets() const { return mColorSets; }

private:
    std::vector<EETerrainTable *> mTerrains;    // 4  the lines of the lists (these two are our names)
    std::vector<EETerrainTypeTable *> mColorSets;       // 14
    EEUIFSETRBPaintType *mPaint;                // 24 (these are our names)
    EEUIFSETRBPaintType *mBulldozer;            // 28
    EEUIFSETerrainPaint *mWorld;                // 2c
    UITextLabel *mTypeLabel;                    // 30
    UITextLabel *mColorLabel;                   // 34
    EESEUITerrainTypeLB *mTerrainType;          // 38
    EESEUITerrainColorLB *mTerrainColorType;    // 3c
    UIBitmap *mPreview;                         // 40 (these are our names)
    U32 mLoadedTerrain;                         // 44 of mTerrains, or -1
};

ASSERT_SIZE(EEUIFSETerrain, 0x48);

#endif
