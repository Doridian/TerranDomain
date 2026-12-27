// The globals of the executable's main source file, "Empire Earth.cpp", which
// makes them when the game starts.
#ifndef EE_EMPIREEARTH_H
#define EE_EMPIREEARTH_H

#include "../common/Types.h"

struct HHOOK__;
struct HINSTANCE__;

class EEWonNet;
class Class_0052aa81;
class EECBEditableCivilization;
class EEArtificialIntelligence;
class EEDatabase;
class EEDataPreLoading;
class EEGraphics;
class EEMusicManager;
class EETechTree;
class EEUIManager;
class ESChecksum;
class GE3DPoint;
class EEMouse;
class EEUserInterface;
class FSFileSpec;
class FSPath;
class NESynchronousCommunications;
class RTSMousePointer;
class RTSRenderObject;
class EEPhysics;
class GEModelManager;
class GEFont;
class GERasterizer;
class GEWindow;
class GERectangle;
class GETextureManager;
class GEViewport;
class GEWindow;
class SEConductor;
class GEViewport;
class SESoundManager;
class TMTimer;
class UResourceFile;
class UString;
class UWideString;

extern EEPhysics *gPhysicsThread;
extern UString DAT_00913a68;            // of the scenario editor's
extern UString DAT_00913aa8;            // its name
extern UString DAT_00913a88;            // the name of the thread that loads ahead
extern EEDataPreLoading *gDataPreLoadingThread;
extern UString DAT_00913a98;            // the graphics thread's name
extern UString DAT_00913a78;            // and the mouse pointer's
extern RTSMousePointer *gMousePointerThread;
extern SEConductor *DAT_00919844;
extern SESoundManager *gSoundManager;
extern EEWonNet *DAT_00919850;
extern EECBEditableCivilization *DAT_00943518;
extern U32 DAT_008abc84;                // all units / DAT_008abc80, rounded up: how much more they push
extern bool DAT_009128c9;               // the game is over
extern UString DAT_00919b48;            // whose campaigns are played: "default"
extern GEViewport DAT_00919470;         // what is seen of the world
extern bool DAT_00919461;               // and whether it's orthographic
extern S32 DAT_008abc80;                // 2000 as a game starts
extern UResourceFile *gResource;               // the game's strings, Language.dll
extern FSPath *DAT_0091978c;           // where the game's files are
extern FSPath *DAT_00919790;           // where the saved games are
extern UString DAT_00919708;           // an archive's extension
extern UString DAT_00919760;           // a file that isn't part of the checksum, encrypted
extern HINSTANCE__ *DAT_0091985c;      // the executable's
extern HHOOK__ *DAT_00919864;          // 00536099's
extern U32 DAT_008aa06c;               // six numbers that the language's strings 50 to 55 can set
extern U32 DAT_008aa070;
extern U32 DAT_008aa074;
extern U32 DAT_008aa078;
extern U32 DAT_008aa07c;
extern U32 DAT_008aa080;
extern TMTimer *sTimer;                // what the physics thread's ticks go by
extern EETechTree DAT_00917de8;        // nobody's: for looking technologies up
extern EEDatabase DAT_009182e8;        // dbobjects, while the unit classes are made
extern EEArtificialIntelligence *gArtificialIntelligence;
extern Class_0052aa81 DAT_00918ea8;
extern U32 DAT_00919420;               // which of the network adapters
extern UString DAT_00919728;           // a saved game's extension
extern EEUIManager *gUIManager;
extern GEFont *gFontArial10;
extern UWideString DAT_00919ae8;               // what went wrong while loading or saving
extern U32 DAT_009193f0;                // the difficulty chosen for a campaign or scenario
extern NESynchronousCommunications *DAT_0091984c;   // an EEServer or an EEClient, NULL without a game
extern bool DAT_0091986c;
extern bool DAT_009128ca;               // the lists of what to draw are there (EERenderObject)
extern bool DAT_009128cb;
extern bool DAT_009128cc;
extern bool DAT_0091945d;               // options: EEAmbientSoundManager's
extern bool DAT_0091945f;               // the music goes by how much fighting there is to see
extern float DAT_009193b4;              // how loud the music is
extern bool DAT_00919465;               // and the weather
extern bool DAT_00919467;               // screenshots are JPEGs, otherwise BMPs
extern bool DAT_00919468;               // the interface is drawn anew in each frame, whatever the renderer can
extern bool DAT_00919469;               // the statistics after a game have a picture of the day behind them
extern U32 DAT_00919448;                // the option for what's transparent
extern bool DAT_00919452;               // the camera goes and sees farther
extern U32 DAT_00919414;                // how many levels of detail of the textures are left out
extern U32 DAT_00919418;                // how much detail models have: 0 as much as the graphic says, 1 half, 2 all
extern bool DAT_0091944f;               // models move between the frames of an animation
extern bool DAT_00919459;               // textures are filtered between their levels
extern bool DAT_00919453;               // the clouds are shown
extern bool DAT_00919454;               // and shadows
extern float DAT_009193a8;              // how fast the view scrolls (EEAScroll)
extern bool DAT_0091945e;               // there is blood
extern bool DAT_00919462;               // units have light and shade
extern float DAT_009193b0;              // option: how loud the sounds are
extern U32 DAT_009193c4;                // what the camera does, by the options (EECameraControl.h)
extern float DAT_009193c0;              // how far the fog begins before the end of the view
extern U32 DAT_009193f4;                // the bits for a pixel of the interface's textures: 16 or 32
extern U32 DAT_009193f8;                // the screen's height in pixels
extern U32 DAT_009193fc;                // and its width
extern bool DAT_00919461;               // the camera sees everything at one scale, not in perspective
extern U32 DAT_008cf760;                // 0 as a game starts
extern UString DAT_009139a8;            // whose campaigns: FUN_00675f8a's
extern UWideString DAT_00919308;        // the name of the one who plays here
extern UWideString DAT_0091931c;        // and in a game of the lobby
extern UWideString DAT_009192b8;        // and of the last game that he hosted
extern UWideString DAT_00913260;        // the version, for those who connect
extern U32 DAT_00919868;                // the checksum of the executable, for them too
extern EEGraphics *gGraphicsThread;
extern EEMusicManager *gMusicManager;
extern GEViewport DAT_00919470;                // what the camera sees of the world
extern S32 DAT_00919430;                       // how many of their largest levels are left out: 0 or 1
extern U32 DAT_00919434;                       // how many bits textures have for a pixel
extern GETextureManager *gTextureManager;
extern GEModelManager *gModelManager;
extern GERasterizer *DAT_00919794;
extern GEWindow *DAT_009197a4;                 // the game's window
extern bool DAT_00919464;                      // the text is written with an input method (IME)
extern UString DAT_009196f8;                   // a campaign's extension
extern UString DAT_00919718;                   // a scenario's extension
extern FSPath *DAT_00919790;                   // where the players' civilizations are
extern UString DAT_00919e50;                   // and their extension
extern UString DAT_00919374;                   // the last game that was saved or loaded, without its extension
extern UString DAT_00919384;                   // and the last scenario
extern UWideString DAT_00919748;               // set at the program's start; the loading form can show it
extern bool DAT_00917998;                      // the menu for games with others was chosen, not one of the others
extern U32 DAT_00917968;                       // 2 as a saved game is loaded; nothing reads it
extern UString DAT_00919394;                   // the password of the account in the lobby, if it's kept
extern UString DAT_008cf538;                   // and what was typed last
extern bool DAT_008b0fa8;                      // set as a game starts
extern UString DAT_00913a58;                   // the name of the interface's thread
extern GEFont *gFontArial10;
extern GEFont *gFontArial12;
extern GEFont *gFontArial14;
extern GEFont *gFontArial18;
extern GEFont *gFontTahoma9;
extern GEFont *gFontTahoma10;
extern GEFont *gFontTahoma12;
extern GEFont *gFontTahoma16;
extern GEFont *DAT_009197dc;
extern GEFont *DAT_009197e0;
extern GEFont *DAT_009197e4;
extern GEFont *DAT_009197e8;
extern GEFont *DAT_009197ec;
extern GEFont *DAT_009197f0;
extern GEFont *gFontArial16;
extern GEFont *gFontArial18;
extern GEFont *gFontArial20;
extern GEFont *gFontArial24;
extern GEFont *gFontArial36;
extern GEFont *gFontArial48;
extern GEFont *gFontArial72;
extern GEFont *gFontArial8;
extern GEFont *gFontArial9;
extern GEFont *gFontCourier10;
extern GEFont *gFontCourier12;
extern GEFont *gFontCourier14;
extern GEFont *gFontCourier8;
extern GEFont *gFontTahoma10;
extern GEFont *gFontTahoma14;
extern GEFont *gFontTahoma18;
extern GEFont *gFontTahoma20;
extern GEFont *gFontTahoma24;
extern GEFont *gFontTahoma36;
extern GEFont *gFontTahoma48;
extern GEFont *gFontTahoma72;
extern GEFont *gFontTahoma8;
extern GEFont *gFontTimesNewRoman10;
extern GEFont *gFontTimesNewRoman12;
extern GEFont *gFontTimesNewRoman14;
extern GEFont *gFontTimesNewRoman9;
extern U32 DAT_00919428;                       // the screen
extern bool DAT_00941444;                       // whether the building that the player is placing is shown
extern EEUserInterface *gUserInterfaceThread;
extern EEMouse *gMouse;
extern GEWindow *DAT_009197a4;           // the game's window

extern RTSRenderObject *DAT_00943304;    // what draws the interface,
extern RTSRenderObject *DAT_00943308;    // the water,
extern RTSRenderObject *DAT_0094330c;    // the units,
extern RTSRenderObject *DAT_00943310;    // the shadows on the ground,
extern RTSRenderObject *DAT_00943314;    // the ground,
extern RTSRenderObject *DAT_00943318;    // the effects before all that

void FUN_0053529d(U32 width, U32 height, bool);     // sets the resolution
void FUN_00535c52();                            // lets go of what the graphics have of a game
void FUN_005351e8(const GERectangle &rectangle);    // where the world is shown, on a screen of 1600 by 1200 units
void FUN_00499a65();                            // clears 9 of 12 bytes at 008cf6d8
// plays the sound in a file with a name, .wav or .mp3; instance is -1 if there's none
extern UWideString DAT_00913b48;        // the names of the campaigns' files, without the extension: the first,
extern UWideString DAT_00913b30;        // the second,
extern UWideString DAT_00913b18;        // the third,
extern UWideString DAT_00913b00;        // the fourth,
extern UWideString DAT_00913ae8;        // one that no button starts,
extern UWideString DAT_00913ad0;        // and the learning campaign
void FUN_00534d67();                            // loads what the graphics need in a game
void FUN_00663432();                            // leaves the game, as a server or a client
void FUN_00534f42();                            // finds the data archive of the campaign again
// logs a text, and with a checksum whether the world has the same
void FUN_0053c193(const GE3DPoint &location, GE3DPoint &result, float &depth);     // where the frame shows a place
void FUN_0053bb63(const UString &text, bool locksWorld, const ESChecksum *checksum);
void FUN_00535c1f();                            // stops the music and the sounds
void FUN_00534d27();                            // makes sTimer
void FUN_005346e4(U32 player, bool alliesToo);  // the computer's players attack him

void FUN_0053590d(U32 width, U32 height, U32 depth, bool);  // the video mode
bool FUN_00522c91(const char *commandLine);     // takes the command line to pieces
bool FUN_00522a36(const char *commandLine);     // and does what it says, once the game is there
bool FUN_005360ca();                            // makes all parts of the game
void FUN_00536308();                            // and the last of it, after the films
void FUN_00538867();                            // plays the films
bool FUN_0053883f();                            // whether this is the only one
void FUN_00535fcc();                            // ends a game: each thread is stopped before what it uses is let go of
void FUN_00534b1f();                            // registers what is saved with a game
U32 FUN_00534814(FSFileSpec &directory, const UString &name, bool);    // files' checksum
S32 FUN_004f43a5();                             // nothing: 0 (many functions of the original are folded into it)
void FUN_004dda35(U32 itemsPerChunk, U32 maximumChunks);    // the sizes of two pools of the graphics thread
void FUN_004eb0e0(U32 itemsPerChunk, U32 maximumChunks);
void FUN_004ddd2a();                            // and frees them
void FUN_004eb2fe();
void FUN_005f88cf();                            // makes a table of distances
void FUN_00535c70();                            // tells the managers where the files are

#endif
