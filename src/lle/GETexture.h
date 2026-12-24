// GETexture: only what others need of it so far. It isn't decompiled yet: its
// fields and most of its functions are missing (lle's exports).
#ifndef LLE_GETEXTURE_H
#define LLE_GETEXTURE_H

#include "UReferenceCounter.h"

class GETexture : public UReferenceCounter {
public:
    void Dereference();             // takes it out of its manager, too
};

#endif
