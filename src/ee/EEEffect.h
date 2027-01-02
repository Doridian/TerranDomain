// EEEffect: an effect, as smoke or an explosion, drawn by the graphics thread
// (docs/GRAPHICS.md). Most are flat pictures that face the camera: EEEffect2D,
// or models: EEEffect3D. "Empire Earth\Graphics Thread\EEEffect.cpp".
//
// Flat pictures aren't drawn one by one: those of one texture are collected,
// up to 512 of them, and drawn together, in one of two ways: added to what is
// behind them, or in front of it as opaque as they are.
#ifndef EE_EEEFFECT_H
#define EE_EEEFFECT_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/ErrorSystem.h"
#include "../lle/URandom.h"
#include "../lle/UReferenceCounter.h"
#include "../lle/UString.h"
#include "../lle/GE3DPoint.h"
#include "../lle/GETextureOrder.h"

#include <deque>
#include <map>

class EEGraphicEffect;
class EEGraphicObject;
class EEUnit;
class FSFile;
class GEColor;
class GEModel;
class GEPolygonArray;
class GETexture;
class GETransformation;
class GEVertexArray;

const S32 kEffectNotSeen = 10;                      // what FUN_004f8512 gives for one that isn't to be drawn (our name)
const S32 kEffectIsOver = 7;                        // Slot4c: EEEffectManager ends it (our name)
#define kPi 3.1415927f                              // (our names)
#define kTwoPi 6.2831855f
const U32 kPicturesTogether = 512;                  // that are drawn at once

class GETextureCoordinate;

class EEEffect : public UReferenceCounter {
public:
    // those of one texture are drawn together (our name)
    typedef std::map<GETexture *, std::deque<EEEffect *> BY_TEXTURE> List;

    // flat pictures of one texture that wait to be drawn (our name)
    struct Pictures {
        GEVertexArray *mVertices;                   // four each
        GETexture *mTexture;
        float mAlphaReference;                      // the least that any of them needs
        U32 mVertexCount;
    };

    EEEffect(EEUnit *unit, EEGraphicEffect *effect, U32 kind, bool keepsUnit);
    EEEffect(U32 kind, bool keepsUnit)                // for the pool, or to be loaded: nothing else is set
    {
        mKind = kind;
        mKeepsUnit = keepsUnit;
        mIsSaved = true;
        mIsForPlayer = false;
        mPlayer = 0;
    }
    virtual ~EEEffect();
    virtual void FUN_004f8dc6(bool used);           // references its graphics
    // before, and in place of, what EEROTerrain, EEROUnits and EEROWater draw
    virtual S32 Slot08() { return keseOK; }
    virtual S32 Slot0c() { return keseOK; }
    virtual S32 Slot10() { return keseOK; }
    virtual S32 Slot14() { return keseOK; }
    virtual S32 Slot18() { return keseOK; }         // draws it, with the water
    virtual void FUN_004f9a31();                    // lets go of its graphics
    virtual void FUN_004f9a02(EEUnit *unit, EEUnit *other);     // another in the place of a unit
    virtual S32 FUN_004f8512(List *lists);          // adds it to the lists it's drawn with; 0 when it did
    virtual void FUN_004f8b6c();                    // clears it, for the pool
    virtual void Slot2c() = 0;                      // copies what it needs from the world
    virtual S32 Slot30() = 0;                       // starts it
    virtual void FUN_004d84a5() { Dereference(); }  // the last reference is gone: back to the pool
    virtual S32 FUN_004f8d38(U32 major, U32 minor, FSFile *file);       // loads it
    virtual S32 FUN_004f9733();            // after loading everything
    virtual S32 FUN_004f97bc(U32 major, U32 minor, FSFile *file);       // saves it
    virtual void FUN_004f9927(const GETransformation &transformation);  // it's there now
    virtual void FUN_004f984d(const GE3DPoint &location);
    virtual S32 Slot4c() = 0;                       // what became of it in this tick; 7: it's over
    virtual void FUN_004d84ab(S32 left, S32 top, S32 right, S32 bottom) {}        // the ground there has changed

    // drops a reference; the last one gives it back to its pool
    void FUN_004fcad3()
    {
        if (GetReferenceCount() > 1)
            Dereference();
        else
            FUN_004d84a5();
    }

    const GE3DPoint &FUN_004f8464() const;          // where its unit is
    EEGraphicObject *FUN_004f8ca7() const;          // its graphic, or one at random of its set
    void FUN_004f8cb7(EEUnit *unit, EEGraphicEffect *effect, bool keepsUnit);   // starts one from the pool
    void FUN_004f8cf8(bool keepsUnit);              // the same, to be loaded
    void FUN_004f8d0b();

    U32 GetID() const { return mID; }               // (our name)
    void SetForPlayer(U32 player)                   // (our name) only he sees it, and it isn't saved
    {
        mIsForPlayer = true;
        mPlayer = player;
        mIsSaved = false;
    }

    static void FUN_004f83a7();                     // makes what the pictures are collected in
    static void FUN_004f8b26();                     // and deletes it
    static void FUN_004f8dbc();                     // makes the two planes
    static void FUN_004f9a27();                     // and lets go of them
    static void FUN_004f852a();
    static void FUN_004f8827();
    static void FUN_004f8bfb();
    static void FUN_004f8c13();
    static void FUN_004f842f(GETexture *texture);   // starts to collect pictures with a texture
    static void FUN_004f8c2b();                     // lets go of it
    static void FUN_004f9716();                     // draws what was collected
    static void FUN_004f9569();                     // the one kind,
    static void FUN_004f9658();                     // and the other
    static KEPT FUN_004f8dd9(const GE3DPoint &point, U32 fog);        // how much of it is left in the fog

    // a picture that faces the camera, added to what is behind it
    static void FUN_004f8e65(const GE3DPoint &location, const GEColor &color, float roll, float size, float opacity,
                             float brightness, float alphaReference);
    // one that lies on the ground
    static void FUN_004f90d9(const GE3DPoint &location, const GEColor &color, float yaw, float size, float opacity,
                             float brightness, float alphaReference);
    // and one that faces the camera
    static void FUN_004f931c(const GE3DPoint &location, const GEColor &color, float roll, float size, float opacity,
                             float brightness, float alphaReference);

#ifdef PORT
    // an upright one between two places, for The Art of Conquest (aoc:00503ac8, our name)
    static void AddWall(const GE3DPoint &from, const GE3DPoint &to, float height, const GEColor &color,
                        const GETextureCoordinate &corner, const GETextureCoordinate &size, float opacity,
                        float alphaReference);
    // FUN_004f90d9's with an opacity for each corner: top left, and on clockwise. aoc:00503634
    static void AddFading(const GE3DPoint &location, const GEColor &color, float size, const float opacities[4],
                          float brightness, float alphaReference);
#endif

    static KEPT FUN_004f8c48(float low, float high);           // random numbers: not the world's, as each player
    static S32 FUN_004f8c62(S32 low, S32 high);                 // sees others
    static KEPT FUN_004f8c9c();                                // 0 to 1

    union {
        EEUnit *mUnit;                              // 8  what it's at, referenced; NULL without
        U32 mUnitID;                                //    while it's loaded, -1 without
    };
    EEGraphicEffect *mEffect;                       // c  referenced
    EEEffect *mNext;                                // 10 in EEEffectManager's list
    EEEffect *mPrevious;                            // 14
    U32 mKind;                                      // 18 which class it is: as its EEGraphicEffect's mField_6c (our name)
    U32 mID;                                        // 1c its number in EEEffectManager
    U32 mPlayer;                                    // 20 the number of the player it's for,
    S32 mRegionX;                                   // 24 of the map's mEffectRegions, -1 for none
    S32 mRegionY;                                   // 28
    bool mKeepsUnit;                                // 2c stays with its unit when that becomes another (our name)
    bool mIsForPlayer;                              // 2d and whether only he sees it (our name)
    bool mIsSaved;                                  // 2e (our name)

    static GEModel *DAT_008d2664;                   // squares of 1: flat,
    static GEModel *DAT_008d2668;                   // and upright

private:
    static Pictures DAT_008d2618;                   // in front of what's behind them
    static Pictures DAT_008d2628;                   // added to it
    static URandomIntegers DAT_008d2638;
    static UString DAT_008d2650;
    static GEPolygonArray *DAT_008d2660;            // two triangles for each four vertices
    static const U32 DAT_0082c15c;                  // no number: 0
};

ASSERT_SIZE(EEEffect, 0x30);

// What isn't lit by the renderer's fog: how much of it is left in the fog, 1 to
// 0, when fog is 1. It turns the renderer's fog off then, and leaves it off
void FUN_0050fb71(const GE3DPoint &point, U32 fog, float &left);

#endif
