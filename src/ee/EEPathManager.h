// EEPathManager: the searches for ways, a few steps of them each tick.
// docs/PATHFINDING.md.
#ifndef EE_EEPATHMANAGER_H
#define EE_EEPATHMANAGER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/U2DPoint.h"
#include "../lle/U2DRectangle.h"
#include "../lle/UMemoryPool.h"
#include "EEPathManagerNode.h"

#include <deque>
#include <map>
#include <stdio.h>
#include <vector>

class EEAIAStarBoundedPathGoal;
class EEAIAStarBoundedStorage;
class EEAIAStarGraphStorage;
class EEAIAStarPathfindingGoal;
class EEAIAStarPathGraphGoal;
class EEAIAStarStorage;
class EEAIBoundedPathGoalModifierBase;
class EEAIGraphPathGoalModifierBase;
class EEAIPathSubSector;
class RTSMap;
class EEAutoPathRequest;
class EEComplexUnit;
class EEMap;
class GE3DPoint;
class RTSTile;
struct EEWaypoint;
struct Passable_0061e60c;

template <class TStorage, class TGoal, class TMap> class EEAIAStarMachine;
template <class TStorage, class TGoal, class TNode> class EEAIAStarGraphMachine;

typedef EEAIAStarMachine<EEAIAStarStorage, EEAIAStarPathfindingGoal, EEMap> TileMachine;                // (our names)
typedef EEAIAStarMachine<EEAIAStarBoundedStorage, EEAIAStarBoundedPathGoal, EEMap> BoundedMachine;
typedef EEAIAStarGraphMachine<EEAIAStarGraphStorage, EEAIAStarPathGraphGoal, EEAIPathSubSector> GraphMachine;

// What a search is for: a machine's mID
const U32 kSearchLand = 1;                                      // (our names)
const U32 kSearchWater = 2;                                     // can enter water
#ifdef PORT
const U32 kSearchSpace = 16;                                    // the same in The Art of Conquest's space
#endif
const U32 kSearchBounded = 4;                                   // in a rectangle

// Where a unit was sent
struct UnitDestination_004a41ab {
    UnitDestination_004a41ab()
        : mUnit(0), mTime(0) {}

    U2DPoint<S32> mPlace;
    U32 mUnit;                                                  // its id
    U32 mTime;
};

class EEPathManager {
public:
    typedef std::map<U2DPoint<S32>, U32> DestinationCounts;     // how often it was sent to each place (our name)

    EEPathManager();
    virtual ~EEPathManager();

    void FUN_004a0b53(EEComplexUnit *unit, const U2DPoint<S32> &to);    // logs that a unit is sent somewhere
    void FUN_004a0b92();                                        // deletes the free machines
    void FUN_004a0c11();                                        // drops all searches
    void FUN_004a0c9c();                                        // forgets the counts of destinations
    // how many steps a search may take, by the distance
    void FUN_004a0ce8(GraphMachine *machine, const U2DPoint<S32> &from, const U2DPoint<S32> &to);
    void FUN_004a0e2f(EEAIAStarMachineBase *machine, EEComplexUnit *unit, const U2DPoint<S32> &from, const U2DPoint<S32> &to);
    void FUN_004a0ebc(EEMap *map);                              // makes the machine for searches in a rectangle
    void FUN_004a0f1b(EEComplexUnit *unit);                     // gives up the way over the graph a unit's search is for
    void FUN_004a0f98(EEAutoPathRequest *request);              // that a group's is for
    void FUN_004a1015(EEComplexUnit *unit);                     // gives up a unit's
    void FUN_004a1065(FILE *file);                              // all of it, for the out of sync dump
    GraphMachine *FUN_004a1351(U32 id);                         // a machine
    TileMachine *FUN_004a13ee(U32 id, EEMap *map);
    EEPathManagerNode *FUN_004a14b8();                          // an empty node
    bool FUN_004a14ce(EEComplexUnit *unit);                     // whether a way of the unit's is searched for
    bool FUN_004a151c(EEComplexUnit *unit);                     // whether none waits
    bool FUN_004a156e(EEComplexUnit *unit, U2DPoint<S32> &to);  // false with where to, if a way of the unit's waits
    // searches the graph alone: the result has a reference for the caller
    EEAutoPathRequest *FUN_004a15e7(U32 player, const U2DPoint<S32> &from, const U2DPoint<S32> &to,
                                    const Passable_0061e60c &passable, U32 id, S32 limit,
                                    EEAIGraphPathGoalModifierBase *modifier, bool isInOneTurn);
    // the same for a unit; whether the search goes on
    bool FUN_004a164f(EEComplexUnit *unit, const U2DPoint<S32> &from, const U2DPoint<S32> &to, U32 player, U32 id,
                      S32 limit, EEAIGraphPathGoalModifierBase *modifier, bool isInOneTurn);
    bool FUN_004a1681(EEComplexUnit *unit, const U2DPoint<S32> &from, const U2DPoint<S32> &to, bool &isRunning,
                      U32 player, EEAutoPathRequest *request, U32 id, S32 limit,
                      EEAIGraphPathGoalModifierBase *modifier, bool isInOneTurn);
    // a way in a rectangle, or near where it starts if that is empty; whether it gets there
    bool FUN_004a189c(EEComplexUnit *unit, EEMap *map, const U2DPoint<S32> &from, const U2DPoint<S32> &to,
                      const U2DRectangle<S32> &bounds, std::vector<U2DPoint<S32> > &way, U32 id, S32 limit,
                      EEAIBoundedPathGoalModifierBase *modifier, std::vector<U2DPoint<S32> > *tiles);
    // a unit wants to go somewhere
    void FUN_004a1aff(EEComplexUnit *unit, const U2DPoint<S32> &from, const U2DPoint<S32> &to, bool isInOneTurn,
                      S32 limit, bool withGraph, EEAIGraphPathGoalModifierBase *modifier);
    EEPathManagerNode *FUN_004a1db8(EEComplexUnit *unit);       // the unit's search, or NULL
    // a way around what's near; whether it gets there
    bool FUN_004a1e11(EEComplexUnit *unit, EEMap *map, U32 id, const U2DPoint<S32> &from, const U2DPoint<S32> &to,
                      std::vector<GE3DPoint> &way, S32 distance, S32, bool &);
    static void FUN_004a2034(std::vector<GE3DPoint> &way, const std::deque<EEWaypoint> &waypoints,
                              EEComplexUnit *unit);         // goes on along the waypoints; the unit isn't used
    bool FUN_004a2214(EEComplexUnit *unit, std::vector<GE3DPoint> &way);    // drops what's behind the unit
    void FUN_004a239f(EEComplexUnit *unit, std::vector<GE3DPoint> &way);    // adds the waypoints it still has
    // the first steps of a way, at once; moves to where they lead; whether they're enough
    bool FUN_004a24e1(EEComplexUnit *unit, EEMap *map, U32 id, const U2DPoint<S32> &from, U2DPoint<S32> &to);
    // a search over the graph is done
    bool FUN_004a26e3(EEComplexUnit *unit, EEAutoPathRequest *request, GraphMachine *machine);
    bool FUN_004a2a4c(EEPathManagerNode *node);
    // one over tiles is done
    void FUN_004a2b29(EEPathManagerNode *node);                 // joins the way with those the unit has
    void FUN_004a3136(RTSMap *map);                             // for a new game
    void FUN_004a327e(EEPathManagerNode *node);
    void FUN_004a32c0(EEPathManagerNode *node);                 // takes it as it is
    void FUN_004a332b();                                        // forgets everything, for the next game
    void FUN_004a33bb(GraphMachine *machine);                   // a machine is free
    void FUN_004a3414(EEAIAStarMachineBase *machine);        // a TileMachine
    void FUN_004a3476(EEPathManagerNode *node);                 // so is a node
    void FUN_004a3492(EEComplexUnit *unit);                     // takes a unit's search from the graph's queue
    void FUN_004a351e(EEAutoPathRequest *request);              // gives up a search
    void FUN_004a35aa(EEComplexUnit *unit, bool withGraph);     // takes a unit's search from the queue
    void FUN_004a3641();                                        // changes the graph, when it's time
    void FUN_004a368e();                                        // at the end
    void FUN_004a36f3(bool isPending, bool isUrgent);           // the graph has to change
    bool FUN_004a3757(BoundedMachine *machine, EEComplexUnit *unit, const U2DPoint<S32> &from, const U2DPoint<S32> &to,
                      S32 limit);
    // the way with another instead of its last count places
    bool FUN_004a37a7(const std::vector<GE3DPoint> &way, const std::vector<GE3DPoint> &other, std::vector<GE3DPoint> &result,
                      S32 count);
    void FUN_004a396b();                                        // a tick
    void FUN_004a399b();                                        // of the searches over the graph
    void FUN_004a3a54();                                        // counts the destinations
    void FUN_004a3e19();                                        // stops the units that were sent to one too often
    void FUN_004a3f1a();                                        // of those over tiles
#ifdef PORT
    // A whole way over the tiles, if the tick has steps left for it and it gets there: from its end, as the machines give it
    bool FindWayAtOnce(EEComplexUnit *unit, const U2DPoint<S32> &from, const U2DPoint<S32> &to, std::vector<GE3DPoint> &way);
    void TakeWay(EEComplexUnit *unit, const U2DPoint<S32> &to, std::vector<GE3DPoint> &way);     // the unit goes along it
    static void Straighten(EEAIAStarPathfindingGoal &goal, std::vector<GE3DPoint> &way);
#endif
    void FUN_004a668a(EEMap *map, U2DPoint<S32> &place);       // moves a place outside the map onto it
    void FUN_005e7c26(const std::pair<U32, U2DPoint<S32> > &destination) { mUnknownac.push_back(destination); }

    UMemoryPool<EEPathManagerNode> mNodes;                      // 4
    std::map<U32, DestinationCounts *> mDestinationCounts;      // 3c  by unit
    std::deque<UnitDestination_004a41ab> mDestinations;         // 48  the last ones, the newest first
    std::deque<EEPathManagerNode *> mSearches;                  // 5c  over tiles, that aren't done
    std::deque<EEPathManagerNode *> mGraphSearches;             // 70  over the graph
    std::deque<TileMachine *> mFreeMachines;                    // 84  35 at most
    std::deque<GraphMachine *> mFreeGraphMachines;              // 98  25 at most
    std::vector<std::pair<U32, U2DPoint<S32> > > mUnknownac;    // ac  units' ids and where to, of a saved game
    BoundedMachine *mBoundedMachine;                            // bc
    U32 mNextCount;                                             // c0  when the destinations are counted
    U32 mNextCheck;                                             // c4  and the units stopped
    S32 mUnknownc8;                                             // c8  how long a way is that is found without the sectors, by the map's size; 5 at first
    U32 mUnknowncc;                                             // cc
    S32 mNextRequest;                                           // d0  the id of the next one
    U32 mChangeTime;                                            // d4  when the graph changes
    bool mIsChangePending;                                      // d8
#ifdef PORT
    S32 mStepsLeft;                                             // in this tick, of searches that are done at once
#endif
};

ASSERT_SIZE(EEPathManager, 0xdc);

extern EEPathManager DAT_00917d00;

#endif
