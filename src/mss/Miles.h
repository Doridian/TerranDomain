// What the sound plug-in calls of the Miles Sound System (mss32.dll), declared
// from the calls: the names are its imports', the parameters are what's passed.
// Miles itself is neither here nor needed: the port has another library.
#ifndef MSS_MILES_H
#define MSS_MILES_H

#include "../common/Platform.h"
#include "../common/Types.h"

struct IDirectSound;
struct AILDigitalDriver;        // only Miles knows these two; the names are ours
struct AILSample;

// The numbers of the preferences that are set or read; what they are follows
// from what the plug-in does with them. The names are ours.
enum {
    kAILMixerChannels = 1,
    kAILUseWaveOut = 15,
    kAILFragmentSize = 34,      // in milliseconds
    kAILFragmentCount = 35,
    kAILMixFragmentCount = 42   // how many of them are mixed ahead
};

enum {
    kAILSamplePlaying = 4       // AIL_sample_status's; our name
};

#define AIL_IMPORT extern "C" __declspec(dllimport)

AIL_IMPORT AILSample *__stdcall AIL_allocate_sample_handle(AILDigitalDriver *driver);
AIL_IMPORT void __stdcall AIL_close_digital_driver(AILDigitalDriver *driver);
AIL_IMPORT S32 __stdcall AIL_digital_CPU_percent(AILDigitalDriver *driver);
AIL_IMPORT void __stdcall AIL_end_sample(AILSample *sample);
AIL_IMPORT void *__stdcall AIL_file_read(const char *name, void *to);   // allocates it for 0
AIL_IMPORT U32 __stdcall AIL_file_size(const char *name);
AIL_IMPORT void __stdcall AIL_get_DirectSound_info(AILSample *sample, IDirectSound **directSound, void **buffer);
AIL_IMPORT U32 __stdcall AIL_get_preference(U32 number);
AIL_IMPORT U32 __stdcall AIL_get_timer_highest_delay();
AIL_IMPORT void __stdcall AIL_init_sample(AILSample *sample);
AIL_IMPORT char *__stdcall AIL_last_error();
AIL_IMPORT void *__stdcall AIL_mem_alloc_lock(U32 size);
AIL_IMPORT void __stdcall AIL_mem_free_lock(void *memory);
AIL_IMPORT AILDigitalDriver *__stdcall AIL_open_digital_driver(U32 rate, S32 bits, S32 channels, U32 flags);
AIL_IMPORT void __stdcall AIL_release_sample_handle(AILSample *sample);
AIL_IMPORT U32 __stdcall AIL_sample_granularity(AILSample *sample);
AIL_IMPORT void __stdcall AIL_sample_ms_position(AILSample *sample, S32 *total, S32 *current);
AIL_IMPORT U32 __stdcall AIL_sample_playback_rate(AILSample *sample);
AIL_IMPORT U32 __stdcall AIL_sample_position(AILSample *sample);
AIL_IMPORT U32 __stdcall AIL_sample_status(AILSample *sample);
AIL_IMPORT void __stdcall AIL_serve();
AIL_IMPORT void __stdcall AIL_set_digital_master_volume(AILDigitalDriver *driver, S32 volume);
AIL_IMPORT void __stdcall AIL_set_DirectSound_HWND(AILDigitalDriver *driver, HWND window);
AIL_IMPORT S32 __stdcall AIL_set_named_sample_file(AILSample *sample, const char *name, const void *data, U32 size,
                                                   S32 block);
AIL_IMPORT S32 __stdcall AIL_set_preference(U32 number, S32 value);
AIL_IMPORT void __stdcall AIL_set_redist_directory(const char *directory);
AIL_IMPORT void __stdcall AIL_set_sample_loop_count(AILSample *sample, S32 count);      // 0 for ever
AIL_IMPORT void __stdcall AIL_set_sample_pan(AILSample *sample, S32 pan);               // 0 to 127
AIL_IMPORT void __stdcall AIL_set_sample_playback_rate(AILSample *sample, S32 rate);
AIL_IMPORT void __stdcall AIL_set_sample_position(AILSample *sample, U32 position);
AIL_IMPORT void __stdcall AIL_set_sample_volume(AILSample *sample, S32 volume);         // 0 to 127
AIL_IMPORT void __stdcall AIL_shutdown();
AIL_IMPORT void __stdcall AIL_start_sample(AILSample *sample);
AIL_IMPORT S32 __stdcall AIL_startup();

// From Miles' import library: registers AIL_shutdown with atexit. Our name.
extern "C" S32 RegisterAILShutdown();

#endif
