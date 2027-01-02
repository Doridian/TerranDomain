// The rows of the game's tables, db\*.dat (docs/FORMATS.md). Written by
// tools/dat.py rows from config/dat/, which has the evidence for each name:
// change them there.
#ifndef EE_DBROWS_H
#define EE_DBROWS_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"

#ifdef PORT
#include "../common/Edition.h"

class DbRowReader;
#endif

struct DbAIUnitTargetingRow {
    char name[100];
    S32 value;
    S32 index;
    S32 field_6c;
    S32 field_70;
    S32 field_74;
    S32 field_78;
    S32 field_7c;
    S32 field_80;
    S32 field_84;
    S32 field_88;
    S32 field_8c;
    S32 field_90;
    S32 field_94;
    S32 field_98;
    S32 field_9c;

#ifdef PORT
    void Read(DbRowReader &from);
    static U32 GetFileSize() { return 160; }
#endif
};

ASSERT_SIZE(DbAIUnitTargetingRow, 0xa0);

struct DbAmbientSoundRow {
    char name[100];
    S32 value;
    S32 index;
    S32 sound;                          // dbsounds.index
    float field_70;
    float field_74;
    float field_78;
    float field_7c;
    float field_80;
    S32 field_84;
    S32 field_88;
    S32 field_8c;
    S32 field_90;
    S32 field_94;

#ifdef PORT
    void Read(DbRowReader &from);
    static U32 GetFileSize() { return 152; }
#endif
};

ASSERT_SIZE(DbAmbientSoundRow, 0x98);

struct DbAnimalRow {
    char name[100];
    S32 value;
    S32 index;
    S32 object;                         // dbobjects.index
    S32 field_70;
    S32 field_74;
    bool field_78;
    unsigned char pad_79[3];
    S32 field_7c;
    S32 field_80;
    bool field_84;
    bool field_85;
    unsigned char pad_86[2];
    S32 field_88;
    S32 field_8c;
    S32 field_90;
    S32 field_94;
    bool field_98;
    unsigned char pad_99[3];
    float field_9c;
    S32 field_a0;
    S32 field_a4;
    S32 field_a8;
    S32 field_ac;
    S32 field_b0;
    S32 field_b4;
    bool field_b8;
    bool field_b9;
    bool field_ba;
    bool field_bb;
    bool field_bc;
    bool field_bd;
    unsigned char pad_be[2];
    float field_c0;
    float field_c4;
    S32 field_c8;
    S32 field_cc;
    S32 field_d0;
    S32 field_d4;
    float field_d8;
    S32 field_dc;
    S32 field_e0;
    S32 field_e4;                       // dbgraphics.index
    S32 field_e8;                       // dbgraphics.index
    S32 field_ec;                       // dbgraphics.index
    S32 field_f0;                       // dbgraphics.index
    S32 field_f4;
    S32 field_f8;
    S32 field_fc;
    S32 field_100;
    S32 field_104;
    S32 field_108;
    S32 field_10c;

#ifdef PORT
    void Read(DbRowReader &from);
    static U32 GetFileSize() { return 272; }
#endif
};

ASSERT_SIZE(DbAnimalRow, 0x110);

struct DbAreaEffectRow {
    char name[100];
    S32 value;
    S32 index;
    S32 kind;
    S32 shape;
    S32 field_74;                       // dbgfxeffects.index
    S32 unitSet;                        // dbunitset.index
    S32 relation;
    S32 field_80;                       // dbgfxeffects.index
    S32 graphic;                        // dbgraphics.index
    S32 field_88;
    S32 field_8c;
    S32 field_90;
    S32 field_94;
    S32 field_98;
    float radius;
    float red;
    float green;
    float blue;
    float field_ac;
    float field_b0;
    bool field_b4;
    bool field_b5;
    bool field_b6;
    bool field_b7;
    bool field_b8;
    unsigned char pad_b9[3];

#ifdef PORT
    void Read(DbRowReader &from);
    static U32 GetFileSize() { return 188; }
#endif
};

ASSERT_SIZE(DbAreaEffectRow, 0xbc);

struct DbButtonRow {
    char name[100];
    char file[100];
    S32 value;
    S32 index;
    S32 field_d0;
    S32 field_d4;
    S32 field_d8;
    S32 uiLocation;

#ifdef PORT
    void Read(DbRowReader &from);
    static U32 GetFileSize() { return 224; }
#endif
};

ASSERT_SIZE(DbButtonRow, 0xe0);

struct DbCalamityRow {
    char name[100];
    float field_64;
    float field_68;
    float field_6c;
    float field_70;
    S32 field_74;
    float field_78;
    S32 value;
    S32 index;
    S32 classType;
    S32 field_88;
    S32 field_8c;
    S32 field_90;
    S32 field_94;
    S32 field_98;
    S32 field_9c;
    S32 field_a0;
    S32 field_a4;
    S32 field_a8;
    S32 field_ac;
    S32 field_b0;
    S32 field_b4;
    S32 field_b8;
    S32 field_bc;
    S32 field_c0;
    S32 field_c4;
    S32 field_c8;
    bool field_cc;
    bool field_cd;
    unsigned char pad_ce[2];
    bool field_d0;
    bool field_d1;
    unsigned char pad_d2[2];
    S32 field_d4;
    S32 field_d8;
    S32 field_dc;
    S32 field_e0;
    S32 nameString;                     // a string of Language.dll
    bool field_e8;
    unsigned char pad_e9[3];

#ifdef PORT
    void Read(DbRowReader &from);
    static U32 GetFileSize() { return 236; }
#endif
};

ASSERT_SIZE(DbCalamityRow, 0xec);

struct DbCivilizationRow {
    S32 value;
    S32 index;
    char name[100];
    S32 nameString;                     // a string of Language.dll
    S32 costIncrease;
    S32 unitSet;                        // dbunitset.index
    float bonuses[74];
#ifdef PORT
    // The Art of Conquest's, else 0
    float powerBonuses[46];
#endif

#ifdef PORT
    void Read(DbRowReader &from);
    static U32 GetFileSize() { return IsConquest() ? 600 : 416; }
#endif
};

ASSERT_SIZE(DbCivilizationRow, 0x1a0);

struct DbCliffTerrainRow {
    char name[100];
    S32 value;
    S32 index;
    S32 field_6c;
    S32 field_70;
    S32 field_74;
    bool field_78;
    unsigned char pad_79[3];

#ifdef PORT
    void Read(DbRowReader &from);
    static U32 GetFileSize() { return 124; }
#endif
};

ASSERT_SIZE(DbCliffTerrainRow, 0x7c);

struct DbColorTableRow {
    char name[100];
    S32 value;
    S32 index;
    float field_6c[3];
    float field_78[3];
    float field_84[3];
    S32 field_90;
    S32 field_94;
    S32 field_98;
    S32 field_9c;
    S32 field_a0;
    S32 field_a4;

#ifdef PORT
    void Read(DbRowReader &from);
    static U32 GetFileSize() { return 168; }
#endif
};

ASSERT_SIZE(DbColorTableRow, 0xa8);

struct DbCPBehaviorRow {
    S32 value;
    S32 index;
    S32 aMin;
    S32 aMax;
    S32 a;
    S32 bMin;
    S32 bMax;
    S32 b;
    S32 field_20;
    S32 cMin;
    S32 cMax;
    S32 cDivisor;
    float c;
    bool inEditor;
    unsigned char pad_35[3];

    DbCPBehaviorRow() { inEditor = false; }

#ifdef PORT
    void Read(DbRowReader &from);
    static U32 GetFileSize() { return 56; }
#endif
};

ASSERT_SIZE(DbCPBehaviorRow, 0x38);

struct DbEffectRow {
    S32 value;
    S32 index;
    float set;
    float add;
    float multiply;
    S32 object;                         // dbobjects.index
    S32 newObject;                      // dbobjects.index
    S32 unitSet;                        // dbunitset.index
    S32 type;
    S32 graphic;                        // dbgraphics.index
    S32 tech;                           // dbtechtree.id
    S32 attribute;
    S32 sound;                          // dbsounds.index
    S32 button;                         // dbbuttons.index
    S32 behavior;
    S32 field_3c;
    S32 field_40;
#ifdef PORT
    // The Art of Conquest's, else 0
    S32 field_aoc_44;
    S32 field_aoc_48;
    S32 field_aoc_4c;
    S32 field_aoc_50;
    bool field_aoc_54;
#endif

#ifdef PORT
    void Read(DbRowReader &from);
    static U32 GetFileSize() { return IsConquest() ? 88 : 68; }
#endif
};

ASSERT_SIZE(DbEffectRow, 0x44);

struct DbEventRow {
    char name[100];
    S32 value;

#ifdef PORT
    void Read(DbRowReader &from);
    static U32 GetFileSize() { return 104; }
#endif
};

ASSERT_SIZE(DbEventRow, 0x68);

struct DbFamilyRow {
    char name[100];
    S32 value;
    S32 index;
    S32 damagePercent[68];

#ifdef PORT
    void Read(DbRowReader &from);
    static U32 GetFileSize() { return 380; }
#endif
};

ASSERT_SIZE(DbFamilyRow, 0x17c);

struct DbGameVariantRow {
    char name[100];
    S32 value;
    S32 index;
    float field_6c;
    S32 field_70;
    float field_74;
    S32 field_78;
    float field_7c;
    S32 field_80;
    float field_84;
    S32 field_88;
    float field_8c;
    S32 field_90;
    float field_94;
    S32 field_98;
    float field_9c;
    S32 field_a0;
    float field_a4;
    S32 field_a8;
    float field_ac;
    S32 field_b0;
    float field_b4;
    S32 field_b8;
    float field_bc;
    float field_c0;
    float field_c4;
    S32 field_c8;
    S32 field_cc;
    float field_d0;
    float field_d4;
    float field_d8;
    S32 field_dc;                       // dbunitset.index
    float field_e0;
    S32 field_e4;
    S32 field_e8;
    S32 field_ec;
    S32 field_f0;
    S32 field_f4;
    S32 field_f8;
    S32 field_fc;
    S32 field_100;
    S32 field_104;
    S32 field_108;
    bool field_10c;
    unsigned char pad_10d[3];
    S32 field_110;

#ifdef PORT
    void Read(DbRowReader &from);
    static U32 GetFileSize() { return 276; }
#endif
};

ASSERT_SIZE(DbGameVariantRow, 0x114);

struct DbGfxEffectRow {
    char name[100];
    S32 value;
    S32 index;
    S32 field_6c;
    S32 field_70;
    S32 graphic;                        // dbgraphics.index
    float field_78;
    float field_7c;
    float field_80;
    S32 field_84;
    S32 field_88;
    S32 field_8c;
    S32 field_90;
    S32 field_94;
    S32 field_98;
    S32 field_9c;                       // dbgfxeffects.index
    S32 field_a0;                       // dbgfxeffects.index
    S32 field_a4;                       // dbgfxeffects.index
    S32 nameString;                     // a string of Language.dll
    float field_ac;
    float field_b0;
    float field_b4;
    float field_b8;
    float field_bc;
    float field_c0;
    float field_c4;
    float field_c8;
    float field_cc;
    float field_d0;
    float field_d4;
    float field_d8;
    bool field_dc;
    bool field_dd;
    bool field_de;
    bool field_df;
    bool field_e0;
    unsigned char pad_e1[3];
    S32 field_e4;

#ifdef PORT
    void Read(DbRowReader &from);
    static U32 GetFileSize() { return 232; }
#endif
};

ASSERT_SIZE(DbGfxEffectRow, 0xe8);

struct DbGraphicRow {
    char name[100];
    S32 value;
    S32 index;
    bool field_6c;
    unsigned char pad_6d[3];
    S32 field_70;
    S32 field_74;
    bool field_78;
    unsigned char pad_79[3];
    S32 firstFrame0;
    S32 lastFrame0;
    S32 field_84;
    bool field_88;
    unsigned char pad_89[3];
    S32 field_8c;
    S32 field_90;
    S32 field_94;
    S32 sound0;                         // dbsounds.index
    S32 otherSound0;                    // dbsounds.index
    bool field_a0;
    bool field_a1;
    unsigned char pad_a2[2];
    S32 firstFrame13;
    S32 lastFrame13;
    S32 field_ac;
    bool field_b0;
    unsigned char pad_b1[3];
    S32 field_b4;
    S32 field_b8;
    S32 field_bc;
    S32 sound13;                        // dbsounds.index
    S32 otherSound13;                   // dbsounds.index
    bool field_c8;
    bool field_c9;
    unsigned char pad_ca[2];
    S32 firstFrame7;
    S32 lastFrame7;
    S32 field_d4;
    bool field_d8;
    unsigned char pad_d9[3];
    S32 field_dc;
    S32 field_e0;
    S32 field_e4;
    S32 sound7;                         // dbsounds.index
    S32 otherSound7;                    // dbsounds.index
    bool field_f0;
    bool field_f1;
    unsigned char pad_f2[2];
    S32 firstFrame8;
    S32 lastFrame8;
    S32 field_fc;
    bool field_100;
    unsigned char pad_101[3];
    S32 field_104;
    S32 field_108;
    S32 field_10c;
    S32 sound8;                         // dbsounds.index
    S32 otherSound8;                    // dbsounds.index
    bool field_118;
    bool field_119;
    unsigned char pad_11a[2];
    S32 firstFrame4;
    S32 lastFrame4;
    S32 field_124;
    bool field_128;
    unsigned char pad_129[3];
    S32 field_12c;
    bool field_130;
    bool field_131;
    unsigned char pad_132[2];
    S32 firstFrame5;
    S32 lastFrame5;
    S32 field_13c;
    bool field_140;
    unsigned char pad_141[3];
    S32 field_144;
    bool field_148;
    bool field_149;
    unsigned char pad_14a[2];
    S32 firstFrame12;
    S32 lastFrame12;
    S32 field_154;
    bool field_158;
    unsigned char pad_159[3];
    S32 field_15c;
    S32 field_160;
    S32 field_164;
    S32 sound12;                        // dbsounds.index
    S32 otherSound12;                   // dbsounds.index
    bool field_170;
    bool field_171;
    unsigned char pad_172[2];
    S32 firstFrame11;
    S32 lastFrame11;
    S32 field_17c;
    bool field_180;
    unsigned char pad_181[3];
    S32 field_184;
    S32 field_188;
    S32 field_18c;
    S32 sound11;                        // dbsounds.index
    S32 otherSound11;                   // dbsounds.index
    bool field_198;
    bool field_199;
    unsigned char pad_19a[2];
    S32 firstFrame9;
    S32 lastFrame9;
    S32 field_1a4;
    bool field_1a8;
    unsigned char pad_1a9[3];
    S32 field_1ac;
    S32 field_1b0;
    S32 field_1b4;
    S32 sound9;                         // dbsounds.index
    S32 otherSound9;                    // dbsounds.index
    bool field_1c0;
    bool field_1c1;
    unsigned char pad_1c2[2];
    S32 firstFrame10;
    S32 lastFrame10;
    S32 field_1cc;
    bool field_1d0;
    unsigned char pad_1d1[3];
    S32 field_1d4;
    S32 field_1d8;
    S32 field_1dc;
    S32 sound10;                        // dbsounds.index
    S32 otherSound10;                   // dbsounds.index
    bool field_1e8;
    bool field_1e9;
    unsigned char pad_1ea[2];
    S32 firstFrame6;
    S32 lastFrame6;
    S32 field_1f4;
    bool field_1f8;
    unsigned char pad_1f9[3];
    S32 field_1fc;
    S32 field_200;
    S32 field_204;
    S32 sound6;                         // dbsounds.index
    S32 otherSound6;                    // dbsounds.index
    bool field_210;
    bool field_211;
    unsigned char pad_212[2];
    S32 firstFrame3;
    S32 lastFrame3;
    S32 field_21c;
    bool field_220;
    unsigned char pad_221[3];
    S32 field_224;
    S32 field_228;
    S32 field_22c;
    S32 sound3;                         // dbsounds.index
    S32 otherSound3;                    // dbsounds.index
    bool field_238;
    bool field_239;
    unsigned char pad_23a[2];
    S32 firstFrame1;
    S32 lastFrame1;
    S32 field_244;
    bool field_248;
    unsigned char pad_249[3];
    S32 field_24c;
    S32 field_250;
    S32 field_254;
    S32 sound1;                         // dbsounds.index
    S32 otherSound1;                    // dbsounds.index
    bool field_260;
    bool field_261;
    unsigned char pad_262[2];
    S32 firstFrame2;
    S32 lastFrame2;
    S32 field_26c;
    bool field_270;
    unsigned char pad_271[3];
    S32 field_274;
    S32 field_278;
    S32 field_27c;
    S32 sound2;                         // dbsounds.index
    S32 otherSound2;                    // dbsounds.index
    bool field_288;
    unsigned char pad_289[3];
    S32 field_28c;
    bool field_290;
    unsigned char pad_291[3];
    S32 field_294;
    S32 field_298;
    S32 field_29c;
    S32 field_2a0;
    S32 field_2a4;
    S32 field_2a8;
    S32 field_2ac;
    bool field_2b0;
    unsigned char pad_2b1[3];
    float field_2b4;
    S32 field_2b8;
    float field_2bc;
    S32 field_2c0;
    S32 field_2c4;
    bool field_2c8;
    unsigned char pad_2c9[3];

#ifdef PORT
    void Read(DbRowReader &from);
    static U32 GetFileSize() { return 716; }
#endif
};

ASSERT_SIZE(DbGraphicRow, 0x2cc);

struct DbMusicRow {
    char name[100];
    float field_64;
    float field_68;
    char file[52];
    float field_a0;
    float field_a4;
    float field_a8;
    float field_ac;
    S32 field_b0;
    bool field_b4;
    bool field_b5;
    bool field_b6;
    bool field_b7;
    bool field_b8;
    bool field_b9;
    bool field_ba;
    bool field_bb;
    bool field_bc;
    bool field_bd;
    bool field_be;
    bool field_bf;
    bool field_c0;
    bool field_c1;
    bool field_c2;
    unsigned char pad_c3[1];

#ifdef PORT
    void Read(DbRowReader &from);
    static U32 GetFileSize() { return 196; }
#endif
};

ASSERT_SIZE(DbMusicRow, 0xc4);

struct DbObjectRow {
    char name[100];
    S32 value;
    S32 family;                         // dbfamily.index
    S32 field_6c;
    S32 epoch;
    S32 index;
    S32 hitPoints;
    S32 field_7c;
    float minRange;
    float range;
    float lineOfSight;
    float reloadTime;
    float areaEffect;
    float speed;
    float acceleration;
    float angularAcceleration;
    float maxAngularVelocity;
    float turretMaxAngularVelocity;
    bool field_a8;
    unsigned char pad_a9[3];
    S32 flightTime;
    float field_b0;
    float field_b4;
    bool field_b8;
    unsigned char pad_b9[3];
    S32 field_bc;
    S32 attack;
    S32 armorShock;
    S32 armorArrow;
    S32 armorPierce;
    S32 armorGun;
    S32 armorLaser;
    S32 armorMissile;
    S32 field_dc;                       // dbobjects.index
    S32 ammoType;
    bool inGame;
    unsigned char pad_e5[3];
    float field_e8;
    char script[52];
    S32 classType;
    S32 field_124;
    S32 button;                         // dbbuttons.index
    S32 graphic;                        // dbgraphics.index
    float field_130;
    float field_134;
    float field_138;
    float field_13c;
    float field_140;
    float field_144;
    float field_148;
    float field_14c;
    S32 field_150;                      // dbsounds.index
    S32 field_154;                      // dbsounds.index
    S32 field_158;                      // dbsounds.index
    S32 field_15c;                      // dbsounds.index
    S32 field_160;                      // dbsounds.index
    S32 field_164;                      // dbsounds.index
    S32 repairRate;
    S32 field_16c;
    S32 field_170;
    S32 field_174;
    S32 field_178;
    S32 field_17c;
    S32 field_180;
    S32 field_184;
    S32 field_188;
    S32 field_18c;
    S32 field_190;
    S32 field_194;
    S32 field_198;
    float field_19c;
    bool field_1a0;
    unsigned char pad_1a1[3];
    S32 field_1a4;
    float field_1a8;
    S32 field_1ac;
    S32 field_1b0;
    bool field_1b4;
    bool field_1b5;
    bool field_1b6;
    bool field_1b7;
    bool field_1b8;
    bool field_1b9;
    bool field_1ba;
    bool field_1bb;
    bool field_1bc;
    unsigned char pad_1bd[3];
    S32 leadership;
    S32 field_1c4;
    bool field_1c8;
    bool field_1c9;
    unsigned char pad_1ca[2];
    float field_1cc;
    S32 field_1d0;
    float field_1d4;
    S32 nameString;                     // a string of Language.dll
    S32 field_1dc;
    S32 healingPoints;
    S32 field_1e4;
    bool field_1e8;
    bool field_1e9;
    bool field_1ea;
    unsigned char pad_1eb[1];
    S32 field_1ec;
    bool fireWhileMoving;
    unsigned char pad_1f1[3];
    float field_1f4;
    float field_1f8;
    float field_1fc;
    float outerCollisionSphere;
    float innerCollisionSphere;
    bool field_208;
    bool field_209;
    unsigned char pad_20a[2];
    float missileDelayTime;
    float field_210;
    S32 ammunition;
    bool field_218;
    bool field_219;
    bool affectedByGravity;
    bool shootsHigh;
    S32 field_21c;
    S32 field_220;
    S32 field_224;
    S32 field_228;
    S32 field_22c;
    S32 field_230;
    bool field_234;
    unsigned char pad_235[3];
    S32 upgrade;                        // dbupgrade.index
    S32 conversionPercent;
    float field_240;
    bool field_244;
    bool field_245;
    bool field_246;
    bool field_247;
    bool field_248;
    bool field_249;
    unsigned char pad_24a[2];
    S32 field_24c;                      // dbgfxeffects.index
    S32 field_250;                      // dbgfxeffects.index
    S32 field_254;                      // dbgfxeffects.index
    S32 field_258;                      // dbgfxeffects.index
    S32 field_25c;                      // dbgfxeffects.index
    S32 field_260;                      // dbgfxeffects.index
    S32 field_264;                      // dbgfxeffects.index
    S32 field_268;                      // dbgfxeffects.index
    S32 field_26c;                      // dbgfxeffects.index
    S32 field_270;                      // dbgfxeffects.index
    S32 field_274;                      // dbgfxeffects.index
    S32 field_278;                      // dbgfxeffects.index
    S32 field_27c;                      // dbgfxeffects.index
    S32 field_280;                      // dbgfxeffects.index
    S32 field_284;                      // dbgfxeffects.index
    S32 field_288;                      // dbgfxeffects.index
    S32 field_28c;                      // dbgfxeffects.index
    S32 field_290;                      // dbgfxeffects.index
    S32 field_294;                      // dbgfxeffects.index
    S32 field_298;                      // dbgfxeffects.index
    S32 field_29c;                      // dbgfxeffects.index
    S32 field_2a0;                      // dbgfxeffects.index
    S32 field_2a4;                      // dbgfxeffects.index
    S32 field_2a8;                      // dbgfxeffects.index
    S32 field_2ac;                      // dbgfxeffects.index
    S32 field_2b0;                      // dbgfxeffects.index
    S32 field_2b4;
    S32 field_2b8;
    S32 field_2bc;
    S32 field_2c0;
    S32 field_2c4;
    float field_2c8;
    S32 field_2cc;
    S32 field_2d0;
    S32 field_2d4;
    S32 field_2d8;
    bool field_2dc;
    bool field_2dd;
    bool field_2de;
    bool field_2df;
    bool field_2e0;
    bool field_2e1;
    bool field_2e2;
    bool field_2e3;
    bool field_2e4;
    bool field_2e5;
    bool field_2e6;
    bool field_2e7;
    bool field_2e8;
    bool field_2e9;
    bool field_2ea;
    bool field_2eb;
    bool field_2ec;
    unsigned char pad_2ed[3];
    S32 field_2f0;
    S32 field_2f4;
    S32 field_2f8;
    S32 field_2fc;
    S32 field_300;
    S32 field_304;
    S32 field_308;
    float carryAmount;
    S32 field_310;
    S32 maxObjectsCarried;
    bool field_318;
    bool field_319;
    bool buildOnElevation;
    unsigned char pad_31b[1];
    S32 field_31c;
    S32 field_320;
    S32 field_324;                      // dbobjects.index
    S32 field_328;                      // dbobjects.index
    S32 field_32c;
    S32 field_330;
    S32 field_334;
    S32 field_338;
    S32 field_33c;
    S32 field_340;                      // a string of Language.dll
    S32 field_344;
    S32 field_348;
    S32 field_34c;
    S32 field_350;
    float field_354;
    float field_358;
    float field_35c;
    float field_360;
    float field_364;
    float field_368;
    bool field_36c;
    unsigned char pad_36d[3];
    S32 field_370;
    S32 buildTechCount;
    S32 tech;                           // dbtechtree.id
    bool field_37c;
    bool field_37d;
    bool field_37e;
    bool field_37f;
    bool field_380;
    bool field_381;
    unsigned char pad_382[2];
    S32 field_384;                      // dbobjects.index
    S32 power;
    S32 field_38c;
    S32 behavior;                       // dbunitbehavior.index
    S32 field_394;
    float field_398;
    float field_39c;
    float field_3a0;
    float field_3a4;
    float field_3a8;
    bool field_3ac;
    bool field_3ad;
    bool field_3ae;
    bool field_3af;
    bool field_3b0;
    char field_3b1[100];
    char field_415[100];
    unsigned char pad_479[3];
    S32 buildTechs[200];                // dbtechtree.id
#ifdef PORT
    // The Art of Conquest's, else 0
    bool field_aoc_2eb;
    bool field_aoc_381;
    S32 field_aoc_47c;
    S32 field_aoc_480;
    bool field_aoc_7a4;
#endif

#ifdef PORT
    void Read(DbRowReader &from);
    static U32 GetFileSize() { return IsConquest() ? 1960 : 1948; }
#endif
};

ASSERT_SIZE(DbObjectRow, 0x79c);

struct DbPremadeCivRow {
    S32 value;
    S32 index;
    char name[100];
    S32 checksum;
    S32 nameString;                     // a string of Language.dll
    S32 epochsString;                   // a string of Language.dll

#ifdef PORT
    void Read(DbRowReader &from);
    static U32 GetFileSize() { return 120; }
#endif
};

ASSERT_SIZE(DbPremadeCivRow, 0x78);

struct DbRandomMapRow {
    S32 value;
    S32 field_4;
    char name[100];
    S32 field_6c;
    S32 field_70;
    S32 field_74;
    S32 field_78;
    S32 field_7c;
    S32 field_80;

#ifdef PORT
    void Read(DbRowReader &from);
    static U32 GetFileSize() { return 132; }
#endif
};

ASSERT_SIZE(DbRandomMapRow, 0x84);

struct DbSoundRow {
    char name[100];
    S32 value;
    S32 index;
    S32 field_6c;
    S32 field_70;
    S32 field_74;
    bool field_78;
    unsigned char pad_79[3];
    S32 field_7c;
    S32 field_80;

#ifdef PORT
    void Read(DbRowReader &from);
    static U32 GetFileSize() { return 132; }
#endif
};

ASSERT_SIZE(DbSoundRow, 0x84);

struct DbStartingResourcesRow {
    char name[100];
    S32 value;
    S32 index;
    S32 nameString;                     // a string of Language.dll
    S32 food;
    S32 wood;
    S32 stone;
    S32 gold;
    S32 iron;

#ifdef PORT
    void Read(DbRowReader &from);
    static U32 GetFileSize() { return 132; }
#endif
};

ASSERT_SIZE(DbStartingResourcesRow, 0x84);

struct DbTechTreeRow {
    char name[100];
    S32 value;
    S32 id;
    S32 fromEpoch;
    S32 toEpoch;
    S32 event;                          // dbevents.row
    S32 field_78;                       // dbevents.row
    S32 costWood;
    S32 costStone;
    S32 field_84;
    S32 costGold;
    S32 field_8c;
    S32 costIron;
    S32 costFood;
    S32 timeMs;
    S32 field_9c;                       // dbtechtree.id
    S32 field_a0;                       // dbtechtree.id
    S32 field_a4;                       // dbtechtree.id
    S32 field_a8;                       // dbtechtree.id
    S32 object;                         // dbobjects.index
    S32 button;                         // dbbuttons.index
    bool makesObject;
    bool field_b5;
    unsigned char pad_b6[2];
    S32 nameString;                     // a string of Language.dll
    S32 kind;
    S32 field_c0;
    S32 field_c4;
    S32 field_c8;
    S32 field_cc;
    S32 field_d0;
    S32 field_d4;
    S32 field_d8;
    S32 field_dc;
    S32 field_e0;
    float field_e4;
    float field_e8;
    float field_ec;
    float field_f0;
    bool field_f4;
    bool field_f5;
    unsigned char pad_f6[2];
    S32 field_f8;
    S32 field_fc;
    S32 field_100;
    S32 field_104;
#ifdef PORT
    // The Art of Conquest's, else 0
    bool field_aoc_f6;
    bool field_aoc_f7;
    bool field_aoc_f8;
    bool field_aoc_f9;
    bool field_aoc_fa;
#endif

#ifdef PORT
    void Read(DbRowReader &from);
    static U32 GetFileSize() { return IsConquest() ? 268 : 264; }
#endif
};

ASSERT_SIZE(DbTechTreeRow, 0x108);

struct DbTerrainRow {
    char name[100];
    S32 value;
    S32 index;
    S32 field_6c;
    S32 nameString;                     // a string of Language.dll
    S32 field_74;
    S32 field_78;
    S32 texturesWide;
    S32 texturesHigh;
    bool field_84;
    bool field_85;
    bool field_86;
    unsigned char pad_87[1];
    S32 field_88;
    S32 rangeFirst[3];
    S32 rangeLast[3];
    S32 field_a4;
    S32 field_a8;
    S32 field_ac;
    S32 color[3];
    S32 field_bc;
    float field_c0;
    float field_c4;
    bool field_c8;
    bool field_c9;
    bool field_ca;
    bool field_cb;

#ifdef PORT
    void Read(DbRowReader &from);
    static U32 GetFileSize() { return 204; }
#endif
};

ASSERT_SIZE(DbTerrainRow, 0xcc);

struct DbTerrainTypeRow {
    char name[100];
    S32 value;
    S32 index;
    S32 field_6c;
    S32 field_70;
    S32 nameString;                     // a string of Language.dll
    S32 field_78;
    bool field_7c;
    unsigned char pad_7d[3];

#ifdef PORT
    void Read(DbRowReader &from);
    static U32 GetFileSize() { return 128; }
#endif
};

ASSERT_SIZE(DbTerrainTypeRow, 0x80);

struct DbUnitBehaviorRow {
    char name[100];
    S32 value;
    S32 index;
    bool field_6c;
    bool field_6d;
    bool field_6e;
    bool field_6f;
    bool field_70;
    bool field_71;
    bool field_72;
    unsigned char pad_73[1];
    S32 field_74;
    S32 field_78;

#ifdef PORT
    void Read(DbRowReader &from);
    static U32 GetFileSize() { return 124; }
#endif
};

ASSERT_SIZE(DbUnitBehaviorRow, 0x7c);

struct DbUnitSetRow {
    char name[100];
    S32 value;
    S32 index;
    S32 families[8];                    // dbfamily.index
    S32 objects[8];                     // dbobjects.index
    S32 field_ac;                       // dbunitset.index
    S32 field_b0;                       // dbunitset.index
    bool field_b4;
    unsigned char pad_b5[3];

#ifdef PORT
    void Read(DbRowReader &from);
    static U32 GetFileSize() { return 184; }
#endif
};

ASSERT_SIZE(DbUnitSetRow, 0xb8);

struct DbUpgradeRow {
    char name[100];
    float stepAttack;
    float stepHitPoints;
    float stepSpeed;
    float stepRange;
    float stepShock;
    float stepArrow;
    float stepPierce;
    float stepGun;
    float stepLaser;
    float stepMissile;
    float stepFlightTime;
    float stepLeadership;
    float stepAreaEffect;
    float stepTransport;
    float costAttack;
    float costHitPoints;
    float costSpeed;
    float costRange;
    float costShock;
    float costArrow;
    float costPierce;
    float costGun;
    float costLaser;
    float costMissile;
    float costFlightTime;
    float costLeadership;
    float costRepair;
    float costAreaEffect;
    float costTransport;
    S32 field_d8;
    S32 value;
    S32 index;
    S32 field_e4;
    S32 field_e8;
    bool field_ec;
    unsigned char pad_ed[3];

#ifdef PORT
    void Read(DbRowReader &from);
    static U32 GetFileSize() { return 240; }
#endif
};

ASSERT_SIZE(DbUpgradeRow, 0xf0);

struct DbWeaponToHitRow {
    char name[100];
    S32 value;
    S32 index;
    S32 percentShock;
    S32 percentArrow;
    S32 percentPierce;
    S32 percentGun;
    S32 percentLaser;
    S32 percentMissile;

#ifdef PORT
    void Read(DbRowReader &from);
    static U32 GetFileSize() { return 132; }
#endif
};

ASSERT_SIZE(DbWeaponToHitRow, 0x84);

struct DbWorldRow {
    float field_0;
    float field_4;
    S32 value;
    S32 index;
    S32 field_10;
    S32 field_14;
    S32 field_18;

#ifdef PORT
    void Read(DbRowReader &from);
    static U32 GetFileSize() { return 28; }
#endif
};

ASSERT_SIZE(DbWorldRow, 0x1c);

#ifdef PORT
// The Art of Conquest's
struct DbCivPowerRow {
    char name[100];
    S32 value;
    S32 number;
    float cost;
    S32 unitSet;                        // dbunitset.index
    S32 tech;
    S32 field_aoc_78;
    S32 field_aoc_7c;
    S32 field_aoc_80;
    float field_aoc_84;
    S32 field_aoc_88;
    S32 field_aoc_8c;
    S32 field_aoc_90;
    S32 field_aoc_94;

    void Read(DbRowReader &from);
    static U32 GetFileSize() { return 152; }
};
#endif

#endif
