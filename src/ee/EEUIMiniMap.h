// EEUIMiniMap: the small map of the main form (from RTTI): its two pictures, the four lines around what the camera
// sees, and the flare of the last event. EEMiniMap keeps the pictures (docs/MAP.md, "The small map").
#ifndef EE_EEUIMINIMAP_H
#define EE_EEUIMINIMAP_H

#include "../common/StaticAssert.h"
#include "../lle/GELine.h"
#include "../lle/UIControl.h"

class EEAMiniMap;
class EEMiniMap;
class GEBitmap;

class EEUIMiniMap : public UIControl {
public:
    EEUIMiniMap(const GERectangle &rectangle, UIForm *form, U32 index, U32 id, U32 borderThickness);
    virtual ~EEUIMiniMap();

    virtual S32 CopyData();
    virtual S32 DrawPolygons();

protected:
    virtual S32 MouseLButtonDown();
    virtual S32 MouseLButtonUp();                       // moves the camera there, or places a flare
    virtual S32 MouseMove(const GE2DPoint &location);   // moves the camera
    virtual S32 MouseRButtonDown();                     // sends the selected units there
    virtual S32 MouseRButtonUp();

public:
    virtual void SetLocation(const GE2DPoint &location);

protected:
    virtual void TabbedTo() {}
    virtual void TabbedFrom() {}

public:
    virtual S32 UpdateKeyboard() { return 0; }

    static void FUN_0065e432();                         // makes the pictures
    static void FUN_0065e56c();                         // and drops them
    static void FUN_0065ec44(EEMiniMap *miniMap);       // the map to show, after its size has changed

private:
    void FUN_0065eafa();                                // moves the camera to where the mouse is

    GE2DPoint mOrigin;                          // a0 the pictures' corner: the control's without its border (our name)
    GELine mLines[4];                           // a8 around what the camera sees (our name)
    EEAMiniMap *mAction;                        // d8 the one that every click posts again (our name)
    bool mUnknowndc[4];                         // dc whether each line is drawn: always
    bool mShowsEvent;                           // e0 the flare is drawn (our name)
    bool mIsRed;                                // e1 it blinks: red next, not white (our name)

    static GEBitmap *DAT_009432e0;              // the ground
    static GEBitmap *DAT_009432e4;              // the units and the fog, half as large
    static GEBitmap *DAT_009432e8;              // the flare

    // the name of what is saved
    static GERectangle DAT_009432d0;
};

ASSERT_SIZE(EEUIMiniMap, 0xe4);

#endif
