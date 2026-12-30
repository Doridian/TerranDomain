// The engine's inline functions that the tests call and that clang leaves nothing of in the native
// build, as they are inline everywhere or nobody there needs them: here they have a place and a name.
#define private public
#define protected public
#include "../../src/lle/ESCallerLog.h"
#include "../../src/lle/FSPersistentList.h"
#include "../../src/lle/GE2DPoint.h"
#include "../../src/lle/GELOD.h"
#include "../../src/lle/GEModel.h"
#include "../../src/lle/GEModelManager.h"
#include "../../src/lle/GERhombus.h"
#include "../../src/lle/GETerrainMesh.h"
#include "../../src/lle/GETextureManager.h"
#include "../../src/lle/GEVector.h"
#include "../../src/lle/NESynchronousServer.h"
#include "../../src/lle/U2DConvexHull.h"
#include "../../src/lle/U2DGrahamsAlgorithm.h"
#include "../../src/lle/U2DPolygon.h"
#include "../../src/lle/U2DSparseArray.h"
#include "../../src/lle/U2DSparseArrayPointContainerListHeader.h"
#include "../../src/lle/UList.h"
#undef private
#undef protected

#include <new>

template class U2DPolygon<float>;
template class U2DConvexHull<float>;
template class U2DGrahamsAlgorithm<float>;
template class UList<GELODVertex *>;

// the class is abstract, and the constructor its descendant's calls
struct Server : public NESynchronousServer {
    virtual void DrawDebugInfo(unsigned char, U32, bool, bool) {}
    virtual bool IsClient() { return false; }
    virtual bool IsServer() { return true; }
    virtual void BootPlayer(unsigned char, bool, bool) {}
    virtual bool IsWaiting() { return false; }
    virtual bool IsLoading() { return false; }
    virtual void BeforePause() {}
    virtual void OnReconnectTimeout() {}
    virtual void OnXferStatus(unsigned char &, unsigned char &, U32 &, unsigned char &) {}
    virtual void Unknown17(U32) {}
    virtual void Unknown18() {}
    virtual unsigned char GetFirstFreePlayer() { return 0; }
    virtual bool Unknown20() { return false; }
    virtual UWideString *GetPlayerName(unsigned char) { return 0; }
    virtual unsigned char GetPlayerSlot(unsigned char) { return 0; }
    virtual bool AcceptInput(NEMessage *) { return true; }
    virtual void BeforeInput(NEMessage *) {}
    virtual bool IsPlayerThere(unsigned char) { return false; }
    virtual void OnLaggers(std::vector<unsigned char> &, bool) {}
    virtual void HandleMessage(NEMessage *) {}
};

// what they call has a function of its own, and they themselves stay
#pragma clang optimize off

template <class T>
__attribute__((used)) static void Construct(void *place) { new (place) T; }

template <class T>
__attribute__((used, noinline, optnone)) static void Destroy(T *object) { object->T::~T(); }

template <class T>
__attribute__((used)) static void Copy(void *place, const T &other) { new (place) T(other); }

template <class T>
__attribute__((used)) static void Assign(T &object, const T &other) { object = other; }

template void Construct<U2DConvexHull<float> >(void *);
template void Construct<U2DSparseArrayPointContainer>(void *);
template void Construct<U2DSparseArrayPointContainerListHeader>(void *);
template void Destroy(U2DSparseArrayPointContainer *);
template void Destroy(U2DSparseArrayPointContainerListHeader *);
template void Destroy(GERhombus *);
template void Copy(void *, const ESCallerLog &);
template void Copy(void *, const FSPersistentList &);
template void Copy(void *, const GEModel &);
template void Copy(void *, const GEModelManager &);
template void Copy(void *, const GETextureManager &);
template void Copy(void *, const Server &);
template void Assign(GETerrainMesh &, const GETerrainMesh &);

__attribute__((used)) static float Measure(const GEVector &vector, const GE2DPoint &point)
{
    return vector.GetMagnitude() + point.DistanceTo(point);
}
