// Plays a recording, as hook/ee/replay.cpp does in the original: always eight ticks of 40 ms for a communications tick, or
// as many as there are to the next order, nothing from the clock or the server's own ticks, and a hash after each tick.
#include "platform/Host.h"
#include "Replay.h"
#include "CalamityChecks.h"
#include "ComputerChecks.h"
#include "PowerChecks.h"
#include "StateHash.h"

#include "../hook/ee/replay.h"
#include "../src/ee/Class_0052aa81.h"
#include "../src/ee/EEAJoinOrHostAGame.h"
#include "../src/ee/EECPCivilizationManager.h"
#include "../src/ee/EECPResourceManager.h"
#include "../src/ee/EECPUnitManager.h"
#include "../src/ee/EEComputerPlayer.h"
#include "../src/ee/EEEMStorm.h"
#include "../src/ee/EEGameState.h"
#include "../src/ee/EEMessages.h"
#include "../src/ee/EEPhysics.h"
#include "../src/ee/EEScenarioManager.h"
#include "../src/ee/EEServer.h"
#include "../src/ee/EEUIManager.h"
#include "../src/ee/EEWorld.h"
#include "../src/ee/EmpireEarth.h"
#include "../src/lle/FSMemoryFile.h"
#include "../src/ee/EEPSaveGameHeader.h"
#include "../src/ee/SavedGames.h"
#include "../src/lle/FSFileSpec.h"
#include "../src/lle/NEMessages.h"
#include "../src/lle/TMTimer.h"
#include "../src/lle/TSLocks.h"
#include "../src/lle/UIForm.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>

Replay *gReplay;
bool gWasRefused;
bool gHasLobbyStarted;                              // the tests set the players up beforehand, as WON's lobby did

enum { kTicksPerSecond = 25, kTicksPerCT = 8, kFormMainScreen = 12, kTriggersVersion = 231 };

// as EEServer.cpp's
static const U32 kColors[kNumPlayerOptions] = { 0, 1, 4, 9, 2, 15, 5, 6, 8, 9, 10, 11, 12, 13, 14, 15 };

typedef std::vector<std::string> Line;              // its columns
typedef std::vector<unsigned char> Bytes;

struct Order {
    U32 mTick;
    bool mForce;                                    // executed whatever is selected
    Bytes mData;
};

struct Storm {
    U32 mTick;
    S32 mKind;
    bool mIsMade;
};

static FILE *sDump;

static void WriteDump(const char *text, U32 size) { fwrite(text, 1, size, sDump); }

static Bytes FromHex(const std::string &text)
{
    Bytes bytes;
    for (size_t i = 0; i + 1 < text.size(); i += 2)
        bytes.push_back((unsigned char)strtoul(text.substr(i, 2).c_str(), NULL, 16));
    return bytes;
}

static U32 NumberOf(const std::string &text) { return (U32)strtoul(text.c_str(), NULL, 10); }

class Recording : public Replay {
public:
    explicit Recording(const ReplayArguments &arguments)
        : mArguments(arguments), mHashes(NULL), mSeed(0), mComputers(1), mTriggersTick(0), mNext(0), mTicks(0), mBegun(0),
          mHasBegun(false), mGameType(kGameTypeRandomMap), mEnded(0), mFair(0), mRules(0), mReportEvery(0), mUnitsEvery(0), mRandomTick(0)
    {
    }

    bool Open();
    virtual void Start();
    virtual void Tick(EEPhysics &physics);
    virtual void Take(EEPhysics &physics);
    virtual bool IsDrawn() const { return mTicks == 0 || mArguments.mAfterTick != NULL; }

private:
    bool Read(const Line &line);
    void MakeStorms();
    void LoadTriggers();
    void HashTick();
    void Report() const;
    void ReportPrices() const;
    void ReportUnits() const;
    void Finish(const char *why);
    bool IsTogether() const { return mArguments.mPeople != 0 || mArguments.mNumber != 0; }
    void Join();
    static DWORD WINAPI StartTogether(void *recording);
    static DWORD WINAPI WaitForRefusal(void *recording);
    void SetPace();
    void GiveOrders();

    ReplayArguments mArguments;
    FILE *mHashes;
    U32 mSeed;
    U32 mComputers;
    std::string mFile;
    std::string mCampaign;
    std::vector<Order> mOrders;                     // by their ticks
    std::vector<Storm> mStorms;
    U32 mTriggersTick;
    Bytes mTriggers;
    size_t mNext;                                   // of the orders
    bool mHasCalamities = false;                    // CalamityChecks.h
    bool mHasPowers = false;                        // PowerChecks.h
    bool mChecksComputer = false;                   // ComputerChecks.h
    volatile U32 mTicks;                            // played
    U32 mBegun;
    bool mHasBegun;
    U32 mGameType;
    U32 mEnded;                                     // when this copy had all its ticks
    U32 mFair;
    U32 mRules;                                     // EEGameOptions.h's
    std::vector<std::pair<U32, U32> > mPrices;      // technologies and where they are researched
    U32 mReportEvery;
    U32 mUnitsEvery;
    bool mHasBuildings = false;                     // and the buildings, too
    U32 mRandomTick;                                // of the last orders at random
};

bool ReplayOpen(const ReplayArguments &arguments)
{
    Recording *recording = new Recording(arguments);
    if (!recording->Open()) {
        delete recording;
        return false;
    }
    gReplay = recording;
    return true;
}

bool Recording::Open()
{
    FILE *file = (fopen)(mArguments.mRecording, "rb");
    if (file == NULL) {
        fprintf(stderr, "play: can't read %s\n", mArguments.mRecording);
        return false;
    }
    Line line(1);
    bool isRead = true;
    U32 number = 1;
    for (int c; isRead && (c = getc(file)) != EOF;) {
        if (c == '\t') {
            line.push_back(std::string());
        } else if (c == '\n') {
            isRead = Read(line);
            if (!isRead)
                fprintf(stderr, "play: %s:%u: unknown line %s\n", mArguments.mRecording, number, line[0].c_str());
            line.assign(1, std::string());
            number++;
        } else if (c != '\r') {
            line.back() += (char)c;
        }
    }
    fclose(file);
    if (!isRead)
        return false;
    mHashes = (fopen)(mArguments.mHashes, "wb");
    if (mHashes != NULL && mArguments.mDump != NULL)
        sDump = (fopen)(mArguments.mDump, "wb");
    if (mHashes == NULL || (mArguments.mDump != NULL && sDump == NULL)) {
        fprintf(stderr, "play: can't write the hashes\n");
        return false;
    }
    return true;
}

bool Recording::Read(const Line &line)
{
    const std::string &kind = line[0];
    if ((line.size() == 1 && kind.empty()) || kind[0] == '#' || kind == "option" || kind == "ticks")
        return true;                                // the options are in the settings already
    if (line.size() < 2)
        return false;
    if (kind == "start") {
        mGameType = line[1] == "random" ? kGameTypeRandomMap : line[1] == "campaign" ? kGameTypeCampaign
            : line[1] == "scenario" ? kGameTypeScenario : kGameTypeSavedGame;
    } else if (kind == "seed") {
        mSeed = NumberOf(line[1]);
    } else if (kind == "computers") {
        mComputers = NumberOf(line[1]);
    } else if (kind == "fair") {                    // the players, by a bit each
        mFair = NumberOf(line[1]);
    } else if (kind == "rules") {                   // those to choose, by a bit each
        mRules = NumberOf(line[1]) & kRules;
    } else if (kind == "price" && line.size() >= 3) {
        mPrices.push_back(std::make_pair(NumberOf(line[1]), NumberOf(line[2])));
    } else if (kind == "report") {                  // every so many ticks
        mReportEvery = NumberOf(line[1]);
    } else if (kind == "calamities") {
        mHasCalamities = true;
    } else if (kind == "powers") {
        mHasPowers = true;
    } else if (kind == "computer") {
        mChecksComputer = true;
    } else if (kind == "units") {
        mUnitsEvery = NumberOf(line[1]);
        mHasBuildings = line.size() >= 3 && line[2] == "buildings";
    } else if (kind == "file") {
        mFile = line[1];
    } else if (kind == "campaign") {
        mCampaign = line[1];
    } else if (kind == "storm" && line.size() >= 3) {
        Storm storm = { NumberOf(line[1]), (S32)NumberOf(line[2]), false };
        mStorms.push_back(storm);
    } else if (kind == "triggers" && line.size() >= 3) {
        mTriggersTick = NumberOf(line[1]);
        mTriggers = FromHex(line[2]);
    } else if (kind == "order" && line.size() >= 5) {
        Order order = { NumberOf(line[1]), line[2] != "0", FromHex(line[4]) };
        mOrders.push_back(order);
    } else {
        return false;
    }
    return true;
}

// The process ends here: a game's own end isn't what is looked at
void Recording::Finish(const char *why)
{
    fprintf(mHashes, "end\t%u\t%s\t%u\n", mTicks, why, TMGetTime() - mBegun);
    fclose(mHashes);
    if (sDump != NULL)
        fclose(sDump);
    if (IsTogether() && mTicks != 0)
        mEnded = max(TMGetTime(), 1u);              // the others may not be there yet, and need this one's answers
    else
        HostExit(0);
}

// The name of a copy's player: P1 is the host
static UWideString NameOf(U32 number)
{
    char name[8];
    snprintf(name, sizeof(name), "P%u", number + 1);
    return UWideString(name);
}

// A scenario's or saved game's settings, with a place for each person (as hook/ee/lobby.cpp)
static bool SetPlaces(U32 kind, const char *name, U32 people)
{
    EEGameOptions &options = DAT_00918ea8.mValues;  // these are what the game copies when it hosts
    EEPSaveGameHeader header;
    FSFileSpec *file = NULL;
    std::vector<UWideString> problems;
    if (FUN_005408fc(UString(name), UString(kind == kGameTypeSavedGame ? "Saved Games\\" : "Scenarios\\"), file) != keseOK)
        return false;
    header.mMajor = EEPSaveGameHeader::DAT_0082c90c;
    header.mMinor = EEPSaveGameHeader::DAT_0082c910;
    bool isRead = header.FUN_0053f60a(file) == keseOK;
    delete file;
    if (!isRead)
        return false;
    if (kind == kGameTypeSavedGame)
        options = header.mOptions;
    options.mGameType = kind;
    options.SetMapType(name);
    for (U32 i = 0; i < kNumPlayerOptions; i++) {
        EEPlayerOptions &place = options.mPlayers[i];
        if (kind != kGameTypeSavedGame) {
            place.mType = i < people ? kPlayerTypeHuman : kPlayerTypeClosed;
            place.mName = i < people ? NameOf(i) : UWideString("");
            place.mPlayer = i;
        }
        // a saved game's places are for those who were in it, by name
        if ((place.mType == kPlayerTypeHuman) != (i < people) || (i < people && place.mName != NameOf(i)))
            return false;
        place.mField_4 = place.mType;
        place.mField_34 = i == 0;
        place.mIsReady = false;
    }
    return FUN_00541004(header.mOptions, options, true, problems, header.mPlayerCount - 1);     // the lobby's own question
}

// The server then finds a place for who joins, and sends the file, too
static void OpenPlaces(U32 people)
{
    EEGameOptions &options = EEWorld::DAT_00918300.GetGameOptions();
    options.mLock->WriteLock();
    options.mField_408 = false;
    for (U32 i = 1; i < people; i++) {
        options.mPlayers[i].mType = kPlayerTypeOpen;
        if (options.mGameType != kGameTypeSavedGame)
            options.mPlayers[i].mName = UWideString("");
    }
    options.mLock->WriteUnlock();
}

// As the game's own lobby did it once all was agreed on: the host has the list of players already, and who connects gets
// the place with his name.
void Recording::Join()
{
    bool isHost = mArguments.mPeople != 0;
    UWideString name = NameOf(mArguments.mNumber);
    gHasLobbyStarted = true;
    DAT_00918ea8.mValues.mSierraUserID = name;          // the world knows this copy's player by them
    DAT_00918ea8.mValues.mPlayerName = name;
    EEAction *action = new EEAJoinOrHostAGame(isHost ? EEAJoinOrHostAGame::kHostFromLobby : EEAJoinOrHostAGame::kJoinAddressFromLobby,
                                              name, UWideString(isHost ? "TerranDomain" : mArguments.mAddress));
    action->FUN_0040164c();
    if (DAT_0091984c == NULL || (isHost && !((EEServer *)DAT_0091984c)->GetGameWasPublished()))
        Finish("no server");
    if (mArguments.mGo != NULL) {
        gHasLobbyStarted = false;                   // the older forms' way, in which the server finds the places
        if (isHost)
            OpenPlaces(mArguments.mPeople);
    }
    gUIManager->mUnknown13c = false;
    gUIManager->Push(gUIManager->GetFormByID(kFormMainScreen));
    CreateThread(NULL, 0, isHost ? StartTogether : WaitForRefusal, this, 0, NULL);
}

DWORD WINAPI Recording::WaitForRefusal(void *recording)
{
    while (!gWasRefused)
        Sleep(20);
    ((Recording *)recording)->Finish("refused");
    return 0;
}

// Once all are there. As the "Start Game" of the lobby's form
DWORD WINAPI Recording::StartTogether(void *recording)
{
    const Recording &self = *(const Recording *)recording;
    EEGameOptions &options = EEWorld::DAT_00918300.GetGameOptions();
    for (FILE *go = NULL; self.mArguments.mGo != NULL && go == NULL; Sleep(20))
        if ((go = (fopen)(self.mArguments.mGo, "rb")) != NULL)
            fclose(go);
    for (U32 i = 0; i < self.mArguments.mPeople && self.mArguments.mGo == NULL; i++)
        while (!options.mPlayers[i].mIsReady)
            Sleep(20);
    Sleep(200);                                     // the last one's settings are still on their way
    EEServer *server = (EEServer *)DAT_0091984c;
    server->AllowNewPlayers(false);
    server->SetGameState(2);
    server->mNumStartLoadingResponses = 0;
    server->StopPing();
    server->ResetXfer();
    server->mLoadingState = 1;
    // a lobby begins without cheats, and then units out of nothing and the like, of the orders at random, would be refused
    // (OrderChecks.cpp). All settings at once, which the host takes from the message, too: older ones may still be on their way
    options.mCheatCodes = true;
    server->ProcessGuaranteedLocalUserInput(new EEMFullGameOptions(options), kNESlotAll);
    server->ProcessGuaranteedLocalUserInput(new EEMStartLoading((unsigned char)self.mArguments.mPeople, self.mSeed), kNESlotAll);
    return 0;
}

// The host sends the next tick at once if the simulation keeps up, and not after 350 ms. While somebody's answer is
// late, the server's own waiting stays.
void Recording::SetPace()
{
    enum { kFast = 8, kSlow = 1000, kAhead = 6 };   // milliseconds, milliseconds, communications ticks
    if (mArguments.mPeople == 0 || DAT_0091984c == NULL || !DAT_0091984c->IsServer())
        return;
    EEServer *server = (EEServer *)DAT_0091984c;
    if (server->GetIsWaitingForSomebody() || server->GetProcessingSendToAllAndWait())
        return;
    U32 ahead = server->GetCurrentCommunicationsTick() - server->GetNumberOfCTsProcessedInPhysics();
    U32 interval = mEnded != 0 || ahead > kAhead ? kSlow : kFast;
    if (server->GetSendInterval() != interval)
        server->SetSendInterval(interval);
}

// This copy's player, as the interface sends his orders
void Recording::GiveOrders()
{
    static const bool kWithout[256] = { false };
    RandomOrder orders[16];
    if (mArguments.mRandomEvery == 0 || mTicks < 100 || mTicks - mRandomTick < mArguments.mRandomEvery)
        return;
    mRandomTick = mTicks;
    U32 count = random_orders(mArguments.mRandomSeed, kWithout, true, orders, 16);
    for (U32 i = 0; i < count; i++)
        if (NEMessage *message = NEMessage::ConvertMemoryToMessage(orders[i].bytes))
            DAT_0091984c->ProcessGuaranteedLocalUserInput(message, kNESlotAll);
}

void Recording::Start()
{
    U32 people = max(mArguments.mPeople, 1u);
    if (IsTogether() && mGameType != kGameTypeRandomMap) {
        if (mArguments.mPeople != 0 && !SetPlaces(mGameType, mFile.c_str(), people))
            Finish("the file is missing or isn't for so many people");
        Join();
        return;
    }
    if (IsTogether())                               // these are what the game copies then
        DAT_00918ea8.mValues.mGameType = kGameTypeRandomMap;
    DAT_00918ea8.mValues.mDifficultyLevel |= mRules;
    EEGameOptions &options = IsTogether() ? DAT_00918ea8.mValues : EEWorld::DAT_00918300.mUnknown51c;
    if (mGameType == kGameTypeRandomMap) {
        if (!IsTogether())
            options = DAT_00918ea8.mValues;
        for (U32 i = 0; i < kNumPlayerOptions; i++) {
            EEPlayerOptions &player = options.mPlayers[i];
            player.mType = i < people ? kPlayerTypeHuman : i < people + mComputers ? kPlayerTypeComputer : kPlayerTypeClosed;
            player.mPlayer = i;
            player.mColor = kColors[i];
            player.mCivilization = 5;
            player.mField_34 = i == 0;
            player.mIsReady = false;
            player.mField_36 = true;
            if (IsTogether() && i < people)
                player.mName = NameOf(i);
        }
        if (IsTogether()) {
            Join();
            return;
        }
    } else {
        options.FUN_00524ed6();
        options.SetMapType(mFile.c_str());
        if (!mCampaign.empty())
            options.mField_380 = UWideString(mCampaign.c_str());
        DAT_00917588.mOptions.mGameType = 2;
    }
    options.mDifficultyLevel &= ~kComputersPlayFair;
    if (mFair != 0) {
        options.mDifficultyLevel |= kComputersPlayFair;
        gFairPlayers = mFair;
    }
    options.mGameType = mGameType;
    options.mField_408 = false;
    DAT_00917588.mOptions.mField_408 = false;
    EEServer *server = new EEServer(UWideString("EEName"), DAT_00918ea8.GetNetworkAdapter(), 0, 0, true, true);
    DAT_0091984c = server;
    server->StartThreads();
    server->mNumStartLoadingResponses = 0;
    server->StopPing();
    server->mLoadingState = 1;
    gUIManager->mUnknown13c = false;
    server->ProcessLocalUserInput(new EEMStartLoading(1, mSeed), kNESlotAll);
    gUIManager->Push(gUIManager->GetFormByID(kFormMainScreen));
}

// The game itself never makes one any more (docs/BUGS.md)
void Recording::MakeStorms()
{
    EEEnvironmentManager *weather = EEWorld::DAT_00918300.mEnvironment;
    weather->FUN_005244a9(true);                    // off without the dialog of a game's settings, and after loading
    for (size_t i = 0; i < mStorms.size(); i++) {
        if (mStorms[i].mTick != mTicks || mStorms[i].mIsMade)
            continue;
        mStorms[i].mIsMade = true;                  // over the network this comes round while the tick is waited for
        weather->mStorms.push_back(new EEEMStorm(mStorms[i].mKind, weather));
    }
}

// A scenario's, for this game, as the editor loads them alone
void Recording::LoadTriggers()
{
    unsigned char *data = new unsigned char[mTriggers.size()];
    memcpy(data, &mTriggers[0], mTriggers.size());
    FSMemoryFile file(data, mTriggers.size(), 1000, true);
    mTriggers.clear();
    if (EEWorld::DAT_00918300.mScenarioManager->Load(0, kTriggersVersion, &file) != keseOK)
        Finish("triggers");
}

void Recording::HashTick()
{
    StateLine state;
    bool isDumped = sDump != NULL && mTicks >= mArguments.mFirstDumped && mTicks <= mArguments.mLastDumped;
    HashState(mTicks, state, isDumped ? WriteDump : NULL, mArguments.mLastDumped - mArguments.mFirstDumped <= 100);
    fprintf(mHashes, "%u\t%08x\t%08x\t%08x\t%08x\t%08x\t%08x\t%u\n", mTicks, state.mRandom, state.mClock, state.mUnits,
            state.mOrder, state.mPlayers, state.mWorld, state.mUnitCount);
    if (mTicks % 64 == 0)
        fflush(mHashes);
}

// What the first player would pay, for tools/fixtest.py
void Recording::ReportPrices() const
{
    for (size_t i = 0; i < mPrices.size(); i++) {
        EETechTreeNode *node = EEWorld::DAT_00918300.GetPlayer(1)->GetTechTree()->FUN_004019a1(mPrices[i].first);
        printf("price\t%u\t%u", mPrices[i].first, mPrices[i].second);
        for (U32 j = kFood; node != NULL && j < kCostCount; j++)
            printf("\t%d", node->FUN_005be8b4(j, mPrices[i].second, 1.0f));
        printf("\n");
    }
    fflush(stdout);
}

// How the players stand, for tools/computers.py
void Recording::Report() const
{
    const std::vector<EEEMStorm *> &storms = EEWorld::DAT_00918300.mEnvironment->mStorms;
    for (size_t i = 0; i < storms.size(); i++)
        printf("storm\t%u\t%d\n", mTicks, storms[i]->GetKind());
    for (U32 i = 1; i < EEWorld::DAT_00918300.mPlayerCount; i++) {
        EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(i);
        printf("report\t%u\t%u\t%d\t%d\t%d", mTicks, i, player->mComputerPlayer != NULL && player->mComputerPlayer->PlaysFair(),
               player->mFirstUnit != NULL && !player->mUnknown467, player->FUN_00556e11(true, true));
        for (U32 kind = 0; kind < kStatisticCount; kind++)
            printf("\t%u", player->mStatistics.FUN_0055dcd3(kind));
        for (U32 resource = 2; resource < 7; resource++)
            printf("\t%d", player->GetResource(resource));
        if (player->mComputerPlayer != NULL) {
            EECPCivilizationManager *civilization = player->mComputerPlayer->mCivilization;
            for (U32 resource = 0; resource < kResourceCount; resource++)
                printf("\t%u\t%u\t%d", (U32)civilization->mResources->mGatherers[resource].size(),
                       civilization->mResources->mWanted[resource], civilization->mResources->mNeeded[resource]);
            std::map<U32, std::deque<EEComplexUnit *> *>::iterator at = civilization->mUnits->mUnits.begin();
            printf("\tunits");
            for (; at != civilization->mUnits->mUnits.end(); ++at)
                if (!(*at).second->empty())
                    printf(" %u:%u", (*at).first, (U32)(*at).second->size());
        }
        printf("\n");
    }
    fflush(stdout);
}

// Where the players' units are, and what is left of their ways
void Recording::ReportUnits() const
{
    for (RTSUnit *each = EEWorld::DAT_00918300.RTSWorld::mUnits.mFirst; each != NULL; each = each->mLink->mNext) {
        EEComplexUnit *unit = ((EEUnit *)each)->GetComplexUnit();
        if (unit != NULL && unit->mPlayer != NULL && unit->mPlayer->mPlayerNumber != 0 && unit->mTile != NULL
            && (unit->mUpgrade->GetSpeed() > 0.0f || mHasBuildings && unit->mClass->Slot54())) {
            GE3DPoint to(-1.0f, -1.0f, 0.0f);       // the last of its goals
            if (!unit->GetGoalQueue(0).mGoals.empty())
                unit->GetGoalQueue(0).mGoals.back()->FUN_0060aaf0(to);
            printf("unit\t%u\t%u\t%u\t%u\t%.3f\t%.3f\t%u\t%u\t%.2f\t%.2f\t%d\n", mTicks, unit->mPlayer->mPlayerNumber, unit->mUnitID,
                   unit->mClass->mClassType, unit->GetX(), unit->GetY(), unit->mAction != NULL ? unit->mAction->mState : 0,
                   (U32)unit->mWaypoints.size(), to.GetX(), to.GetY(), (int)unit->mClass->mIndex);
        }
    }
    fflush(stdout);
}

// As the hook DLL does when it draws: round the units that aren't idle, another every 50 ticks, so that two pictures
// after the same tick show the same.
static void LookAround()
{
    static U32 turn;
    const U32 kIdle = 5000;
    EEUnit *found = NULL;
    U32 busy = 0;
    for (U32 pass = 0; pass < 2; pass++) {
        U32 wanted = busy != 0 ? turn++ % busy : 0;
        busy = 0;
        for (RTSUnit *each = EEWorld::DAT_00918300.RTSWorld::mUnits.mFirst; each != NULL; each = each->mLink->mNext) {
            EEUnit *unit = (EEUnit *)each;
            if (unit->GetComplexUnit() != NULL && unit->mPlayer != NULL && unit->mPlayer->mPlayerNumber != 0
                && unit->GetComplexUnit()->mAction != NULL && unit->GetComplexUnit()->mAction->mState != kIdle
                && busy++ == wanted)
                found = unit;
        }
    }
    if (found == NULL)
        return;
    EECameraControl &camera = EEWorld::DAT_00918300.GetCamera();
    camera.FUN_0051ee1d();
    camera.FUN_0051ec85(GE3DPoint(found->GetTileX() + 0.5f, found->GetTileY() + 0.5f, 0.0f), true, true);
}

// As many as there is time for: the world's lock is left now and then, for the threads that wait for it
void Recording::Tick(EEPhysics &physics)
{
    if (mEnded != 0) {
        SetPace();
        if (TMGetTime() - mEnded > 20000)
            HostExit(0);
        return;
    }
    if (!physics.mIsRunning) {
        physics.PlayTick();
        return;
    }
    SetPace();
    U32 start = TMGetTime();
    U32 turns = 0;
    if (!mHasBegun) {
        mHasBegun = true;
        mBegun = start;
    }
    do {
        U32 before = physics.mUnknownb4;
        if (!mStorms.empty())
            MakeStorms();
        if (!mTriggers.empty() && mTriggersTick == mTicks)
            LoadTriggers();
        physics.PlayTick();
        if (physics.mUnknownb4 != before) {
            mTicks++;
            HashTick();
            if (mUnitsEvery != 0 && mTicks % mUnitsEvery == 0)
                ReportUnits();
            if (mTicks == 1)
                ReportPrices();
            if (mHasCalamities)
                CheckCalamities(mTicks, mGameType == kGameTypeSavedGame);
            if (mHasPowers)
                CheckPowers(mTicks);
            if (mChecksComputer)
                CheckComputer(mTicks);
            if (mReportEvery != 0 && mTicks % mReportEvery == 0)
                Report();
            if (mArguments.mAfterTick != NULL) {
                if (mTicks % 50 == 0)
                    LookAround();
                // the thread that draws copies the world first
                EEWorld::DAT_00918300.mLock->WriteUnlock();
                mArguments.mAfterTick(mTicks);
                EEWorld::DAT_00918300.mLock->WriteLock();
            }
            if (mArguments.mTicks != 0 && mTicks >= mArguments.mTicks)
                Finish("ticks");
            else if (IsTogether())
                GiveOrders();
        } else if (IsTogether()) {
            Sleep(1);                               // the next one comes over the network
        }
        SetPace();
        if (physics.mUnknowne6 && mEnded == 0)
            Finish("over");
        if (mEnded != 0)
            return;
        // when it's drawn, a frame every 8 ticks
    } while (physics.mIsRunning && (mArguments.mAfterTick != NULL ? ++turns < 8 : TMGetTime() - start < 100));
}

// Each communications tick has as many ticks, and as long ones, as in a recording, whatever the server made of it
static void SetLengths(EEPhysics &physics)
{
    for (U32 i = 0; i < physics.mServerMessageQueue.size(); i++) {
        NEMessage *&message = physics.mServerMessageQueue[i];
        if (message->GetType() != kNEMPhysicsTick)
            continue;
        NEMPhysicsTick *tick = (NEMPhysicsTick *)message;
        unsigned char ticks = tick->GetPhysicsTicksToPerform();
        if (ticks == 0 || ticks == 0xff || (ticks == kTicksPerCT && tick->GetPhysicsTicksPerSecond() == kTicksPerSecond))
            continue;
        unsigned char most = kTicksPerCT, perSecond = kTicksPerSecond;
        U32 inputs = tick->GetNumberOfPlayerInputs();
        bool hasChecksum = tick->GetGenerateChecksum(), isDumping = tick->GetDumpTheWorld();
        message = new NEMPhysicsTick(most, inputs, perSecond, hasChecksum, isDumping);
        tick->Dereference();
    }
}

void Recording::Take(EEPhysics &physics)
{
    if (IsTogether()) {
        DAT_00918ea8.mValues.mAutoSaveInMilliseconds = 0;
        physics.mServerMessageQueueLock->Enter();
        SetLengths(physics);
        physics.FUN_005470b0();
        physics.mServerMessageQueueLock->Leave();
        return;
    }
    std::vector<NEMessage *> due;
    U32 taken = 0;
    // the game orders its autosaves by way of another thread, on any tick: none
    DAT_00918ea8.mValues.mAutoSaveInMilliseconds = 0;
    // an order to save waits for the server's pause between two communications ticks, and there is none here
    physics.SaveOrLoad();
    physics.mServerMessageQueueLock->Enter();
    while (!physics.mServerMessageQueue.empty()) {
        NEMessage *message = physics.mServerMessageQueue.front();
        physics.mServerMessageQueue.pop_front();
        if (message->GetType() < kEEMEdictProposal && message->GetType() != kNEMPhysicsTick) {
            due.push_back(message);                 // the engine's own: pausing
        } else {
            if (message->GetType() == kNEMPhysicsTick)
                taken++;
            message->Dereference();
        }
    }
    for (; mNext < mOrders.size() && mOrders[mNext].mTick <= mTicks; mNext++) {
        NEMessage *message = NEMessage::ConvertMemoryToMessage(&mOrders[mNext].mData[0]);
        if (message == NULL)
            continue;
        if (EEMessage *order = dynamic_cast<EEMessage *>(message))
            order->mIsExecutedAlways = mOrders[mNext].mForce;
        due.push_back(message);
    }
    unsigned char ticks = kTicksPerCT, ticksPerSecond = kTicksPerSecond;
    if (mNext < mOrders.size() && mOrders[mNext].mTick - mTicks < ticks)
        ticks = (unsigned char)(mOrders[mNext].mTick - mTicks);
    U32 count = due.size();
    U32 processed = DAT_0091984c->GetNumberOfCTsProcessedInPhysics();
    physics.mServerMessageQueue.push_back(new NEMPhysicsTick(ticks, count, ticksPerSecond, false, false));
    for (U32 i = 0; i < count; i++)
        physics.mServerMessageQueue.push_back(due[i]);
    physics.mServerMessageQueueLock->Leave();
    physics.FUN_005470b0();
    DAT_0091984c->SetNumberOfCTsProcessedInPhysics(processed + taken);      // the server counts its own
}
