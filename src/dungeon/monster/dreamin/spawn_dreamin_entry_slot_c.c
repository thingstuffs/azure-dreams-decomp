#include "common.h"
#include "dungeon/monster/dreamin.h"

/* entry; owner: dungeon/func_80DA7000. */
void *(*const dreamin_slot_c_spawn_entry[1])(s16, s16, s16, s16) __attribute__((aligned(4))) = {
    damp_effect_motion_and_fade_sprite
};
