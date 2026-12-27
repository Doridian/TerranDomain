// What the library's vectors put copies of an item with, a function of its own in the original, once for
// each type (docs/DECOMPILING.md, "The STL"). It's not in the files of the members that call it: where VC6
// has its body it puts it inline.
#ifndef PORT
#define LLE_EXPORTS_NOTHING
#define DINKUM_FILL_DEFINED

#include "../common/Types.h"
#include "ESChecksum.h"
#include "FSArchive.h"
#include "FSFileSpec.h"
#include "GE3DPlane.h"
#include "GE3DPoint.h"
#include "GEBoundingBox.h"
#include "GEFontBitmap.h"
#include "GEModelLegacy.h"
#include "GERectangle.h"
#include "GETerrainMesh.h"
#include "SEConductor.h"
#include "SESoundManager.h"
#include "U2DGrahamsAlgorithm.h"
#include "U2DPoint.h"
#include "UGraph.h"
#include "UString.h"
#include "UWideString.h"

#include <vector>

// VC6 ignores `template T *std::vector<T>::Fill(T *, size_t, const T &);`, so pointers ask for them. Nothing
// uses the pointers.
struct FillInstances {
    template <class T>
    struct Of {
        typedef T *(std::vector<T>::*Member)(T *, size_t, const T &);
        static Member Get() { return &std::vector<T>::Fill; }
    };
};

FillInstances::Of<ESChecksumEntry>::Member gFill1 = FillInstances::Of<ESChecksumEntry>::Get();
FillInstances::Of<GEFontBitmap::Character>::Member gFill2 = FillInstances::Of<GEFontBitmap::Character>::Get();
FillInstances::Of<GE3DPoint>::Member gFill3 = FillInstances::Of<GE3DPoint>::Get();
FillInstances::Of<SEConductor::Entry>::Member gFill4 = FillInstances::Of<SEConductor::Entry>::Get();
FillInstances::Of<FSFileSpec>::Member gFill5 = FillInstances::Of<FSFileSpec>::Get();
FillInstances::Of<SESoundManager::SampleEntry>::Member gFill6 = FillInstances::Of<SESoundManager::SampleEntry>::Get();
FillInstances::Of<U2DPoint<S32> >::Member gFill7 = FillInstances::Of<U2DPoint<S32> >::Get();
FillInstances::Of<UGraphSeries>::Member gFill8 = FillInstances::Of<UGraphSeries>::Get();
FillInstances::Of<UString>::Member gFill9 = FillInstances::Of<UString>::Get();
FillInstances::Of<UWideString>::Member gFill10 = FillInstances::Of<UWideString>::Get();
FillInstances::Of<GERectangle>::Member gFill11 = FillInstances::Of<GERectangle>::Get();
FillInstances::Of<GEBoundingBox>::Member gFill12 = FillInstances::Of<GEBoundingBox>::Get();
FillInstances::Of<U2DGrahamsAlgorithm<float>::IndexedPoint >::Member gFill13 = FillInstances::Of<U2DGrahamsAlgorithm<float>::IndexedPoint >::Get();
FillInstances::Of<GE3DPlane>::Member gFill14 = FillInstances::Of<GE3DPlane>::Get();
FillInstances::Of<FSArchive>::Member gFill15 = FillInstances::Of<FSArchive>::Get();
FillInstances::Of<GETerrainMesh::GETMMaterial>::Member gFill16 = FillInstances::Of<GETerrainMesh::GETMMaterial>::Get();
FillInstances::Of<std::vector<U32> >::Member gFill17 = FillInstances::Of<std::vector<U32> >::Get();
FillInstances::Of<NewMaterial>::Member gFill18 = FillInstances::Of<NewMaterial>::Get();
FillInstances::Of<std::vector<GEBoundingBox> >::Member gFill19 = FillInstances::Of<std::vector<GEBoundingBox> >::Get();
FillInstances::Of<SplitVertex>::Member gFill20 = FillInstances::Of<SplitVertex>::Get();
FillInstances::Of<MaterialVertices>::Member gFill21 = FillInstances::Of<MaterialVertices>::Get();

#endif
