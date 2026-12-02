#ifndef TOWN_PLAYER_RECORD_H
#define TOWN_PLAYER_RECORD_H

#include "common.h"
#include "shared/minigame_body.h"

struct KeimaState;

/* initialize_scene_for_mode clears a 0x88-byte node buffer: its 0x20-byte
 * ObjectNodeHeader precedes this 0x68-byte body. Position and sprite storage
 * are supplied separately through the header. The same body sits in the scene
 * object anchor (scene_object_payload_alias) and, in the course minigame, in the
 * node init_view_reference_entity makes, where the course minigame keeps its
 * speed, impulse and lap progress in the tail (update_player_minigame_motion).
 * action_callback runs once per frame from rebuild_menu_node_list; the
 * invoke_object_state_callback action runs sub_callback. Both are called with
 * (body, position, sprite); the installed routines take two to four parameters,
 * so the slots are declared without a parameter list. */
typedef struct TownPlayerRecord {
    /* 0x00 */ void (*action_callback)();
    /* 0x04 */ void (*sub_callback)();
    /* 0x08 */ s16 state; /* course minigame phase (0-4); tested by the scene actions */
    /* 0x0A */ s16 timer;
    /* 0x0C */ u8 pad_0C[2];
    /* 0x0E */ u16 saved_facing;
    /* 0x10 */ s16 facing;
    /* 0x12 */ s16 facing_sector;
    /* 0x14 */ u8 pad_14[2];
    /* 0x16 */ s16 unk_16;
    /* 0x18 */ s16 display_facing;
    /* 0x1A */ u8 pad_1A[2];
    /* 0x1C */ u8 *direction_frames; /* per-sector frame bytes chosen by dispatch_selected_entry_if_nonzero */
    /* 0x20 */ u8 pad_20[0xC];
    /* 0x2C */ void *carried_object;
    /* 0x30 */ s16 move_target_x;
    /* 0x32 */ s16 move_target_y;
    /* 0x34 */ s16 move_target_z;
    /* 0x36 */ s16 target_x;
    /* 0x38 */ s16 target_y;
    /* 0x3A */ u8 pad_3A[4];
    /* 0x3E */ u16 step_sound_timer; /* counts down to the next footstep sound while walking */
    /* 0x40 */ s32 slot;
    /* 0x44 */ s32 **handler_entries;
    /* 0x48 */ s32 speed;
    /* 0x4C */ s32 flags;
    /* 0x50 */ MinigameProgressPair16 progress; /* completed laps and current course rectangle */
    /* 0x54 */ struct KeimaState *course; /* the race-track owner (initialize_race_track_interface stores it) */
    /* 0x58 */ s32 impulse_x;
    /* 0x5C */ s32 impulse_y;
    /* 0x60 */ u8 pad_60[8];
} TownPlayerRecord;

/* The scene object anchor's own body: the town player. */
extern TownPlayerRecord scene_object_payload_alias;


#endif
