#include "common.h"
#include "dungeon/monster/dreamin.h"

/* entry; owner: dungeon/func_80DB3000. */
void *(*const dreamin_slot_a_spawn_entry[1])(s16, s16, s16, s16) __attribute__((aligned(4))) = {
    move_expand_and_fade_effect_sprite
};
