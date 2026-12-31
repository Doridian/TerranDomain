// EEROUnits: the units, trees and buildings, the circles around those that are
// selected, and the bars and names over them (docs/GRAPHICS.md). What it draws
// is listed by EEROGroundShadows. "Empire Earth\Graphics Thread\EEROUnits.cpp"
#ifndef EE_EEROUNITS_H
#define EE_EEROUNITS_H

#include "EERenderObject.h"

class GELine;
class GEModel;
class GETexture;

const U32 kCircleModelCount = 3;

class EEROUnits : public EERenderObject {
public:
    EEROUnits();
    virtual void FUN_00506fb9();
    virtual void FUN_005067d4();
    virtual void FUN_00508390();
    virtual void FUN_0050dc3a();
    virtual ~EEROUnits();

    static void FUN_0050c1a2();                     // makes the models, textures and bars
    static void FUN_0050dcc0();                     // and frees them

    static GELine *DAT_00912cc8;                    // the grid of a building being placed
    static GETexture *DAT_00912cc4;
    static GETexture *DAT_00912d30;                 // three that the effects of other files use, too
    static GETexture *DAT_00912d34;
    static GETexture *DAT_00912d38;
    static GEModel *DAT_00912d3c;                   // never made
    static GEModel *DAT_00912d40;                   // the ring of morale: eight triangles
    static GEModel *DAT_00912d44[kCircleModelCount];    // circles around selected ones, by their size
    static GETexture *DAT_00912d50;
    static GETexture *DAT_00912d54;

#ifdef PORT
    // Draws what casts shadows, before the frame, if they are the renderer's (../common/Look.h); and what has them on it is
    // drawn between two calls of the second one
    static void DrawShadows();
    static void UseShadows(bool isOn);
    static bool HasShadows();
#endif

    // where a point of the world is on the screen
    static void FUN_0050dd81(const GE3DPoint &point, GE2DPoint &result);

private:
    void FUN_00509d0b();                            // the circles of what flies
    void FUN_00509e00();                            // the rings of morale
    // a bar over a unit, from one end to the share of it in one color, the rest in another
    void FUN_00509fdd(RenderUnit &unit, const GEColor &color, const GEColor &restColor, float share, S32 row);
    void FUN_0050a4a1(RenderPlacedBuilding &building);
    void FUN_0050ac6d();                            // the circles of the others
    void FUN_0050ae59(GETransformation &transformation, RenderSimpleObject &object);    // draws a tree or the like
    void FUN_0050af9b(RenderSimpleObject &object);  // its bar
    void FUN_0050b235(RenderLists::SimpleMap &objects);
    void FUN_0050b348();                            // the circles of trees and the like
    S32 FUN_0050b41f(RenderUnit &unit);             // a unit's bars: how high they are
    void FUN_0050b4ac(RenderUnit &unit);            // draws a unit
    void FUN_0050b9a4(RenderLists::UnitMap &units);
    void FUN_0050bc0b();                            // all bars
    void FUN_0050bd9d(RenderUnit *units, U32 count);    // the names
};

ASSERT_SIZE(EEROUnits, 4);

#endif
