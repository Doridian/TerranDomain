// RTSVisibleMap: what a player has seen of the map, it seems, before RTSMap and the
// tiles did that. All that is left are the names of what it saved.
#include "../lle/UString.h"

class RTSVisibleMap {
private:
    static UString DAT_00913140;
    static UString DAT_00913128;
    static UString DAT_00913118;
    static UString DAT_00913108;
    static UString DAT_009130f8;
    static UString DAT_009130e8;
};

UString RTSVisibleMap::DAT_00913140("RTSVisibleMap-TileHeight");
UString RTSVisibleMap::DAT_00913128("RTSVisibleMap-TileWidth");
UString RTSVisibleMap::DAT_00913118("RTSVisibleMap-TileData");
UString RTSVisibleMap::DAT_00913108("RTSVisibleMap-AllLOS");
UString RTSVisibleMap::DAT_009130f8("RTSVisibleMap-MapCreated");
UString RTSVisibleMap::DAT_009130e8("RTSVisibleMap-NumTilesSaved");
