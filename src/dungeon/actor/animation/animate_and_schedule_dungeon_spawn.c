#include "shared/object_node.h"
#include "dungeon/player/held_item_kind_data.h"
#include "common.h"
#include "dungeon/level.h"
#include "shared/dungeon_height_query.h"
#include "shared/entity.h"
#include "dungeon/actor.h"
#include "dungeon/actor/effect.h"
#include "engine/runtime.h"
#include "dungeon/actor/animation.h"
#include "dungeon/effect/sprite.h"




typedef struct {
    u8 x;
    u8 y;
} CoordBuf;

void upload_vram_row_and_cache(void *, s32, s32, s32); /* Unprototyped: uses the value as a pointer where the definition has an integer (or the reverse) */

/* Advance the animation and handle delayed object spawning. */
void animate_and_schedule_dungeon_spawn(EntityRec *state, struct ObjectPosition *unused_1,
                                        struct SpriteFrameState *unused_2) {
    DungeonItemEntry spawn_data;
    CoordBuf spawn_tile;
    s16 spawn_height;
    s16 spawn_delay;
    s32 height_result;
    u16 anim_ticks;
    u16 anim_offset;

    anim_ticks = ((u16)state->x.w.i) - 1;
    state->x.w.i = anim_ticks;
    if ((anim_ticks << 0x10) <= 0) {
        state->x.w.i = 1U;
        anim_offset = ((u16)state->y.w.i) + 8;
        state->y.w.i = anim_offset;
        if ((s16) anim_offset >= 0x70) {
            state->y.w.i = 0U;
        }
        upload_vram_row_and_cache(spawn_animation_vram_rows + ((s16) ((u16)state->y.w.i) * 4), 0x7380, 1, 2);
    }
    if ((test_resident_bit(0xA2) != 0) && ((has_saved_entry_key(6, 3) << 0x10) == 0) && ((has_active_dungeon_cell_key(6, 3) << 0x10) == 0)) {
        DungeonItemEntry *item = &held_item_record;
        if ((item->subtype != 3) || (item->kind != 6)) {
            if ((*(s16 *)&state->z) == 0) {
                state->z.w.frac = 0x40;
            }
        }
    }
    if ((*(s16 *)&state->z) != 0) {
        spawn_delay = (u16) (*(s16 *)&state->z) - 1;
        state->z.w.frac = spawn_delay;
        if ((spawn_delay << 0x10) == 0) {
            spawn_data.subtype = 3;
            spawn_data.kind = 6;
            spawn_data.amount = 0;
            spawn_data.flags = 0;
            do {

            } while ((select_dungeon_spawn_tile(&spawn_tile.x, &spawn_tile.y) << 0x10) < 0);
            height_result = (s16)sample_terrain_surface_height((spawn_tile.x << 6) | 0x20, (spawn_tile.y << 6) | 0x20, -0x400);
            spawn_height = height_result;
            place_item_at_valid_floor_position(spawn_tile.x, spawn_tile.y, spawn_height, get_item_sprite_source(&spawn_data), &spawn_data);
        }
    }
}
