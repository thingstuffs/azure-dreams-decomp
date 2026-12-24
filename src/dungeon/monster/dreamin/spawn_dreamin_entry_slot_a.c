#include "common.h"
#include "dungeon/monster/dreamin.h"

struct ActorRecord *(*const dreamin_slot_a_spawn_entry[1])(s16, s16, s16, s16) __attribute__((aligned(4))) = {
    move_expand_and_fade_effect_sprite
};
