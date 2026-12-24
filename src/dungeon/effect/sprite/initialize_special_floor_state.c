#include "shared/runtime_dispatch.h"
#include "common.h"
#include "shared/dungeon_floor.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/level/floor_flags.h"



/* Set the state values to 0x20 and 0x31 and enable the associated flags. */
void initialize_special_floor_state(void) {
    runtime_dispatch_state.spawn_x = 0x20;
    runtime_dispatch_state.spawn_y = 0x31;
    runtime_dispatch_state.flags16 |= 1;
    dungeon_floor_flags |= FLOOR_MAP_VIEW_HIDDEN;
}
