// ISDevice: the keyboard or the mouse (lle's exports). Abstract.
#ifndef LLE_ISDEVICE_H
#define LLE_ISDEVICE_H

#include "ISEntity.h"
#include "UString.h"

#include <vector>

class LLE_API ISDevice {
public:
    // an index that's too high gives 0 and kErrorOutOfRange
    virtual S32 GetEntity(U32 index, ISEntity *&entity) const = 0;
    virtual U32 GetEntityCount() const = 0;
    virtual U32 GetFirstDigitalEntity() const = 0;      // the first key or button
    virtual void Refresh() = 0;                         // once a frame
    virtual void Resume() = 0;
    virtual S32 SetMode(U32 mode) = 0;
    virtual void Suspend() = 0;

    static U32 GetCount() { return sDevices.size(); }
    static S32 GetDevice(U32 index, ISDevice *&device);
    const UString &GetName() const { return mName; }
    bool IsSuspended() const { return mIsSuspended; }

protected:
    ISDevice(const UString &name);
    virtual ~ISDevice();

    bool mIsSuspended;
    UString mName;

private:
    static std::vector<ISDevice *> sDevices;
};

ASSERT_SIZE(ISDevice, 0x18);

#endif
