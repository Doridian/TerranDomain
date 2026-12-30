// The plug-ins of a game that is only computed: each says that all is well.
#ifndef TD_SILENT_PLUGINS_H
#define TD_SILENT_PLUGINS_H

void SilentRegisterSound();         // in the place of Miles' mixer: keeps what it is told of each sound, and plays none
void SilentRegisterNetwork();       // in the place of TCP: a game that nobody else hears of

#endif
