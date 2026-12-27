// As VectorInstances.cpp, for the type that is DX7Rasterizer's own.
#ifndef PORT
#undef DINKUM_INLINE_DEEPER
#define DINKUM_MADE_IN_PLACE

#include "DX7Rasterizer.h"

#include <vector>

struct DeviceVectorInstances {
    typedef std::vector<DX7Rasterizer::Device *> Devices;
    typedef void (Devices::*PushBack)(DX7Rasterizer::Device *const &);
    typedef void (Devices::*Clear)();
    static PushBack sPushBack;
    static Clear sClear;
};
DeviceVectorInstances::PushBack DeviceVectorInstances::sPushBack = &DeviceVectorInstances::Devices::push_back;
DeviceVectorInstances::Clear DeviceVectorInstances::sClear = &DeviceVectorInstances::Devices::clear;

#endif
