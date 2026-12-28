// What hook.cpp shares with the probes in hook/<module>/ (docs/HOOK.md).
#ifndef HOOK_HOOK_H
#define HOOK_HOOK_H

// One line to the trace, if one is being written (TD_HOOK_TRACE).
void trace_write(const char *line);

// Ends the process at once, with the counts (TD_HOOK_CALLS) as they are now.
void hook_finish();

// Writes " module:address" of a place in the code, as config/ has it.
void hook_where(char *out, unsigned long address);

// A line to the log.
void hook_log(const char *what, const char *name);

// fill.cpp: nothing without TD_HOOK_FILL; and a module's imports, once it is there
void fill_install();
void fill_attach(void *module);

#endif
