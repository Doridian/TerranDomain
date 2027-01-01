// The port's network plug-in, in the place of "TCP Protocol.dll" (docs/NETWORK.md, "The port's transport").
#ifndef TD_NETWORK_H
#define TD_NETWORK_H

void NetworkRegister();

// Whether the last game couldn't be hosted because another program, or copy of the game, has the port; and which that is
bool NetworkIsPortTaken(unsigned &port);

#endif
