#include "common.h"
#include "shared/dungeon_floor.h"
#include "dungeon/level/floor_flags.h"


/* Sets FLOOR_CAMERA_REFRESH in dungeon_floor_flags. */
void request_dungeon_camera_refresh(void) {
    dungeon_floor_flags |= FLOOR_CAMERA_REFRESH;
}
