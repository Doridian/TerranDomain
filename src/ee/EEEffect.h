// EEEffect: an effect, as smoke or an explosion, drawn by the graphics thread
// (docs/GRAPHICS.md). It isn't decompiled yet: this is only what the render
// objects need of it. "Empire Earth\Graphics Thread\".
#ifndef EE_EEEFFECT_H
#define EE_EEEFFECT_H

#include "../common/Types.h"
#include "../lle/UReferenceCounter.h"

#include <deque>
#include <map>

class GE3DPoint;
class GETexture;

class EEEffect : public UReferenceCounter {
public:
    // those of one texture are drawn together (our name)
    typedef std::map<GETexture *, std::deque<EEEffect *> > List;

    virtual S32 FUN_004f8dc6() = 0;
    // before, and in place of, what EEROTerrain, EEROUnits and EEROWater draw
    virtual void Slot08() = 0;
    virtual void Slot0c() = 0;
    virtual void Slot10() = 0;
    virtual void Slot14() = 0;
    virtual void Slot18() = 0;                      // draws it, with the water
    virtual void FUN_004f9a31() = 0;
    virtual void FUN_004f9a02() = 0;
    virtual S32 FUN_004f8512(List *lists) = 0;      // adds it to the lists it's drawn with; 0 when it did
    virtual void FUN_004f8b6c() = 0;
    virtual void Slot2c() = 0;                      // copies what it needs from the world
    virtual void Slot30() = 0;
    virtual void FUN_004d84a5() = 0;                // the last reference is gone: back to the pool
    virtual void FUN_004f8d38() = 0;
    virtual void FUN_004f9733() = 0;
    virtual void FUN_004f97bc() = 0;
    virtual void FUN_004f9927() = 0;
    virtual void FUN_004f984d() = 0;
    virtual S32 Slot4c() = 0;                       // what became of it in this tick; 7: it's over
    virtual void FUN_004d84ab() = 0;

    unsigned char mUnknown8[0x18];
    U32 mUnknown20;                                 // 20 the number of the player it's for,
    unsigned char mUnknown24[9];
    unsigned char mUnknown2d;                       // 2d and whether only he sees it: 0 all do, 1 he does
    bool mUnknown2e;                                // 2e true

    // drops a reference; the last one gives it back to its pool
    void FUN_004fcad3()
    {
        if (GetReferenceCount() > 1)
            Dereference();
        else
            FUN_004d84a5();
    }

    static void FUN_004f842f(GETexture *texture);   // starts to collect polygons with a texture
    static void FUN_004f8c2b();                     // lets go of it
    static void FUN_004f9716();                     // draws what was collected
};

// What isn't lit by the renderer's fog: how much of it is left in the fog, 1 to
// 0, when fog is 1. It turns the renderer's fog off then, and leaves it off
void FUN_0050fb71(const GE3DPoint &point, U32 fog, float &left);

#endif
