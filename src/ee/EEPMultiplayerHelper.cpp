#include "EEPMultiplayerHelper.h"

#include "../lle/FSFile.h"
#include "../lle/NESynchronousClient.h"
#include "../lle/NESynchronousServer.h"
#include "../lle/UString.h"
#include "EEPhysics.h"
#include "EmpireEarth.h"

UString EEPMultiplayerHelper::DAT_00919948("EEPMultiplayerHelper-NemmMessageNumber");
UString EEPMultiplayerHelper::DAT_00919930("EEPMultiplayerHelper-NescCt");
UString EEPMultiplayerHelper::DAT_00919920("EEPMultiplayerHelper-NescPt");
UString EEPMultiplayerHelper::DAT_00919910("EEPMultiplayerHelper-NescommCt");
UString EEPMultiplayerHelper::DAT_00919900("EEPMultiplayerHelper-NescommLastTickRecvd");
UString EEPMultiplayerHelper::DAT_009198f0("EEPMultiplayerHelper-sNessLastCt");
UString EEPMultiplayerHelper::DAT_009198e0("EEPMultiplayerHelper-NessCt");
UString EEPMultiplayerHelper::DAT_009198d0("EEPMultiplayerHelper-NessPt");

EEPMultiplayerHelper::EEPMultiplayerHelper() : FSPersistent(8)
{
}

EEPMultiplayerHelper::~EEPMultiplayerHelper()
{
}

FSPersistent *EEPMultiplayerHelper::CreateDefault() const
{
    return new EEPMultiplayerHelper;
}

// The places of the ticks are the server's and the client's own (the names of the
// labels say which); only the physics ticks are taken over again
S32 EEPMultiplayerHelper::Load(U32 major, U32 minor, FSFile *file)
{
    U32 processedTicks = 0;
    U32 lastTickReceived = 0;
    U32 serverLastTick = 0;
    U32 serverTick = 0;
    U32 serverPhysicsTick = 0;
    U32 clientTick = 0;
    U32 clientPhysicsTick = 0;
    U32 messageNumber = 0;

    S32 result = gPhysicsThread->FUN_0054664b(major, minor, *file);
    if (result == keseOK)
        result = file->Read(messageNumber);
    if (result == keseOK)
        result = file->Read(clientTick);
    if (result == keseOK)
        result = file->Read(clientPhysicsTick);
    if (result == keseOK)
        result = file->Read(processedTicks);
    if (result == keseOK)
        result = file->Read(lastTickReceived);
    if (result == keseOK)
        result = file->Read(serverLastTick);
    if (result == keseOK)
        result = file->Read(serverTick);
    if (result == keseOK)
        result = file->Read(serverPhysicsTick);
    if (result == keseOK && DAT_0091984c != NULL) {
        NESynchronousCommunications *communications = dynamic_cast<NESynchronousCommunications *>(DAT_0091984c);
        if (DAT_0091984c->IsServer()) {
            NESynchronousServer *server = dynamic_cast<NESynchronousServer *>(DAT_0091984c);
            server->SetCurrentPhysicsTick(serverPhysicsTick);
        } else {
            NESynchronousClient *client = dynamic_cast<NESynchronousClient *>(DAT_0091984c);
            client->SetCurrentPhysicsTick(clientPhysicsTick);
        }
    }
    return result;
}

// Version 0.12 would leave the physics thread out, but never gets there: up to it, there's nothing
S32 EEPMultiplayerHelper::Save(U32 major, U32 minor, FSFile *file)
{
    S32 result = keseOK;
    U32 processedTicks = 0;
    U32 lastTickReceived = 0;
    U32 serverLastTick = 0;
    U32 serverTick = 0;
    U32 serverPhysicsTick = 0;
    U32 clientTick = 0;
    U32 clientPhysicsTick = 0;
    U32 messageNumber = 0;

    if (major <= 0 && minor <= 12)
        return keseOK;
    if (major == 0 && minor == 12) {
        NESynchronousCommunications *communications = dynamic_cast<NESynchronousCommunications *>(DAT_0091984c);
        processedTicks = communications->GetNumberOfCTsProcessedInPhysics();
        lastTickReceived = communications->GetLastTickReceived();
        if (DAT_0091984c->IsServer()) {
            NESynchronousServer *server = dynamic_cast<NESynchronousServer *>(DAT_0091984c);
            serverLastTick = server->GetLastCTMessageID();
            serverTick = server->GetCurrentCommunicationsTick();
            serverPhysicsTick = server->GetCurrentPhysicsTick();
            messageNumber = server->GetMessageManagerCurrentMessageNumber();
        } else {
            NESynchronousClient *client = dynamic_cast<NESynchronousClient *>(DAT_0091984c);
            clientTick = client->GetCurrentCommunicationsTick();
            clientPhysicsTick = client->GetCurrentPhysicsTick();
        }
        result = file->Write(messageNumber);
        if (result != keseOK)
            return result;
        result = file->Write(clientTick);
        if (result != keseOK)
            return result;
        result = file->Write(clientPhysicsTick);
        if (result != keseOK)
            return result;
        result = file->Write(processedTicks);
        if (result != keseOK)
            return result;
        result = file->Write(lastTickReceived);
        if (result != keseOK)
            return result;
        result = file->Write(serverLastTick);
        if (result != keseOK)
            return result;
        result = file->Write(serverTick);
        if (result != keseOK)
            return result;
        result = file->Write(serverPhysicsTick);
        return result;
    } else {
        NESynchronousCommunications *communications = dynamic_cast<NESynchronousCommunications *>(DAT_0091984c);
        processedTicks = communications->GetNumberOfCTsProcessedInPhysics();
        lastTickReceived = communications->GetLastTickReceived();
        if (DAT_0091984c->IsServer()) {
            NESynchronousServer *server = dynamic_cast<NESynchronousServer *>(DAT_0091984c);
            serverLastTick = server->GetLastCTMessageID();
            serverTick = server->GetCurrentCommunicationsTick();
            serverPhysicsTick = server->GetCurrentPhysicsTick();
            messageNumber = server->GetMessageManagerCurrentMessageNumber();
        } else {
            NESynchronousClient *client = dynamic_cast<NESynchronousClient *>(DAT_0091984c);
            clientTick = client->GetCurrentCommunicationsTick();
            clientPhysicsTick = client->GetCurrentPhysicsTick();
        }
        result = gPhysicsThread->FUN_0054744b(major, minor, *file);
        if (result != keseOK)
            return result;
        result = file->Write(messageNumber);
        if (result != keseOK)
            return result;
        result = file->Write(clientTick);
        if (result != keseOK)
            return result;
        result = file->Write(clientPhysicsTick);
        if (result != keseOK)
            return result;
        result = file->Write(processedTicks);
        if (result != keseOK)
            return result;
        result = file->Write(lastTickReceived);
        if (result != keseOK)
            return result;
        result = file->Write(serverLastTick);
        if (result != keseOK)
            return result;
        result = file->Write(serverTick);
        if (result != keseOK)
            return result;
        result = file->Write(serverPhysicsTick);
        return result;
    }
}
