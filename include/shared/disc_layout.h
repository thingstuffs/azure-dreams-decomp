#ifndef SHARED_DISC_LAYOUT_H
#define SHARED_DISC_LAYOUT_H

/* First sectors of files on the disc, and of parts of the two large ones, as the code gives them to the drive. */
enum DiscSector {
    /* in TOWN/TOWN.BIN, which begins at 0xC05 */
    DISC_TOWN_SPRITES = 0x1B8D, /* sprite resources FIRST_TOWN_SPRITE_RESOURCE and up */
    /* STRT/M_GAME1.STR: sound of the town's games */
    DISC_TOWN_SOUND = 0x2C3D,
    /* in DUNGEON/DUNGEON.BIN, which begins at 0x3016 */
    DISC_FLOOR_MONSTERS = 0x3F5E, /* one sector for each set of monsters and terrain that a floor can have */
    DISC_BELDO_LARGE_SPRITES = 0x421F,
    DISC_MONSTER_CODE = 0x4340,
    DISC_GHOSH_CODE = 0x569C,
    DISC_BELDO_LARGE_CODE = 0x56B1,
    DISC_MONSTER_SPRITES = 0x56D6, /* sprite resources 1 to 0x39, but not 0x38, which is at DISC_BELDO_LARGE_SPRITES */
    DISC_SPELL_EFFECTS = 0x607F,
    /* STR/MERGE.STR, sound of the tower, is the value of cd_cue_base */
    /* STR/STAFROLL.STR: the music of the credits */
    DISC_CREDITS_SOUND = 0x15B7C
};

/* A sprite resource: the frames and parts, then the image. The large Beldo has more frames. */
#define SPRITE_BUNDLE_SECTORS 0x1A
#define SPRITE_IMAGE_SECTORS 0x11
#define SPRITE_RESOURCE_SECTORS (SPRITE_BUNDLE_SECTORS + SPRITE_IMAGE_SECTORS)
#define BELDO_LARGE_BUNDLE_SECTORS 0x4E
#define FIRST_TOWN_SPRITE_RESOURCE 0x3A

/* The code of a monster is on the disc seven times, once for each place in memory; the code of Ghosh and of the large
 * Beldo is there once. */
#define MONSTER_CODE_SECTORS 12
#define MONSTER_CODE_GHOSH_SECTORS 0x18 /* Read the two-bank Ghosh module */
#define MONSTER_CODE_BELDO_LARGE_SECTORS 0x24 /* Read the three-bank large Beldo module */
#define MONSTER_CODE_SLOTS 7

#define SPELL_EFFECT_SECTORS 12

/* A piece of sound in one of the .STR files, for the last two arguments of sound_set_cd_cue_parameters: the first word has
 * the channel of the piece above its first sector, the second word the file number above its last sector. The sectors are
 * counted from the beginning of the .STR file (audio_dispatch_stream_request). */
#define CD_SOUND_FROM(channel, sector) ((channel) << 24 | (sector))
#define CD_SOUND_TO(file, sector) ((file) << 24 | (sector))

/* in DISC_TOWN_SOUND */
#define TOWN_SOUND_NO_RECORD_FROM CD_SOUND_FROM(0, 0) /* the game is over and the best score stands */
#define TOWN_SOUND_NO_RECORD_TO CD_SOUND_TO(1, 0x290)
/* End-of-game record cue, also used for a tied gym best or a perfect snowball score. */
#define TOWN_SOUND_RECORD_FROM CD_SOUND_FROM(1, 1)
#define TOWN_SOUND_RECORD_TO CD_SOUND_TO(1, 0x271)
#define TOWN_SOUND_SELFI_FROM CD_SOUND_FROM(2, 2) /* Selfi disappears by magic */
#define TOWN_SOUND_SELFI_TO CD_SOUND_TO(1, 0xEA)
/* at cd_cue_base */
#define TOWER_SOUND_FUSION_FROM CD_SOUND_FROM(0, 0)
#define TOWER_SOUND_FUSION_TO CD_SOUND_TO(1, 0x530)
#define TOWER_SOUND_REPLACE_FROM CD_SOUND_FROM(4, 0xAD4) /* a monster becomes another one */
#define TOWER_SOUND_REPLACE_TO CD_SOUND_TO(5, 0xCC4)
#define TOWER_SOUND_DOOR_FROM CD_SOUND_FROM(6, 0x65E) /* the entrance of the tower */
#define TOWER_SOUND_DOOR_TO CD_SOUND_TO(3, 0x8B6)
/* in DISC_CREDITS_SOUND */
#define CREDITS_SOUND_FROM CD_SOUND_FROM(0, 0)
#define CREDITS_SOUND_TO CD_SOUND_TO(1, 0x93C8)

#endif
