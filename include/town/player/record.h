#ifndef TOWN_PLAYER_RECORD_H
#define TOWN_PLAYER_RECORD_H

#include "common.h"
#include "shared/minigame_body.h"

struct KeimaState;

/* spawn_town_player clears a 0x88-byte node buffer: its 0x20-byte
 * ObjectNodeHeader precedes this 0x68-byte body. Position and sprite storage
 * are supplied separately through the header. The same body sits in the scene
 * object anchor (town_player_record) and, in the course minigame, in the
 * node spawn_minigame_player makes, where the course minigame keeps its
 * speed, impulse and lap progress in the tail (update_player_minigame_motion).
 * action_callback runs once per frame from update_town_player, or from update_player_on_bicycle; the
 * invoke_object_state_callback action runs sub_callback. Both are called with
 * (body, position, sprite); the installed routines take none to four parameters,
 * so the slots are declared without a parameter list. */
typedef struct TownPlayerRecord {
    /* 0x00 */ void (*action_callback)();
    /* 0x04 */ void (*sub_callback)();
    /* 0x08 */ s16 ride_decision_or_race_phase; /* scene action state and course phase */
    /* 0x0A */ s16 timer;
    /* 0x0C */ u8 pad_0C[2];
    /* 0x0E */ u16 saved_facing;
    /* 0x10 */ s16 facing;
    /* 0x12 */ s16 facing_sector;
    /* 0x14 */ u8 pad_14[2];
    /* 0x16 */ s16 sprite_mode;
    /* 0x18 */ s16 display_facing;
    /* 0x1A */ u8 pad_1A[2];
    /* 0x1C */ u8 *direction_frames; /* per-sector frame bytes chosen by dispatch_selected_entry_if_nonzero */
    /* 0x20 */ u8 pad_20[0xC];
    /* 0x2C */ void *carried_object;
    /* 0x30 */ s16 move_target_x;
    /* 0x32 */ s16 move_target_y;
    /* 0x34 */ s16 move_target_z;
    /* 0x36 */ s16 target_x_or_item_subtype;
    /* 0x38 */ s16 target_y_or_item_kind;
    /* 0x3A */ u8 pad_3A[4];
    /* 0x3E */ u16 step_sound_timer; /* counted down while a direction is held; a footstep sounds at multiples of 12 or 8 when overlay_height_in_range is set */
    /* 0x40 */ s32 slot;
    /* 0x44 */ u8 ***direction_frame_sets;
    /* 0x48 */ s32 speed;
    /* 0x4C */ s32 landing_effect_flags;
    /* 0x50 */ MinigameProgressPair16 progress; /* completed laps and current course rectangle */
    /* 0x54 */ struct KeimaState *course; /* the race-track owner (start_race_track_minigame stores it) */
    /* 0x58 */ s32 impulse_x;
    /* 0x5C */ s32 impulse_y;
    /* 0x60 */ u8 pad_60[8];
} TownPlayerRecord;

/* TownPlayerRecord.sprite_mode selects the player’s clothes and movement animations. */
enum TownSpriteMode {
    TOWN_SPRITE_NORMAL = 0, /* Use the normal player sprites and running actions */
    TOWN_SPRITE_SWIMSUIT = 1, /* Use the swimsuit bundle and water movement controls */
};

/* TownPlayerRecord.facing_sector caches the last camera-relative sprite direction. */
/* The unset value forces the first frame refresh. Angles are sector centers in degrees of view minus heading. */
enum TownFacingSector { TOWN_SECTOR_UNSET = -1, TOWN_SECTOR_NEG_90 = 0, TOWN_SECTOR_NEG_45 = 1, TOWN_SECTOR_ALIGNED = 2, TOWN_SECTOR_POS_45 = 3, TOWN_SECTOR_POS_90 = 4, TOWN_SECTOR_POS_135 = 5, TOWN_SECTOR_OPPOSITE = 6, TOWN_SECTOR_NEG_135 = 7 };

/* The scene object anchor's own body: the town player. */
#include "shared/town_handler.h"

/* The town player node stores an ObjectNodeHeader followed by a TownPlayerRecord. */
#define TOWN_PLAYER_NODE_WORDS 0x22 /* Clear the complete player node in both town and course setup */

#endif
