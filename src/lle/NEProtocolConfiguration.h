// NEProtocolConfiguration: a plug-in's settings, a list of named parameters
// (lle's exports). A parameter is any text or one of a few named values.
#ifndef LLE_NEPROTOCOLCONFIGURATION_H
#define LLE_NEPROTOCOLCONFIGURATION_H

#include "../common/StaticAssert.h"
#include "LLEApi.h"
#include "UString.h"

class FSFileSpec;

// The results are kErrorOutOfRange for an index that isn't there and
// kErrorFailed for a parameter of the other kind.
class LLE_API NEProtocolConfiguration {
public:
    NEProtocolConfiguration();
    NEProtocolConfiguration(U32 parameterCount, U32 protocolType);
    // the only way to copy one: operator= is the compiler's
    NEProtocolConfiguration(const NEProtocolConfiguration &other);
    ~NEProtocolConfiguration();

    U32 GetParameterCount() const { return mParameterCount; }
    U32 GetProtocolType() const { return mProtocolType; }

    S32 GetParameterName(U32 index, UString &name) const;
    S32 SetParameterName(U32 index, const UString &name);
    S32 IsParameterDiscrete(U32 index, bool &isDiscrete) const;

    S32 SetParameterToArbitrary(U32 index);
    S32 GetParameterValue(U32 index, UString &value) const;
    S32 SetParameterValue(U32 index, const UString &value);

    S32 SetParameterToDiscrete(U32 index, U32 valueCount, UString *names);
    S32 GetParameterDiscreteValueCount(U32 index, U32 &count) const;
    S32 GetParameterDiscreteValueName(U32 index, U32 value, UString &name) const;
    S32 GetParameterDiscreteValue(U32 index, U32 &value) const;
    S32 SetParameterDiscreteValue(U32 index, U32 value);

    // these give kErrorFailed for any error, and put the file back to where it
    // was. Load leaves what it has read until then
    S32 Load(FSFileSpec &file);
    S32 Save(FSFileSpec &file) const;

private:
    struct Parameter {
        Parameter() : mName((U32)64), mValue((U32)64)
        {
            mDiscreteNames = NULL;
            mDiscreteCount = 0;
            mDiscreteValue = 0;
            mIsDiscrete = false;
        }

        UString *mDiscreteNames;
        UString mName;
        UString mValue;         // when it isn't discrete
        U32 mDiscreteCount;
        U32 mDiscreteValue;     // an index in the names
        bool mIsDiscrete;
    };

    Parameter *mParameters;
    U32 mParameterCount;
    U32 mProtocolType;
};

ASSERT_SIZE(NEProtocolConfiguration, 0xc);

#endif
