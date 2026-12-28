#include "StateHash.h"

#include "../src/ee/EEActiveGroup.h"
#include "../src/ee/EEAirTrafficControl.h"
#include "../src/ee/EEArtificialIntelligence.h"
#include "../src/ee/EECPAttackCommander.h"
#include "../src/ee/EECPAttackGroup.h"
#include "../src/ee/EECPAttackSubGroup.h"
#include "../src/ee/EECPAttackSubGroupUnit.h"
#include "../src/ee/EECPASTargetUnit.h"
#include "../src/ee/EECPBuildManager.h"
#include "../src/ee/EECPCivilizationManager.h"
#include "../src/ee/EECPCombatManager.h"
#include "../src/ee/EECPDefenseCommander.h"
#include "../src/ee/EECPExplorationManager.h"
#include "../src/ee/EECPIArmy.h"
#include "../src/ee/EECPIntelligence.h"
#include "../src/ee/EECPMilitaryAidPackage.h"
#include "../src/ee/EECPPersonnel.h"
#include "../src/ee/EECPResearchManager.h"
#include "../src/ee/EECPResourceCenter.h"
#include "../src/ee/EECPResourceManager.h"
#include "../src/ee/EECPUnitManager.h"
#include "../src/ee/EECPWallManager.h"
#include "../src/ee/EEComplexUnit.h"
#include "../src/ee/EEComputerPlayer.h"
#include "../src/ee/EEFormation.h"
#include "../src/ee/EEHerd.h"
#include "../src/ee/EEPPatrolGroup.h"
#include "../src/ee/EEPhysics.h"
#include "../src/ee/EEPlayer.h"
#include "../src/ee/EESavedGroup.h"
#include "../src/ee/EESelectedGroup.h"
#include "../src/ee/EETechTree.h"
#include "../src/ee/EETown.h"
#include "../src/ee/EEUnitAction.h"
#include "../src/ee/EEUnitClass.h"
#include "../src/ee/EEUnitClassUpgrade.h"
#include "../src/ee/EEUnitGoal.h"
#include "../src/ee/EEWUnitsOffMapInfo.h"
#include "../src/ee/EEWorld.h"
#include "../src/ee/EmpireEarth.h"

#include <string.h>

extern U32 DAT_00919b68;        // messages executed

// Every field of every unit goes through these on every tick: as calls they take half as long again.
#ifdef _MSC_VER
#define ALWAYS_INLINE __forceinline
#else
#define ALWAYS_INLINE inline
#endif

namespace {

StateWriter gWriter;            // while there's a dump
bool gIsWhole;                  // which has every part on every tick
U32 gTick;

class Hash {                    // FNV-1a over 32-bit words
public:
    Hash() : mValue(0x811c9dc5) {}
    ALWAYS_INLINE void Add(U32 word)
    {
        mValue = (mValue ^ word) * 0x01000193;
        mValue ^= mValue >> 15;
    }
    U32 Get() const { return mValue; }

private:
    U32 mValue;
};

// An object's fields: hashed, and written if there's a dump.
class Fields : public Hash {
public:
    Fields(const char *kind, U32 number, const EEPlayer *of = NULL)
    {
        if (gWriter) {
            mUsed = 0;
            Number(gTick, 10);
            Text("\t");
            Text(kind);
            if (of) {
                Text(" of player ");
                Number(of->mPlayerNumber, 10);
            }
            Text("\t");
            Number(number, 10);
        }
    }
    ~Fields()
    {
        if (gWriter) {
            Text("\n");
            gWriter(sLine, mUsed);
        }
    }

    ALWAYS_INLINE void Field(const char *name, U32 value)
    {
        Add(value);
        if (gWriter)
            Write(name, value);
    }
    ALWAYS_INLINE void Field(const char *name, S32 value) { Field(name, (U32)value); }
    void Field(const char *name, U16 value) { Field(name, (U32)value); }
    void Field(const char *name, unsigned char value) { Field(name, (U32)value); }
    ALWAYS_INLINE void Field(const char *name, bool value)        // its byte: one that isn't 0 or 1 was never set
    {
        unsigned char byte;
        memcpy(&byte, &value, 1);
        Field(name, (U32)byte);
    }
    ALWAYS_INLINE void Field(const char *name, const float &value)    // its bits, which the FPU would change if they're no number
    {
        U32 bits;
        memcpy(&bits, &value, 4);
        Field(name, bits);
    }

    // the number of what a pointer leads to: an address is another one in every run
    void Unit(const char *name, const RTSUnit *unit) { Field(name, unit ? unit->mUnitID : 0xffffffff); }
    void Player(const char *name, const RTSPlayer *player) { Field(name, player ? player->mPlayerNumber : 0xff); }

    void Tile(const char *name, const U2DPoint<S32> &tile)
    {
        Field(name, tile.GetX());
        Field(name, tile.GetY());
    }
    void Tile(const char *name, const U2DRectangle<S32> &tiles)
    {
        Field(name, tiles.GetLeft());
        Field(name, tiles.GetTop());
        Field(name, tiles.GetRight());
        Field(name, tiles.GetBottom());
    }
    void Point(const char *name, const GE3DPoint &point)
    {
        Field(name, point.GetX());
        Field(name, point.GetY());
        Field(name, point.GetZ());
    }
    void Place(const char *name, const EECPILocation &place)
    {
        Tile(name, place.mTile);
        Field(name, place.mArea);
        Field(name, place.mKind);
        Field(name, place.mPlayer);
    }

    // lists: how many, and each of them (VC6 wants no reference to const: deque and map have but one iterator)
    template <class List>
    void Count(const char *name, List &list) { Field(name, (U32)list.size()); }
    template <class List>
    void Values(const char *name, List &list)
    {
        Count(name, list);
        for (typename List::iterator each = list.begin(); each != list.end(); ++each)
            Field(name, *each);
    }
    template <class List>
    void Units(const char *name, List &list)
    {
        Count(name, list);
        for (typename List::iterator each = list.begin(); each != list.end(); ++each)
            Unit(name, *each);
    }
    template <class List>
    void Players(const char *name, List &list)
    {
        Count(name, list);
        for (typename List::iterator each = list.begin(); each != list.end(); ++each)
            Player(name, *each);
    }
    template <class List>
    void Tiles(const char *name, List &list)
    {
        Count(name, list);
        for (typename List::iterator each = list.begin(); each != list.end(); ++each)
            Tile(name, *each);
    }
    template <class List>
    void Pairs(const char *name, List &list)
    {
        Count(name, list);
        for (typename List::iterator each = list.begin(); each != list.end(); ++each) {
            Field(name, (*each).first);
            Field(name, (*each).second);
        }
    }
    template <class T>
    void Array(const char *name, T *values, U32 count)
    {
        for (U32 i = 0; i < count; i++)
            Field(name, values[i]);
    }

private:
    void Text(const char *text)
    {
        while (*text)
            sLine[mUsed++] = *text++;
    }
    void Number(U32 value, U32 base)
    {
        char digits[12];
        U32 count = 0;
        do
            digits[count++] = "0123456789abcdef"[value % base];
        while (value /= base);
        while (count)
            sLine[mUsed++] = digits[--count];
    }
    void Write(const char *name, U32 value)
    {
        if (mUsed > sizeof sLine - 0x100) {
            gWriter(sLine, mUsed);
            mUsed = 0;
        }
        Text("\t");
        Text(name);
        Text("=");
        Number(value, 16);
    }

    static U32 mUsed;
    static char sLine[0x4000];
};

U32 Fields::mUsed;
char Fields::sLine[0x4000];

#define FIELD(h, object, name) (h).Field(#name, (object).name)
#define ARRAY(h, object, name, count) (h).Array(#name, (object).name, count)

U32 HashClock(EEPhysics &physics)
{
    Fields h("clock", 0);
    h.Field("mRandom", physics.mRandom.GetSeed());
    FIELD(h, physics, mUnknownb4);
    FIELD(h, physics, mUnknown94);
    FIELD(h, physics, mTickTime);
    return h.Get();
}

U32 HashUnit(EEUnit &unit)
{
    Fields h("unit", unit.GetUnitID());
    // One without a number is out of the world, but still held by somebody; its player may be freed (docs/BUGS.md, ee:0052da13)
    EEPlayer *player = unit.GetUnitID() == 0xffffffff ? NULL : unit.GetPlayer();
    h.Field("player", player ? player->mPlayerNumber : 0xff);
    FIELD(h, unit, mTileX);
    FIELD(h, unit, mTileY);
    FIELD(h, unit, mUnitID);
    h.Field("class", unit.GetClass()->GetIndex());
    FIELD(h, unit, mIsQueuedForDeletion);
    FIELD(h, unit, mHitPoints);
    if (!unit.GetComplexUnit())
        return h.Get();

    EEComplexUnit &u = *unit.GetComplexUnit();
    h.Count("mWaypoints", u.mWaypoints);
    for (std::deque<EEWaypoint>::iterator way = u.mWaypoints.begin(); way != u.mWaypoints.end(); ++way)
        h.Point("mWaypoints", (*way).mLocation);
    h.Field("mUnknownc4.size", u.mUnknownc4.GetCount());
    h.Point("mProjectileStart", u.mProjectileStart);    // the constructor leaves the point after this one, which it
                                                        // guards, as it found it
    for (U32 row = 0; row < 4; row++)
        for (U32 column = 0; column < 4; column++)
            h.Field("mModel.mLocation", u.mModel.GetLocation().GetElement(row, column));
    h.Field("mModel.mScale", u.mModel.GetScale());
    h.Field("mModel.mFrame", u.mModel.GetFrame());
    h.Field("mAngularVelocity.yaw", u.mAngularVelocity.GetYaw());
    h.Field("mAngularVelocity.pitch", u.mAngularVelocity.GetPitch());
    h.Field("mAngularVelocity.roll", u.mAngularVelocity.GetRoll());
    h.Field("mUnknown188.yaw", u.mUnknown188.GetYaw());
    h.Field("mUnknown188.pitch", u.mUnknown188.GetPitch());
    h.Tile("mCollisionTile", u.mCollisionTile);
    h.Field("mActiveGroup", u.mActiveGroup != NULL);
    h.Field("mAction", u.GetState());
    h.Field("mCurrentGoal", u.mCurrentGoal != NULL);
    FIELD(h, u, mCruiseAltitude);
    FIELD(h, u, mUnknown214);
    FIELD(h, u, mUnknown218);
    FIELD(h, u, mUnknown21c);
    FIELD(h, u, mUnknown220);
    FIELD(h, u, mUnknown224);
    FIELD(h, u, mUnknown228);
    FIELD(h, u, mUnknown22c);
    FIELD(h, u, mUnknown230);
    FIELD(h, u, mUnknown234);
    FIELD(h, u, mVelocity);
    FIELD(h, u, mUnknown23c);
    FIELD(h, u, mGrowthRate);
    FIELD(h, u, mUnknown244);
    FIELD(h, u, mCollisionResolutionCount);
    FIELD(h, u, mUnknown24c);
    FIELD(h, u, mUnknown250);
    FIELD(h, u, mUnknown254);
    FIELD(h, u, mUnknown25c);
    FIELD(h, u, mAnimation);
    FIELD(h, u, mCurrentPhysicsAction);
    FIELD(h, u, mCrewHitPoints);
    FIELD(h, u, mUnknown27c);
    FIELD(h, u, mUnknown280);
    FIELD(h, u, mUnknown284);
    FIELD(h, u, mUnknown288);
    FIELD(h, u, mFlightTime);
    FIELD(h, u, mUnknown290);
    FIELD(h, u, mUnknown29c);
    FIELD(h, u, mReloadTime);
    FIELD(h, u, mUnknown2ac);
    FIELD(h, u, mUnknown2b0);
    FIELD(h, u, mUnknown2b4);
    FIELD(h, u, mUnknown2b8);
    FIELD(h, u, mPower);
    FIELD(h, u, mUnknown2d4);
    FIELD(h, u, mUnknown2d8);
    FIELD(h, u, mAmmunition);
    FIELD(h, u, mUnknown2e8);
    FIELD(h, u, mOrbitalCount);
    FIELD(h, u, mUnknown2fc);
    FIELD(h, u, mUnknown300);
    FIELD(h, u, mTimesUpdated);
    FIELD(h, u, mUnknown308);
    FIELD(h, u, mUnknown30c);
    FIELD(h, u, mUnknown310);
    FIELD(h, u, mUnknown314);
    FIELD(h, u, mUnknown318);
    FIELD(h, u, mUnknown31c);
    FIELD(h, u, mUnknown320);
    FIELD(h, u, mUnknown324);
    return h.Get();
}

// --- the players
//
// What a player is, has and wants, and for a computer player all it goes by. Left out: names, pictures and
// sounds, what only its screen shows (the events, the selection before the server has it), what is never
// set, and what the game keeps only to find something else faster.

// Some of it is long and seldom changes: that is hashed every so many ticks, each player on another one.
// A dump has everything, whichever tick it is.
bool IsDue(const EEPlayer &player, U32 period) { return gTick == 1 || (gTick + player.mPlayerNumber * 5) % period == 0; }

// A technology's: researched, obsolete, what of its needs is there.
U32 State(const EETechTreeNode &node)
{
    return (U32)node.mIsResearched | (U32)node.mIsObsolete << 1 | (U32)node.mUnknown06 << 2 | (U32)node.mIsObsoleteInEditor << 3
           | (U32)node.mMet << 8;
}

}

// A friend of the classes that keep something to themselves.
class GameState {
public:
    static U32 HashPlayer(EEPlayer &p);
    static void HashBelongings(EEPlayer &p, Hash &hash);
    static void HashTechnologies(EEPlayer &p, Hash &hash);
    static U32 HashComputerPlayer(EEComputerPlayer &p);
    static void HashManagers(EEPlayer &player, Hash &hash);

private:
    static void AddGroup(Fields &h, EEGroup &group);
    static void AddValue(Fields &h, const char *name, const EEActiveGroupValue &value);
    static void AddTask(Fields &h, const char *name, EECPAGTask &task);
    static void HashAttackGroup(EEComputerPlayer &p, EECPAttackGroup &group, Hash &hash);
    static void HashCivilization(EEComputerPlayer &p, EECPCivilizationManager &m, Hash &hash);
    static void HashCombat(EEComputerPlayer &p, EECPCombatManager &m, Hash &hash);
};

// Every tick. Of the player's own numbers these aren't here: mUnknownae0 and mUnknownae4, from the real clock (a
// sound), and mUnknownb45 and mUnknownb46, which the interface's thread sets (the civilization's form was opened).
U32 GameState::HashPlayer(EEPlayer &p)
{
    Fields h("player", p.mPlayerNumber);
    U32 i;

    h.Units("mToDelete", p.mToDelete);
    h.Units("mWaiting", p.mWaiting);
    for (i = 0; i < (U32)kUnitHashSize; i++)
        h.Field("mHash", p.mHash[i].mCount);
    h.Unit("mFirstUnit", p.mFirstUnit);
    h.Unit("mLastUnit", p.mLastUnit);
    FIELD(h, p, mUniqueID);
    FIELD(h, p, mPlayerNumber);
    FIELD(h, p, mUnitCount);
    FIELD(h, p, mUnknown464);
    FIELD(h, p, mUnknown465);
    FIELD(h, p, mUnknown466);
    FIELD(h, p, mUnknown467);
    h.Units("mUnknown7ec", p.mUnknown7ec);
    h.Pairs("mUnknown7fc", p.mUnknown7fc);
    h.Players("mUnknown824", p.mUnknown824);
    h.Count("mUnknown834", p.mUnknown834);
    h.Count("mActiveGroups", p.mActiveGroups);
    h.Count("mUnknown854", p.mUnknown854);
    h.Players("mAllies", p.mAllies);
    h.Units("mUnknown894", p.mUnknown894);
    h.Units("mUnknown8a4", p.mUnknown8a4.mItems);
    h.Values("mUnknown8e8", p.mUnknown8e8);
    h.Units("mUnknown8f8", p.mUnknown8f8.mItems);
    h.Unit("mUnknown9d8", p.mUnknown9d8);
    h.Units("mSelection", p.mSelection->mUnits);
    h.Field("mCurrentEpoch", p.mTechTree->mCurrentEpoch);
    h.Array("mResources", p.mResources + kFood, kCostCount - kFood);    // the two before are never set
    h.Array("mUnknownab8", p.mUnknownab8[0], 5);
    h.Array("mUnknownab8", p.mUnknownab8[1], 5);
    FIELD(h, p, mUnknown9e0);
    ARRAY(h, p, mIsEnemy, kPlayerCount);
    FIELD(h, p, mUnknowna28);
    FIELD(h, p, mUnknowna2c);
    FIELD(h, p, mUnknowna30);
    FIELD(h, p, mUnknowna34);
    FIELD(h, p, mUnknowna38);
    FIELD(h, p, mUnknowna3c);
    FIELD(h, p, mUnknowna40);
    ARRAY(h, p, mUnknowna44, 10);
    FIELD(h, p, mUnknowna6c);
    ARRAY(h, p, mUnknowna70, kPlayerCount);
    FIELD(h, p, mUnknownab4);
    FIELD(h, p, mUnknownae8);
    FIELD(h, p, mUnknownaec);
    FIELD(h, p, mUnknownb0c);
    FIELD(h, p, mUnknownb10);
    FIELD(h, p, mUnknownb14);
    FIELD(h, p, mUnknownb18);
    FIELD(h, p, mUnknownb1c);
    FIELD(h, p, mUnknownb20);
    FIELD(h, p, mUnknownb24);
    FIELD(h, p, mUnknownb28);
    ARRAY(h, p, mUnknownb2c, kPlayerCount);
    FIELD(h, p, mUnknownb3d);
    FIELD(h, p, mUnknownb3e);
    FIELD(h, p, mUnknownb3f);
    FIELD(h, p, mUnknownb40);
    FIELD(h, p, mUnknownb41);
    FIELD(h, p, mUnknownb42);
    FIELD(h, p, mUnknownb43);
    FIELD(h, p, mUnknownb44);
    FIELD(h, p, mUnknownb47);
    FIELD(h, p, mUnknownb49);
    return h.Get();
}

void GameState::AddGroup(Fields &h, EEGroup &group)
{
    h.Units("mUnits", group.mUnits);
    FIELD(h, group, mUnknown38);
    h.Count("mRequests", group.mRequests);
    h.Field("mFormation", group.mFormation ? (U32)group.mFormation->mKind : 0xffffffff);
    if (group.mFormation) {
        h.Point("mFormation.mLocation", group.mFormation->mLocation);
        h.Field("mFormation.mFacing", group.mFormation->mFacing);
    }
}

void GameState::AddValue(Fields &h, const char *name, const EEActiveGroupValue &value)
{
    h.Field(name, value.mAverage);
    h.Field(name, value.mHighest);
    h.Field(name, value.mLowest);
}

// Every 16 ticks.
void GameState::HashBelongings(EEPlayer &p, Hash &hash)
{
    U32 i;
    {
        Fields h("belongings", 0, &p);
        if (p.mPlayerNumber != 0)       // nature's are all the trees
            for (RTSUnit *unit = p.mFirstUnit; unit; unit = unit->mNext)
                h.Unit("mFirstUnit", unit);
        h.Values("mUnknown468.mBonuses", p.mUnknown468.mBonuses);
        h.Values("mUnknown468.mLater", p.mUnknown468.mLater);
        FIELD(h, p.mUnknown468, mPoints);
        FIELD(h, p.mUnknown468, mAllPoints);
        FIELD(h, p.mUnknown468, mUnknown3c);
        FIELD(h, p.mUnknown468, mIsUnchosen);
        for (i = 0; i < kStatisticCount; i++) {
            EEPlayerStatistic &statistic = p.mStatistics.mStatistics[i];
            FIELD(h, statistic, mHighest);
            FIELD(h, statistic, mIsWhole);
            h.Count("mStatistics", statistic.mValues);
            if (!statistic.mValues.empty()) {
                h.Field("mValue", statistic.mValues.back().mValue);
                h.Field("mTime", statistic.mValues.back().mTime);
            }
        }
        h.Count("mUnknown7bc", p.mUnknown7bc);
        for (i = 0; i < p.mUnknown7bc.size(); i++) {
            EEWUnitsOffMapInfo &gone = *p.mUnknown7bc[i];
            h.Tile("mTile", gone.mTile);
            h.Unit("mUnit", gone.mUnit);
            FIELD(h, gone, mTime);
            FIELD(h, gone, mUnknown14);
        }
        h.Count("mPatrolGroups", p.mPatrolGroups);
        for (i = 0; i < p.mPatrolGroups.size(); i++) {
            EEPPatrolGroup *patrol = p.mPatrolGroups[i];
            if (!patrol)
                continue;
            h.Units("mPoints", patrol->mPoints);
            FIELD(h, *patrol, mID);
            FIELD(h, *patrol, mIsLoop);
            FIELD(h, *patrol, mUnknown1d);
        }
        h.Count("mQueuedImprovements", p.mQueuedImprovements);
        for (std::map<U32, EEQueuedImprovement>::iterator queued = p.mQueuedImprovements.begin();
             queued != p.mQueuedImprovements.end(); ++queued) {
            h.Field("first", (*queued).first);
            h.Field("mUnknown0", (*queued).second.mUnknown0);
            h.Values("mUnknown4", (*queued).second.mUnknown4);
        }
        for (i = 0; i < kSavedGroupCount; i++)
            h.Units("mSavedGroups", p.mSavedGroups[i]->mUnits);
        for (i = 0; i < 2; i++) {
            EEAirTrafficControl &control = *p.mAirTrafficControls[i];
            FIELD(h, control, mUnknown18);
            FIELD(h, control, mUnknown1c);
            h.Count("mAirports", control.mAirports);
            for (U32 j = 0; j < control.mAirports.size(); j++) {
                EEAirport &airport = control.mAirports[j];
                h.Unit("mAirport", airport.mAirport);
                h.Count("mLandings", airport.mLandings);
                h.Count("mTakeoffs", airport.mTakeoffs);
            }
        }
        hash.Add(h.Get());
    }
    for (i = 0; i < p.mTowns.size(); i++) {
        EETown &town = *p.mTowns[i];
        Fields h("town", town.mNumber, &p);
        FIELD(h, town, mID);
        FIELD(h, town, mType);
        h.Field("mTiles", town.mTiles.Size());
        h.Tile("mRegions", town.mRegions);
        FIELD(h, town, mArea);
        FIELD(h, town, mNumber);
        FIELD(h, town, mUnknown78);
        FIELD(h, town, mUnknown7c);
        FIELD(h, town, mUnknown80);
        FIELD(h, town, mUnknown84);
        FIELD(h, town, mUnknown88);
        FIELD(h, town, mUnknown8c);
        FIELD(h, town, mUnknown90);
        FIELD(h, town, mReach);
        FIELD(h, town, mIsNearWater);
        hash.Add(h.Get());
    }
    for (i = 0; i < p.mHerds.size(); i++) {
        EEHerd &herd = *p.mHerds[i];
        Fields h("herd", i, &p);
        h.Field("mTiles", herd.mTiles.Size());
        h.Units("mUnits", herd.mUnits);
        h.Tile("mRange", herd.mRange);
        h.Tile("mTargetTile", herd.mTargetTile);
        h.Unit("mLeader", herd.mLeader);
        h.Unit("mTarget", herd.mTarget);
        FIELD(h, herd, mUnknownb8);
        FIELD(h, herd, mAnimal);
        FIELD(h, herd, mAreaID);
        FIELD(h, herd, mUnknownc4);
        FIELD(h, herd, mUnknownc8);
        FIELD(h, herd, mNextBirth);
        FIELD(h, herd, mNextHunt);
        FIELD(h, herd, mUnknownd4);
        FIELD(h, herd, mUnknownd8);
        FIELD(h, herd, mLandingEnd);
        FIELD(h, herd, mCirclingEnd);
        FIELD(h, herd, mUnknowne4);
        FIELD(h, herd, mReach);
        FIELD(h, herd, mYoungCount);
        FIELD(h, herd, mMostUnits);
        FIELD(h, herd, mContinent);
        FIELD(h, herd, mUnknownf6);
        FIELD(h, herd, mHasYoung);
        FIELD(h, herd, mUnknownf9);
        hash.Add(h.Get());
    }
    for (i = 0; i < p.mUnknown834.size(); i++) {
        EEActiveGroup &group = *p.mUnknown834[i];
        Fields h("group", i, &p);
        AddGroup(h, group);
        h.Field("mGoal", group.mGoal ? (U32)group.mGoal->mKind : 0xffffffff);
        h.Count("mLocations", group.mLocations);
        for (std::map<U32, GE3DPoint>::iterator at = group.mLocations.begin(); at != group.mLocations.end(); ++at) {
            h.Field("first", (*at).first);
            h.Point("second", (*at).second);
        }
        AddValue(h, "mSpeed", group.mSpeed);
        AddValue(h, "mAcceleration", group.mAcceleration);
        AddValue(h, "mMaxAngularVelocity", group.mMaxAngularVelocity);
        AddValue(h, "mAngularAcceleration", group.mAngularAcceleration);
        FIELD(h, group, mUnknown6c);
        FIELD(h, group, mPerSpeed);
        FIELD(h, group, mPerAcceleration);
        FIELD(h, group, mPerMaxAngularVelocity);
        FIELD(h, group, mPerAngularAcceleration);
        FIELD(h, group, mUnknownb0);
        FIELD(h, group, mUnknownb4);
        FIELD(h, group, mUnknownb5);
        FIELD(h, group, mUnknownb6);
        hash.Add(h.Get());
    }
}

// Every 256 ticks: all technologies, and all unit classes as the player has them.
void GameState::HashTechnologies(EEPlayer &p, Hash &hash)
{
    U32 i;
    {
        EETechTree &tree = *p.mTechTree;
        Fields h("technologies", 0, &p);
        FIELD(h, tree, mCurrentEpoch);
        FIELD(h, tree, mStartEpoch);
        FIELD(h, tree, mEndEpoch);
        FIELD(h, tree, mUnknown4f0);
        FIELD(h, tree, mUnknown4f4);
        FIELD(h, tree, mUnknown4fc);
        for (i = 0; i < (U32)kEpochCount; i++) {
            EETechTreeEpoch &epoch = tree.mEpochs[i];
            FIELD(h, epoch, mCurrentSOL);
            FIELD(h, epoch, mUnknown50);
            h.Field("mState", State(epoch));
            h.Count("mTechs", epoch.mTechs);
            for (U32 j = 0; j < epoch.mTechs.size(); j++)
                h.Field("mState", State(epoch.mTechs[j]));
        }
        hash.Add(h.Get());
    }
    for (i = 0; i < p.mUpgrades.size(); i++) {
        if (!p.mUpgrades[i])
            continue;
        EEUnitClassUpgrade &upgrade = *p.mUpgrades[i];
        Fields h("class", i, &p);
        ARRAY(h, upgrade.mImprovement, mLevels, kUpgradeCount);
        FIELD(h, upgrade.mImprovement, mTotal);
        FIELD(h, upgrade, mUnknown84);
        FIELD(h, upgrade, mField_240);
        FIELD(h, upgrade, mConversionPercent);
        FIELD(h, upgrade, mUnknown90);
        FIELD(h, upgrade, mUnknown94);
        FIELD(h, upgrade, mField_e8);
        FIELD(h, upgrade, mRange);
        FIELD(h, upgrade, mAreaEffect);
        FIELD(h, upgrade, mLineOfSight);
        FIELD(h, upgrade, mAcceleration);
        FIELD(h, upgrade, mSpeed);
        FIELD(h, upgrade, mAngularAcceleration);
        FIELD(h, upgrade, mMaxAngularVelocity);
        FIELD(h, upgrade, mTurretMaxAngularVelocity);
        FIELD(h, upgrade, mUnknownbc);
        FIELD(h, upgrade, mUnknownc0);
        FIELD(h, upgrade, mPerAcceleration);
        FIELD(h, upgrade, mPerAngularAcceleration);
        FIELD(h, upgrade, mPerMaxAngularVelocity);
        FIELD(h, upgrade, mPerSpeed);
        FIELD(h, upgrade, mPerTurretMaxAngularVelocity);
        FIELD(h, upgrade, mAttack);
        FIELD(h, upgrade, mLeadership);
        ARRAY(h, upgrade, mArmor, kArmorCount);
        FIELD(h, upgrade, mUnknownf8);
        ARRAY(h, upgrade, mField_2f0, 4);
        FIELD(h, upgrade, mField_350);
        ARRAY(h, upgrade, mTimes, 7);
        FIELD(h, upgrade, mField_38c);
        FIELD(h, upgrade, mFlightTime);
        FIELD(h, upgrade, mWorkRate);
        FIELD(h, upgrade, mReloadTime);
        FIELD(h, upgrade, mMaxObjectsCarried);
        FIELD(h, upgrade, mRepairRate);
        FIELD(h, upgrade, mHitPoints);
        FIELD(h, upgrade, mPower);
        FIELD(h, upgrade, mCarryAmount);
        FIELD(h, upgrade, mHealingPoints);
        FIELD(h, upgrade, mField_219);
        FIELD(h, upgrade, mBuildOnElevation);
        FIELD(h, upgrade, mConvertBuilding);
        FIELD(h, upgrade, mConvertPriest);
        FIELD(h, upgrade, mUnknown160);
        hash.Add(h.Get());
    }
}

// Every tick: its own fields, most of them the numbers it plays by.
U32 GameState::HashComputerPlayer(EEComputerPlayer &p)
{
    Fields h("computer player", p.mPlayerNumber);
    h.Units("mToKill", p.mToKill);
    h.Count("mAreas", p.mAreas);
    FIELD(h, p, mUnknownba0);
    FIELD(h, p, mDifficulty);
    FIELD(h, p, mFavoriteLand);
    FIELD(h, p, mFavoriteNaval);
    FIELD(h, p, mFavoriteAir);
    FIELD(h, p, mUnitCostMedium);
    FIELD(h, p, mComputerVsComputerAggression);
    FIELD(h, p, mCarrierChance);
    FIELD(h, p, mCarrierCapShare);
    FIELD(h, p, mUnknownbc4);
    FIELD(h, p, mUnknownbc8);
    FIELD(h, p, mCounterShare);
    FIELD(h, p, mCounterShareIslands);
    FIELD(h, p, mCounterSpecializedChance);
    FIELD(h, p, mTownGuardShare);
    FIELD(h, p, mCitizenShare);
    FIELD(h, p, mUnknownbe0);
    FIELD(h, p, mUnknownbe4);
    FIELD(h, p, mUnknownbe8);
    FIELD(h, p, mUnknownbec);
    FIELD(h, p, mGuardContinentShare);
    FIELD(h, p, mGuardChokepointAirShare);
    FIELD(h, p, mGuardChokepointShare);
    FIELD(h, p, mGuardHighGroundShare);
    FIELD(h, p, mUnknownc00);
    FIELD(h, p, mUnknownc04);
    FIELD(h, p, mUnknownc08);
    FIELD(h, p, mUnknownc0c);
    FIELD(h, p, mUnknownc10);
    FIELD(h, p, mUnknownc14);
    FIELD(h, p, mUnknownc18);
    FIELD(h, p, mUnknownc1c);
    FIELD(h, p, mUnknownc20);
    FIELD(h, p, mGuardTownShare);
    FIELD(h, p, mUnknownc28);
    FIELD(h, p, mGuardWaterwayShare);
    FIELD(h, p, mHeroChance);
    FIELD(h, p, mHeroCapShare);
    FIELD(h, p, mDefensiveUnitCap);
    FIELD(h, p, mSiegePercentage);
    FIELD(h, p, mAttackResponseRange);
    FIELD(h, p, mUnknownc44);
    FIELD(h, p, mUnknownc48);
    FIELD(h, p, mPriestCapShare);
    FIELD(h, p, mPriestChance);
    FIELD(h, p, mProphetCapShare);
    FIELD(h, p, mProphetChance);
    FIELD(h, p, mUnknownc5c);
    FIELD(h, p, mUnknownc60);
    FIELD(h, p, mUnknownc64);
    FIELD(h, p, mNavalUnitWeight);
    FIELD(h, p, mAirUnitWeight);
    FIELD(h, p, mUnknownc70);
    FIELD(h, p, mAttackFrequencyFactorDeathmatchEasy);
    FIELD(h, p, mAttackFrequencyFactorDeathmatchMedium);
    FIELD(h, p, mAttackFrequencyFactorDeathmatchHard);
    FIELD(h, p, mInitialAttackFactorDeathmatchEasy);
    FIELD(h, p, mInitialAttackFactorDeathmatchMedium);
    FIELD(h, p, mInitialAttackFactorDeathmatchHard);
    FIELD(h, p, mUnknownc90);
    FIELD(h, p, mUnknownc94);
    FIELD(h, p, mUnknownc98);
    FIELD(h, p, mUnknownc9c);
    FIELD(h, p, mUnknownca0);
    FIELD(h, p, mShipsDeathmatchEasy);
    FIELD(h, p, mShipsDeathmatchMedium);
    FIELD(h, p, mShipsDeathmatchHard);
    FIELD(h, p, mShipsEasy);
    FIELD(h, p, mShipsMedium);
    FIELD(h, p, mShipsHard);
    FIELD(h, p, mShipMinutes);
    FIELD(h, p, mAllyAidEasy);
    FIELD(h, p, mAllyAidMedium);
    FIELD(h, p, mAllyAidHard);
    FIELD(h, p, mUnknownccc);
    FIELD(h, p, mCarriersMax);
    FIELD(h, p, mAirExplorers);
    FIELD(h, p, mAttackEnemyChance);
    FIELD(h, p, mAttackClaimResourceChance);
    FIELD(h, p, mAttackRevengeChance);
    FIELD(h, p, mUnknownce4);
    FIELD(h, p, mUnknownce8);
    FIELD(h, p, mAttackFrequencyFactorEasy);
    FIELD(h, p, mAttackFrequencyFactorHard);
    FIELD(h, p, mAttackDelayMax);
    FIELD(h, p, mAttackDelayMin);
    FIELD(h, p, mAttackFrequencyMax);
    FIELD(h, p, mAttackFrequencyMin);
    FIELD(h, p, mUnknownd04);
    FIELD(h, p, mInitialAttackFactorEasy);
    FIELD(h, p, mInitialAttackFactorHard);
    FIELD(h, p, mUnknownd10);
    FIELD(h, p, mUnknownd14);
    FIELD(h, p, mUnknownd18);
    FIELD(h, p, mUnknownd1c);
    FIELD(h, p, mInitialAttackDelayBoundMax);
    FIELD(h, p, mInitialAttackDelayBoundMin);
    FIELD(h, p, mInitialAttackDelayMax);
    FIELD(h, p, mInitialAttackDelayMin);
    FIELD(h, p, mAttackGroupFactorEasy);
    FIELD(h, p, mAttackGroupFactorMedium);
    FIELD(h, p, mAttackGroupFactorHard);
    FIELD(h, p, mLastAttackBuildings);
    FIELD(h, p, mUnknownd40);
    FIELD(h, p, mUnknownd44);
    FIELD(h, p, mUnitCostEasy);
    FIELD(h, p, mUnitCostHard);
    FIELD(h, p, mDefenseGroupSizeMax);
    FIELD(h, p, mDefenseGroupSizeMin);
    FIELD(h, p, mEpochMinutesMax);
    FIELD(h, p, mEpochMinutesMin);
    FIELD(h, p, mEpochFactorEasy);
    FIELD(h, p, mEpochFactorHard);
    FIELD(h, p, mUnknownd68);
    FIELD(h, p, mUnknownd6c);
    FIELD(h, p, mExpansionSecondsEasy);
    FIELD(h, p, mExpansionSecondsMedium);
    FIELD(h, p, mExpansionSecondsHard);
    FIELD(h, p, mHeroesMax);
    FIELD(h, p, mImprovementsPerUnit);
    FIELD(h, p, mImprovedUnits);
    FIELD(h, p, mDefenseReplenishDelayMax);
    FIELD(h, p, mDefenseReplenishDelayMin);
    FIELD(h, p, mLandExplorers);
    FIELD(h, p, mUnknownd94);
    FIELD(h, p, mAntiAirMax);
    FIELD(h, p, mAirportsMax);
    FIELD(h, p, mArcheryRangesMax);
    FIELD(h, p, mBarracksMax);
    FIELD(h, p, mDocksMax);
    FIELD(h, p, mGranariesMax);
    FIELD(h, p, mHospitalsMax);
    FIELD(h, p, mCyberFactoriesMax);
    FIELD(h, p, mCyberLaboratoriesMax);
    FIELD(h, p, mNavalYardsMax);
    FIELD(h, p, mSiegeFactoriesMax);
    FIELD(h, p, mStablesMax);
    FIELD(h, p, mTankFactoriesMax);
    FIELD(h, p, mTemplesMax);
    FIELD(h, p, mTowersMax);
    FIELD(h, p, mUniversitiesMax);
    FIELD(h, p, mMilitaryBuildingsMinEasy);
    FIELD(h, p, mMilitaryBuildingsMinDeathmatchEasy);
    FIELD(h, p, mMilitaryBuildingsMinMedium);
    FIELD(h, p, mMilitaryBuildingsMinDeathmatchMedium);
    FIELD(h, p, mMilitaryBuildingsMinHard);
    FIELD(h, p, mMilitaryBuildingsMinDeathmatchHard);
    FIELD(h, p, mPopulationFactorEasy);
    FIELD(h, p, mPopulationFactorMedium);
    FIELD(h, p, mPopulationFactorHard);
    FIELD(h, p, mPriestsMax);
    FIELD(h, p, mProphetsMax);
    FIELD(h, p, mResearchSeconds);
    FIELD(h, p, mResearchFactorEasy);
    FIELD(h, p, mResearchFactorHard);
    FIELD(h, p, mDropOffDistance);
    FIELD(h, p, mExtraResources);
    FIELD(h, p, mSeaExplorers);
    FIELD(h, p, mTownCenterUpgradeSeconds);
    FIELD(h, p, mPrioritiesMore);
    FIELD(h, p, mUnknowne24);
    FIELD(h, p, mUnknowne28);
    FIELD(h, p, mUnknowne2c);
    FIELD(h, p, mUnknowne30);
    FIELD(h, p, mUnknowne34);
    FIELD(h, p, mUnknowne38);
    FIELD(h, p, mUnknowne3c);
    FIELD(h, p, mUnknowne40);
    FIELD(h, p, mUnknowne44);
    FIELD(h, p, mUnknowne48);
    FIELD(h, p, mUnknowne4c);
    FIELD(h, p, mAntiAirPerUnits);
    FIELD(h, p, mAirportsPerUnits);
    FIELD(h, p, mArcheryRangesPerUnits);
    FIELD(h, p, mBarracksPerUnits);
    FIELD(h, p, mDocksPerUnits);
    FIELD(h, p, mGranariesPerUnits);
    FIELD(h, p, mHospitalsPerUnits);
    FIELD(h, p, mCyberFactoriesPerUnits);
    FIELD(h, p, mCyberLaboratoriesPerUnits);
    FIELD(h, p, mNavalYardsPerUnits);
    FIELD(h, p, mSiegeFactoriesPerUnits);
    FIELD(h, p, mStablesPerUnits);
    FIELD(h, p, mTankFactoriesPerUnits);
    FIELD(h, p, mTemplesPerUnits);
    FIELD(h, p, mTowersPerUnits);
    FIELD(h, p, mUniversitiesPerUnits);
    FIELD(h, p, mCapitolUpgradeSeconds);
    FIELD(h, p, mFlameThrowers);
    FIELD(h, p, mTownGuardUpdateEasy);
    FIELD(h, p, mTownGuardUpdateMedium);
    FIELD(h, p, mTownGuardUpdateHard);
    FIELD(h, p, mTownGuardUpdateDeathmatchEasy);
    FIELD(h, p, mTownGuardUpdateDeathmatchMedium);
    FIELD(h, p, mTownGuardUpdateDeathmatchHard);
    FIELD(h, p, mDefenseUpdateEasy);
    FIELD(h, p, mDefenseUpdateMedium);
    FIELD(h, p, mDefenseUpdateHard);
    FIELD(h, p, mDefenseUpdateDeathmatchEasy);
    FIELD(h, p, mDefenseUpdateDeathmatchMedium);
    FIELD(h, p, mDefenseUpdateDeathmatchHard);
    FIELD(h, p, mIslandExpansionMinutesEasy);
    FIELD(h, p, mIslandExpansionMinutesMedium);
    FIELD(h, p, mIslandExpansionMinutesHard);
    FIELD(h, p, mUnknowned4);
    FIELD(h, p, mUnknowned8);
    FIELD(h, p, mUnknownedc);
    FIELD(h, p, mUnknownee0);
    FIELD(h, p, mUnknownee4);
    FIELD(h, p, mUnknownee8);
    FIELD(h, p, mUnknowneec);
    FIELD(h, p, mUnknownef0);
    FIELD(h, p, mAttacks);
    FIELD(h, p, mUnknownef5);
    FIELD(h, p, mUnknownef6);
    FIELD(h, p, mUnknownef7);
    FIELD(h, p, mUnknownef8);
    FIELD(h, p, mUnknownef9);
    FIELD(h, p, mUnknownefa);
    FIELD(h, p, mPaysOnePercent);
    FIELD(h, p, mBuildsAndRepairs);
    FIELD(h, p, mExplores);
    FIELD(h, p, mUnknownefe);
    FIELD(h, p, mGathers);
    FIELD(h, p, mDefends);
    FIELD(h, p, mUnknownf01);
    FIELD(h, p, mIgnoresHumansLevel);
    FIELD(h, p, mUnknownf03);
    FIELD(h, p, mUnknownf04);
    FIELD(h, p, mHasAttacked);
    return h.Get();
}

void GameState::AddTask(Fields &h, const char *name, EECPAGTask &task)
{
    h.Place(name, task.mLocation);
    h.Unit(name, task.mTarget);
    h.Player(name, task.mPlayer);
    h.Field(name, task.mUnknown24);
    h.Field(name, task.mUnknown28);
    h.Field(name, task.mUnknown2c);
    h.Field(name, task.mUnknown30);
    h.Field(name, task.mUnknown31);
}

void GameState::HashAttackGroup(EEComputerPlayer &p, EECPAttackGroup &group, Hash &hash)
{
    U32 i;
    {
        Fields h("attack group", group.mNumber, &p);
        AddTask(h, "mTask", group.mTask);
        FIELD(h, group, mNumber);
        FIELD(h, group, mUnknown64);
        FIELD(h, group, mContinent);
        FIELD(h, group, mIsDone);
        h.Count("mSubGroups", group.mSubGroups);
        h.Count("mOrders", group.mOrders);
        for (std::deque<EECPAGOrder>::iterator each = group.mOrders.begin(); each != group.mOrders.end(); ++each) {
            EECPAGOrder &order = *each;
            h.Place("mLocation", order.mLocation);
            h.Field("mSubGroup", order.mSubGroup ? order.mSubGroup->mNumber : 0);
            h.Field("mOther", order.mOther ? order.mOther->mNumber : 0);
            FIELD(h, order, mUnit);
            FIELD(h, order, mUnknown28);
            FIELD(h, order, mKind);
            FIELD(h, order, mUnknown30);
            FIELD(h, order, mState);
            FIELD(h, order, mIsSet);
        }
        hash.Add(h.Get());
    }
    for (i = 0; i < group.mSubGroups.size(); i++) {
        EECPAttackSubGroup &part = *group.mSubGroups[i];
        U32 j;
        {
            Fields h("part of an attack group", part.mNumber, &p);
            h.Values("mUnknown20", part.mUnknown20);
            h.Count("mTargets", part.mTargets);
            for (j = 0; j < part.mTargets.size(); j++)
                h.Field("mTargets", part.mTargets[j]->mUnitID);
            h.Count("mLesserTargets", part.mLesserTargets);
            for (j = 0; j < part.mLesserTargets.size(); j++)
                h.Field("mLesserTargets", part.mLesserTargets[j]->mUnitID);
            h.Count("mWay", part.mWay);
            h.Tile("mBounds", part.mBounds);
            h.Place("mUnknowncc", part.mUnknowncc);
            h.Place("mUnknowne4", part.mUnknowne4);
            AddTask(h, "mTask", part.mTask);
            h.Tile("mUnknown178", part.mUnknown178);
            h.Field("mUnknown188", part.mUnknown188 ? part.mUnknown188->mNumber : 0xffffffff);
            h.Field("mSearch", part.mSearch != NULL);
            FIELD(h, part, mReach);
            FIELD(h, part, mCaution);
            FIELD(h, part, mNumber);
            FIELD(h, part, mNextTargets);
            FIELD(h, part, mNextUpdate);
            FIELD(h, part, mUnknown1ac);
            FIELD(h, part, mUnknown1b0);
            FIELD(h, part, mNextFollow);
            FIELD(h, part, mNextGo);
            FIELD(h, part, mNextGuard);
            FIELD(h, part, mNextPlace);
            FIELD(h, part, mGatherUntil);
            FIELD(h, part, mSplitCount);
            FIELD(h, part, mSplit);
            FIELD(h, part, mState);
            FIELD(h, part, mKind);
            FIELD(h, part, mRole);
            FIELD(h, part, mUnknown1dc);
            FIELD(h, part, mUnknown1dd);
            FIELD(h, part, mUnknown1de);
            FIELD(h, part, mUnknown1df);
            FIELD(h, part, mUnknown1e0);
            FIELD(h, part, mUnknown1e1);
            hash.Add(h.Get());
        }
        for (j = 0; j < part.mUnits.size(); j++) {
            EECPAttackSubGroupUnit &unit = *part.mUnits[j];
            Fields h("unit in an attack group", unit.mUnit ? unit.mUnit->mUnitID : 0xffffffff, &p);
            h.Place("mUnknown24", unit.mUnknown24);
            h.Tile("mUnknown3c", unit.mUnknown3c);
            h.Unit("mTarget", unit.mTarget);
            h.Unit("mUnknown50", unit.mUnknown50 ? unit.mUnknown50->mUnit : NULL);
            FIELD(h, unit, mKind);
            FIELD(h, unit, mState);
            FIELD(h, unit, mUnknown5c);
            FIELD(h, unit, mUnknown60);
            FIELD(h, unit, mUnknown64);
            FIELD(h, unit, mUnknown68);
            FIELD(h, unit, mUnknown6c);
            FIELD(h, unit, mNextUpdate);
            FIELD(h, unit, mUnknown74);
            FIELD(h, unit, mUnknown78);
            FIELD(h, unit, mUnknown7c);
            FIELD(h, unit, mUnknown80);
            FIELD(h, unit, mUnknown81);
            FIELD(h, unit, mUnknown82);
            hash.Add(h.Get());
        }
    }
}

void GameState::HashCombat(EEComputerPlayer &p, EECPCombatManager &m, Hash &hash)
{
    U32 i;
    {
        Fields h("combat", 0, &p);
        h.Count("mUnsafe", m.mUnsafe);
        for (std::map<U2DPoint<S32>, S32>::iterator region = m.mUnsafe.begin(); region != m.mUnsafe.end(); ++region) {
            h.Tile("mUnsafe", (*region).first);
            h.Field("mUnsafe", (*region).second);
        }
        h.Count("mDefenseTasks", m.mDefenseTasks);
        for (i = 0; i < m.mDefenseTasks.size(); i++)
            AddTask(h, "mDefenseTasks", m.mDefenseTasks[i]);
        h.Count("mAttackTasks", m.mAttackTasks);
        for (i = 0; i < m.mAttackTasks.size(); i++)
            AddTask(h, "mAttackTasks", m.mAttackTasks[i]);
        h.Values("mWonderTimes", m.mWonderTimes);
        FIELD(h, m, mNextGroup);
        FIELD(h, m, mNextSubGroup);
        FIELD(h, m, mUnknown60);
        FIELD(h, m, mUnknown61);
        FIELD(h, m, mIsActive);
        FIELD(h, m, mUnknown63);
        FIELD(h, m, mUnknown64);

        EECPAttackCommander &attack = *m.mAttackCommander;
        h.Count("mAttackCommander", attack.mGroups);
        FIELD(h, attack, mNextCleanup);
        FIELD(h, attack, mUnknown28);
        FIELD(h, attack, mUpdated);
        FIELD(h, attack, mUpdatedLeast);
        FIELD(h, attack, mUnknown34);
        FIELD(h, attack, mUnknown38);

        EECPDefenseCommander &defense = *m.mDefenseCommander;
        h.Count("mDefenseCommander", defense.mGroups);
        FIELD(h, defense, mNextUpdate);
        FIELD(h, defense, mUnknown3c);
        FIELD(h, defense, mNextShips);
        FIELD(h, defense, mNextCitizens);
        FIELD(h, defense, mIsActive);

        EECPPersonnel &personnel = *m.mPersonnel;
        h.Count("mPersonnel", personnel.mUnits);
        for (std::multimap<U32, EEComplexUnit *>::iterator free = personnel.mUnits.begin(); free != personnel.mUnits.end(); ++free) {
            h.Field("mPersonnel", (*free).first);
            h.Unit("mPersonnel", (*free).second);
        }
        h.Values("mWaiting", personnel.mWaiting);
        FIELD(h, personnel, mNextNumber);
        FIELD(h, personnel, mNextUpdate);
        FIELD(h, personnel, mIsBusy);
        hash.Add(h.Get());
    }
    for (std::map<S32, EECPPersonnelRequest *>::iterator at = m.mPersonnel->mRequests.begin(); at != m.mPersonnel->mRequests.end(); ++at) {
        EECPPersonnelRequest &request = *(*at).second;
        Fields h("request for units", (*at).first, &p);
        h.Count("mUnits", request.mUnits);
        for (i = 0; i < request.mUnits.size(); i++) {
            h.Unit("mUnit", request.mUnits[i].mUnit);
            FIELD(h, request.mUnits[i], mUnitClass);
            FIELD(h, request.mUnits[i], mUnitID);
            FIELD(h, request.mUnits[i], mIsCertain);
        }
        h.Tile("mTile", request.mTile);
        FIELD(h, request, mPart);
        FIELD(h, request, mContinent);
        FIELD(h, request, mTown);
        FIELD(h, request, mTime);
        FIELD(h, request, mUntil);
        FIELD(h, request, mPresent);
        FIELD(h, request, mNumber);
        hash.Add(h.Get());
    }
    for (std::map<S32, EECPMilitaryAidPackage *>::iterator aid = m.mDefenseCommander->mGroups.begin();
         aid != m.mDefenseCommander->mGroups.end(); ++aid) {
        EECPMilitaryAidPackage &package = *(*aid).second;
        Fields h("aid", (*aid).first, &p);
        h.Values("mGroups", package.mGroups);
        h.Tile("mTile", package.mTile);
        h.Player("mPlayer", package.mPlayer);
        FIELD(h, package, mNeed);
        FIELD(h, package, mTown);
        FIELD(h, package, mState);
        FIELD(h, package, mNextUpdate);
        FIELD(h, package, mNextGroup);
        FIELD(h, package, mEnemy);
        hash.Add(h.Get());
    }
    for (std::map<U32, EECPIntelligencePlayerFile *>::iterator known = m.mIntelligence->mFiles.begin();
         known != m.mIntelligence->mFiles.end(); ++known) {
        EECPIntelligencePlayerFile &file = *(*known).second;
        Fields h("intelligence", (*known).first, &p);
        h.Count("mClasses", file.mClasses);
        for (i = 0; i < file.mClasses.size(); i++) {
            FIELD(h, file.mClasses[i], mUnitClass);
            FIELD(h, file.mClasses[i], mCount);
        }
        h.Count("mFamilies", file.mFamilies);
        for (i = 0; i < file.mFamilies.size(); i++) {
            FIELD(h, file.mFamilies[i], mFamily);
            FIELD(h, file.mFamilies[i], mCount);
        }
        h.Tile("mBounds", file.mBounds);
        h.Count("mArmies", file.mArmies);
        for (i = 0; i < file.mArmies.size(); i++) {
            EECPIArmy &army = *file.mArmies[i];
            h.Field("mTiles", army.mTiles.Size());
            FIELD(h, army, mUnknown68);
            FIELD(h, army, mUnknown6c);
            FIELD(h, army, mContinent);
            FIELD(h, army, mUnknown74);
            FIELD(h, army, mPower);
            FIELD(h, army, mUnknown7c);
            FIELD(h, army, mReach);
            FIELD(h, army, mUnknown84);
        }
        FIELD(h, file, mStrength);
        FIELD(h, file, mNavalPower);
        FIELD(h, file, mLandPower);
        FIELD(h, file, mAirPower);
        FIELD(h, file, mNextUpdate);
        FIELD(h, file, mUnknown60);
        FIELD(h, file, mUnknown64);
        FIELD(h, file, mUnknown68);
        FIELD(h, file, mBuildingCount);
        FIELD(h, file, mCitizenCount);
        FIELD(h, file, mShipCount);
        FIELD(h, file, mAircraftCount);
        FIELD(h, file, mLandCount);
        FIELD(h, file, mUnknown80);
        FIELD(h, file, mUnknown84);
        FIELD(h, file, mHitPoints);
        ARRAY(h, file, mGatherers, 7);
        FIELD(h, file, mUnknowna8);
        hash.Add(h.Get());
    }
    for (std::deque<EECPAttackGroup *>::iterator group = m.mAttackCommander->mGroups.begin();
         group != m.mAttackCommander->mGroups.end(); ++group)
        HashAttackGroup(p, **group, hash);
}

void GameState::HashCivilization(EEComputerPlayer &p, EECPCivilizationManager &m, Hash &hash)
{
    U32 i;
    {
        Fields h("civilization", 0, &p);
        h.Pairs("mUnitCounts", m.mUnitCounts);
        h.Pairs("mMost", m.mMost);
        h.Pairs("mPerUnits", m.mPerUnits);
        h.Unit("mSettlement", m.mSettlement);
        h.Unit("mTownCenter", m.mTownCenter);
        FIELD(h, m, mNextEpochAdvanceTime);
        FIELD(h, m, mBuildingsTime);
        FIELD(h, m, mRepairTime);
        FIELD(h, m, mSettlementTime);
        FIELD(h, m, mTownCenterTime);
        FIELD(h, m, mHouseTime);
        FIELD(h, m, mAirportTime);
        FIELD(h, m, mUnknown74);
        FIELD(h, m, mHasStarted);
        FIELD(h, m, mMeetsRequirements);
        FIELD(h, m, mUnknown77);
        FIELD(h, m, mIsAdvancing);
        FIELD(h, m, mIsTimeNeeded);
        FIELD(h, m, mAdvances);
        FIELD(h, m, mBuilds);
        h.Field("mBuildsHouses", p.mUnknownef5 && m.mBuildsHouses);     // set when it first chooses its tasks
        hash.Add(h.Get());
    }
    {
        EECPResourceManager &resources = *m.mResources;
        Fields h("resources", 0, &p);
        h.Values("mForests", resources.mForests);
        h.Units("mAnimals", resources.mAnimals);
        h.Units("mFish", resources.mFish);
        for (i = 0; i < kResourceCount; i++)
            h.Units("mGatherers", resources.mGatherers[i]);
        ARRAY(h, resources, mNeeded, kResourceCount);
        ARRAY(h, resources, mWanted, kResourceCount);
        FIELD(h, resources, mBoatTime);
        FIELD(h, resources, mUnknown170);
        FIELD(h, resources, mBalanceTime);
        FIELD(h, resources, mGatherTime);
        FIELD(h, resources, mCleanTime);
        ARRAY(h, resources, mUnknown180, kResourceCount);
        FIELD(h, resources, mHasStarted);
        FIELD(h, resources, mIsActive);
        hash.Add(h.Get());
    }
    {
        EECPBuildManager &build = *m.mBuild;
        Fields h("buildings", 0, &p);
        for (i = 0; i < (U32)kEpochCount; i++) {
            h.Count("mToBuild", build.mToBuild[i]);
            for (std::deque<QueuedBuilding>::iterator queued = build.mToBuild[i].begin(); queued != build.mToBuild[i].end(); ++queued) {
                h.Field("mToBuild", (*queued).first);
                h.Tile("mToBuild", (*queued).second);
            }
        }
        h.Count("mCoast", build.mCoast);
        h.Tile("mStart", build.mStart);
        FIELD(h, build, mNextArea);
        FIELD(h, build, mUnfinishedTime);
        FIELD(h, build, mBuildTime);
        FIELD(h, build, mHasCoast);
        hash.Add(h.Get());
    }
    {
        EECPResearchManager &research = *m.mResearch;
        Fields h("research", 0, &p);
        h.Values("mCandidates", research.mCandidates);
        for (i = 0; i < (U32)kEpochCount; i++)
            h.Values("mToResearch", research.mToResearch[i]);
        h.Pairs("mChosen", research.mChosen);
        FIELD(h, research, mNextTime);
        FIELD(h, research, mEpoch);
        FIELD(h, research, mHasStarted);
        FIELD(h, research, mIsFirst);
        FIELD(h, research, mIsActive);
        hash.Add(h.Get());
    }
    {
        EECPUnitManager &units = *m.mUnits;
        Fields h("training", 0, &p);
        h.Count("mUnits", units.mUnits);
        for (std::map<U32, std::deque<EEComplexUnit *> *>::iterator kind = units.mUnits.begin(); kind != units.mUnits.end(); ++kind) {
            h.Field("mUnits", (*kind).first);
            h.Units("mUnits", *(*kind).second);
        }
        for (i = 0; i < (U32)kEpochCount; i++) {
            h.Count("mToTrain", units.mToTrain[i]);
            for (std::deque<QueuedUnits_0049014f>::iterator queued = units.mToTrain[i].begin(); queued != units.mToTrain[i].end();
                 ++queued) {
                FIELD(h, *queued, mUnitClass);
                FIELD(h, *queued, mCount);
                FIELD(h, *queued, mTown);
                FIELD(h, *queued, mContinent);
            }
        }
        h.Pairs("mCounts", units.mCounts);
        FIELD(h, units, mToTrainCount);
        FIELD(h, units, mTrainedCount);
        FIELD(h, units, mIsActive);
        hash.Add(h.Get());
    }
    {
        EECPWallManager &walls = *m.mWalls;
        Fields h("walls", 0, &p);
        h.Count("mTowns", walls.mTowns);
        for (i = 0; i < walls.mTowns.size(); i++) {
            h.Unit("mTowns", walls.mTowns[i].first);
            h.Player("mTowns", walls.mTowns[i].second);
        }
        h.Units("mParts", walls.mParts);
        h.Count("mLines", walls.mLines);
        h.Tiles("mWay", walls.mWay);
        h.Tile("mGate", walls.mGate);
        h.Tile("mFrom", walls.mFrom);
        h.Tile("mTo", walls.mTo);
        h.Unit("mTown", walls.mTown);
        h.Unit("mEnemysTown", walls.mEnemysTown);
        h.Field("mRequest", walls.mRequest != NULL);
        FIELD(h, walls, mUnknown70);
        FIELD(h, walls, mUnknown74);
        FIELD(h, walls, mNextTime);
        FIELD(h, walls, mUnknown7c);
        FIELD(h, walls, mAttempt);
        FIELD(h, walls, mIsAwaited);
        FIELD(h, walls, mIsPlanning);
        hash.Add(h.Get());
    }
}

// Every 16 ticks: what it knows and plans, manager by manager (docs/COMPUTERPLAYER.md).
void GameState::HashManagers(EEPlayer &player, Hash &hash)
{
    EEComputerPlayer &p = *player.mComputerPlayer;
    U32 i;
    {
        Fields h("favorites", 0, &p);
        h.Pairs("mFavorites", p.mFavorites);
        hash.Add(h.Get());
    }
    for (i = 0; i < p.mAreas.size(); i++) {
        EECPResourceCenter &area = *p.mAreas[i];
        Fields h("resource area", i, &p);
        h.Units("mResources", area.mResources);
        h.Unit("mDropOff", area.mDropOff);
        FIELD(h, area, mIsOwn);
        hash.Add(h.Get());
    }
    {
        EECPExplorationManager &exploration = *p.mExploration;
        Fields h("exploration", 0, &p);
        h.Values("mScouts", exploration.mScouts);
        h.Count("mRequests", exploration.mRequests);
        FIELD(h, exploration, mNextUpdate);
        FIELD(h, exploration, mUnknown2c);
        FIELD(h, exploration, mIsActive);
        hash.Add(h.Get());
    }
    HashCivilization(p, *p.mCivilization, hash);
    HashCombat(p, *p.mCombatManager, hash);
}

// A part that's hashed every so many ticks. A whole dump has it on the others, too, when it isn't in the hash.
static void AddWhenDue(Hash &players, EEPlayer &player, void (*add)(EEPlayer &, Hash &), U32 period)
{
    Hash part;
    if (!IsDue(player, period) && !gIsWhole)
        return;
    add(player, part);
    if (IsDue(player, period))
        players.Add(part.Get());
}

void HashState(U32 tick, StateLine &line, StateWriter writer, bool isWhole)
{
    static U32 sWorld;          // the map and more: not every tick, it's slow
    EEPhysics &physics = *gPhysicsThread;
    EEWorld &world = EEWorld::DAT_00918300;
    U32 i;

    gTick = tick;
    gWriter = writer;
    gIsWhole = writer && isWhole;
    line.mRandom = physics.mRandom.GetSeed();

    line.mClock = HashClock(physics);

    line.mUnits = 0;
    line.mUnitCount = 0;
    for (RTSUnit *unit = world.RTSWorld::mUnits.mFirst; unit; unit = unit->mLink->mNext) {
        line.mUnits += HashUnit(*(EEUnit *)unit);
        line.mUnitCount++;
    }
    // what stands about without a tick of its own, trees and mines: nature's, for a dump only
    for (i = 0; writer && i < 0x10000; i++) {
        EEUnit *unit = world.GetUnit(i);
        if (unit && !unit->GetComplexUnit())
            HashUnit(*unit);
    }

    // the order the tick goes through them, last to first
    Hash order;
    for (std::deque<EEComplexUnit *>::iterator each = world.mUnits.begin(); each != world.mUnits.end(); ++each)
        order.Add((*each)->GetUnitID());
    line.mOrder = order.Get();

    // map, area effects, calamities, continents, selections, air traffic; less what's in the other columns
    if (tick % 32 == 1)
        sWorld = physics.FUN_00545ebf(false, 0x35f) - line.mRandom - DAT_00919b68 - physics.mUnknown80;
    line.mWorld = sWorld;

    Hash players;
    if (gArtificialIntelligence) {          // whose turn it is
        Fields h("computer players", 0);
        FIELD(h, *gArtificialIntelligence, mInterval);
        FIELD(h, *gArtificialIntelligence, mNextTime);
        FIELD(h, *gArtificialIntelligence, mNext);
        players.Add(h.Get());
    }
    for (i = 0; i < world.mPlayerCount; i++) {
        EEPlayer *player = world.GetPlayer(i);
        if (!player)
            continue;
        players.Add(GameState::HashPlayer(*player));
        AddWhenDue(players, *player, GameState::HashBelongings, 16);
        AddWhenDue(players, *player, GameState::HashTechnologies, 256);
        if (player->mComputerPlayer) {
            players.Add(GameState::HashComputerPlayer(*player->mComputerPlayer));
            AddWhenDue(players, *player, GameState::HashManagers, 16);
        }
    }
    line.mPlayers = players.Get();
}
