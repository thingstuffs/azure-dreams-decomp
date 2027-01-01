#include "shared/runtime_dispatch.h"
#include "common.h"
#include "shared/dungeon_floor.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/level/floor_flags.h"

/* Sets the spawn tile to (32, 49), sets a dispatch flag and hides the floor map. */
void set_spawn_point_and_hide_floor_map(void) {
    runtime_dispatch_state.spawn_x = 32;
    runtime_dispatch_state.spawn_y = 49;
    runtime_dispatch_state.entry_flags |= DUNGEON_ENTRY_USE_SPAWN_TILE;
    dungeon_floor_flags |= FLOOR_MAP_VIEW_HIDDEN;
}
