// A sound plug-in's functions by the names that src/lle asks for. A plug-in includes it once, below its own.
static FARPROC Find(const char *name)
{
    static const struct {
        const char *mName;
        FARPROC mFunction;
    } kFunctions[] = {
        { "PIMGetName", (FARPROC)GetPluginName }, { "PIMGetType", (FARPROC)GetPluginType },
        { "PIMIsValid", (FARPROC)IsPluginValid },
#define FUNCTION(name) { "SPIM" #name, (FARPROC)name }
        FUNCTION(ActivateMixer), FUNCTION(CreateChannels), FUNCTION(DeactivateMixer), FUNCTION(DeleteWaveData),
        FUNCTION(DestroyChannels), FUNCTION(DuplicateSample), FUNCTION(GetCPUUsage), FUNCTION(GetChannelCount),
        FUNCTION(GetDirectSoundInterface), FUNCTION(GetHighestTimerDelay), FUNCTION(GetMaximumChannelCount),
        FUNCTION(GetSampleOffset), FUNCTION(GetSamplePlayBackTime), FUNCTION(GetVolume), FUNCTION(InitializeMixer),
        FUNCTION(IsChannelBusyPlaying), FUNCTION(LoadWaveData), FUNCTION(MixAhead), FUNCTION(PlayChannel),
        FUNCTION(ProcessMessage), FUNCTION(SetChannelSample), FUNCTION(SetLatency), FUNCTION(SetSampleLooping),
        FUNCTION(SetSampleOffset), FUNCTION(SetSamplePan), FUNCTION(SetSamplePitch), FUNCTION(SetSampleVolume),
        FUNCTION(SetVolume), FUNCTION(StopAllChannels), FUNCTION(StopChannel)
#undef FUNCTION
    };
    for (const auto &function : kFunctions)
        if (strcmp(function.mName, name) == 0)
            return function.mFunction;
    return NULL;
}
