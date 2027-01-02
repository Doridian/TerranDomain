// EERenderObject: what the game's render objects share: the lists of what is to
// be drawn, made anew for each frame, the light, and helpers for the renderer's
// states. All of it is static (docs/GRAPHICS.md).
// "Empire Earth\Graphics Thread\", after EEMouse.
#ifndef EE_EERENDEROBJECT_H
#define EE_EERENDEROBJECT_H

#include "../common/Types.h"
#include "../lle/GE3DPoint.h"
#include "../lle/GEColor.h"
#include "../lle/GELight.h"
#include "../lle/GETransformation.h"
#include "../lle/GEVector.h"
#include "../lle/GEViewport.h"
#include "../lle/UWideString.h"
#include "EEEffect.h"
#include "RTSRenderObject.h"
#include "../lle/GETextureOrder.h"

#include <map>
#include <set>
#include <vector>

class EEDoppelganger;
class EEGraphicObject;
class EEUnit;
class EEUnitClass;
class GEBitmap;
class GEModel;
class GETexture;
class RTSTile;

#ifdef PORT
const U32 kMaxRenderUnits = 2048;                   // room for a wide picture
const U32 kMaxRenderSimpleObjects = 6144;
#else
const U32 kMaxRenderUnits = 512;                    // more aren't drawn
const U32 kMaxRenderSimpleObjects = 1536;
#endif
const U32 kEffectListCount = 5;
const U32 kTimesOfDay = 17;                         // from sunrise to sunrise, each an hour and a half

// EERenderObject::DAT_009128d0. It is never set: always the first
enum {
    kCircleSize = 0,
    kCircleLineOfSight = 1,
    kCircleRange = 2
};

// Which of the lists of effects are drawn when
enum {
    kEffectsWithShadows = 0,
    kEffectsAfterUnits = 1,
    kEffectsWithTerrain = 2,
    kEffectsWithUnits = 3,
    kEffectsWithWater = 4
};

// The types below are without RTTI, and all their names are ours.

// A unit as it's drawn in a frame: a copy, because the next tick may already
// change the unit. Its graphic is referenced, its class stays.
struct RenderUnit {
    GETransformation mTransform;                    // 0
    GEColor mPlayerColor;                           // 40
    GEColor mTint;                                  // 4c
    std::vector<float> mHealth;                     // 58 0 to 1, its own first, then those of the units in it
    std::vector<float> mTurretAngles;               // 68
    std::vector<GEModel *> mTurretModels;           // 78
    std::vector<float> mOrbitalAngles;              // 88
    std::vector<GEModel *> mOrbitalModels;          // 98
    std::vector<float> mWheelAngles;                // a8
    std::vector<GEModel *> mWheelModels;            // b8
    UWideString mName;                              // c8 to be shown over it
    EEUnitClass *mClass;                            // dc
    EEGraphicObject *mGraphic;                      // e0
    EEGraphicObject *mBuildingSite;                 // e4 of what it's built from, while it's built
    float mScale;                                   // e8
    float mUnknownec;                               // ec the class's 464, of the circle around a selected one
    float mUnknownf0;                               // f0 the class's 468 and 46c, of its shadow
    float mUnknownf4;                               // f4
    float mGroundHeight;                            // f8 for its shadow
    float mOpacity;                                 // fc 0 to 1
    float mPower;                                   // 100 0 to 1, for a second bar; -1 without
    float mFrameFraction;                           // 104 how far it is between the two frames
    float mGateOpening;                             // 108
    float mTintShare;                               // 10c
    U32 mType;                                      // 110 the class's 4b4
    U32 mIndex;                                     // 114 and its index
    U32 mFamily;                                    // 118 and family
    U32 mState;                                     // 11c of its script
    S32 mTechnology;                                // 120 that it makes, kNoTechnology for none
    U32 mAnimation;                                 // 124
    S32 mSize;                                      // 128 in tiles
    S32 mFrame;                                     // 12c
    S32 mNextFrame;                                 // 130
    U32 mUnknown134;                                // 134
    U32 mID;                                        // 138 the unit's
    U32 mPlayer;                                    // 13c its number
    U32 mMorale;                                    // 140 how strong the effect on it is
    bool mCanBeThere;                               // 144 of a building being placed
    bool mIsRemembered;                             // 145 what's remembered of it
    bool mHasTint;                                  // 146
    bool mIsGate;                                   // 147 a part that opens
#ifdef PORT
    bool mIsBegun;                                  // (our name) has more than its first hit point
#endif
};

ASSERT_SIZE(RenderUnit, 0x148);

// A tree or the like, which has no parts and always faces the camera
struct RenderSimpleObject {
    GE3DPoint mPosition;                            // 0
    EEGraphicObject *mGraphic;                      // c
    float mScale;                                   // 10
    float mUnknown14;                               // 14 as RenderUnit's ec to f4
    float mUnknown18;                               // 18
    float mUnknown1c;                               // 1c
    float mHealth;                                  // 20
    float mOpacity;                                 // 24
    float mFrameFraction;                           // 28
    U32 mAnimation;                                 // 2c
    S32 mFrame;                                     // 30
    S32 mNextFrame;                                 // 34
    bool mUnknown38;                                // 38 what's remembered of it
};

ASSERT_SIZE(RenderSimpleObject, 0x3c);

const S32 kPlacedTiles = 12;                        // EEGhostUnit's kGhostTiles

// A building that the player is placing, before it's there
struct RenderPlacedBuilding : public RenderUnit {
    float mHeights[kPlacedTiles][kPlacedTiles];     // 148 the ground's, at the corners of its tiles
    bool mIsFree[kPlacedTiles][kPlacedTiles];       // 388 each tile
    S32 mTileX;                                     // 418
    S32 mTileY;                                     // 41c
};

ASSERT_SIZE(RenderPlacedBuilding, 0x420);

// What is drawn in a frame. The maps are by texture, for few changes of it
struct RenderLists {
    typedef std::multimap<GETexture *, RenderUnit * BY_TEXTURE> UnitMap;
    typedef std::multimap<GETexture *, RenderSimpleObject * BY_TEXTURE> SimpleMap;

    RenderLists();
    ~RenderLists() {}

    UnitMap mUnits;                                 // 0
    UnitMap mTransparentUnits;                      // c
    UnitMap mUnitShadows;                           // 18
    SimpleMap mSimpleObjects;                       // 24
    SimpleMap mTransparentSimpleObjects;            // 30
    SimpleMap mSimpleShadows;                       // 3c
    std::vector<RenderPlacedBuilding> mPlacedBuildings;     // 48
    std::vector<RenderUnit *> mSelectedUnits;       // 58
    std::vector<RenderSimpleObject *> mSelectedSimpleObjects;   // 68
    RenderUnit mUnitEntries[kMaxRenderUnits];       // 78
    RenderSimpleObject mSimpleEntries[kMaxRenderSimpleObjects];     // 29078
    RenderUnit *mUnitUnderMouse;                    // 3f878
    RenderSimpleObject *mSimpleUnderMouse;          // 3f87c
    U32 mUnitCount;                                 // 3f880
    U32 mSimpleCount;                               // 3f884
#ifdef PORT
    std::vector<RenderUnit *> mOthersWithBars;      // neither selected nor under the mouse
#endif
};

ASSERT_SIZE(RenderLists, 0x3f888);

// The light of a frame, and other things that go by the clock
struct RenderLight {
    RenderLight();

    GEVector mWind;                                 // 0
    GEColor mTerrainAmbientColor;                   // c
    GEColor mTerrainSunColor;                       // 18
    GEColor mAmbientColor;                          // 24 for units
    GEColor mSunColor;                              // 30
    GEColor mUnlitColor;                            // 3c what all have without the option for light
    GEColor mUnlitHalfColor;                        // 48 half of it
    GEColor mUnlitOtherColor;                       // 54 the same as the first
    float mAmbientIntensity;                        // 60
    float mSunIntensity;                            // 64
    float mTerrainAmbientIntensity;                 // 68
    float mTerrainSunIntensity;                     // 6c
    float mUnknown70;                               // 70 0: how high ships float
    float mTimeOfDay;                               // 74 that it's made for
    float mUnknown78;                               // 78 an angle that turns with the time
    float mUnknown7c;                               // 7c how far the clouds went
    float mUnknown80;                               // 80 and how fast
    float mCameraYaw;                               // 84 what always faces the camera has it
    U32 mTransparency;                              // 88 the option DAT_00918ea8.mValues.mUnknown59c
    bool mUnknown8c;                                // 8c
    bool mHasTimeChanged;                           // 8d
};

ASSERT_SIZE(RenderLight, 0x90);

// A line on the ground. Nothing ever adds one
struct RenderLine {
    std::vector<std::pair<GE3DPoint, float> > mPoints;  // 0
    GETexture *mTexture;                            // 10
    float mWidth;                                   // 14
};

ASSERT_SIZE(RenderLine, 0x18);

// What the lists of a frame are made with
struct RenderFrame {
    EEUnit *mUnitUnderMouse;                        // 0
    float mCameraYaw;                               // 4 less 45 degrees: what always faces the camera has it
    float mFightingUnits;                           // 8 for the music
    U32 mUnknownc;                                  // c the tick it's of
    bool mCountsSounds;                             // 10 what is seen counts for the sounds around
};

ASSERT_SIZE(RenderFrame, 0x14);

class EERenderObject : public RTSRenderObject {
public:
    EERenderObject();
    virtual ~EERenderObject();

    static void FUN_00500379();                     // makes the lists
    static void FUN_00500823(U32 milliseconds);     // moves the bars of a cutscene out in so long
    static void FUN_0050086f(U32 milliseconds);     // and in
    // whether a unit on a tile is seen; one of several tiles only once
    bool FUN_005008b8(EEUnit *unit, RTSTile *tile, std::set<EEUnit *> &seen);
    static void FUN_00500ce6(RenderSimpleObject *entries, U32 &count);      // clears them
    static void FUN_00500d10(RenderUnit *entries, U32 &count);              // and them
    static void FUN_00500db2();                     // and the buildings being placed
    static void FUN_005010a9();                     // lists the effects that can be seen
    void FUN_0050130d();                            // the time, the light and the view of this frame
    void FUN_00501c29();                            // lists the building that is being placed
    // list a tree or the like, and what's remembered of one
    void FUN_00501dff(EEUnit *unit, RenderSimpleObject *object, RenderLists::SimpleMap &objects, RenderFrame &frame);
    static bool FUN_00502200(RTSTile *tile);        // whether the last unit on a tile is such a one
    void FUN_00502224(EEDoppelganger *doppelganger, RenderSimpleObject *object, U32 &count,
                      RenderLists::SimpleMap &objects, U32 most, S32 x, S32 y, RenderFrame &frame);
    // lists a unit or a building
    void FUN_00502622(EEUnit *unit, RenderUnit *object, RenderLists::UnitMap &objects, RenderFrame &frame);
    // list what's remembered of a building or a deposit
    void FUN_005035ad(EEDoppelganger *doppelganger, RenderUnit *object, U32 &count, RenderLists::UnitMap &objects,
                      U32 most, S32 x, S32 y, RenderFrame &frame);
    void FUN_00503a7f();                            // the ground that can be seen
    void FUN_00503b83();                            // lists the units
    static void FUN_005042fe();                     // frees the lists
    static void FUN_00504442(U32 milliseconds);     // fades the light in, in so long
    static void FUN_0050448b(U32 milliseconds);     // and out
    // sets the renderer's fog and light
    bool FUN_005044d7(EEUnit *unit, float &opacity);   // how much of it is seen: whether not all
    static void FUN_005047b2();                     // fog, by the distance
    static void FUN_0050486a();                     // none
    static void FUN_00504881();                     // no light: what's drawn has its own colours
    static void FUN_005048bf();                     // all has the same light
    static void FUN_00504915();
    static void FUN_0050496b();                     // white
    static void FUN_005049d6();                     // the terrain's
    static void FUN_00504a81();                     // of units, but from higher up
    static void FUN_00504ba4();                     // of units
    static void FUN_00504c8b();                     // the same again after another was set
    static void FUN_00504d17();                     // half of it
    static void FUN_00504daf();                     // has the graphics thread draw all the objects
    static void FUN_00504e21();                     // all but the interface

    static RenderLists DAT_008d2cb8;
    static EEEffect::List DAT_008d2c78[kEffectListCount];
    static RenderLight DAT_00912540;
    static U32 DAT_008d29f0;                        // its index in the renderer

    static float DAT_008d2ac4[kTimesOfDay];         // by the time of day: the ambient light's intensity for units,
    static float DAT_008d2b08[kTimesOfDay];         // for the terrain,
    static float DAT_008d2b4c[kTimesOfDay];         // the sun's
    static float DAT_008d2b90;                      // how far the waves on the shore are, 0 to 1

    static float DAT_008a7f68;                      // how bright it is, from 0 to 1,
    static float DAT_008a7f6c;                      // how bright when the fade began,
    static U32 DAT_009128d4;                        // whether it goes out,
    static float DAT_009128d8;                      // its part of a millisecond,
    static float DAT_009128dc;                      // and for how many it goes on
    static U32 DAT_008a7f70;                        // the bars of a cutscene, too: whether they go away,
    static float DAT_008a7f74;                      // 1 without them, 0 with them,
    static float DAT_008a7f78;
    static float DAT_009128e0;
    static float DAT_009128e4;
    static bool DAT_009128ec;                       // they are to be cleared again
    static bool DAT_009128c8;                       // the lists are made
    static GEBitmap *DAT_009128c4;
    static float DAT_009128c0;                      // 1 less the opacity of a cloaked unit that one sees through
    static RenderUnit *DAT_009128a4;                // the unit under the mouse, if it's another player's,
    static UWideString DAT_00912890;                // and that player's name
    static U32 DAT_009128d0;                        // what a selected unit's circle shows: kCircleSize
    static std::vector<RenderLine> DAT_009128b0;
    static U32 DAT_009128f0;                        // the tick of this frame
    static U32 DAT_009128f4;                        // when the music was chosen
    static U32 DAT_009128f8;                        // when the trees moved
    static U32 DAT_009128e8;                        // how far the trees sway, in degrees
};

// variables of EERenderObject.cpp
extern GEViewport DAT_008d2768;    // what this frame shows
extern GEVector DAT_008d2a70;    // where its light goes
extern GEColor DAT_008d2a80;    // the fog's
#ifdef PORT
extern GEColor gSkyColor;       // over the horizon
#endif
extern GEVector DAT_008d2aa0[3];    // the sides whose light all units have
extern GEColor DAT_008d2b98;    // the ambient light's
extern GEColor DAT_008d2ba8[kTimesOfDay];    // the sun's
extern std::vector<U32> DAT_008d2a90;    // the units in the rectangle that is being drawn

ASSERT_SIZE(EERenderObject, 4);

#endif
