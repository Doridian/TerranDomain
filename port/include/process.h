// The C runtime's threads. See windows.h.
#ifndef TD_PROCESS_H
#define TD_PROCESS_H

extern "C" {
//: threads and locks
uintptr_t _beginthreadex(void *, unsigned int stack, unsigned int (*run)(void *), void *what, unsigned int flags,
                         unsigned int *id);
void _endthreadex(unsigned int code);
}

#endif
