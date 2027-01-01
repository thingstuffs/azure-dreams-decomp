/* Named dungeon globals. */
#ifndef DUNGEON_GLOBALS_H
#define DUNGEON_GLOBALS_H
#include "shared/sprite_part_command.h"

#include "common.h"
#include "sdk/libgte_matrix.h"

extern s16 teleport_hue_by_class[];
extern SpritePartCommand linked_graphic_sprite_entries[];
extern s32 particle_object_flags;
extern u8 player_alternate_motion_frames[];
extern u8 player_put_down_frames[];
extern u8 player_tile_motion_frames[];

extern s16 actor_hop_target_height;
extern s16 lift_jitter_offsets[2];
extern SpritePartCommand visual_object_sprite_data;

/* Blocks normal actions during a camera target change. Some tracking callbacks count it down, while others clear it
 * when the transition ends. */
extern u8 camera_transition_timer;

extern CVECTOR *actor_effect_color_targets[4];

#endif
