// Class_0051ae6a: a list of things that sound, which an option turns on and off
// (the class's name isn't known). It isn't decompiled yet: this is only what the
// world needs of it.
#ifndef EE_CLASS_0051AE6A_H
#define EE_CLASS_0051AE6A_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "EEUnit.h"
#include "EEUnitClass.h"

class EEComplexUnit;
class FSFile;

// What of the things that sound a frame shows: how many of each kind (its class's name isn't
// known)
class Class_0051a4c5 {
public:
    void FUN_0051a4c5(EEComplexUnit *unit);
    void FUN_0051a5d5(EEUnit *unit);            // one that's drawn as a tree is
    void FUN_00506249(EEUnit *unit)
    {
        if (unit->GetClass()->mField_198 == 3)
            FUN_0051a5d5(unit);
    }

    unsigned char mUnknown0[0x54];
};

ASSERT_SIZE(Class_0051a4c5, 0x54);

class Class_0051ae6a {
public:
    void FUN_0051ae6a(bool isOn);
    void FUN_0051a9f0();                        // it stops
    void FUN_0051aef8();                        // stops the sounds
    void FUN_0051adc1();                        // plays what fits what was counted
    bool FUN_00506262() const                   // whether it's time to count again
    {
        return mUnknown58 >= mUnknown5c && mUnknown64 == true && !mUnknown65;
    }
    S32 FUN_0051a74e(FSFile &file);             // reads the ambient sounds
    void FUN_0051af34();                        // and lets go of them
    void FUN_0051af3c();                        // from the start again

    // a frame shows a unit (our names)
    void CountUnit(EEComplexUnit *unit) { mUnknown4.FUN_0051a4c5(unit); }
    void CountSimpleUnit(EEUnit *unit) { mUnknown4.FUN_00506249(unit); }

    unsigned char mUnknown0[4];
    Class_0051a4c5 mUnknown4;                   // 4
    S32 mUnknown58;                             // 58 how many frames since it counted
    S32 mUnknown5c;                             // 5c and when it's to count again
    S32 mUnknown60;                             // 60 so many frames later
    bool mUnknown64;                            // 64 it's on
    bool mUnknown65;                            // 65
};

extern Class_0051ae6a DAT_009174e0;

#endif
