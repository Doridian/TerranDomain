// EEUIFSEMap: the scenario editor's page for a new map, empty or random (from RTTI). The names of the
// fields that the original checks are its own.
#ifndef EE_EEUIFSEMAP_H
#define EE_EEUIFSEMAP_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/GERectangle.h"
#include "../lle/UIEvent.h"
#include "../lle/UIRadioButton.h"
#include "EEUIFSEMainGroup.h"

#include <vector>

class EETerrainTable;
class EEUIFSEMap;
class EEUIFileComboBox;
class GEFont;
class UIComboBox;
class UIEditBox;
class UIForm;
class UITextLabel;

// The page's controls (these are our names)
enum {
    kMapTerrainLabel = 0x64,
    kMapCreate = 0x65,
    kMapWidthLabel = 0x66,
    kMapHeightLabel = 0x67,
    kMapStyleLabel = 0x68,
    kMapTerrain = 0x69,
    kMapStyle = 0x6a,
    kMapWidth = 0x6b,
    kMapHeight = 0x6c,
    kMapSeeded = 0x6d,                          // the three kinds of map
    kMapEmpty = 0x6e,
    kMapRandom = 0x6f,
    kMapSeed = 0x70,
    kMapSeedLabel = 0x71,                       // the seed that the random one got
    kMapRandomSize = 0x72,
    kMapRandomSizeLabel = 0x73,
    kMapElevationMapLabel = 0x74,
    kMapElevationMap = 0x75,
    kMapLandCutoffLabel = 0x76,
    kMapLandHeightLabel = 0x77,
    kMapLandCutoff = 0x78,                      // the greatest number of the elevation map
    kMapLandHeight = 0x79,                      // and how high that is
    kMapWaterCutoffLabel = 0x7a,
    kMapWaterDepthLabel = 0x7b,
    kMapWaterDepth = 0x7c,
    kMapWaterCutoff = 0x7d
};

// The button of one of the kinds of map
class UIRBMap : public UIRadioButton {
public:
    UIRBMap(U32 id, const UWideString &text, GEFont *font, const GE2DPoint &location, U32 height, UIForm *form,
            U32 index, bool isChecked)
        : UIRadioButton(id, text, font, GERectangle(location, 100.0f, height), form, index, 0, false, isChecked, false)
    {
    }
    virtual ~UIRBMap() {}

    virtual void Check();                       // shows its controls
    virtual void FUN_00591811();                // hides those of all kinds
};

ASSERT_SIZE(UIRBMap, 0x114);

// The button that makes the map
class UIBMap : public UIButton {
public:
    UIBMap(U32 id, const GE2DPoint &location, U32 height, UIForm *form, U32 index, EEUIFSEMap *page)
        : UIButton(id, NULL, NULL, NULL, GERectangle(location, 260.0f, height), form, index, 2), mPage(page)
    {
    }
    virtual ~UIBMap() {}

protected:
    virtual void ButtonUp();

private:
    EEUIFSEMap *mPage;                          // 104 (our name)
};

ASSERT_SIZE(UIBMap, 0x108);

// An elevation map is chosen, or none
class EEUIFSEEMapType : public UIEvent {
public:
    EEUIFSEEMapType(EEUIFSEMap *page) : mPage(page) {}
    virtual ~EEUIFSEEMapType() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);

private:
    EEUIFSEMap *mPage;                          // c (our name)
};

ASSERT_SIZE(EEUIFSEEMapType, 0x10);

class EEUIFSEMap : public EEUIFSEMainGroup {
public:
    EEUIFSEMap(U32 &index, UIForm *form, GEFont *font);
    virtual ~EEUIFSEMap();

    virtual void FUN_0058bf37();
    virtual void FUN_0058c4f1(const GE2DPoint &) {}

    void FUN_00593a23();                        // makes the map
    void FUN_00593b92(bool hasElevationMap);    // shows what goes with an elevation map, or with none

private:
    std::vector<EETerrainTable *> mTerrains;    // 4  those to choose from (our name)
    UIButton *mCreateMap;                       // 14
    UITextLabel *mUnknown18;                    // 18 mDefaultTerrain's
    UITextLabel *mRandomMapSizeLabel;           // 1c
    UITextLabel *mUnknown20;                    // 20 mUnknown34's
    UITextLabel *mUnknown24;                    // 24 mUnknown38's
    UITextLabel *mUnknown28;                    // 28 mMapStyle's
    UIComboBox *mDefaultTerrain;                // 2c
    UIComboBox *mMapStyle;                      // 30 the random maps' scripts
    UIComboBox *mUnknown34;                     // 34 the empty map's width
    UIComboBox *mUnknown38;                     // 38 and height
    UIComboBox *mRandomMapSize;                 // 3c
    UIEditBox *mUnknown40;                      // 40 the seed to use
    UITextLabel *mUnknown44;                    // 44 and the one that was used
    EEUIFileComboBox *mUnknown48;               // 48 the elevation maps
    UITextLabel *mElevationFileLabel;           // 4c
    UITextLabel *mWaterDepthLabel;              // 50
    UITextLabel *mWaterCutoffLabel;             // 54
    UITextLabel *mLandHeightLabel;              // 58
    UITextLabel *mLandCutoffLabel;              // 5c
    UIEditBox *mUnknown60;                      // 60 in the order of the labels
    UIEditBox *mUnknown64;                      // 64
    UIEditBox *mUnknown68;                      // 68
    UIEditBox *mUnknown6c;                      // 6c
    UIRBMap *mMap[3];                           // 70 empty, random, random with a seed
};

ASSERT_SIZE(EEUIFSEMap, 0x7c);

#endif
