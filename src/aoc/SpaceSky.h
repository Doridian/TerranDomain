// What is around and under a map with space: two shells of stars (aoc:005126ce, aoc:00513ebd), and the textures of the cliffs
// where the ground ends (aoc:0050ea27). The names are ours.
#ifndef AOC_SPACESKY_H
#define AOC_SPACESKY_H

class SpaceSky {
public:
    static void Update();               // for the map as it is, before it's drawn. It makes the models at first
    static void Draw(unsigned screen, bool hasInner);
    static void Release();
    static void GiveCliffTextures();    // to the map's mesh, if it has none
};

#endif
