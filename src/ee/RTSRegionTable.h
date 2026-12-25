// RTSRegionTable: the map in squares of so many tiles, and for each what is in
// it. Its name is from RTTI, its members' are ours.
#ifndef EE_RTSREGIONTABLE_H
#define EE_RTSREGIONTABLE_H

#include "../common/Types.h"

#include <vector>

template <class T>
class RTSRegionTable {
public:
    virtual ~RTSRegionTable();

    std::vector<T> *mRegions;                   // 4
    S32 mTilesPerRegion;                        // 8  both ways
    U32 mTilesInRegion;                         // c
    U32 mWidth;                                 // 10 in regions
    U32 mHeight;                                // 14
};

#endif
