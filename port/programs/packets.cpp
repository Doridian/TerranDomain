// Made-up packets for the messages' import functions (docs/NETWORK.md, "What a port has to check"):
//   packets [SEED [COUNT]]
// Some are of random bytes, some are messages that were taken before with bytes changed, cut off or put into a tick's answer.
// None may crash or read what isn't its own (make packets has the sanitizers look), and one that is taken has to be the same
// again after it's written and read once more.
#include "../../src/ee/EEMessages.h"
#include "../../src/lle/NEMessages.h"
#include "../../src/lle/NEPacket.h"

#include <stdio.h>
#include <stdlib.h>

#include <algorithm>
#include <random>
#include <vector>

typedef std::vector<unsigned char> Bytes;

static Bytes Write(NEMessage &message)
{
    unsigned char *bytes = NULL;
    U32 size = 0;
    message.ExportMessage(&bytes, size);
    Bytes result(bytes, bytes + size);
    delete[] bytes;
    return result;
}

int main(int count, char **arguments)
{
    std::mt19937 random(count > 1 ? (unsigned)atoi(arguments[1]) : 1);
    U32 cases = count > 2 ? (U32)atoi(arguments[2]) : 300000;
    std::vector<Bytes> known[256];
    U32 taken = 0, kinds = 0;
    NEMessage::RegisterKnownMessages();
    EEMessage::FUN_004b18a8();
    for (U32 i = 0; i < cases; i++) {
        unsigned char type = (unsigned char)(random() % 0xb0);
        Bytes packet;
        U32 way = random() % 4;
        if (way == 0 || known[type].empty()) {
            packet.resize(random() % (random() % 8 == 0 ? 1400 : 80));
            bool isSmall = random() % 2 != 0;               // counts that may well be right
            for (U32 j = 0; j < packet.size(); j++)
                packet[j] = (unsigned char)(isSmall ? (random() % 3 == 0 ? random() % 8 : 0) : random());
        } else {
            packet = known[type][random() % known[type].size()];
            for (U32 j = random() % 4; j > 0 && !packet.empty(); j--)
                packet[random() % packet.size()] = (unsigned char)random();
            if (way == 2)
                packet.resize(random() % (packet.size() + 1));
        }
        if (packet.size() > 1)
            packet[1] = type;
        if (way == 3 && !known[type].empty()) {             // two in an answer
            Bytes answer(4 + 4 + 4 + 2, 0);
            answer[1] = kNEMCommunicationsTickResponse;
            answer.push_back((unsigned char)(2 + (random() % 8 == 0)));
            answer.insert(answer.end(), known[type][0].begin(), known[type][0].end());
            answer.insert(answer.end(), packet.begin(), packet.end());
            packet = answer;
        }
        // its own memory, of its own size
        unsigned char *bytes = new unsigned char[packet.size() + 1];
        std::copy(packet.begin(), packet.end(), bytes);
        NEMessage *message = NEPacket::ConvertToMessage(bytes, (U32)packet.size());
        delete[] bytes;
        if (message == NULL)
            continue;
        taken++;
        Bytes first = Write(*message);
        message->Dereference();
        if (first.size() > packet.size()) {
            printf("packets: type %x: %zu bytes of %zu\n", type, first.size(), packet.size());
            return 1;
        }
        message = NEPacket::ConvertToMessage(first.data(), (U32)first.size());
        if (message == NULL || Write(*message) != first) {
            printf("packets: type %x isn't the same again\n", type);
            return 1;
        }
        message->Dereference();
        if (first[1] == type && known[type].size() < 50) {
            kinds += known[type].empty();
            known[type].push_back(first);
        }
    }
    printf("packets: %u made, %u taken, of %u types\n", cases, taken, kinds);
    return 0;
}
