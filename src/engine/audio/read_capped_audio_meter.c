#include "common.h"
#include "engine/audio.h"
#include "shared/dungeon_floor.h"
#include "slus/runtime_directory.h"

/* Return the current value capped at 40 in SCENE_CATEGORY_DUNGEON, or zero otherwise. */
s32 get_capped_dungeon_floor(void)
{
    if (runtime_dispatch_mode_alias[0] == SCENE_CATEGORY_DUNGEON) {
        s32 capped_floor = 0x28;
        s32 floor_number = floor_generation_state.floor_number;

        if (floor_number < 0x29) {
            capped_floor = floor_number;
        }
        return capped_floor;
    }
    return 0;
}
