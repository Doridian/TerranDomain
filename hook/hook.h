// What hook.cpp shares with the probes in hook/<module>/ (docs/HOOK.md).
#ifndef HOOK_HOOK_H
#define HOOK_HOOK_H

// One line to the trace, if one is being written (TD_HOOK_TRACE).
void trace_write(const char *line);

// Ends the process at once, with the counts (TD_HOOK_CALLS) as they are now.
void hook_finish();

#endif
