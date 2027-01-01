#include "script_symbols.h"
#include "engine/graphics.h"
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
#include "shared/item_ids.h"
#include "dungeon/level/movement_limits.h"
#include "script_symbols.h"

typedef struct {
    u8 x;
    u8 y;
} CoordBuf;

/* Cycle the floor palette. After the ending, start a 64-tick countdown if no Wind Crystal is held, stored in inventory or on the floor.
 * Once started, the countdown runs to completion and tries to place one even if a crystal has since appeared. */
void animate_and_schedule_dungeon_spawn(FloorAnimationBody *animation, struct ObjectPosition *unused_position,
                                        struct SpriteFrameState *unused_sprite) {
    DungeonItemEntry spawn_data;
    CoordBuf spawn_tile;
    s16 spawn_height;
    s32 height_result;
    s16 anim_ticks;
    s16 anim_offset;

    anim_ticks = animation->row_ticks - 1;
    animation->row_ticks = anim_ticks;
    if (anim_ticks <= 0) {
        animation->row_ticks = 1;
        anim_offset = animation->row + 8;
        animation->row = anim_offset;
        if (anim_offset >= 0x70) {
            animation->row = 0;
        }
        upload_vram_row_and_cache(spawn_animation_vram_rows + (animation->row * 2), CLUT_ID(0, 462), 1,
                                  PALETTES_NOT_KEPT);
    }
    if ((test_resident_bit(F_end_ending) != 0) && (has_inventory_item(ITEM_KIND_CRYSTAL, ITEM_WIND_CRYSTAL) == 0) &&
        (has_ground_item(ITEM_KIND_CRYSTAL, ITEM_WIND_CRYSTAL) == 0)) {
        DungeonItemEntry *item = &held_item_record;
        if ((item->subtype != ITEM_WIND_CRYSTAL) || (item->kind != ITEM_KIND_CRYSTAL)) {
            if (animation->spawn_delay == 0) {
                animation->spawn_delay = 64;
            }
        }
    }
    if (animation->spawn_delay != 0) {
        animation->spawn_delay--;
        if (animation->spawn_delay == 0) {
            spawn_data.subtype = ITEM_WIND_CRYSTAL;
            spawn_data.kind = ITEM_KIND_CRYSTAL;
            spawn_data.amount = 0;
            spawn_data.flags = 0;
            do {

            } while (select_dungeon_spawn_tile(&spawn_tile.x, &spawn_tile.y) < 0);
            height_result = sample_terrain_surface_height(tile_center(spawn_tile.x), tile_center(spawn_tile.y),
                                                          TERRAIN_FROM_TOP);
            spawn_height = height_result;
            place_item_at_valid_floor_position(spawn_tile.x, spawn_tile.y, spawn_height,
                                               get_item_sprite_source(&spawn_data), &spawn_data);
        }
    }
}
