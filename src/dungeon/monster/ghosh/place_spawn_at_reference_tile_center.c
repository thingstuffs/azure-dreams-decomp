#include "common.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "dungeon/effect.h"
#include "dungeon/monster/ghosh.h"
#include "dungeon/level/terrain_surface_height_api.h"

/* Invokes the placement helper at the tile center using the current entity value. */
void place_spawn_at_reference_tile_center(void) {
    setup_object_within_planar_range(
        &g_dungeon_status.monster_spawn_table,
        tile_origin(reference_tile_object.tile_x) | TILE_SIZE / 2,
        tile_origin(reference_tile_object.tile_y) | TILE_SIZE / 2,
        dungeon_actor_ring_anchor->ground_height,
        1,
        0x400
        );
}
