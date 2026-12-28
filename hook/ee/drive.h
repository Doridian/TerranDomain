// What the replay harness asks of the interface's (docs/INTERFACE.md, hook/ee/drive.cpp).
#ifndef HOOK_EE_DRIVE_H
#define HOOK_EE_DRIVE_H

// Whether the interface is played by a list of steps (TD_STEPS).
bool drive_on();

// How many of so many ticks may pass now: none but those a step asks for. After each lot what the
// computer players and the interface sent has to have come back from the server, whose communications ticks
// are counted by sent and executed.
unsigned drive_ticks(unsigned ticks, unsigned done, unsigned sent, unsigned executed);

// The next order that a step gives by itself, as it goes over the wire, or NULL
unsigned char *drive_order();

void drive_frame();                 // a frame is drawn

unsigned replay_ticks();            // of the simulation, so far (replay.cpp)

#endif
