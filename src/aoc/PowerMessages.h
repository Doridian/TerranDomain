// The orders that The Art of Conquest's powers add: what a player's selected units do, or his buildings.
#ifndef AOC_POWERMESSAGES_H
#define AOC_POWERMESSAGES_H

#include "../ee/EEMessage.h"

// One that has nothing but its selection (our name)
class EEMPowerOrder : public EEMessage {
public:
    EEMPowerOrder(unsigned char type) : EEMessage(type) {}

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message) { return false; }
};

// Fanaticism: the selected units fight better for a while, and lose some of their hit points.
class EEMGoFanatic : public EEMPowerOrder {
public:
    EEMGoFanatic() : EEMPowerOrder(kEEMGoFanatic) {}
    EEMGoFanatic(unsigned char *payload) : EEMPowerOrder(kEEMGoFanatic) { ImportMessage(payload); }

    virtual void Execute();
    virtual char *GetMessageLabel() const { return (char *)"Go Fanatic"; }
};

// Just In Time Manufacturing, on or off: what is ordered while it's on is made at once, for more.
class EEMJITManufacturing : public EEMPowerOrder {
public:
    EEMJITManufacturing() : EEMPowerOrder(kEEMJITManufacturing) {}
    EEMJITManufacturing(unsigned char *payload) : EEMPowerOrder(kEEMJITManufacturing) { ImportMessage(payload); }

    virtual void Execute();
    virtual char *GetMessageLabel() const { return (char *)"JIT Manufacturing"; }
};

// The market's: buys or sells a hundred of a resource for gold, or five times that.
class EEMExchangeResources : public EEMPowerOrder {
public:
    EEMExchangeResources(bool isSale, S32 resource, bool isFive)
        : EEMPowerOrder(kEEMExchangeResources), mIsSale(isSale), mResource(resource), mIsFive(isFive) {}
    EEMExchangeResources(unsigned char *payload) : EEMPowerOrder(kEEMExchangeResources) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual void Execute();
    virtual char *GetMessageLabel() const { return (char *)"Exchange Resources"; }

    bool mIsSale;
    S32 mResource;
    bool mIsFive;
};

#endif
