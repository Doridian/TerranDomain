// The game's integer point and rectangle. Neither has a virtual function, so
// RTTI doesn't name them: they go by the address of their first method here.
#ifndef EE_POINTS_H
#define EE_POINTS_H

#include "../common/Types.h"

class Class_00409914 {      // a point
public:
    S32 FUN_00409914(const Class_00409914 &other) const;    // the distance, squared
    bool FUN_00409931(const Class_00409914 &other) const;   // operator==
    float FUN_0041210d(const Class_00409914 &other) const;  // the distance, squared, as a float
    bool FUN_00417aa4(const Class_00409914 &other) const;   // an order: by y, then x backwards

    S32 x;
    S32 y;
};

class Class_0040ddc6 {      // a rectangle, its edges inside it
public:
    bool FUN_0040ddc6(const Class_00409914 &point) const;   // is the point in it?
    void FUN_0041da0d(S32 amount, bool notNegative);        // grow on every side

    S32 maxY;
    S32 minX;
    S32 maxX;
    S32 minY;
};

#endif
