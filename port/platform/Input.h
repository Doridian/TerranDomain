// What a window tells the game of the keyboard and the mouse. The game reads it through DirectInput's interfaces
// (Input.cpp) and its window's messages. As long as nobody tells anything, nobody touches them.
#ifndef TD_INPUT_H
#define TD_INPUT_H

#include "Platform.h"

void InputKey(DWORD key, bool isDown);          // one of dinput.h's DIK_
void InputButton(DWORD button, bool isDown);    // left, right, middle, other
void InputWheel(LONG by);                       // 120 for a notch, up
void InputMove(LONG x, LONG y);                 // by how much
void InputReleaseAll();                         // when the window loses the keyboard

// The pointer's place in the game's picture. The game would add up the mouse's movements by its own speed; here the
// pointer is where the system has it, so that it can leave the window. False as long as there is no window.
void InputSetPointer(float x, float y);
bool InputGetPointer(float &x, float &y);
// The game scrolls the map by the mouse's movements, and the pointer has to stay.
void InputHoldPointer(bool isHeld);
bool InputIsPointerHeld();

// Windows.cpp: a message for the game's window, from its own thread; it's gone when the game has none
void PlatformSendToWindow(UINT message, WPARAM first, LPARAM second);

// Called whenever a thread looks for messages, any thread; NULL without a window
extern void (*gPlatformPump)();

#endif
