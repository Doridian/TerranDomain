// What decodes a film, for RenderMovie: port/film/, where there is FFmpeg. Without it films are over at once.
#ifndef TD_RENDER_FILM_H
#define TD_RENDER_FILM_H

class Film {
public:
    virtual ~Film() {}

    virtual unsigned int GetWidth() const = 0;
    virtual unsigned int GetHeight() const = 0;
    // Decodes the next picture. False at the end.
    virtual bool ReadFrame() = 0;
    // When it's to be seen, in milliseconds from the film's start
    virtual unsigned int GetFrameTime() const = 0;
    // As X8R8G8B8, rows of so many bytes
    virtual void CopyFrame(unsigned char *to, unsigned int bytesPerRow) = 0;
    // The sound begins, or is over
    virtual void StartSound() = 0;
    virtual void Rewind() = 0;
};

extern Film *(*gOpenFilm)(const char *file);        // a path of the system's; NULL if it isn't one

#endif
