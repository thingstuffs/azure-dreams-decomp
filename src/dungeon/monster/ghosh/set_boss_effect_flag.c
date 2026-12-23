#include "common.h"
#include "shared/dungeon_floor.h"
#include "dungeon/level/floor_flags.h"


/* Sets bit 0x40 in dungeon_floor_flags. */
void set_boss_effect_flag(void) {
    dungeon_floor_flags |= FLOOR_CAMERA_REFRESH;
}
