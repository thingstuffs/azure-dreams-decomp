#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#ifndef MODULE_DUNGEON_OVL_D5B0B8_H
#define MODULE_DUNGEON_OVL_D5B0B8_H

#include "common.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/game_work.h"
#include "engine/node.h"
#include "engine/node/allocation.h"

   /* saved_arg1 in func_801708B8 */

typedef struct Copy16 {
    s32 word[4];
} Copy16;

typedef struct { Copy16 block[3]; } Copy48;

extern void select_sprite_entry(void *, u8, s32);
extern void func_80047784(void *, u8, s32);
#include "dungeon/effect/tracked_sprite.h"

extern u8 D_800D5594[];
extern s8 view_direction_depth_biases[];
extern u8 u_boat_linked_effect_direction_frames[];

/* Creates an owner-linked object with copied position and direction-adjusted sprite data. */
#endif
