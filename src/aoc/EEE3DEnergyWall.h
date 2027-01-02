// EEE3DEnergyWall: what shines between the posts of The Art of Conquest's space walls and gates: a
class EEComplexUnit;
// flickering sheet to each neighbour on one side, so that each is drawn once. A class of EE-AOC.exe
// (its RTTI; the addresses are aoc's), which Empire Earth doesn't have: the port's only.
#ifndef AOC_EEE3DENERGYWALL_H
#define AOC_EEE3DENERGYWALL_H

#include "../common/Types.h"
#include "../ee/EEEffect3D.h"
#include "../lle/GE3DPoint.h"
#include "../lle/GEColor.h"
#include "../lle/GETextureCoordinate.h"

const U32 kEffectEnergyWall = 52;                   // the mKind of these (our name)

class EEE3DEnergyWall : public EEEffect3D {
public:
    EEE3DEnergyWall(EEUnit *unit, EEGraphicEffect *effect);         // aoc:004ed649
    EEE3DEnergyWall();                                              // aoc:004ed6eb, to be loaded
    virtual ~EEE3DEnergyWall();                                     // aoc:004ed745
    virtual S32 Slot18();                                           // aoc:004edb6c
    virtual S32 FUN_004f8512(List *lists);                          // aoc:004ed9d0
    virtual void Slot2c() {}
    virtual S32 Slot30();                                           // aoc:004edb58
    virtual S32 FUN_004f8d38(U32 major, U32 minor, FSFile *file);   // aoc:004edce0, 004edd9c
    virtual S32 FUN_004f97bc(U32 major, U32 minor, FSFile *file);   // aoc:004ede8b
    virtual S32 Slot4c();                                           // aoc:004edf19
    virtual bool FUN_004fac04(RTSTile *tile);                       // aoc:004ed98d

private:
    // the unit's own place, those of four neighbours, and, of a gate, the other end's four and that end (our names)
    enum { kFirst = 1, kOther = 5, kEnd = 9, kPointCount = 10 };

    void Place();                                                   // aoc:004ed784
    void FindNeighbours();                                          // aoc:004edf5a
    void FindNeighbours(const GE3DPoint &from, U32 first);          // aoc:004ee00c

    EEGraphicObject *mGraphic;                      // 74 referenced
    float mOpacity;                                 // 7c between posts,
    float mGateOpacity;                             // 80 and in the gate, less when it's open
    GETextureCoordinate mOffset;                    // 84 of the texture, another each time
    bool mIsPlaced;                                 // 8c
    bool mIsRemembered;                             // 8d seen only as remembered: it doesn't flicker
    GEColor mColor;                                 // 90 the player's
    bool mIsGate;                                   // 9c
    GE3DPoint mPoints[kPointCount];                 // a0
    U32 mNeighbours;                                // 118 a bit for each of mPoints that has one
    S32 mNextLook;                                  // 11c ms until it looks for them again
};

void ShowWallEnergy(EEComplexUnit *wall);               // if it's the walls of space. aoc:0064f8c0
void ShowGateEnergy(EEComplexUnit *gate);               // of these, on a gate's first part. aoc:0064f8f9

#endif
