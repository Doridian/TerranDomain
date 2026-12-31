// The renderer's device on OpenGL ES 3.0, which is WebGL 2, too, or on OpenGL 3.3, with a window of SDL3's.
#ifndef TD_PICTURE_OPENGL_H
#define TD_PICTURE_OPENGL_H

struct SDL_Window;

// Makes gRenderDevice draw in this window, which has to be made with SDL_WINDOW_OPENGL after OpenGLPrepare(). False,
// with the reason on stderr, if there is no such driver. Where there's no OpenGL ES, OpenGL 3.3 does it as well.
void OpenGLPrepare(bool isES);
bool OpenGLStart(SDL_Window *window);

// Where the picture is in the window, in pixels, as large as fits: it keeps its shape. And the picture's own size.
struct PicturePlace {
    float mLeft, mTop, mWidth, mHeight;
    float mOwnWidth, mOwnHeight;
};

PicturePlace OpenGLGetPlace(SDL_Window *window);

unsigned int OpenGLGetShown();      // how many frames so far

// Waits for the next whole frame and writes it, as a PPM. Not for the thread that draws.
bool OpenGLSavePicture(const char *file);

#endif
