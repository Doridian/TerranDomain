// The tiles between two: every pair on a square around one, with the four kinds.
#include "../difftest/Difftest.h"

#include "../../src/lle/U2DPoint.h"

#include <vector>

DIFFTEST(TilesBetween, "FUN_0063379d")
{
    void (*between)(S32, S32, S32, S32, std::vector<U2DPoint<S32> > &, bool, bool);
    S32 at = 0;

    t.Function(between);
    while (t.Case(8000)) {
        std::vector<U2DPoint<S32> > tiles;
        S32 which = at++;
        S32 x = t.Random(0, 50);
        S32 y = t.Random(0, 50);

        if (t.OneIn(2))
            tiles.push_back(U2DPoint<S32>(1, 2));               // goes away
        between(x, y, x + which / 4 % 41 - 20, y + which / 164 % 41 - 20, tiles, (which & 1) != 0, (which & 2) != 0);
        t.Put((U32)tiles.size());
        for (U32 i = 0; i < tiles.size(); i++)
            t.Put(&tiles[i], 8);
    }
}
