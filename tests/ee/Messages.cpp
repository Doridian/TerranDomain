// The game's messages: made from bytes and written again, the packed list of
// units, and the host counting who has loaded.
#include "../difftest/Difftest.h"

#define private public
#include "../../src/ee/EEMessages.h"
#include "../../src/ee/EEServer.h"

enum { kRoom = 1024 };          // for a message's bytes

// --- every type, by the factory

// Those that have more than numbers: how many bytes before a list and before
// the text, without the header, and after it.
struct Layout {
    unsigned char mType;
    U32 mBeforeText;
    bool mHasUpgrades;          // a u8 count and u16s come before the text
};

static const Layout kLayouts[] = {
    { kEEMChat, 2, false },
    { kEEMFullPlayerInformation, 13, false },
    { kEEMGameOptions, 9, false },
    { kEEMLoadOrSaveGame, 16, false },
    { kEEMPlayerSlotInfo, 4, false },
    { kEEMInGameChat, 1, false },
    { kEEMCivUpgradesRequested, 7, true },
    { kEEMCivUpgradesPurchased, 7, true },
    { kEEMFullGameOptions, 49, false },
};

static bool HasPackedUnits(U32 type)
{
    return type == kEEMSelectUnits || type == kEEMAddUnitsToSelectedGroup || type == kEEMAddAndRemoveUnitsFromSelectedGroup;
}

// As the sender packs them: the player, then groups.
static U32 PackUnits(Test &t, unsigned char *packed)
{
    U32 size = 0;
    packed[size++] = (unsigned char)t.Random(0, 16);
    U32 groups = t.Random(1, 6);
    for (U32 i = 0; i < groups; i++) {
        U32 kind = t.Random(0, 3);
        U32 count = t.Random(0, 9);
        packed[size++] = (unsigned char)(kind << 6 | count);
        if (kind == 3)
            count = 0;                  // the marker for no units
        else
            count += kind;              // the bytes of the middle
        for (U32 j = 0; j < count; j++)
            packed[size++] = (unsigned char)t.Random();
    }
    return size;
}

static void MakeBytes(Test &t, U32 type, unsigned char *bytes)
{
    U32 i;
    for (i = 0; i < kRoom; i++)
        bytes[i] = (unsigned char)t.Random();
    bytes[1] = (unsigned char)type;
    if (HasPackedUnits(type)) {
        bytes[5] = (unsigned char)PackUnits(t, bytes + 6);
        return;
    }
    if (type == kEEMSelectTheseUnits) {
        U32 count = t.Random(0, 20);
        memcpy(bytes + 5, &count, sizeof(count));
        return;
    }
    for (i = 0; i < sizeof(kLayouts) / sizeof(kLayouts[0]); i++) {
        if (kLayouts[i].mType != type)
            continue;
        unsigned char *at = bytes + 4 + kLayouts[i].mBeforeText;
        if (kLayouts[i].mHasUpgrades) {
            U32 count = t.Random(0, 20);
            at[-1] = (unsigned char)count;
            at += 2 * count;
        }
        char text[40];
        t.RandomText(text, 30, "abcXYZ 019");
        U32 size = strlen(text) + 2;
        memcpy(at, &size, sizeof(size));
        memcpy(at + 4, text, strlen(text) + 1);
        at[4 + size - 1] = 0;
    }
}

DIFFTEST(MessageFactory, "EEMessage::FUN_004b1b31")
{
    NEMessage *(*make)(unsigned char *);
    t.Function(make);
    while (t.Case(4000)) {
        U32 type = kEEMEdictProposal + t.GetCase() % (kEEMPlayerInformation - kEEMEdictProposal + 1);
        // the factory has none of these, and an unknown type ends the program
        if (type == 0x45 || type == 0x69 || type == kEEMEndCinematic)
            continue;
        unsigned char bytes[kRoom];
        MakeBytes(t, type, bytes);
        EEMessage *message = static_cast<EEMessage *>(make(bytes));
        t.Put((U32)message->GetType());
        t.Put((U32)message->GetOriginatingSlot());
        t.Put((U32)message->mSelectionSerial);
        t.Put(message->GetCanSendWhilePaused());
        t.Put(message->IsResponse(message));
        t.Put(message->GetMessageLabel());
        unsigned char *payload = NULL;
        U32 size = 0;
        message->ExportMessage(&payload, size);
        t.Put(size);
        t.Put(message->ExportSize());
        t.Put(payload, size);
        // a text's end isn't the sender's, and ChangeFormation's last field isn't read
        if (type != kEEMChangeFormation)
            t.Put(memcmp(payload, bytes, size));
        delete[] payload;
        delete message;
    }
}

// --- the packed list of units

DIFFTEST(PackUnits, "EEMSelectUnits::FUN_004bd15a")
{
    unsigned char (*pack)(const std::vector<U32> &, U32, unsigned char *);
    void (*unpack)(const unsigned char *, unsigned char, std::vector<U32> &);
    t.Function(pack);
    t.Find("EEMSelectUnits::FUN_004bd2c4", unpack);
    while (t.Case(3000)) {
        std::vector<U32> units;
        U32 count = t.Random(0, t.OneIn(4) ? 90 : 12);
        U32 middles[4];
        U32 i;
        middles[0] = 0;
        middles[1] = t.Random(0, 0xff);
        middles[2] = t.Random(0xff, 0x101);
        middles[3] = t.Random(0, 0xffff);
        for (i = 0; i < count; i++)
            units.push_back(t.Random(0, 16) << 24 | middles[t.Random(0, 3)] << 8 | t.Random(0, 0xff));
        unsigned char packed[512];
        memset(packed, 0xcd, sizeof(packed));
        unsigned char size = pack(units, t.Random(0, 300), packed);
        t.Put((U32)size);
        t.Put(packed, sizeof(packed));

        std::vector<U32> back;
        unpack(packed, size, back);
        t.Put(back.size());
        for (i = 0; i < back.size(); i++)
            t.Put(back[i]);
    }
}

// --- the host counts the machines that know the settings

typedef std::map<unsigned char, unsigned char> SlotMap;

static bool sIsServer;
static U32 sSent;               // what the server was given to send
static unsigned char sSentType;
static unsigned char sSentTo;
static bool sSentFlag;          // EEMLoadMainScreen's

static bool __fastcall IsServer(EEServer *)
{
    return sIsServer;
}

static S32 __fastcall ProcessLocalUserInput(EEServer *, int, NEMessage *message, unsigned char slot)
{
    sSent++;
    sSentType = message->GetType();
    sSentTo = slot;
    if (sSentType == kEEMLoadMainScreen)
        sSentFlag = static_cast<EEMLoadMainScreen *>(message)->mField_10;
    delete static_cast<EEMessage *>(message);
    return 0;
}

// An EEServer that isn't connected to anything: only the two virtual functions
// and the members that Execute gets to.
static void *sServerFunctions[40];

static EEServer *MakeServer(char *room)
{
    memset(room, 0, sizeof(EEServer));
    EEServer *server = (EEServer *)room;
    sServerFunctions[4] = (void *)IsServer;
    sServerFunctions[6] = (void *)ProcessLocalUserInput;
    *(void ***)room = sServerFunctions;
    new ((void *)&server->mSendToSlots) SlotMap;
    // who plays from which slot, for FUN_004c37c4
    new ((void *)server->mUnknown214) SlotMap;
    for (unsigned char slot = 0; slot < 6; slot++)
        ((SlotMap *)server->mUnknown214)->insert(std::pair<const unsigned char, unsigned char>(slot, 5 - slot));
    return server;
}

DIFFTEST(StartLoadingResponse, "EEMStartLoadingResponse::Execute")
{
    void (EEMStartLoadingResponse::*execute)();
    EEServer **current;
    t.Function(execute);
    t.Find("DAT_0091984c", current);
    char room[sizeof(EEServer)];
    EEServer *server = MakeServer(room);
    *current = server;
    while (t.Case(3000)) {
        sIsServer = !t.OneIn(20);
        sSent = 0;
        sSentType = 0;
        sSentTo = 0;
        sSentFlag = false;
        if (t.OneIn(8))
            server->mNumStartLoadingResponses = 0;
        U32 players = t.Random(1, 6);
        server->SetNumHumanPlayers((unsigned char)players);
        // FUN_004c483a has nobody else to tell then, and leaves the world alone
        server->mNumPlayersGone = (unsigned char)players;
        server->mLoadingState = 0;

        unsigned char bytes[8];
        bytes[0] = 0;
        bytes[1] = kEEMStartLoadingResponse;
        bytes[2] = 0xff;
        bytes[3] = 0;
        bytes[4] = 0;
        bytes[5] = (unsigned char)t.Random(0, 7);
        bytes[6] = (unsigned char)(t.OneIn(5) ? 0xff : t.Random(0, 7));
        bytes[7] = (unsigned char)t.Random(0, 7);
        EEMStartLoadingResponse response(bytes);
        (response.*execute)();

        t.Put((U32)server->mNumStartLoadingResponses);
        t.Put((U32)server->mLoadingState);
        t.Put(sSent);
        t.Put((U32)sSentType);
        t.Put((U32)sSentTo);
        t.Put(sSentFlag);
        t.Put(server->mSendToSlots.size());
        for (SlotMap::iterator slot = server->mSendToSlots.begin(); slot != server->mSendToSlots.end(); ++slot) {
            t.Put((U32)slot->first);
            t.Put((U32)slot->second);
        }
    }
}

// It takes nothing of the options that isn't copied as it is
DIFFTEST(MessageOfOptions, "??0EEMFullGameOptions@@QAE@ABVEEGameOptions@@@Z")
{
    void (EEMFullGameOptions::*construct)(const void *);
    t.Function(construct);
    while (t.Case(500)) {
        static U32 options[0x800 / 4];
        static U32 room[sizeof(EEMFullGameOptions) / 4];
        for (U32 i = 0; i < sizeof(options) / 4; i++)
            options[i] = t.Random();
        UWideString *map = new (&((EEGameOptions *)options)->mMapType) UWideString;
        char text[20];
        t.RandomText(text, sizeof(text) - 1, "abcXYZ 123");
        *map = text;
        memset(room, 0, sizeof(room));
        EEMFullGameOptions *message = (EEMFullGameOptions *)room;
        (message->*construct)(options);
        t.Put(room + 2, 4);              // its type and the slots
        t.Put(message->mIsExecutedAlways);
        t.Put((const char *)message->mMapType);
        U32 end = (U32)&message->mMapType + sizeof(UWideString) - (U32)room;
        t.Put((char *)room + end, sizeof(EEMFullGameOptions) - end);
    }
}
