// The members of the library's vectors that are functions of their own in the original, once for each
// type (docs/DECOMPILING.md, "The STL"): those of objects, whose destructors insert calls itself. Those of
// a type that the linker folded with another's aren't here.
#ifndef PORT
#define LLE_EXPORTS_NOTHING
#define DINKUM_BODIES
#define DINKUM_ASSIGN
#define DINKUM_FILL_CALLED
#define DINKUM_DESTROYED_IN_PLACE

#include "../common/Types.h"
#include "ESChecksum.h"
#include "FSFileSpec.h"
#include "GE3DPlane.h"
#include "GE3DPoint.h"
#include "GEBoundingBox.h"
#include "GEFontBitmap.h"
#include "GERectangle.h"
#include "SEConductor.h"
#include "SESoundManager.h"
#include "U2DGrahamsAlgorithm.h"
#include "U2DPoint.h"
#include "UGraph.h"
#include "UString.h"
#include "UWideString.h"

#include "VectorInstances.h"

typedef ESChecksumEntry Item1;
typedef std::vector<Item1> Vector1;

typedef GEFontBitmap::Character Item2;
typedef std::vector<Item2> Vector2;

typedef GE3DPoint Item3;
typedef std::vector<Item3> Vector3;

typedef SEConductor::Entry Item4;
typedef std::vector<Item4> Vector4;

typedef FSFileSpec Item5;
typedef std::vector<Item5> Vector5;

typedef SESoundManager::SampleEntry Item6;
typedef std::vector<Item6> Vector6;

typedef U2DPoint<S32> Item7;
typedef std::vector<Item7> Vector7;

typedef UGraphSeries Item8;
typedef std::vector<Item8> Vector8;

typedef UString Item9;
typedef std::vector<Item9> Vector9;

typedef UWideString Item10;
typedef std::vector<Item10> Vector10;

typedef GERectangle Item11;
typedef std::vector<Item11> Vector11;

typedef GEBoundingBox Item12;
typedef std::vector<Item12> Vector12;

typedef U2DGrahamsAlgorithm<float>::IndexedPoint Item13;
typedef std::vector<Item13> Vector13;

typedef GE3DPlane Item14;
typedef std::vector<Item14> Vector14;

INSERT(1)
INSERT(2)
INSERT(3)
INSERT(4)
INSERT(5)
INSERT(6)
INSERT(7)
INSERT(8)
INSERT(9)
INSERT(10)
INSERT(11)
INSERT(12)
INSERT(13)
INSERT(14)
ASSIGN(1)
ASSIGN(2)
ASSIGN(3)
ASSIGN(4)
ASSIGN(6)
ASSIGN(9)
ASSIGN(10)
ASSIGN(11)
ASSIGN(12)
COPY(1)
COPY(2)
COPY(4)
COPY(6)
COPY(8)
COPY(9)
COPY(10)
COPY(12)
RESERVE(7)

#endif
