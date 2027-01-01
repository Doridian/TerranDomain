// The port's network plug-in, in the place of "TCP Protocol.dll" (docs/NETWORK.md, "The port's transport").
#ifndef TD_NETWORK_H
#define TD_NETWORK_H

#include <string>

// The meeting server's address (server/), for games over the internet: a name or address, with ":port" if it's another than
// 33335, or on a page the address of a WebSocket. $TD_SERVER goes first. "": there is none
void NetworkRegister(const std::string &server);

// Whether games are hosted and listed over the internet, by the meeting server, or on the local network, which the server
// doesn't hear of. A page only has the first. By a game's code one can join either way
void NetworkSetInternet(bool isInternet);
bool NetworkIsInternet();

// The code by which others join the game that is hosted here over the internet. Waits for it so long; "": the server doesn't answer
std::string NetworkWaitForCode(unsigned int milliseconds);

// Whether the last game couldn't be hosted because another program, or copy of the game, has the port; and which that is
bool NetworkIsPortTaken(unsigned &port);

#endif
