#include "NEProtocolConfiguration.h"

#include "ErrorSystem.h"
#include "FSFileSpec.h"

NEProtocolConfiguration::NEProtocolConfiguration()
{
    mProtocolType = 0;
    mParameterCount = 0;
    mParameters = NULL;
}

NEProtocolConfiguration::NEProtocolConfiguration(U32 parameterCount, U32 protocolType)
{
    mProtocolType = protocolType;
    mParameterCount = parameterCount;
    mParameters = new Parameter[parameterCount];
}

NEProtocolConfiguration::NEProtocolConfiguration(const NEProtocolConfiguration &other)
{
    mProtocolType = other.mProtocolType;
    mParameterCount = other.mParameterCount;
    U32 count = mParameterCount;
    mParameters = new Parameter[count];
    for (U32 i = 0; i < count; i++) {
        delete[] mParameters[i].mDiscreteNames;
        mParameters[i].mDiscreteNames = NULL;
        mParameters[i].mIsDiscrete = other.mParameters[i].mIsDiscrete;
        mParameters[i].mName = other.mParameters[i].mName;
        if (mParameters[i].mIsDiscrete) {
            U32 values = other.mParameters[i].mDiscreteCount;
            mParameters[i].mDiscreteCount = values;
            mParameters[i].mDiscreteValue = other.mParameters[i].mDiscreteValue;
            UString::SetDefaultAllocationLength(64);
            UString *names = new UString[values];
            mParameters[i].mDiscreteNames = names;
            const UString *otherNames = other.mParameters[i].mDiscreteNames;
            for (U32 j = 0; j < values; j++)
                names[j] = otherNames[j];
        } else {
            mParameters[i].mValue = other.mParameters[i].mValue;
            mParameters[i].mDiscreteCount = 0;
            mParameters[i].mDiscreteValue = 0;
        }
    }
}

NEProtocolConfiguration::~NEProtocolConfiguration()
{
    for (U32 i = 0; i < mParameterCount; i++)
        delete[] mParameters[i].mDiscreteNames;
    delete[] mParameters;
}

S32 NEProtocolConfiguration::GetParameterDiscreteValue(U32 index, U32 &value) const
{
    if (index < mParameterCount) {
        if (mParameters[index].mIsDiscrete) {
            value = mParameters[index].mDiscreteValue;
            return keseOK;
        }
        return kErrorFailed;
    }
    return kErrorOutOfRange;
}

S32 NEProtocolConfiguration::GetParameterDiscreteValueCount(U32 index, U32 &count) const
{
    if (index < mParameterCount) {
        if (mParameters[index].mIsDiscrete) {
            count = mParameters[index].mDiscreteCount;
            return keseOK;
        }
        return kErrorFailed;
    }
    return kErrorOutOfRange;
}

S32 NEProtocolConfiguration::GetParameterDiscreteValueName(U32 index, U32 value, UString &name) const
{
    if (index < mParameterCount) {
        if (mParameters[index].mIsDiscrete && value < mParameters[index].mDiscreteCount) {
            name = mParameters[index].mDiscreteNames[value];
            return keseOK;
        }
        return kErrorFailed;
    }
    return kErrorOutOfRange;
}

S32 NEProtocolConfiguration::GetParameterName(U32 index, UString &name) const
{
    if (index < mParameterCount) {
        name = mParameters[index].mName;
        return keseOK;
    }
    return kErrorOutOfRange;
}

S32 NEProtocolConfiguration::GetParameterValue(U32 index, UString &value) const
{
    if (index < mParameterCount) {
        if (!mParameters[index].mIsDiscrete) {
            value = mParameters[index].mValue;
            return keseOK;
        }
        return kErrorFailed;
    }
    return kErrorOutOfRange;
}

S32 NEProtocolConfiguration::IsParameterDiscrete(U32 index, bool &isDiscrete) const
{
    if (index < mParameterCount) {
        isDiscrete = mParameters[index].mIsDiscrete;
        return keseOK;
    }
    return kErrorOutOfRange;
}

S32 NEProtocolConfiguration::Load(FSFileSpec &file)
{
    S32 result;
    S32 position;
    U32 i;
    for (i = 0; i < mParameterCount; i++) {
        delete[] mParameters[i].mDiscreteNames;
        mParameters[i].mDiscreteNames = NULL;
    }
    delete[] mParameters;
    if (file.GetPosition(position) == keseOK) {
        if (file.Read(mProtocolType) == keseOK && (result = file.Read(mParameterCount)) == keseOK) {
            U32 count = mParameterCount;
            mParameters = new Parameter[count];
            for (i = 0; i < count; i++) {
                Parameter &parameter = mParameters[i];
                if (parameter.mName.Load(file) == keseOK) {
                    if (file.Read(parameter.mIsDiscrete) != keseOK) {
                        result = kErrorFailed;
                        break;
                    }
                    if (parameter.mIsDiscrete) {
                        if (file.Read(parameter.mDiscreteValue) != keseOK) {
                            result = kErrorFailed;
                            break;
                        }
                        result = file.Read(parameter.mDiscreteCount);
                        if (result != keseOK) {
                            result = kErrorFailed;
                            break;
                        }
                        UString::SetDefaultAllocationLength(64);
                        parameter.mDiscreteNames = new UString[parameter.mDiscreteCount];
                        for (U32 j = 0; j < parameter.mDiscreteCount; j++) {
                            result = parameter.mDiscreteNames[j].Load(file);
                            if (result != keseOK) {
                                result = kErrorFailed;
                                break;
                            }
                        }
                        if (result != keseOK)
                            break;
                    } else {
                        result = parameter.mValue.Load(file);
                        if (result != keseOK) {
                            result = kErrorFailed;
                            break;
                        }
                    }
                } else {
                    result = kErrorFailed;
                    break;
                }
            }
        } else {
            result = kErrorFailed;
        }
        if (result != keseOK)
            file.SetPosition(position, kFSFromStart, false);
    } else {
        result = kErrorFailed;
    }
    return result;
}

S32 NEProtocolConfiguration::Save(FSFileSpec &file) const
{
    S32 result;
    S32 position;
    U32 i;
    if (file.GetPosition(position) == keseOK) {
        if (file.Write(mProtocolType) == keseOK && (result = file.Write(mParameterCount)) == keseOK) {
            U32 count = mParameterCount;
            for (i = 0; i < count; i++) {
                Parameter &parameter = mParameters[i];
                if (parameter.mName.Save(file) == keseOK) {
                    if (file.Write(parameter.mIsDiscrete) != keseOK) {
                        result = kErrorFailed;
                        break;
                    }
                    if (parameter.mIsDiscrete) {
                        if (file.Write(parameter.mDiscreteValue) != keseOK) {
                            result = kErrorFailed;
                            break;
                        }
                        result = file.Write(parameter.mDiscreteCount);
                        if (result != keseOK) {
                            result = kErrorFailed;
                            break;
                        }
                        for (U32 j = 0; j < parameter.mDiscreteCount; j++) {
                            result = parameter.mDiscreteNames[j].Save(file);
                            if (result != keseOK) {
                                result = kErrorFailed;
                                break;
                            }
                        }
                        if (result != keseOK)
                            break;
                    } else {
                        result = parameter.mValue.Save(file);
                        if (result != keseOK) {
                            result = kErrorFailed;
                            break;
                        }
                    }
                } else {
                    result = kErrorFailed;
                    break;
                }
            }
        } else {
            result = kErrorFailed;
        }
        if (result != keseOK)
            file.SetPosition(position, kFSFromStart, false);
    } else {
        result = kErrorFailed;
    }
    return result;
}

S32 NEProtocolConfiguration::SetParameterDiscreteValue(U32 index, U32 value)
{
    if (index < mParameterCount) {
        if (mParameters[index].mIsDiscrete) {
            if (value < mParameters[index].mDiscreteCount) {
                mParameters[index].mDiscreteValue = value;
                return keseOK;
            }
        } else {
            return kErrorFailed;
        }
    }
    return kErrorOutOfRange;
}

S32 NEProtocolConfiguration::SetParameterName(U32 index, const UString &name)
{
    if (index < mParameterCount) {
        mParameters[index].mName = name;
        return keseOK;
    }
    return kErrorOutOfRange;
}

S32 NEProtocolConfiguration::SetParameterToArbitrary(U32 index)
{
    if (index < mParameterCount) {
        if (mParameters[index].mIsDiscrete) {
            delete[] mParameters[index].mDiscreteNames;
            mParameters[index].mDiscreteNames = NULL;
            mParameters[index].mDiscreteCount = 0;
            mParameters[index].mDiscreteValue = 0;
            mParameters[index].mIsDiscrete = false;
        }
        return keseOK;
    }
    return kErrorOutOfRange;
}

S32 NEProtocolConfiguration::SetParameterToDiscrete(U32 index, U32 valueCount, UString *names)
{
    if (index < mParameterCount) {
        if (mParameters[index].mIsDiscrete)
            delete[] mParameters[index].mDiscreteNames;
        mParameters[index].mDiscreteCount = valueCount;
        mParameters[index].mDiscreteValue = 0;
        mParameters[index].mIsDiscrete = true;
        UString::SetDefaultAllocationLength(64);
        mParameters[index].mDiscreteNames = new UString[valueCount];
        for (U32 i = 0; i < valueCount; i++)
            mParameters[index].mDiscreteNames[i] = names[i];
        return keseOK;
    }
    return kErrorOutOfRange;
}

S32 NEProtocolConfiguration::SetParameterValue(U32 index, const UString &value)
{
    if (index < mParameterCount) {
        if (!mParameters[index].mIsDiscrete) {
            mParameters[index].mValue = value;
            return keseOK;
        }
        return kErrorFailed;
    }
    return kErrorOutOfRange;
}
