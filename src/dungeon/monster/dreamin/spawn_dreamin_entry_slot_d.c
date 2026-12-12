#include "common.h"
#include "dungeon/monster/dreamin.h"

/* entry; owner: dungeon/func_80DA1000. */
void *(*const dreamin_slot_d_spawn_entry[1])(s16, s16, s16, s16) __attribute__((aligned(4))) = {
    move_and_fade_effect_sprite
};
