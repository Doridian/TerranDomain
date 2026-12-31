// The game's window, through SDL3: what happens to it becomes the messages and the input that the game knows.
#ifndef TD_PICTURE_WINDOW_H
#define TD_PICTURE_WINDOW_H

struct WindowOptions {
    int mWidth, mHeight;
    bool mIsFullScreen;
    bool mIsShown;                  // or drawn in memory only
};

// The window, and gRenderDevice on it. False, with the reason on stderr, if there is no such thing. For main()'s thread,
// which the game has to be started from, too.
bool WindowOpen(const WindowOptions &options);

// Plays a file's lines as if somebody sat there, for tests. X and Y are the game's own pixels, which are 800x600 in the
// scenario editor and 1024x768 in the menus, whatever the window has: "wait MILLISECONDS", "move X Y", "click X Y [BUTTON]",
// "down BUTTON", "up BUTTON", "wheel NOTCHES", "key NAME", "hold NAME", "release NAME" (SDL's names of keys),
// "type TEXT", "size W H" of the window, "picture FILE", "speed MILLISECONDS" (says how many frames a second), "quit".
bool WindowPlayScript(const char *file);

#endif
