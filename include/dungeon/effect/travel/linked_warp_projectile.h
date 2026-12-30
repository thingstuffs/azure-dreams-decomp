#ifndef DUNGEON_EFFECT_TRAVEL_LINKED_WARP_PROJECTILE_H
#define DUNGEON_EFFECT_TRAVEL_LINKED_WARP_PROJECTILE_H

#include "common.h"
#include "shared/animation_views.h"

/* The body installed by create_linked_sprite_pieces and updated by
 * update_warp_projectile_and_water_hits. The first 0x20 bytes are animation state. */
typedef struct LinkedWarpProjectileBody {
    MATRIX animation_state;
    struct ObjectNodeHeader *linked_node; /* the piece that this one copies, 0 for the first; see WARP_MARKED_PARENT */
    u8 pad_24[0x8];
    s16 phase;
    u8 pad_2E[0x2];
    s16 fade_ticks;
    s16 animation_step;
    s16 heading;
    s16 animation_end;
    s16 animation_start;
    u8 pad_3A[0x2];
    /* UNION: gaia_shoot.c:update_warp_projectile_and_water_hits writes the halves of current_tile, compares both tiles
     * as one word and then copies the halves of current_tile to previous_tile. */
    union {
        s32 packed;
        struct {
            s16 x;
            s16 y;
        } tile;
    } current_tile, previous_tile;
    u16 hit_direction;
    s16 tiles_left;
    s16 piece_index;
} LinkedWarpProjectileBody;

/* linked_node without the top bit of the address. In the parts of the homing attack this mark means a copy that stands where
 * its parent stands now; here every copy does, and the updater only puts the bit back. */
#define WARP_MARKED_PARENT(node) ((struct ObjectNodeHeader *)((u32)(node) & 0x7FFFFFFF))
#define WARP_PARENT(link) ((struct ObjectNodeHeader *)((u32)(link) | 0x80000000))

#endif
