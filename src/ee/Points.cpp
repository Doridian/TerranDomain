#include "Points.h"

S32 Class_00409914::FUN_00409914(const Class_00409914 &other) const
{
    S32 dy = y - other.y;
    S32 dx = x - other.x;
    return dx * dx + dy * dy;
}

bool Class_00409914::FUN_00409931(const Class_00409914 &other) const
{
    return x == other.x && y == other.y;
}

float Class_00409914::FUN_0041210d(const Class_00409914 &other) const
{
    S32 dy = y - other.y;
    S32 dx = x - other.x;
    return (float)(dx * dx) + (float)(dy * dy);
}

bool Class_00409914::FUN_00417aa4(const Class_00409914 &other) const
{
    return other.y > y || (y == other.y && x > other.x);
}

bool Class_0040ddc6::FUN_0040ddc6(const Class_00409914 &point) const
{
    return point.x >= minX && point.x <= maxX && point.y >= minY && point.y <= maxY;
}

void Class_0040ddc6::FUN_0041da0d(S32 amount, bool notNegative)
{
    minX -= amount;
    minY -= amount;
    maxX += amount;
    maxY += amount;
    if (notNegative) {
        minX = minX > 0 ? minX : 0;
        minY = minY > 0 ? minY : 0;
    }
}
